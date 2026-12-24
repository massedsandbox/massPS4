#pragma once
#include <cstdint>
#include <fstream>
#include <string>
namespace masscore {
struct ElfInfo { bool valid=false; uint64_t entry=0; uint16_t segments=0; std::string error; };
inline uint64_t readLE(const unsigned char* p,unsigned n){uint64_t v=0;for(unsigned i=0;i<n;++i)v|=uint64_t(p[i])<<(8*i);return v;}
inline ElfInfo inspectElf(std::istream& f){
 ElfInfo r; unsigned char h[64]={};
 f.seekg(0,std::ios::end); auto end=f.tellg(); f.seekg(0);
 if(end<std::streamoff(64)||!f.read(reinterpret_cast<char*>(h),64)){r.error="Truncated header";return r;}
 if(h[0]!=127||h[1]!='E'||h[2]!='L'||h[3]!='F'||h[4]!=2||h[5]!=1||h[6]!=1){r.error="Expected little-endian ELF64";return r;}
 if(readLE(h+18,2)!=62||readLE(h+20,4)!=1||readLE(h+52,2)!=64){r.error="Unsupported ELF architecture or version";return r;}
 uint64_t off=readLE(h+32,8), size=uint64_t(std::streamoff(end));unsigned count=unsigned(readLE(h+56,2)), stride=unsigned(readLE(h+54,2));
 if(!count||count==65535||stride!=56||off>size||uint64_t(count)*stride>size-off){r.error="Invalid program header table";return r;}
 f.seekg(std::streamoff(off));unsigned char p[56];unsigned loads=0;
 for(unsigned i=0;i<count;++i){if(!f.read(reinterpret_cast<char*>(p),56)){r.error="Truncated program header";return r;}if(readLE(p,4)!=1)continue;
 uint64_t pos=readLE(p+8,8), bytes=readLE(p+32,8), mem=readLE(p+40,8), va=readLE(p+16,8);
 if(pos>size||bytes>size-pos||bytes>mem||mem>UINT64_MAX-va){r.error="Invalid load segment";return r;}++loads;}
 if(!loads){r.error="No loadable segments";return r;}r.valid=true;r.entry=readLE(h+24,8);r.segments=uint16_t(loads);return r;
}
}
