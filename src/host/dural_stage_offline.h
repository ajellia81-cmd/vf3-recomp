#pragma once
// Revision D-only, offline adaptation of mr-finster/vf3-recomp 9d4922f (MIT).
#include <algorithm>
#include <cstdint>
namespace vf3_stage {
enum Method { OFF=0, START_GUARD_PUNCH=1, BUTTON_GUARD=2, BUTTON_PUNCH=3, BUTTON_KICK=4, BUTTON_ESCAPE=5 };
enum : uint16_t { PUNCH=16, KICK=32, GUARD=64, ESCAPE=128, START=256, COIN=512, BUTTONS=PUNCH|KICK|GUARD|ESCAPE };
inline constexpr uint32_t MODE=0x102008, SCREEN=0x102010, TIMER=0x10200C, COUNTER=0x10637C,
  PICKER=0x106092, PICKED=0x10636A, ROW=0x1020C5, COLUMN=0x1020C6, STAGE=0x1020C7, HELD=0x100080;
inline constexpr uint8_t STAGES[2][7]={{14,9,12,4,1,5},{2,7,11,8,6,15,13}};
inline constexpr uint16_t METHOD_BUTTONS[]={0,0,GUARD,PUNCH,KICK,ESCAPE};

struct Picker {
  struct Player { uint16_t last=0, extra=0; int at=-1; enum { Idle, Normal, Dural, Original } choice=Idle; };
  Player players[2];

  template <typename Ram>
  uint16_t filter(Ram &ram,int p,uint16_t bits,int method) {
    auto &s=players[p];
    const uint16_t fresh=bits & ~s.last;
    s.last=bits;
    const auto byte=[&](uint32_t a)->int { return ram[a^3]; };
    if (ram.size() <= (COUNTER^3) || method <= OFF || method > BUTTON_ESCAPE ||
        byte(MODE)!=5 || (byte(SCREEN)!=19 && byte(SCREEN)!=20) || ((byte(PICKER)==1) != (p==1))) {
      s=Player{}; s.last=bits; return bits;
    }
    if (byte(PICKED)!=255) {
      if (s.choice==Player::Idle) return bits;
      return s.choice==Player::Normal ? uint16_t(bits & ~START) : uint16_t(START);
    }
    const uint32_t raw_timer=(uint32_t(byte(TIMER)) << 24)|(uint32_t(byte(TIMER+1)) << 16)|(uint32_t(byte(TIMER+2)) << 8)|uint32_t(byte(TIMER+3));
    if (raw_timer>703) return bits;
    const int timer=int(raw_timer);
    const bool held=byte(HELD+3)&(0x10<<p);
    if (s.choice==Player::Idle) {
      const bool chords=method==START_GUARD_PUNCH;
      const bool dural=chords ? ((bits&START) && (fresh&GUARD)) : bool(fresh&METHOD_BUTTONS[method]);
      const bool original=!dural && chords && (bits&START) && (fresh&PUNCH);
      if (!dural && !original) {
        if (chords && (bits&START) && (fresh&BUTTONS) && byte(SCREEN)==20) {
          s.choice=Player::Normal; s.extra=fresh&BUTTONS; return uint16_t(bits&~(START|BUTTONS));
        }
        return bits;
      }
      int row=byte(ROW), col=byte(COLUMN), stage=byte(STAGE);
      if (row<=1 && col<=row+5) {
        int dr=0, dc=0;
        if ((fresh&8) && !(fresh&1)) dc=1;
        if ((fresh&4) && !(fresh&2)) dc=-1;
        if (fresh&2) { if (bits&8) dc=1; dr=1; }
        if (fresh&1) { if (bits&4) dc=-1; dr=-1; }
        row=std::clamp(row+dr,0,1);
        col=(col+dc+row+6)%(row+6);
        stage=STAGES[row][col];
      }
      if (stage==4 || stage==6) return dural ? bits : uint16_t(bits&~START);
      s.choice=dural ? Player::Dural : Player::Original;
      s.at=(timer>=64 && (timer&63)<8) ? (timer>>6)-1 : timer>>6;
      int n=byte(COUNTER);
      if (dural) {
        n+=(17-(n+s.at)%17)%17;
        // The game compares an 8-bit post-increment counter. Keep the full sum
        // below 256 so both its sum and wrapped byte have the intended residue.
        if (n+s.at>255) n-=17;
      } else {
        while ((n+s.at)%17==0 || uint8_t(n+s.at)%17==0) n+=n>=128 ? -1 : 1;
      }
      ram[COUNTER^3]=uint8_t(n);
    }
    if (byte(SCREEN)!=20) return s.choice==Player::Normal ? 0 : START;
    if (s.choice==Player::Normal)
      return uint16_t((bits&~(START|BUTTONS))|(held ? 0 : s.extra));
    const bool inside=timer<64 ? s.at==0 : ((timer>>6)==s.at && (timer&63)>=4 && (timer&63)<=59);
    if (held && (inside || (timer>>6)<s.at)) return START | (s.choice==Player::Dural ? GUARD : PUNCH);
    return START;
  }
};

template <typename Controls, typename Ram>
void apply(Picker &picker,Ram &ram,Controls &c,int method) {
  for (int p=0;p<2;++p) {
    const uint16_t bits=(c.up[p]?1:0)|(c.down[p]?2:0)|(c.left[p]?4:0)|(c.right[p]?8:0)|
      (c.punch[p]?PUNCH:0)|(c.kick[p]?KICK:0)|(c.guard[p]?GUARD:0)|(c.escape[p]?ESCAPE:0)|(c.start[p]?START:0)|(c.coin[p]?COIN:0);
    const uint16_t result=picker.filter(ram,p,bits,method);
    c.up[p]=result&1; c.down[p]=result&2; c.left[p]=result&4; c.right[p]=result&8;
    c.punch[p]=result&PUNCH; c.kick[p]=result&KICK; c.guard[p]=result&GUARD; c.escape[p]=result&ESCAPE;
    c.start[p]=result&START; c.coin[p]=result&COIN;
  }
}
}
