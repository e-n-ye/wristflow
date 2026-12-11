//! Fixed original-board provisioning and independent recovery. No arbitrary addresses.
#[path = "../first_media.rs"]
mod media;
#[path = "../trace_media.rs"]
mod trace_media;
#[path = "../first_reads.rs"]
mod reads;
#[path = "../port.rs"]
#[allow(dead_code)]
mod port;
#[path = "../common.rs"]
#[allow(dead_code)]
mod common;
#[cfg(test)]
#[path = "../simulated.rs"]
#[allow(dead_code)]
mod simulated;
#[cfg(not(test))]
#[path = "../sector.rs"]
#[allow(dead_code)]
mod sector;
#[cfg(not(test))]
#[path = "../first_wire.rs"]
mod wire;
use media::{Action, Inputs, Nor, SIZE};
use serde::Deserialize;
use serde_json::{json, Value};
use sha2::{Digest, Sha256};
use std::{fs,io::Write,path::{Path,PathBuf}};
type Result<T> = std::result::Result<T, Box<dyn std::error::Error>>;
fn require(ok: bool, why: &str) -> Result<()> {
    if ok { Ok(()) } else { Err(std::io::Error::other(why).into()) }
}
fn hash(bytes: &[u8]) -> String { format!("{:x}", Sha256::digest(bytes)) }
fn save(path: &Path, data: &[u8]) -> Result<()> {
    let mut f = fs::File::create_new(path)?;
    f.write_all(data)?;
    f.sync_all()?;
    Ok(())
}
fn checkpoint(out: &Path, event: Value) -> Result<()> {
    let mut f = fs::OpenOptions::new().append(true).create(true).open(out.join("media-events.jsonl"))?;
    writeln!(f, "{event}")?;
    f.sync_all()?;
    Ok(())
}
#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct Config {
    action: Action, simulation: bool, port: String, out: PathBuf, bundle: PathBuf,
    before: Option<PathBuf>, before_sha256: Option<String>, fixture: Option<PathBuf>,
    cancel: PathBuf, stub: PathBuf, seconds: u64, listen_seconds: u64, authorization: String,
    #[serde(default)]
    signature_then_body: bool,
    trace_boot: Option<PathBuf>,
    display_pair_sha256: Option<[String; 2]>,
    pair_guard: Option<PairGuard>,
    #[serde(default)]
    simulate_torn_boot: bool,
}
impl Config {
    fn validate(&self) -> Result<()> {
        let (max_window, max_listen) = if self.signature_then_body {
            require(self.action == Action::EnterIdentity, "Paired phone window requires read-only entry")?;
            (1740, 1620)
        } else if self.action.current_display_pair() {
            // Only this scope reads the signed stable body over 500K before writing.
            (300, 35)
        } else if self.action.display_pair() {
            (180, 35)
        } else if self.action.identity() {
            (480, 320)
        } else {
            (1800, 900)
        };
        require(!self.out.exists() && !self.cancel.exists() && (30..=max_window).contains(&self.seconds) &&
                self.listen_seconds <= max_listen && self.listen_seconds < self.seconds, "Invalid window or reused output")?;
        let restore = matches!(self.action, Action::Restore | Action::RestoreWithB | Action::RestoreTrialB |
                              Action::RestoreHandoffB | Action::RestoreTraceA);
        if self.action.traced() {
            require(self.seconds <= 90 && self.listen_seconds <= 35,"Trace time limit exceeded")?;
        }
        require(self.trace_boot.is_some() == (self.action.short_entry() || self.action == Action::TraceTrialB), "Unexpected boot image argument")?;
        let health_model = self.action.health_model();
        let has_reference = restore || self.action.key_regions() || self.action.trial_read() || self.action.handoff() || self.action.journal_dma() || health_model.is_some() || self.action.display_pair();
        require(self.before.is_some() == has_reference && self.before_sha256.is_some() == has_reference, "Missing or unexpected NOR reference")?;
        if self.action == Action::InspectReceiver {
            require(self.seconds <= 240 && self.listen_seconds <= 160, "Receiver discovery time limit exceeded")?;
        }
        if self.action.key_regions() || self.action.trial_read() || self.action == Action::TraceTrialB {
            require(self.before_sha256.as_deref() == Some(media::INSTALLED_SHA), "Wrong installed reference binding")?;
        }
        if self.action.journal_dma() {
            require(self.before_sha256.as_deref() == Some(media::RESTORED_SHA) && self.seconds <= 800 &&
                    self.listen_seconds <= 420, "Wrong journal DMA reference or time limit")?;
        }
        if health_model.is_some() {
            require(self.before_sha256.as_deref() == health_model && self.seconds <= 800 &&
                    self.listen_seconds <= 420, "Wrong 06 model or time limit")?;
        }
        require(self.display_pair_sha256.is_some() == self.action.display_pair(), "Display-pair digest binding missing or unexpected")?;
        if self.action.display_pair() {
            require(self.before_sha256.as_deref() == self.action.display_model(), "Wrong stable display reference")?;
        }
        require(self.pair_guard.is_some() == self.action.current_display_pair(), "Missing or unexpected current pair guard")?;
        require(!self.simulate_torn_boot || (self.simulation && self.action == Action::InstallDisplayPairCurrent),
                "Torn write injection is simulation-only")?;
        if let Some(guard) = &self.pair_guard {
            require(guard.restore.is_some() == self.action.restore_display_pair() &&
                    (guard.running.is_some() || self.simulation || guard.restore.is_some()),
                    "Missing live Product receipt or restore preimage")?;
        }
        let scope = match self.action {
            Action::Install => "first-install-receiver-journal-boot-and-enter",
            Action::VerifyOriginal => "verify-original-nor-and-start-original",
            Action::EnterReceiver => "enter-pinned-receiver-without-flash-write",
            Action::InspectReceiver => "read-installed-key-regions-enter-for-gatt-and-return",
            Action::InstallIdentity => "replace-installed-receiver-and-boot-enter-identity",
            Action::EnterIdentity => "enter-installed-identity-receiver-read-only",
            Action::RestoreIdentity => "restore-provisioned-pair-after-identity-window",
            Action::Restore => "restore-first-install-and-start-original",
            Action::RestoreWithB => "restore-first-install-and-owned-b-extents-and-start-original",
            Action::RestoreTrialB => "restore-05-b-and-stable-a-keep-installed-identity-pair",
            Action::EnterTrialB => "enter-for-android-05-trial-and-passive-return",
            Action::InspectTrialB => "read-05-after-autonomous-return-and-start-stable-a",
            Action::TraceTrialB => "temporary-handoff-boot-and-android-05",
            Action::RestoreHandoffB => "restore-pretrace-boot-stable-a-and-original-b",
            Action::TraceJournalDma => "trace-05-journal-dma-with-key-readback",
            Action::RestoreJournalDma => "restore-05-journal-dma-key-regions",
            Action::TestFixedRollback => "install-corrected-boot-and-try-05-once",
            Action::InspectFixedRollback => "inspect-corrected-05-return-keys-and-restart-a",
            Action::EnterHealthB => "verify-post-05-keys-and-enter-for-manual-06",
            Action::InspectHealthB => "verify-confirmed-06-keys-and-ordinary-restart",
            Action::RestoreHealthB => "restore-post-05-journal-and-b-pages-restart-a",
            Action::InstallDisplayPair => "install-512k-display-pair-restart-stable-b",
            Action::RestoreDisplayPair => "restore-original-display-pair-restart-stable-b",
            Action::InstallDisplayPair2026112001 => "install-512k-display-pair-restart-stable-b-2026112001",
            Action::RestoreDisplayPair2026112001 => "restore-original-display-pair-restart-stable-b-2026112001",
            Action::InstallDisplayPairCurrent => "install-verified-display-pair-restart-stable",
            Action::RestoreDisplayPairCurrent => "restore-same-window-display-pair-restart-stable",
            Action::TraceOriginalA => "ordinary-a-three-range-trace",
            Action::RestoreTraceA => "restore-three-trace-ranges",
        };
        if self.simulation {
            require(self.fixture.is_some() && self.port == "SIMULATED" && self.authorization == "simulation", "Simulation cannot address a serial port")
        } else {
            require(cfg!(windows) && self.fixture.is_none() && self.port == "COM5" && self.authorization == scope,
                    "Original COM5 and matching window authorization required")
        }
    }
}
// Fixed original-board key ranges. No addresses come from host input.
const PAIR_PROTECTED: [(usize, usize); 4] = [(0, 0x10000), (0xda0000, 0xda4000),
                                           (0x81f000, 0x820000), (0x41f000, 0x420000)];

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct PairRestore {
    keys: PathBuf,
    protected_sha256: [String; 4],
    attempted: Vec<usize>,
}

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct PairGuard {
    codec: PathBuf,
    codec_sha256: String,
    // Per-slot full tail-sector digests of independently verified signed packages.
    tail_sha256: [Vec<String>; 2],
    running: Option<[u32; 2]>,
    restore: Option<PairRestore>,
}

