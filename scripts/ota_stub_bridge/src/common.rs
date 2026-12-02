//! Shared finite snapshot and owned reset; no Flash write operations.
use crate::Result;
use crate::port;
use serde::Serialize;
use serde_json::{Value,json};
use sftool_lib::{sf32lb52::SF32LB52Tool,common::sifli_debug::{SifliDebug,SifliUartCommand}};
use std::{thread,time::Duration};

pub fn checkpoint(out: &std::path::Path, report: &Value) -> Result<()> {
    use std::{fs, io::Write};
    // Keep write intents even when the final report never arrives.
    let index = fs::read_dir(out)?.filter_map(|entry| entry.ok())
        .filter(|entry| entry.file_name().to_string_lossy().starts_with("state-")).count();
    let mut file = fs::File::create_new(out.join(format!("state-{index:03}.json")))?;
    file.write_all(&serde_json::to_vec_pretty(report)?)?;
    file.sync_all()?;
    Ok(())
}

pub fn ready_guard(value: &Value) -> Result<()> {
    use crate::require;
    require(value["cpuwait"] == true, "LCPU CPUWAIT not observed; stop before first write")?;
    let channels = value["channels"].as_array().ok_or("Missing ready channels")?;
    for channel in channels.iter().filter(|channel| channel["enabled"] == true) {
        for key in ["source", "destination"] {
            let address = channel[key].as_u64().ok_or("Missing DMA endpoint")?;
            require(!(0x12000000..0x13000000).contains(&address), "Observed DMA NOR endpoint; stop before first write")?;
        }
        // The known UART1 receive channel is the only allowed active DMA client.
        require(channel["address"] == 0x50081080u32 && channel["source"] == 0x50084024u32 &&
            channel["destination"].as_u64().is_some_and(|v| (0x20000000..0x20080000).contains(&v)),
            "Unexplained enabled DMA; stop before first write")?;
    }
    Ok(())
}

#[derive(Serialize)]
struct Channel { address: u32, enabled: bool, ccr: u32, count: u32, source: u32, destination: u32 }

// Addresses and offsets are from the locked SDK SF32LB52 register definitions.
// A snapshot reports hardware values; it does not classify an enabled DMA as owned.
pub fn snapshot(tool: &mut SF32LB52Tool) -> Result<Value> {
    snapshot_impl(tool,false)
}
pub fn snapshot_strict(tool: &mut SF32LB52Tool) -> Result<Value> {
    snapshot_impl(tool,true)
}

pub(crate) fn require_exit_frame(frame: &[u8]) -> Result<()> {
    crate::require(frame == [0x7e, 0x79, 2, 0, 0x10, 0, 0xd0, 6],
        "Missing or foreign debug Exit response; stop before next command")
}

pub fn receive_exit(tool: &mut SF32LB52Tool, trace: &port::Trace, phase: &str) -> Result<()> {
    // The pinned library sends Exit without receiving its D0 response.
    let mut frame = [0; 8];
    sftool_lib::common::serial_io::for_tool(tool).read_exact_with_timeout(
        &mut frame, Duration::from_secs(1), "fixed debug Exit response")?;
    require_exit_frame(&frame)?;
    trace.event(json!({"kind":"debug_exit_response","phase":phase,"frame_hex":"7e7902001000d006"}))?;
    Ok(())
}

fn snapshot_impl(tool: &mut SF32LB52Tool,fail_stop:bool) -> Result<Value> {
    tool.debug_command(SifliUartCommand::Enter)?;
    let result=(|| -> Result<Value> {
        let pmr=tool.debug_read_word32(0x40040000)?;
        let rstr=tool.debug_read_word32(0x40000000)?;
        let mut channels=Vec::new();
        for base in [0x50081008u32,0x40001008u32] {
            for index in 0..8 {
                let address=base+index*0x14;
                let ccr=tool.debug_read_word32(address)?;
                // Record endpoints even when disabled; never turn a failed read into zero.
                let count=tool.debug_read_word32(address+4)?;
                let peripheral=tool.debug_read_word32(address+8)?;
                let memory=tool.debug_read_word32(address+12)?;
                let (source,destination)=if ccr&0x10!=0 {(memory,peripheral)}else{(peripheral,memory)};
                channels.push(Channel {address,enabled:ccr&1!=0,ccr,count,source,destination});
            }
        }
        let address=0x50001008;
        let ccr=tool.debug_read_word32(address)?;
        channels.push(Channel {address,enabled:ccr&1!=0,ccr,
            count:tool.debug_read_word32(address+4)?,
            source:tool.debug_read_word32(address+8)?,
            destination:tool.debug_read_word32(address+12)?});
        Ok(json!({"pmr":pmr,"cpuwait":pmr&4!=0,"rstr1":rstr,"channels":channels,
            "all_flash_users_controlled":false,"continuous_quiescence_proven":false}))
    })();
    if fail_stop && result.is_err() {return result;}
    // Exit is a single command, not an ACK-based proof that the application runs.
    let exit=tool.debug_command(SifliUartCommand::Exit);
    match result { Ok(value)=>{exit?;Ok(value)}, Err(error)=>Err(error) }
}


pub fn pulse(tool: &mut SF32LB52Tool, trace: &port::Trace, role: &str) -> Result<()> {
    let intent=trace.event(json!({"kind":"rts_pulse_intent","role":role}));
    if role=="entry" {intent?;} else {trace.allow_cleanup_rts();}
    let high=tool.port.write_request_to_send(true);
    if high.is_ok() {thread::sleep(Duration::from_millis(100));}
    // Releasing the line must still happen after cancellation or a failed log.
    let low=tool.port.write_request_to_send(false);
    thread::sleep(Duration::from_millis(100));
    let _=trace.event(json!({"kind":"rts_pulse_complete","role":role,"high_ok":high.is_ok(),"low_ok":low.is_ok()}));
    high?;low?;
    Ok(())
}
