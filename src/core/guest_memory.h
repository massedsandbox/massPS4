#pragma once
#include <cstdint>
#include <vector>
#include <cstring>
namespace masscore {
class GuestMemory {
 uint64_t base_;
 std::vector<unsigned char> bytes_;
 bool contains(uint64_t address,size_t count) const {
  return address>=base_ && address-base_<=bytes_.size() && count<=bytes_.size()-size_t(address-base_);
 }
public:
 explicit GuestMemory(uint64_t base=0x10000,size_t size=16*1024*1024):base_(base),bytes_(size,0){}
 bool read(uint64_t address,void* out,size_t count) const {
  if(!contains(address,count)||(!out&&count))return false;
  if(count)std::memcpy(out,bytes_.data()+size_t(address-base_),count);
  return true;
 }
 bool write(uint64_t address,const void* in,size_t count){
  if(!contains(address,count)||(!in&&count))return false;
  if(count)std::memcpy(bytes_.data()+size_t(address-base_),in,count);
  return true;
 }
 bool zero(uint64_t address,size_t count){
  if(!contains(address,count))return false;
  if(count)std::memset(bytes_.data()+size_t(address-base_),0,count);
  return true;
 }
};
}
