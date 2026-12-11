//! Daily A/B installation. Physical writes are restricted to the inactive slot and alternate journal.
#[path = "../common.rs"]
mod common;
#[path = "../port.rs"]
mod port;
#[cfg(test)]
#[path = "../simulated.rs"]
mod simulated;

use serde::Deserialize;
use serde_json::json;
use sftool_lib::common::ram_command::{Command, DownloadStub, RamCommand, Response};
use sftool_lib::common::sifli_debug::{SifliDebug, SifliUartCommand};
use sftool_lib::read_flash::ReadFlashTrait;
use sftool_lib::sf32lb52::SF32LB52Tool;
use sftool_lib::speed::SpeedTrait;
use sftool_lib::utils::Utils;
use sftool_lib::{BeforeOperation, CancelToken, ReadFlashFile, ReadFlashParams, SifliToolBase};
use sha2::{Digest, Sha256};
use std::fs::{self, File};
use std::io::{self, Read, Write};
use std::path::{Path, PathBuf};
use std::time::{Duration, Instant};

type Result<T> = std::result::Result<T, Box<dyn std::error::Error>>;
const STUB_SHA: &str = "d4db9c27a0539da431fd253ee4b09c8d3ddb033bf0dc1ae4cc3bf322fa069e43";
// Original board, shared by both production receiver/boot pairs.
const FTAB_SHA: &str = "e46d9f470763558719a948b50aed936eebaf276b237fbb6f514941a0368aaef3";
// Exact 60 KiB flash readbacks, including the 0xff tail.
const BOOT_SHAS: [&str; 2] = [
    "b6151c37cf452ed06883f18036f91d35c6b60e0b7708cc0cfb7d5e1515b6651a", // 11/20 pair
    "50ae289d56489e942073215692dc9f5a890dac03cd8135bdfada5b3061087278", // 12/11 pair
];
const SLOTS: [u32; 2] = [0x1202_0000, 0x1242_0000];
const SLOT_BYTES: usize = 0x400000;
const META: u32 = 0x12da_0000;
const UNIT: usize = 8192;
const SECTOR: usize = 4096;
const CHUNK: usize = 65536;
const SIGNED: usize = 336;

fn require(ok: bool, message: &str) -> Result<()> {
    if ok { Ok(()) } else { Err(io::Error::other(message).into()) }
}

fn hash(data: &[u8]) -> String { format!("{:x}", Sha256::digest(data)) }

fn save(path: &Path, data: &[u8]) -> Result<()> {
    let mut file = File::create_new(path)?;
    file.write_all(data)?;
    file.sync_all()?;
    Ok(())
}

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct Config {
    port: String,
    out: PathBuf,
    cancel: PathBuf,
    stub: PathBuf,
    codec: PathBuf,
    codec_sha: String,
    candidate_sha: String,
    stable_header_sha: String,
    legacy: bool,
    token: u32,
    pause_after_first_body: bool,
    recovery: bool,
}

trait Nor {
    fn read(&mut self, name: &str, address: u32, length: usize) -> Result<Vec<u8>>;
    fn program(&mut self, address: u32, data: &[u8]) -> Result<()>;
    fn verify(&mut self, address: u32, data: &[u8]) -> Result<()>;
    fn pause(&mut self) -> Result<()>;
}

fn le32(bytes: &[u8]) -> u32 { u32::from_le_bytes(bytes.try_into().unwrap()) }

// A diagnostic fragment can precede a complete receipt on the same UART line.
// Keep the entire suffix so a splice inside the receipt still fails validation.
fn ota_receipt(line: &str) -> Option<&str> {
    line.rfind("[ota-usb] ").map(|start| &line[start..])
}

fn saved_generation(line: &str, token: u32, slot: usize, release: u32) -> Option<u32> {
    let prefix = format!("[ota-usb] ready token={token} slot={} release={release} saved_generation=", char::from(b'A' + slot as u8));
    let digits = ota_receipt(line)?.strip_prefix(&prefix)?;
    if !digits.bytes().all(|byte| byte.is_ascii_digit()) { return None; }
    digits.parse().ok()
}

