#include "../src/core/boot.h"
#include <sstream>
#include <iostream>
int main(){
 std::string elf(128,'\0');
 auto put=[&](size_t off,uint64_t v,unsigned n){for(unsigned i=0;i<n;++i)elf[off+i]=char(v>>(8*i));};
 elf[0]=127;elf[1]='E';elf[2]='L';elf[3]='F';elf[4]=2;elf[5]=1;elf[6]=1;
 put(16,2,2);put(18,62,2);put(20,1,4);put(24,0x10000,8);put(32,64,8);put(52,64,2);put(54,56,2);put(56,1,2);
 put(64,1,4);put(68,5,4);put(72,120,8);put(80,0x10000,8);put(96,6,8);put(104,8,8);
 elf[120]=char(0xb8);elf[121]=42;elf[125]=char(0xf4);
 std::istringstream stream(elf);masscore::GuestMemory mem;auto boot=masscore::loadElf(stream,mem);
 if(!boot.ok){std::cerr<<boot.error;return 1;}
 auto cpu=masscore::runTestCpu(mem,boot.entry);
 if(!cpu.halted||cpu.rax!=42)return 2;
 unsigned char b=255;if(!mem.read(0x10006,&b,1)||b!=0)return 3;
 if(mem.write(0xffffffffffffffffULL,&b,1))return 4;
 std::cout<<"Core smoke test passed\n";return 0;
}