impl PairGuard {
    fn check(&self, io: &mut dyn Nor, out: &Path, reference: &[u8], live: &[u8]) -> Result<()> {
        for (slot, tail) in [0x41f000, 0x81f000].into_iter().enumerate() {
            require(self.tail_sha256[slot].contains(&hash(&live[tail..tail + media::PAGE])),
                    "A/B signature sector differs from verified signed package")?;
        }
        if let Some(restore) = &self.restore {
            for ((start, end), expected) in PAIR_PROTECTED.iter().zip(&restore.protected_sha256) {
                require(&hash(&live[*start..*end]) == expected,
                        &format!("Protected region changed since installation at {start:#x}"))?;
            }
            for region in [media::BOOT, media::DISPLAY_RX] {
                for offset in (region.start..region.end).step_by(media::CHUNK) {
                    let end = (offset + media::CHUNK).min(region.end);
                    require(restore.attempted.contains(&offset) || live[offset..end] == reference[offset..end],
                            &format!("Unattempted pair block changed at {offset:#x}"))?;
                }
            }
        }
        require(hash(&fs::read(&self.codec)?) == self.codec_sha256, "A/B journal codec changed")?;
        let result = std::process::Command::new(&self.codec)
            .arg("--inspect-stable").arg(out.join("key-00da0000.bin"))
            .stdin(std::process::Stdio::null()).output()?;
        require(result.status.success(), "No eligible stable A/B journal")?;
        let selection = std::str::from_utf8(&result.stdout)?.split_ascii_whitespace()
            .map(str::parse::<usize>).collect::<std::result::Result<Vec<_>, _>>()?;
        require(selection.len() == 3 && selection[0] < 2 && selection[1] < 2 && selection[2] > 0,
                "Invalid stable journal selection")?;
        let (slot, bank, generation) = (selection[0], selection[1], selection[2]);
        let ends = [0x420000, 0x820000];
        for (index, end) in ends.into_iter().enumerate() {
            let identity = 0xda0000 + bank * 8192 + 16 + index * 40;
            require(live[identity..identity + 40] == live[end - 336 + 40..end - 336 + 80],
                    "Selected journal slot identity disagrees with the authenticated signature sector")?;
        }
        let stable_end = ends[slot];
        let stable_start = stable_end - 0x400000;
        let signed_header = &live[stable_end - 336..stable_end];
        let release = u32::from_le_bytes(signed_header[44..48].try_into()?);
        require(self.running.is_none_or(|expected| expected == [slot as u32, release]),
                "Running Product and protected stable identity disagree")?;
        let length = u32::from_le_bytes(signed_header[40..44].try_into()?) as usize;
        require((8..=0x400000 - 336).contains(&length), "Stable body length outside slot")?;
        let mut digest = Sha256::new();
        for offset in (stable_start..stable_start + length).step_by(media::CHUNK) {
            let count = (stable_start + length - offset).min(media::CHUNK);
            let data = io.read(&format!("stable-{offset:08x}"), offset, count)?;
            require(data.len() == count, "Short stable Product body read")?;
            digest.update(data);
        }
        let body_sha = digest.finalize();
        require(body_sha[..] == signed_header[48..80], "Stable physical body SHA-256 differs")?;
        let protected_sha256 = PAIR_PROTECTED.map(|(start, end)| hash(&live[start..end]));
        checkpoint(out, json!({"pair_stable":[slot, release], "generation":generation,
                               "bank":bank, "body_bytes":length, "body_sha256":format!("{body_sha:x}"),
                               "stable_header_sha256":hash(signed_header), "protected_sha256":protected_sha256}))
    }
}