fn stable_slot(line: &str, release: u32) -> Option<usize> {
    let receipt = ota_receipt(line)?;
    ['A', 'B'].iter().position(|slot| {
        receipt == format!("[ota-usb] protocol=1 slot={slot} release={release} trial=0 services=1")
    })
}

fn stage(nor: &mut impl Nor, cfg: &Config, header: &[u8], body: &[u8], stable_header: &[u8], running: Option<usize>) -> Result<(usize, u32)> {
    let before = nor.read("journal-before.bin", META, 2 * UNIT)?;
    if cfg.recovery {
        require(before == fs::read(cfg.out.join("recovery-journal.bin"))?, "Interrupted journal differs from original")?;
    }
    let ready_path = cfg.out.join("ready.bin");
    let selection_path = cfg.out.join("selection.txt");
    require(hash(&fs::read(&cfg.codec)?) == cfg.codec_sha, "Journal codec changed")?;
    let status = std::process::Command::new(&cfg.codec)
        .args([cfg.out.join("journal-before.bin"), cfg.out.join("candidate-header.bin"),
               ready_path.clone(), selection_path.clone()])
        .stdin(std::process::Stdio::null()).status()?;
    require(status.success(), "No eligible stable journal")?;
    let selection = fs::read_to_string(selection_path)?;
    let fields = selection.split_ascii_whitespace().map(str::parse::<u32>).collect::<std::result::Result<Vec<_>, _>>()?;
    require(fields.len() == 3 && fields[0] <= 1 && fields[1] <= 1, "Invalid journal selection")?;
    let stable = fields[0] as usize;
    require(running.is_none_or(|slot| slot == stable), "Running slot and journal differ")?;
    let other = fields[1] as usize;
    let old_record = &before[(1 - other) * UNIT..(1 - other) * UNIT + 128];
    let old_identity = 16 + 40 * stable;
    let stable_release = le32(&stable_header[44..48]);
    require(old_record[old_identity..old_identity + 40] == stable_header[40..80] &&
            stable_release != le32(&header[44..48]), "Stable signed identity or release differs")?;
    let stable_tail = SLOTS[stable] + (SLOT_BYTES - SIGNED) as u32;
    require(nor.read("stable-header.bin", stable_tail, SIGNED)? == stable_header, "Stable signature bytes changed")?;
    let base = SLOTS[1 - stable];
    let tail = base + (SLOT_BYTES - SECTOR) as u32;
    let unit_address = META + (other * UNIT) as u32;
    let ready = fs::read(ready_path)?;
    require(ready.len() == 128 && ready[12] as usize == stable && ready[13] == 1 && ready[14] as usize == 1 - stable &&
            le32(&ready[8..12]) == fields[2] + 1, "Journal codec returned an unexpected transition")?;

    let body_bytes = body.len().div_ceil(SECTOR) * SECTOR;
    let mut guards = vec![base - SECTOR as u32, tail + SECTOR as u32, META - SECTOR as u32, META + (2 * UNIT) as u32];
    if body_bytes < SLOT_BYTES - SECTOR {
        guards.push(base + body_bytes as u32);
        guards.push(tail - SECTOR as u32);
    }
    guards.sort_unstable();
    guards.dedup();
    let mut before_guards = Vec::new();
    for &address in &guards {
        before_guards.push(nor.read(&format!("guard-before-{address:08x}.bin"), address, SECTOR)?);
    }
    if cfg.recovery {
        for (&address, data) in guards.iter().zip(&before_guards) {
            require(*data == fs::read(cfg.out.join(format!("recovery-guard-{address:08x}.bin")))?,
                    "Interrupted window changed a protected sector")?;
        }
        return Ok((stable, stable_release));
    }

    // Keep the signature sector separate, including any body bytes sharing it.
    let erased_tail = [0xff; SECTOR];
    nor.program(tail, &erased_tail)?;
    nor.verify(tail, &erased_tail)?;
    let main_end = body.len().min(SLOT_BYTES - SECTOR);
    for (index, chunk) in body[..main_end].chunks(CHUNK).enumerate() {
        let address = base + (index * CHUNK) as u32;
        let mut block = chunk.to_vec();
        block.resize(chunk.len().div_ceil(SECTOR) * SECTOR, 0xff);
        nor.program(address, &block)?;
        nor.verify(address, &block)?;
        if index == 0 {
            require(nor.read("first-body-readback.bin", address, block.len())? == block,
                    "First body block disagrees with board CRC")?;
        }
        if index == 0 && cfg.pause_after_first_body {
            nor.pause()?;
            return Err("Stopped at the first body block boundary".into());
        }
    }
    let mut signed_tail = erased_tail;
    signed_tail[..body.len() - main_end].copy_from_slice(&body[main_end..]);
    signed_tail[SECTOR - SIGNED..].copy_from_slice(header);
    nor.program(tail, &signed_tail)?;
    require(nor.read("candidate-tail-readback.bin", tail, SECTOR)? == signed_tail,
            "Candidate signed tail readback differs")?;
    for (&address, bytes) in guards.iter().zip(&before_guards) {
        require(nor.read(&format!("guard-candidate-{address:08x}.bin"), address, SECTOR)? == *bytes,
                "Candidate write affected a guard sector")?;
    }
    require(nor.read("journal-precommit.bin", META, 2 * UNIT)? == before, "Journal changed before READY")?;
    let mut image = vec![0xff; UNIT];
    image[..128].copy_from_slice(&ready);
    save(&cfg.out.join("ready-write-intent.bin"), &image)?;
    nor.program(unit_address, &image)?;
    let mut expected = before;
    expected[other * UNIT..(other + 1) * UNIT].copy_from_slice(&image);
    require(nor.read("journal-after.bin", META, 2 * UNIT)? == expected, "READY or old record readback differs")?;
    for (&address, bytes) in guards.iter().zip(&before_guards) {
        require(nor.read(&format!("guard-committed-{address:08x}.bin"), address, SECTOR)? == *bytes,
                "READY write affected a guard sector")?;
    }
    save(&cfg.out.join("ready-verified"), b"")?;
    Ok((stable, stable_release))
}

