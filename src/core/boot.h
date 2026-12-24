#pragma once
#include "elf_loader.h"
#include "guest_memory.h"
#include <algorithm>
namespace masscore {
struct BootResult { bool ok=false; uint64_t entry=0; std::string error; };
inline BootResult loadElf(std::istream& f,GuestMemory& memory){
 auto info=inspectElf(f); if(!info.valid)return {false,0,info.error};
 unsigned char h[64],p[56],buffer[4096];
 f.clear();f.seekg(0);if(!f.read(reinterpret_cast<char*>(h),64))return {false,0,"Header read failed"};
 if(readLE(h+16,2)!=2)return {false,0,"Only fixed-address ET_EXEC supported"};
 uint64_t table=readLE(h+32,8);unsigned count=unsigned(readLE(h+56,2));bool entryOk=false;
 for(unsigned i=0;i<count;++i){
  f.seekg(std::streamoff(table+56ull*i));if(!f.read(reinterpret_cast<char*>(p),56))return {false,0,"Segment header read failed"};
  if(readLE(p,4)!=1)continue;
  uint64_t offset=readLE(p+8,8),va=readLE(p+16,8),size=readLE(p+32,8),mem=readLE(p+40,8);
  if(mem>16*1024*1024||!memory.zero(va,size_t(mem)))return {false,0,"Segment outside guest memory"};
  if((readLE(p+4,4)&1)&&info.entry>=va&&info.entry-va<size)entryOk=true;
  f.seekg(std::streamoff(offset));
  for(uint64_t n=0;n<size;){size_t chunk=size_t(std::min<uint64_t>(sizeof(buffer),size-n));if(!f.read(reinterpret_cast<char*>(buffer),chunk)||!memory.write(va+n,buffer,chunk))return {false,0,"Segment copy failed"};n+=chunk;}
 }
 if(!entryOk)return {false,0,"Entry outside executable segment"};
 return {true,info.entry,{}};
}
struct CpuResult { bool halted=false; uint64_t rax=0,rip=0; std::string error; };
inline CpuResult runTestCpu(const GuestMemory& mem,uint64_t entry,unsigned budget=10000){
 CpuResult r;r.rip=entry;
 for(unsigned i=0;i<budget;++i){
  unsigned char op[10]={};if(!mem.read(r.rip,op,1)){r.error="Fetch fault";return r;}
  if(op[0]==0xf4){r.halted=true;return r;}
  if(op[0]==0x90){++r.rip;continue;}
  if(op[0]==0xb8&&mem.read(r.rip,op,5)){r.rax=readLE(op+1,4);r.rip+=5;continue;}
  if(op[0]==0x48&&mem.read(r.rip,op,10)&&op[1]==0xb8){r.rax=readLE(op+2,8);r.rip+=10;continue;}
  r.error="Unsupported instruction";return r;
 }
 r.error="Instruction budget exhausted";return r;
}
}
