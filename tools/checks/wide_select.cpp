#include "../../src/host/wide_select.h"
#include <cassert>
#include <vector>

int main()
{
 using namespace wide_select;
 std::vector<uint32_t> plate(size_t(W) * H, 0xFF403020), above(size_t(W) * H), out;
 State state;
 for(int y=0;y<H;++y) for(int x=0;x<W;++x)
  plate[size_t(y)*W+x] += unsigned((x%32)+(y%16)*256);
 for(int x=0;x<24;++x) above[size_t(64)*W+x] = 0xFFFFFFFF;
 for(int k:{18,19,20}) {
  make(3,k,plate,{},out,state,EXT,above,plate);
  assert(out.size()==size_t(WW)*H);
  assert(out[size_t(64)*WW+EXT-1]>>24);
  assert(!(out[size_t(64)*WW+EXT+W/2]>>24));
  edge_lines(above,plate,out,EXT);
  assert(out[size_t(64)*WW]==0xFFFFFFFF);
  assert(!(out[size_t(64)*WW+EXT+W/2]>>24));
 }
}