struct Session<'a> {
    cfg: &'a Config,
    tool: SF32LB52Tool,
    trace: port::Trace,
}

impl Session<'_> {
    fn check(&self) -> Result<()> {
        self.tool.base.cancel_token.check_cancelled()?;
        require(!self.cfg.cancel.exists() && self.trace.fault().is_none(), "Cancelled or wire logging failed")
    }

    fn enter(&mut self) -> Result<()> {
        self.check()?;
        // The parent may send a shell cleanup command only before this boundary.
        save(&self.cfg.out.join("rom-entry-intent"), b"")?;
        common::pulse(&mut self.tool, &self.trace, "entry")?;
        self.tool.download_stub()?;
        let state = common::snapshot_strict(&mut self.tool)?;
        common::receive_exit(&mut self.tool, &self.trace, "ownership")?;
        self.tool.debug_command(SifliUartCommand::Enter)?;
        let aliases = [self.tool.debug_read_word32(0x5004206c)?, self.tool.debug_read_word32(0x50042070)?,
                       self.tool.debug_read_word32(0x50042074)?];
        let ota_word = self.tool.debug_read_word32(0x500cb044)?;
        self.tool.debug_command(SifliUartCommand::Exit)?;
        common::receive_exit(&mut self.tool, &self.trace, "physical")?;
        self.trace.event(json!({"kind":"rom-ready", "registers":state, "aliases":aliases, "ota_word":ota_word}))?;
        common::ready_guard(&state)?;
        require(aliases == [0; 3] && ota_word == 0, "Nonphysical alias or existing OTA request")?;
        self.tool.set_speed(500_000)?;
        Ok(())
    }

    fn app_command(&mut self, command: &str) -> Result<()> {
        self.check()?;
        self.tool.port.write_all(format!("{command}\r\n").as_bytes())?;
        Ok(())
    }

    fn wait_line(&mut self, seconds: u64, mut done: impl FnMut(&str) -> bool) -> Result<String> {
        self.tool.port.set_timeout(Duration::from_millis(40))?;
        let end = Instant::now() + Duration::from_secs(seconds);
        let mut line = Vec::new();
        let mut buffer = [0; 4096];
        while Instant::now() < end {
            self.check()?;
            match self.tool.port.read(&mut buffer) {
                Ok(n) => for &byte in &buffer[..n] {
                    if byte == b'\n' {
                        let text = String::from_utf8_lossy(&line);
                        let text = text.rsplit("msh />").next().unwrap_or(&text).trim();
                        if done(text) { return Ok(text.to_owned()); }
                        line.clear();
                    } else {
                        require(line.len() < 8192, "UART line exceeds bound")?;
                        line.push(byte);
                    }
                },
                Err(error) if error.kind() == io::ErrorKind::TimedOut => (),
                Err(error) => return Err(error.into()),
            }
        }
        Err("Application UART deadline expired".into())
    }

    fn prepare(&mut self, release: u32) -> Result<Option<usize>> {
        if self.cfg.legacy || self.cfg.recovery { return Ok(None); }
        self.app_command("wf_ota status")?;
        let status = self.wait_line(6, |line| stable_slot(line, release).is_some())?;
        let slot = stable_slot(&status, release).unwrap();
        let token = self.cfg.token;
        self.app_command(&format!("wf_ota prepare {token}"))?;
        let refused = format!("[ota-usb] refused token={token}");
        let expired = format!("[ota-usb] expired token={token}");
        let line = self.wait_line(32, |line| saved_generation(line, token, slot, release).is_some()
            || ota_receipt(line).is_some_and(|receipt| receipt == refused || receipt == expired) || line == "SFBL")?;
        require(saved_generation(&line, token, slot, release).is_some(), "No matching saved handoff")?;
        self.trace.event(json!({"kind":"app-saved", "receipt":ota_receipt(&line).unwrap()}))?;
        Ok(Some(slot))
    }
}

