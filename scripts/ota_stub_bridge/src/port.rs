//! Recording wraps the original serial object and all of its duplicate handles.
use serde_json::{Value,json};
use serialport::*;
use std::{fs::File,io::{self,Read,Write},path::Path,sync::{Arc,Mutex},time::{Duration,Instant}};

struct Files {events:File,rx:File,tx:File,intents:File,rx_offset:u64,tx_offset:u64,intent_offset:u64,start:Instant,
    fault:Option<String>,cleanup_rts:bool,high_attempts:u32}
#[derive(Clone)]
pub struct Trace(Arc<Mutex<Files>>);
impl Trace {
    pub fn new(path:&Path)->io::Result<Self> {
        Ok(Self(Arc::new(Mutex::new(Files {events:File::create_new(path.join("wire-events.jsonl"))?,
            rx:File::create_new(path.join("rx.bin"))?,tx:File::create_new(path.join("tx.bin"))?,
            intents:File::create_new(path.join("tx-intents.bin"))?,rx_offset:0,tx_offset:0,intent_offset:0,start:Instant::now(),
            fault:None,cleanup_rts:false,high_attempts:0}))))
    }
    pub fn event(&self,mut value:Value)->io::Result<()> {
        let mut files=self.0.lock().map_err(|_|io::Error::other("Trace poisoned"))?;
        value["elapsed_ns"]=json!(files.start.elapsed().as_nanos().min(u64::MAX as u128) as u64);
        let result=writeln!(files.events,"{value}");
        if let Err(error)=&result {files.fault=Some(error.to_string())}
        result
    }
    pub fn fault(&self)->Option<String> {
        self.0.lock().map(|files|files.fault.clone()).unwrap_or(Some("Trace mutex poisoned".into()))
    }
    fn mark_fault(&self,error:&io::Error) {if let Ok(mut files)=self.0.lock() {files.fault=Some(error.to_string())}}
    pub fn allow_cleanup_rts(&self) {if let Ok(mut files)=self.0.lock() {files.cleanup_rts=true}}
    fn cleanup_rts(&self)->bool {self.0.lock().map(|files|files.cleanup_rts).unwrap_or(false)}
    pub fn high_attempts(&self)->Option<u32> {self.0.lock().ok().map(|files|files.high_attempts)}
    fn bytes(&self,kind:&str,data:&[u8])->io::Result<u64> {
        let mut f=self.0.lock().map_err(|_|io::Error::other("Trace poisoned"))?;
        let offset=match kind {
            "rx"=>{let n=f.rx_offset;f.rx.write_all(data)?;f.rx_offset+=data.len() as u64;n},
            "tx"=>{let n=f.tx_offset;f.tx.write_all(data)?;f.tx_offset+=data.len() as u64;n},
            _=>{let n=f.intent_offset;f.intents.write_all(data)?;f.intent_offset+=data.len() as u64;n},
        };
        let elapsed=f.start.elapsed().as_nanos().min(u64::MAX as u128) as u64;
        writeln!(f.events,"{}",json!({"kind":kind,"offset":offset,"bytes":data.len(),"elapsed_ns":elapsed}))?;
        Ok(offset)
    }
}

