use std::{env,fs};
fn read(b:&[u8],o:usize,n:usize)->Result<u64,String>{
 let s=b.get(o..o.checked_add(n).ok_or("overflow")?).ok_or("truncated ELF")?;
 Ok(s.iter().enumerate().fold(0,|v,(i,&x)|v|((x as u64)<<(8*i))))
}
fn run(b:&[u8])->Result<u64,String>{
 if b.get(..7)!=Some(b"\x7fELF\x02\x01\x01") || read(b,18,2)?!=62 || read(b,16,2)?!=2 || read(b,20,4)?!=1 || read(b,52,2)?!=64{return Err("Unsupported ELF".into())}
 let entry=read(b,24,8)?;let table=usize::try_from(read(b,32,8)?).map_err(|_|"offset")?;let count=read(b,56,2)? as usize;
 if read(b,54,2)?!=56||count==0||count==65535{return Err("Invalid headers".into())}
 let mut mem=vec![0u8;16*1024*1024];let base=0x10000u64;let mut executable=false;
 for i in 0..count{
 let p=table.checked_add(i*56).ok_or("overflow")?;
 if p.checked_add(56).ok_or("overflow")?>b.len(){return Err("Truncated segment header".into())}
 if read(b,p,4)?!=1{continue}
 let va=read(b,p+16,8)?;let off=usize::try_from(read(b,p+8,8)?).map_err(|_|"offset")?;let len=usize::try_from(read(b,p+32,8)?).map_err(|_|"size")?;let size=usize::try_from(read(b,p+40,8)?).map_err(|_|"size")?;
 let start=usize::try_from(va.checked_sub(base).ok_or("address")?).map_err(|_|"address")?;
 if len>size{return Err("Invalid segment size".into())}
 let dest=mem.get_mut(start..start.checked_add(size).ok_or("overflow")?).ok_or("Guest bounds")?;
 dest.fill(0);dest[..len].copy_from_slice(b.get(off..off.checked_add(len).ok_or("overflow")?).ok_or("Truncated segment")?);
 if read(b,p+4,4)?&1!=0&&entry>=va&&entry-va<len as u64{executable=true;}
 }
 if !executable{return Err("Invalid entry".into())}
 let mut ip=usize::try_from(entry-base).map_err(|_|"entry")?;let mut rax=0;
 for _ in 0..10000{match read(&mem,ip,1)?{
 0xf4=>return Ok(rax),0x90=>ip+=1,0xb8=>{rax=read(&mem,ip+1,4)?;ip+=5},
 0x48 if read(&mem,ip+1,1)?==0xb8=>{rax=read(&mem,ip+2,8)?;ip+=10},
 _=>return Err("Unsupported instruction".into())
 }}
 Err("Instruction budget exhausted".into())
}
fn main(){let Some(path)=env::args_os().nth(1) else{println!("massPS4 Rust experimental core: massps4 <file.elf>");return;};
 match fs::read(path).map_err(|e|e.to_string()).and_then(|b|run(&b)){Ok(v)=>println!("Test program halted. RAX = {v}"),Err(e)=>{eprintln!("{e}");std::process::exit(1);}}
}
#[cfg(test)] mod tests{use super::*;#[test]fn rejects_invalid(){assert!(run(b"bad").is_err());}
#[test]fn boots(){let mut b=vec![0u8;126];b[..7].copy_from_slice(b"\x7fELF\x02\x01\x01");for (o,v,n) in [(16,2u64,2),(18,62,2),(20,1,4),(24,0x10000,8),(32,64,8),(52,64,2),(54,56,2),(56,1,2),(64,1,4),(68,5,4),(72,120,8),(80,0x10000,8),(96,6,8),(104,8,8)]{b[o..o+n].copy_from_slice(&v.to_le_bytes()[..n]);}b[120]=0xb8;b[121]=42;b[125]=0xf4;assert_eq!(run(&b),Ok(42));}}