impl Nor for Session<'_> {
    fn read(&mut self, name: &str, address: u32, length: usize) -> Result<Vec<u8>> {
        self.check()?;
        require(length > 0 && length <= CHUNK, "Read extent exceeds bound")?;
        let path = self.cfg.out.join(name);
        require(!path.exists(), "Readback path already exists")?;
        self.trace.event(json!({"kind":"read-intent", "address":address, "bytes":length, "file":name}))?;
        self.tool.read_flash(&ReadFlashParams { files: vec![ReadFlashFile {
            address, size: length as u32, file_path: path.to_string_lossy().into_owned(),
        }] })?;
        File::options().write(true).open(&path)?.sync_all()?;
        let data = fs::read(path)?;
        require(data.len() == length, "Short physical read")?;
        self.trace.event(json!({"kind":"read-verified", "address":address, "bytes":length, "sha256":hash(&data)}))?;
        Ok(data)
    }

    fn program(&mut self, address: u32, data: &[u8]) -> Result<()> {
        self.check()?;
        let len = data.len() as u32;
        require(len > 0 && len as usize <= CHUNK && address % 4096 == 0 && len % 4096 == 0, "Invalid physical write extent")?;
        let intent = json!({"kind":"write-intent", "address":address, "bytes":len, "sha256":hash(data)});
        common::checkpoint(&self.cfg.out, &intent)?;
        self.trace.event(intent)?;
        require(self.tool.command(Command::WriteAndErase {address, len})? == Response::RxWait, "Flash write did not enter RX_WAIT")?;
        require(self.tool.send_data(data)? == Response::Ok, "Flash write acknowledgement missing")?;
        self.trace.event(json!({"kind":"write-ack", "address":address, "bytes":len}))?;
        Ok(())
    }

    fn verify(&mut self, address: u32, data: &[u8]) -> Result<()> {
        self.check()?;
        let len = data.len() as u32;
        let crc = Utils::calculate_crc32(data);
        self.trace.event(json!({"kind":"crc-intent", "address":address, "bytes":len, "crc":crc}))?;
        require(self.tool.command(Command::Verify {address, len, crc})? == Response::Ok, "Board CRC differs or unconfirmed")?;
        self.trace.event(json!({"kind":"crc-verified", "address":address, "bytes":len, "crc":crc}))?;
        Ok(())
    }

    fn pause(&mut self) -> Result<()> {
        self.tool.port.set_timeout(Duration::from_millis(100))?;
        let wait_seconds = 900;
        self.trace.event(json!({"kind":"operator-disconnect-boundary", "wait_seconds":wait_seconds}))?;
        save(&self.cfg.out.join("disconnect-boundary"), b"")?;
        let end = Instant::now() + Duration::from_secs(wait_seconds);
        while Instant::now() < end {
            self.check()?;
            let mut value = [0];
            match self.tool.port.read(&mut value) {
                Ok(_) => (),
                Err(error) if error.kind() == io::ErrorKind::TimedOut => (),
                Err(error) => return Err(format!("Transport interrupted at body boundary: {error}").into()),
            }
        }
        Err("Disconnect window expired at body boundary".into())
    }
}