pub struct Recorded {inner:Box<dyn SerialPort>,trace:Trace}
impl Recorded {pub fn new(inner:Box<dyn SerialPort>,trace:Trace)->Self {Self {inner,trace}}}
impl Recorded {
    fn check(&self)->io::Result<()> {match self.trace.fault() {Some(error)=>Err(io::Error::other(error)),None=>Ok(())}}
}
impl Read for Recorded {
    fn read(&mut self,data:&mut [u8])->io::Result<usize> {
        self.check()?;
        let n=self.inner.read(data)?;
        if n>0 {if let Err(error)=self.trace.bytes("rx",&data[..n]) {self.trace.mark_fault(&error);return Err(error)}}
        Ok(n)
    }
}
impl Write for Recorded {
    fn write(&mut self,data:&[u8])->io::Result<usize> {
        self.check()?;
        let intent=match self.trace.bytes("tx_intent",data) {Ok(value)=>value,Err(error)=>{
            self.trace.mark_fault(&error);return Err(error);
        }};
        match self.inner.write(data) {
            Ok(n)=>{
                // Tell BufWriter that the transmitted bytes were consumed, even if
                // the evidence write fails. A sticky fault forbids every later send.
                if let Err(error)=self.trace.bytes("tx",&data[..n]) {self.trace.mark_fault(&error)}
                Ok(n)
            },
            Err(error)=>{
                let _=self.trace.event(json!({"kind":"tx_error","intent_offset":intent,"error":error.to_string()}));
                self.trace.mark_fault(&error);Err(error)
            },
        }
    }
    fn flush(&mut self)->io::Result<()> {self.check()?;self.inner.flush()}
}
macro_rules! get {
    ($($name:ident -> $result:ty);* $(;)?)=>{$(fn $name(&self)->$result {self.inner.$name()})*};
}
macro_rules! set {
    ($($name:ident($value:ident:$argument:ty));* $(;)?)=>{$(fn $name(&mut self,$value:$argument)->serialport::Result<()> {self.inner.$name($value)})*};
}
impl SerialPort for Recorded {
    get! {name->Option<String>;baud_rate->serialport::Result<u32>;data_bits->serialport::Result<DataBits>;
        flow_control->serialport::Result<FlowControl>;parity->serialport::Result<Parity>;
        stop_bits->serialport::Result<StopBits>;timeout->Duration;bytes_to_read->serialport::Result<u32>;
        bytes_to_write->serialport::Result<u32>}
    set! {set_baud_rate(value:u32);set_data_bits(value:DataBits);set_flow_control(value:FlowControl);
        set_parity(value:Parity);set_stop_bits(value:StopBits);set_timeout(value:Duration)}
    fn write_request_to_send(&mut self,value:bool)->serialport::Result<()> {
        if value && !self.trace.cleanup_rts() {self.check().map_err(serialport::Error::from)?;}
        if let Err(error)=self.trace.event(json!({"kind":"rts_intent","value":value})) {
            if value && !self.trace.cleanup_rts() {return Err(serialport::Error::from(error))}
        }
        if value {if let Ok(mut files)=self.trace.0.lock() {files.high_attempts+=1}}
        let result=self.inner.write_request_to_send(value);
        let _=self.trace.event(json!({"kind":"rts_result","value":value,"ok":result.is_ok()}));
        result
    }
    fn write_data_terminal_ready(&mut self,value:bool)->serialport::Result<()> {self.inner.write_data_terminal_ready(value)}
    fn read_clear_to_send(&mut self)->serialport::Result<bool> {self.inner.read_clear_to_send()}
    fn read_data_set_ready(&mut self)->serialport::Result<bool> {self.inner.read_data_set_ready()}
    fn read_ring_indicator(&mut self)->serialport::Result<bool> {self.inner.read_ring_indicator()}
    fn read_carrier_detect(&mut self)->serialport::Result<bool> {self.inner.read_carrier_detect()}
    fn clear(&self,value:ClearBuffer)->serialport::Result<()> {
        self.trace.event(json!({"kind":"clear_buffers","buffer":format!("{value:?}")})).map_err(serialport::Error::from)?;
        self.inner.clear(value)
    }
    fn try_clone(&self)->serialport::Result<Box<dyn SerialPort>> {
        self.trace.event(json!({"kind":"duplicate_handle","new_port_open":false})).map_err(serialport::Error::from)?;
        Ok(Box::new(Self::new(self.inner.try_clone()?,self.trace.clone())))
    }
    fn set_break(&self)->serialport::Result<()> {self.inner.set_break()}
    fn clear_break(&self)->serialport::Result<()> {self.inner.clear_break()}
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::BufWriter;
    fn directory()->std::path::PathBuf {
        static NEXT:std::sync::atomic::AtomicUsize=std::sync::atomic::AtomicUsize::new(0);
        let root=std::path::PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../artifacts");
        let path=root.join(format!("stub-trace-fault-{}-{}-{}",std::process::id(),NEXT.fetch_add(1,std::sync::atomic::Ordering::Relaxed),std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).unwrap().as_nanos()));
        std::fs::create_dir(&path).unwrap();path
    }
    #[test]
    fn logging_failure_after_transmission_cannot_resend_buffer() {
        let path=directory();let trace=Trace::new(&path).unwrap();
        trace.0.lock().unwrap().tx=File::open(path.join("tx.bin")).unwrap();
        let peer=crate::simulated::Peer::new(vec![],"success");let count=peer.write_counter();
        let mut writer=BufWriter::new(Recorded::new(Box::new(peer),trace.clone()));
        writer.write_all(b"burn_reset\r").unwrap();assert!(writer.flush().is_err());drop(writer);
        assert_eq!(count.load(std::sync::atomic::Ordering::Relaxed),1);
        assert!(trace.fault().is_some());
    }
    #[test]
    fn logging_failure_before_transmission_never_sends_on_drop() {
        let path=directory();let trace=Trace::new(&path).unwrap();
        trace.0.lock().unwrap().intents=File::open(path.join("tx-intents.bin")).unwrap();
        let peer=crate::simulated::Peer::new(vec![],"success");let count=peer.write_counter();
        let mut writer=BufWriter::new(Recorded::new(Box::new(peer),trace));
        writer.write_all(b"burn_reset\r").unwrap();assert!(writer.flush().is_err());drop(writer);
        assert_eq!(count.load(std::sync::atomic::Ordering::Relaxed),0);
    }
    #[test]
    fn recovered_logging_cannot_reenable_entry_after_sticky_fault() {
        let path=directory();let trace=Trace::new(&path).unwrap();
        trace.0.lock().unwrap().events=File::open(path.join("wire-events.jsonl")).unwrap();
        let peer=crate::simulated::Peer::new(vec![],"success");
        let mut port=Recorded::new(Box::new(peer),trace.clone());
        port.write_request_to_send(false).unwrap();
        trace.0.lock().unwrap().events=File::options().append(true).open(path.join("wire-events.jsonl")).unwrap();
        assert!(port.write_request_to_send(true).is_err());assert_eq!(trace.high_attempts(),Some(0));
        trace.allow_cleanup_rts();port.write_request_to_send(true).unwrap();
        port.write_request_to_send(false).unwrap();assert_eq!(trace.high_attempts(),Some(1));
    }
}