struct Memory<'a> { bytes: Vec<u8>, out: &'a Path, action: Action, torn_boot: bool }
impl Nor for Memory<'_> {
    fn preserve_b(&mut self, bytes:&[u8])->Result<()> { save(&self.out.join("original-b-4MiB.bin"),bytes) }
    fn read(&mut self, name: &str, off: usize, count: usize) -> Result<Vec<u8>> {
        let bytes = if count == media::SIZE && off == 0 {
            reads::snapshot(name, |_, offset| Ok(self.bytes.get(offset..offset+media::CHUNK)
                .ok_or("Incomplete simulated NOR block")?.to_vec()))?
        } else {
            self.bytes.get(off..off+count).ok_or("Incomplete simulated NOR")?.to_vec()
        };
        save(&self.out.join(format!("{name}.bin")), &bytes)?;
        Ok(bytes)
    }
    fn write(&mut self, role: &str, off: usize, data: &[u8]) -> Result<()> {
        require(media::writable(self.action, role, off, data.len()), "Simulation write outside scope")?;
        if self.torn_boot && role == "boot" {
            self.bytes[off..off + data.len()].fill(0xff);
            self.bytes[off..off + media::PAGE].copy_from_slice(&data[..media::PAGE]);
            return Err("Simulated interruption after boot erase and first programmed sector".into());
        }
        self.bytes[off..off+data.len()].copy_from_slice(data);
        Ok(())
    }
    fn checkpoint(&mut self, e: Value) -> Result<()> { checkpoint(self.out,e) }
}
fn transact(io: &mut impl Nor,c: &Config, images: &Inputs, source: Option<&[u8]>) -> Result<()> {
    if let Some(guard) = &c.pair_guard {
        let reference = source.ok_or("Missing original display reference")?;
        let restore_keys = guard.restore.as_ref().map(|r| -> Result<_> {
            let keys = fs::read(&r.keys)?;
            require(keys == [&reference[media::BOOT], &reference[media::DISPLAY_RX]].concat(),
                    "Same-window pair preimage differs from original-board reference")?;
            Ok(keys)
        }).transpose()?;
        return media::display_pair_window(io, c.action, images, reference,
            |io, live| guard.check(io, &c.out, reference, live), restore_keys.as_deref());
    }
    if c.action.traced() { trace_media::run(io,c.action,images,source,&c.out) }
    else { media::run(io,c.action,images,source) }
}
fn apply(c: &Config) -> Result<()> {
    c.validate()?;
    let receiver = if c.action.traced() { "certificate.bin" } else { "receiver.bin" };
    let trace_boot = if let Some(path) = &c.trace_boot {
        let mut bytes = fs::read(path)?;
        let size = match c.action {
            Action::TraceJournalDma => 58272,
            Action::TestFixedRollback => 57508,
            _ => 58264,
        };
        require(bytes.len() == size, "Wrong diagnostic BIN length")?;
        bytes.resize(media::BOOT.len(), 255);
        Some(bytes)
    } else { None };
    let images = Inputs { receiver: fs::read(c.bundle.join(receiver))?,
        journal: if c.action.display_pair() { Vec::new() } else { fs::read(c.bundle.join("journal.bin"))? },
        boot: fs::read(c.bundle.join("boot.bin"))?, trace_boot };
    if let Some(expected) = &c.display_pair_sha256 {
        require(*expected == [hash(&images.boot), hash(&images.receiver)], "Display-pair digest mismatch")?;
    }
    if c.action.traced() { trace_media::verify_inputs(&images)?; } else { images.verify(c.action)?; }
    let source = c.before.as_ref().map(fs::read).transpose()?;
    if let Some(d) = &source {
        require(Some(hash(d)) == c.before_sha256, "Previous window original changed")?;
        if c.action.traced() { require(hash(d)==trace_media::ORIGINALS_SHA,"Invalid compact originals")?; }
        else if !c.action.key_regions() && !c.action.trial_read() && !c.action.handoff() && !c.action.journal_dma() && c.action.health_model().is_none() && !c.action.display_pair() { media::original(d)?; }
    }
    let stub = fs::read(&c.stub)?;
    require(stub.len() == 132816 && hash(&stub) == "d4db9c27a0539da431fd253ee4b09c8d3ddb033bf0dc1ae4cc3bf322fa069e43",
            "Pinned official RAM stub required")?;
    fs::create_dir(&c.out)?;
    let result = if c.simulation {
        let mut mem = Memory {bytes:fs::read(c.fixture.as_ref().unwrap())?,out:&c.out,action:c.action,
                              torn_boot:c.simulate_torn_boot};
        require(mem.bytes.len() == SIZE, "Simulation requires a whole NOR fixture")?;
        let result = transact(&mut mem,c,&images,source.as_deref());
        if c.action.current_display_pair() || (result.is_ok() && (c.action.traced() || c.action.identity() ||
            c.action == Action::TraceTrialB || c.action.journal_dma() || c.action.display_pair())) {
            save(&c.out.join("simulated-nor.bin"),&mem.bytes)?;
        }
        result
    } else {
        #[cfg(not(test))]
        { wire::execute(c,&stub,&images,source.as_deref()) }
        #[cfg(test)]
        { Err("Test binary cannot open a port".into()) }
    };
    checkpoint(&c.out, json!({"terminal":true,"ok":result.is_ok(),"error":result.as_ref().err().map(|e|e.to_string()),
                               "simulation":c.simulation,"action":c.action}))?;
    result
}
fn main() {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    let result = (|| -> Result<()> {
        require(args.len()==3 && args[0]=="--config","Explicit config and digest required")?;
        let raw=fs::read(&args[1])?;
        require(raw.len()<=32768 && args[2].to_str()==Some(hash(&raw).as_str()),"Config digest mismatch")?;
        apply(&serde_json::from_slice(&raw)?)
    })();
    if let Err(e)=result { eprintln!("{e}"); std::process::exit(1); }
}