fn run(cfg: Config) -> Result<()> {
    require(cfg!(windows) && cfg.port.strip_prefix("COM").is_some_and(|p| p.parse::<u16>().is_ok_and(|n| n > 0 && n.to_string() == p)), "Canonical Windows COM required")?;
    require((1..=999_999_999).contains(&cfg.token) && !cfg.cancel.exists(), "Invalid or cancelled window")?;
    let stub = fs::read(&cfg.stub)?;
    require(stub.len() == 132816 && hash(&stub) == STUB_SHA, "Wrong locked official stub")?;
    let payload = fs::read(cfg.out.join("candidate.bin"))?;
    let stable = fs::read(cfg.out.join("stable-header.bin.input"))?;
    require((SIGNED + 8..=SLOT_BYTES).contains(&payload.len()) && hash(&payload) == cfg.candidate_sha &&
            stable.len() == SIGNED && hash(&stable) == cfg.stable_header_sha, "Frozen payload differs")?;
    let (header, body) = payload.split_at(SIGNED);
    save(&cfg.out.join("candidate-header.bin"), header)?;
    let stub_path = cfg.out.join("official-stub.bin");
    save(&stub_path, &stub)?;
    let trace = port::Trace::new(&cfg.out)?;
    let opened = serialport::new(&cfg.port, 1_000_000).dtr_on_open(false).timeout(Duration::from_secs(5)).open()?;
    let base = SifliToolBase::new_with_external_stub_and_cancel(cfg.port.clone(), BeforeOperation::NoReset,
        "nor".into(), 1_000_000, 1, false, sftool_lib::progress::no_op_progress_sink(),
        Some(stub_path.to_string_lossy().into_owned()), CancelToken::default());
    let mut session = Session { cfg: &cfg, tool: SF32LB52Tool {base, port: Box::new(port::Recorded::new(opened, trace.clone()))}, trace: trace.clone() };
    let work = (|| -> Result<()> {
        let running = session.prepare(le32(&stable[44..48]))?;
        session.enter()?;
        require(hash(&session.read("ftab.bin", 0x1200_0000, 12288)?) == FTAB_SHA, "Unrecognized FTAB")?;
        let boot_sha = hash(&session.read("boot.bin", 0x1201_0000, 61440)?);
        require(BOOT_SHAS.contains(&boot_sha.as_str()), "Unrecognized production boot")?;
        let (old_slot, old_release) = stage(&mut session, &cfg, header, body, &stable, running)?;
        session.check()?;
        session.tool.set_speed(1_000_000)?;
        trace.event(json!({"kind":"reset-intent"}))?;
        require(session.tool.command(Command::SoftReset)? == Response::Ok, "Reset acknowledgement missing")?;
        let candidate_release = le32(&header[44..48]);
        let trial = format!("[ota-product] slot={} release={candidate_release} trial=1 services=", char::from(b'B' - old_slot as u8));
        let candidate = format!("[ota-product] slot={} release={candidate_release} trial=0 services=1", char::from(b'B' - old_slot as u8));
        let fallback = format!("[ota-product] slot={} release={old_release} trial=0 services=1", char::from(b'A' + old_slot as u8));
        let mut trial_seen = false;
        let line = session.wait_line(90, |line| {
            trial_seen |= line.starts_with(&trial);
            line == candidate || line == fallback
        })?;
        trace.event(json!({"kind":"stable-boot", "receipt":line, "trial_seen":trial_seen}))?;
        save(&cfg.out.join("boot-result.json"), &serde_json::to_vec_pretty(&json!({
            "receipt":line, "trial_seen":trial_seen, "installed":line == candidate, "stable_release":if line == candidate {candidate_release} else {old_release},
        }))?)?;
        require(!cfg.recovery || line == fallback, "Recovery did not return to the original stable slot")
    })();
    drop(session);
    trace.finish()?;
    work
}

