#include "../../src/host/dural_stage_offline.h"
#include <cassert>
#include <vector>
int main() {
  using namespace vf3_stage;
  std::vector<uint8_t> ram(0x110000);
  auto set=[&](uint32_t field,int n) { ram[field^3]=n; };
  set(MODE,5); set(SCREEN,20); set(PICKER,0); set(PICKED,255); set(TIMER+2,1); set(TIMER+3,32);
  set(ROW,0); set(COLUMN,1); set(COUNTER,255);
  Picker pick;
  assert(pick.filter(ram,1,START|GUARD,START_GUARD_PUNCH)==(START|GUARD));
  assert(pick.filter(ram,0,START|GUARD,OFF)==(START|GUARD));
  assert(pick.filter(ram,0,0,START_GUARD_PUNCH)==0);
  assert(pick.filter(ram,0,START|GUARD,START_GUARD_PUNCH)==START);
  assert((ram[COUNTER^3]+4)%17==0);
  set(HELD+3,16);
  assert(pick.filter(ram,0,0,START_GUARD_PUNCH)==(START|GUARD));
  set(SCREEN,0);
  assert(pick.filter(ram,0,GUARD,START_GUARD_PUNCH)==GUARD);
  set(SCREEN,20); set(HELD+3,0); set(COUNTER,251);
  assert(pick.filter(ram,0,START|PUNCH,START_GUARD_PUNCH)==START);
  assert((ram[COUNTER^3]+4)%17!=0 && uint8_t(ram[COUNTER^3]+4)%17!=0);
  set(HELD+3,16);
  assert(pick.filter(ram,0,0,START_GUARD_PUNCH)==(START|PUNCH));
}
