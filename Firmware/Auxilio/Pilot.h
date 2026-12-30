#pragma once
#include <stdint.h>
#include <stdlib.h>

namespace aux {
enum Mode {Manual, Avoid};
enum Phase {Cruise, Pivot, Rescan, Blocked};
enum Key {STOP=2, CHANGE_MODE=4, SLOW=8, OPEN=16, CLOSE=32};
struct Pad { int x=0,y=0,turn=0; unsigned keys=0; uint32_t stamp=0; bool seen=false; };
struct Range { Range(int distance=0,uint32_t t=0):cm(distance),stamp(t){}
  int cm=0; uint32_t stamp=0;
  bool valid(uint32_t t) const { return cm>=2 && cm<=350 && t-stamp<=370; }
};
struct Drive { int l,r; Drive(int left=0,int right=0):l(left),r(right){} };
inline int limit(int v,int lo,int hi){return v<lo?lo:(v>hi?hi:v);}
inline int axis(int v){
  const int mag=limit(abs(v),0,127);
  return mag<=18?0:(v<0?-1:1)*(mag-18)*255/109;
}
struct Pilot {
  Mode mode=Manual;
  Phase phase=Cruise;
  bool armed=false,fresh=false,centering=false,limited=false;
  uint32_t since=0,centerAt=0,autoAt=0;
  unsigned previous=0;
  int aim=160,turnSign=1,pivots=0;
  void reset(){
    armed=false;centering=false;mode=Manual;phase=Cruise;pivots=0;
  }
  Drive step(uint32_t now,bool connected,const Pad& pad,const Range* s){
    fresh=connected && pad.seen && now-pad.stamp<=300;
    unsigned pressed=pad.keys & ~previous;
    previous=pad.keys;
    if(!fresh || (pad.keys&STOP)){reset();return {};}
    int speed=axis(pad.y),steer=axis(pad.x);
    bool neutral=!speed && !steer && !axis(pad.turn);
    if(!armed){
      if(!neutral || pad.keys)centering=false;
      else if(!centering){centering=true;centerAt=now;}
      else if(now-centerAt>=250)armed=true;
      return {};
    }
    // The driver must deliberately leave Auto. Stick deflection only brakes.
    if(mode==Avoid){
      if(pressed&CHANGE_MODE){reset();return {};}
      if(!neutral || now-autoAt>=20000)phase=Blocked;
      if(phase==Blocked)return {};
    }else{
      if(pressed&SLOW)limited=!limited;
      if((pad.keys&(CLOSE|OPEN))==CLOSE)aim=70;
      if((pad.keys&(CLOSE|OPEN))==OPEN)aim=160;
      if(neutral && (pressed&CHANGE_MODE) && pad.keys==CHANGE_MODE){
        mode=Avoid;phase=Rescan;autoAt=since=now;pivots=0;
        return {};
      }
      // Keep a straight approach easy. Normalize both wheels together.
      if(!steer)steer=axis(pad.turn);
      if(speed)steer=steer*(510-abs(speed))/510;
      int l=speed+steer,r=speed-steer;
      int span=limit(abs(l)>abs(r)?abs(l):abs(r),255,510);
      int cap=limited?105:225;
      return {l*cap/span,r*cap/span};
    }
    // Wait for an entire new four-sensor sweep after each pivot.
    if(phase==Rescan && now-since<320)return {};
    for(int i=0;i<4;i++){
      if(!s[i].valid(now)){phase=Blocked;return {};}
    }
    int nearCm=s[0].cm<s[1].cm?s[0].cm:s[1].cm;
    int left=s[2].cm,right=s[3].cm;
    if(nearCm<=8 || left<=6 || right<=6){phase=Blocked;return {};}
    if(phase==Pivot){
      if(now-since>=190 || (turnSign>0?right:left)<21){
        phase=Rescan;since=now;return {};
      }
      return {turnSign*120,-turnSign*120};
    }
    if(nearCm<=32){
      if((left<33 && right<33) || pivots>=4){phase=Blocked;return {};}
      if(!pivots || (turnSign>0?right:left)<33)
        turnSign=abs(right-left)<6?(s[1].cm>=s[0].cm?1:-1):(right>left?1:-1);
      if((turnSign>0?right:left)<33)turnSign=-turnSign;
      ++pivots;phase=Pivot;since=now;return {};
    }
    phase=Cruise;pivots=0;
    int trim=limit((limit(right,0,55)-limit(left,0,55))/2,-20,20);
    int cruise=limit(82+(nearCm-32)*2,82,120);
    return {cruise+trim,cruise-trim};
  }
};
}