fn main() {
    let result = (|| -> Result<()> {
        let args: Vec<_> = std::env::args_os().skip(1).collect();
        require(args.len() == 2, "Expected config file and SHA-256")?;
        let raw = fs::read(&args[0])?;
        require(raw.len() < 16384 && args[1].to_str() == Some(hash(&raw).as_str()), "Bound config differs")?;
        run(serde_json::from_slice(&raw)?)
    })();
    if let Err(error) = result {
        eprintln!("{error}");
        std::process::exit(1);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn save_receipt_requires_fresh_token_identity_and_generation() {
        let ready = "[ota-usb] ready token=43 slot=B release=20 saved_generation=98";
        assert_eq!(saved_generation(ready, 43, 1, 20), Some(98));
        assert_eq!(saved_generation(&format!("rger] entry_fault=20 input_qualifie{ready}"), 43, 1, 20), Some(98));
        assert_eq!(saved_generation(ready.trim_end_matches("98"), 43, 1, 20), None);
        assert_eq!(saved_generation(&format!("{ready}[power] USB OK"), 43, 1, 20), None);
        assert_eq!(saved_generation(&format!("{ready}x"), 43, 1, 20), None);
        assert_eq!(saved_generation(ready, 42, 1, 20), None);
        assert_eq!(saved_generation(ready, 43, 0, 20), None);
        assert_eq!(saved_generation(ready, 43, 1, 19), None);
        assert_eq!(saved_generation("[ota-usb] refused token=43", 43, 1, 20), None);
        assert_eq!(saved_generation("[ota-usb] expired token=43", 43, 1, 20), None);
        assert_eq!(saved_generation("", 43, 1, 20), None);
    }

    #[test]
    fn status_and_terminal_receipts_need_the_complete_suffix() {
        let status = "[ota-usb] protocol=1 slot=B release=20 trial=0 services=1";
        assert_eq!(stable_slot(&format!("[charger] {status}"), 20), Some(1));
        assert_eq!(stable_slot(status, 21), None);
        assert_eq!(stable_slot(status.trim_end_matches('1'), 20), None);
        assert_eq!(stable_slot(&format!("{status}[power] USB OK"), 20), None);
        for kind in ["refused", "expired"] {
            let receipt = format!("[ota-usb] {kind} token=43");
            let line = format!("rger] input_qualifie{receipt}");
            assert_eq!(ota_receipt(&line), Some(receipt.as_str()));
            assert_ne!(ota_receipt(line.trim_end_matches('3')), Some(receipt.as_str()));
            assert_ne!(ota_receipt(&format!("{line}21")), Some(receipt.as_str()));
        }
    }

    #[test]
    fn replay_local_december_9_handoff() {
        let Some(root) = std::env::var_os("WF_USB_READY_REPLAY_LOCAL") else { return };
        let root = PathBuf::from(root);
        for (window, token, generation) in [
            ("20261209-191829-513299-2026120901", 726177721, 705),
            ("20261209-192117-943730-2026120901", 882316058, 706),
        ] {
            let raw = fs::read(root.join(window).join("media/rx.bin")).unwrap();
            let mut status = None;
            let mut ready = None;
            for line in raw.split_inclusive(|&byte| byte == b'\n') {
                if line.last() != Some(&b'\n') { continue; }
                let line = String::from_utf8_lossy(line);
                let line = line.rsplit("msh />").next().unwrap().trim();
                status = status.or_else(|| stable_slot(line, 2026120810));
                if saved_generation(line, token, 0, 2026120810).is_some() {
                    assert_eq!(saved_generation(line, token + 1, 0, 2026120810), None);
                    let truncated = line.strip_suffix(&generation.to_string()).unwrap();
                    assert_eq!(saved_generation(truncated, token, 0, 2026120810), None);
                    ready = saved_generation(line, token, 0, 2026120810);
                    break;
                }
            }
            assert_eq!(status, Some(0), "{window}");
            assert_eq!(ready, Some(generation), "{window}");
        }
    }

    struct FakeNor {
        out: PathBuf,
        bytes: Vec<u8>,
        writes: Vec<(u32, usize)>,
        fault: &'static str,
    }

    impl Nor for FakeNor {
        fn read(&mut self, name: &str, address: u32, length: usize) -> Result<Vec<u8>> {
            let offset = (address - 0x1200_0000) as usize;
            let mut data = self.bytes[offset..offset + length].to_vec();
            if self.fault == "short" && name == "first-body-readback.bin" { data.pop(); }
            if self.fault == "stale" && name == "journal-precommit.bin" { data[0] ^= 1; }
            save(&self.out.join(name), &data)?;
            Ok(data)
        }

        fn program(&mut self, address: u32, data: &[u8]) -> Result<()> {
            self.writes.push((address, data.len()));
            let offset = (address - 0x1200_0000) as usize;
            let destination = &mut self.bytes[offset..offset + data.len()];
            if address == META || address == META + UNIT as u32 {
                if self.fault == "torn" {
                    destination.fill(0xff);
                    destination[..40].copy_from_slice(&data[..40]);
                    return Err("journal write interrupted".into());
                }
                destination.copy_from_slice(data);
                require(self.fault != "lost-ack", "journal acknowledgement lost")?;
            } else {
                destination.copy_from_slice(data);
            }
            Ok(())
        }

        fn verify(&mut self, address: u32, data: &[u8]) -> Result<()> {
            let offset = (address - 0x1200_0000) as usize;
            require(self.fault != "crc" && self.bytes[offset..offset + data.len()] == *data, "CRC mismatch")
        }

        fn pause(&mut self) -> Result<()> {
            if self.fault == "pause-returned" {
                return Ok(());
            }
            Err("USB disconnected".into())
        }
    }

    fn manifest(body: &[u8], version: u32) -> Vec<u8> {
        let mut header = vec![0; SIGNED];
        header[..4].copy_from_slice(b"WFR1");
        header[40..44].copy_from_slice(&(body.len() as u32).to_le_bytes());
        header[44..48].copy_from_slice(&version.to_le_bytes());
        header[48..80].copy_from_slice(&Sha256::digest(body));
        header
    }

    fn record(stable: usize, header: &[u8]) -> [u8; 128] {
        let mut record = [0; 128];
        record[..4].copy_from_slice(b"WFAB");
        record[4] = 1;
        record[6] = 128;
        record[8] = 17;
        record[12] = stable as u8;
        record[14] = 255;
        record[16 + 40 * stable..56 + 40 * stable].copy_from_slice(&header[40..80]);
        let crc = crc::Crc::<u32>::new(&crc::CRC_32_ISO_HDLC).checksum(&record[..124]);
        record[124..].copy_from_slice(&crc.to_le_bytes());
        record
    }

    #[test]
    fn inactive_slot_and_alternate_journal_are_the_only_writes() {
        let codec = PathBuf::from(std::env::var_os("WF_OTA_JOURNAL_CODEC").expect("Build the codec with ota_stub_build.py"));
        // Keep one output per case in the build archive for independent inspection.
        for (index, (stable, fault)) in [(0, ""), (1, ""), (1, "stale"), (1, "short"), (1, "crc"),
            (0, "disconnect"), (0, "pause-returned"), (0, "torn"), (0, "lost-ack"), (1, "running-mismatch")].into_iter().enumerate() {
            let out = codec.parent().unwrap().join(format!("simulation-{index}"));
            fs::create_dir(&out).unwrap();
            let body = vec![0xa5; CHUNK + 93];
            let header = manifest(&body, 20);
            let stable_header = manifest(b"older signed body", 19);
            save(&out.join("candidate-header.bin"), &header).unwrap();
            let cfg = Config {port:"SIMULATED".into(), out:out.clone(), cancel:out.join("cancel"), stub:PathBuf::new(),
                codec:codec.clone(), codec_sha:hash(&fs::read(&codec).unwrap()), candidate_sha:String::new(),
                stable_header_sha:String::new(), legacy:false, token:1, pause_after_first_body:matches!(fault, "disconnect" | "pause-returned"), recovery:false};
            let mut memory = vec![0x5a; 0x1000000];
            let meta = (META - 0x1200_0000) as usize;
            let old = record(stable, &stable_header);
            memory[meta..meta + 128].copy_from_slice(&old);
            let stable_tail = (SLOTS[stable] - 0x1200_0000) as usize + SLOT_BYTES - SIGNED;
            memory[stable_tail..stable_tail + SIGNED].copy_from_slice(&stable_header);
            let mut nor = FakeNor {out, bytes:memory.clone(), writes:Vec::new(), fault};
            let running = if fault == "running-mismatch" {1 - stable} else {stable};
            let result = stage(&mut nor, &cfg, &header, &body, &stable_header, Some(running));
            assert_eq!(result.is_ok(), fault.is_empty(), "{fault}: {result:?}");
            let candidate = (SLOTS[1 - stable] - 0x1200_0000) as usize;
            let target_tail = candidate + SLOT_BYTES - SECTOR;
            assert_eq!(nor.bytes[..candidate], memory[..candidate]);
            assert_eq!(nor.bytes[candidate + 2 * CHUNK..target_tail], memory[candidate + 2 * CHUNK..target_tail]);
            assert_eq!(nor.bytes[target_tail + SECTOR..meta + UNIT], memory[target_tail + SECTOR..meta + UNIT]);
            assert_eq!(nor.bytes[meta + 2 * UNIT..], memory[meta + 2 * UNIT..]);
            if matches!(fault, "" | "torn" | "lost-ack") {
                assert!(cfg.out.join("ready-write-intent.bin").exists());
                assert_eq!(&nor.bytes[candidate..candidate + body.len()], &body);
                assert_eq!(nor.bytes[meta + UNIT + 13], 1);
            } else {
                assert!(!cfg.out.join("ready-write-intent.bin").exists());
                assert_eq!(&nor.bytes[meta..meta + 2 * UNIT], &memory[meta..meta + 2 * UNIT]);
            }
            if matches!(fault, "disconnect" | "pause-returned") {
                assert_eq!(nor.writes, vec![(SLOTS[1] + (SLOT_BYTES - SECTOR) as u32, SECTOR),
                                           (SLOTS[1], CHUNK)]);
                assert_eq!(&nor.bytes[candidate + CHUNK..target_tail], &memory[candidate + CHUNK..target_tail]);
            }
            if fault == "running-mismatch" { assert!(nor.writes.is_empty()); }
        }
    }
}
