#include <Arduino.h>
#include <Bluepad32.h>
#include "Pilot.h"
using namespace aux;

// Physical J6..J9: L, FL, FR, R. J7 and J8 are opposite the printed front labels.
// Keep the logical order used by Pilot.h: FL, FR, L, R.
constexpr uint8_t trigPins[4]={21,18,23,16}, echoPins[4]={19,17,22,4};
constexpr uint8_t servoPin=13,servoChannel=4;
constexpr uint8_t motorPin[2][3]={{32,33,25},{14,26,27}}; // PWM, A, B
constexpr int motorSign[]={1,1}; // Change one sign if that side runs backwards
constexpr int stickSign=1;
Pilot pilot;
Pad pad;
Range sonar[4];
portMUX_TYPE pingLock=portMUX_INITIALIZER_UNLOCKED;
volatile int active=-1;
volatile uint32_t pulseStart=0, pulseWidth=0;
volatile bool risingSeen=false;
void IRAM_ATTR echoEdge(void *arg){
  int i=(int)(uintptr_t)arg;
  portENTER_CRITICAL_ISR(&pingLock);
  if(i==active){
    uint32_t t=micros();
    if(digitalRead(echoPins[i])){pulseStart=t;risingSeen=true;}
    else if(risingSeen){pulseWidth=t-pulseStart;active=-1;}
  }
  portEXIT_CRITICAL_ISR(&pingLock);
}
void pingTask(){
  static int current=-1;
  static int next=0;
  static uint32_t started=0;
  uint32_t us=micros();
  if(current>=0){
    uint32_t width;
    bool done;
    portENTER_CRITICAL(&pingLock);
    done=active<0 || us-started>=22000;
    width=pulseWidth;
    if(done)active=-1;
    portEXIT_CRITICAL(&pingLock);
    if(done){
      sonar[current]={width>=116 && width<=20300 ? int(width/58):0,millis()};
      current=-1;
    }
  }
  if(current<0 && us-started>=65000){
    started=us;current=next;next=(next+1)%4;
    portENTER_CRITICAL(&pingLock);
    pulseWidth=0;risingSeen=false;active=current;
    portEXIT_CRITICAL(&pingLock);
    digitalWrite(trigPins[current],HIGH);delayMicroseconds(12);digitalWrite(trigPins[current],LOW);
  }
}
// BP32.update() dispatches both callbacks in this loop. On a cold connection
// the controller class may still be unknown until a HID report arrives.
ControllerPtr game=nullptr;
uint32_t joinedAt=0;
bool dropping=false;
uint16_t reportedButtons=0;
uint8_t reportedDpad=0;
void joined(ControllerPtr c){
  if(game && game!=c){c->disconnect();return;}
  game=c; joinedAt=millis(); dropping=false;
  pad=Pad(); pilot.reset();
  reportedButtons=0; reportedDpad=0;
  Serial.println("BT connected | waiting for gamepad data");
}
void leftPad(ControllerPtr c){
  if(game!=c)return;
  game=nullptr; dropping=false;
  pad=Pad(); pilot.reset();
  reportedButtons=0; reportedDpad=0;
  Serial.println("BT disconnected");
}
void buttons(){
  const bool updated=BP32.update();
  if(!game || dropping)return;
  if(!game->isConnected()){leftPad(game);return;}
  const uint32_t now=millis();
  if(!updated || !game->hasData() || !game->isGamepad()){
    // Release a failed initial handshake. A working pad is never dropped for idle sticks.
    if(!pad.seen && now-joinedAt>=3500){
      dropping=true;
      Serial.println("BT no gamepad reports in 3.5s | releasing link");
      game->disconnect();
    }
    return;
  }
  if(!pad.seen)Serial.println("BT first gamepad report | release sticks and buttons");
  if(pad.seen && now-pad.stamp>300)pilot.reset();
  reportedButtons=game->buttons();
  reportedDpad=game->dpad();
  pad.x=game->axisX()/4; pad.y=-stickSign*game->axisY()/4; pad.turn=game->axisRX()/4;
  const bool open=game->l1() || (reportedDpad & DPAD_UP);
  const bool close=game->r1() || (reportedDpad & DPAD_DOWN);
  pad.keys=(game->a()?STOP:0)|(game->x()?CHANGE_MODE:0)|
           (game->b()?SLOW:0)|(open?aux::OPEN:0)|(close?aux::CLOSE:0);
  pad.seen=true; pad.stamp=now;
}
const char* padStatus(){
  if(!game)return "NO PAD";
  if(dropping)return "BT RELEASING";
  if(!pad.seen)return "WAIT DATA";
  if(!pilot.fresh)return "STALE PAD";
  if(pad.keys&STOP)return "STOP";
  if(!pilot.armed)return pilot.centering?"CENTERING":"RELEASE CONTROLS";
  return pilot.phase==Blocked?"BLOCKED":"PAD OK";
}
void motor(int i,int target,uint32_t now){
  static int level[2]={},direction[2]={};
  static uint32_t stoppedAt[2]={};
  target*=motorSign[i];
  int sign=(target>0)-(target<0);
  const uint8_t* m=motorPin[i];
  if(!sign || (direction[i] && direction[i]!=sign)){
    if(level[i])stoppedAt[i]=now;
    ledcWrite(i,0);digitalWrite(m[1],LOW);digitalWrite(m[2],LOW);
    level[i]=0;direction[i]=0;return;
  }
  if(now-stoppedAt[i]<45)return;
  direction[i]=sign;
  level[i]=limit(abs(target),0,level[i]+14);
  digitalWrite(m[1],sign>0);digitalWrite(m[2],sign<0);
  ledcWrite(i,level[i]);
}
bool servoReady=false;
void grip(){
  static int position=160;
  if(!servoReady)return;
  if(!pilot.armed){ledcWrite(servoChannel,0);return;}
  position+=limit(pilot.aim-position,-2,2);
  // Begin with horn detached. Adjust mechanical limits before gripping.
  uint32_t width=map(position,0,180,600,2400);
  ledcWrite(servoChannel,(width*65535UL)/20000UL);
}
void setup(){
  Serial.begin(115200);
  for(int i=0;i<2;i++){
    const uint8_t* m=motorPin[i];
    for(int j=0;j<3;j++){pinMode(m[j],OUTPUT);digitalWrite(m[j],LOW);}
    ledcSetup(i,4000,8);ledcWrite(i,0);ledcAttachPin(m[0],i);
  }
  const double hz=ledcSetup(servoChannel,50,16);
  servoReady=hz>=49.5 && hz<=50.5;
  if(servoReady){
    ledcWrite(servoChannel,0);
    ledcAttachPin(servoPin,servoChannel);
  }else Serial.println("GRIP PWM setup failed | GPIO13");
  for(int i=0;i<4;i++){
    pinMode(trigPins[i],OUTPUT);digitalWrite(trigPins[i],LOW);
    pinMode(echoPins[i],INPUT);attachInterruptArg(echoPins[i],echoEdge,(void*)(uintptr_t)i,CHANGE);
  }
  BP32.setup(&joined,&leftPad); BP32.enableVirtualDevice(false); Serial.println("AUXILIO  |  X auto/manual  B speed  A stop  LB/UP open  RB/DOWN close");
}
void loop(){
  buttons();pingTask();
  static uint32_t last=0,report=0;
  if(millis()-last>=10){
    const Pad snap=pad;
    uint32_t t=millis();last=t;
    Drive d=pilot.step(t,game && game->isConnected(),snap,sonar);
    motor(0,d.l,t);motor(1,d.r,t);grip();
    if(t-report>=250){
      report=t;
      const char* mode=pilot.mode==Manual?"MANUAL":"AUTO";
      const uint32_t duty=servoReady?ledcRead(servoChannel):0;
      const unsigned pulseUs=(duty*20000UL+32768UL)/65536UL;
      const unsigned gripKeys=pilot.fresh?snap.keys&(aux::OPEN|aux::CLOSE):0;
      const char* cmd=gripKeys==aux::OPEN?"OPEN":gripKeys==aux::CLOSE?"CLOSE":gripKeys?"BOTH":"-";
      Serial.printf("%s %s | L=%d FL=%d FR=%d R=%d cm | PWM %d %d | %s | BTN=%04X HAT=%02X | GRIP %s %s %uus\n",
        !pilot.armed?"WAIT":pilot.mode==Manual && pilot.limited?"LIMIT":"RUN",mode,
        sonar[2].cm,sonar[0].cm,sonar[1].cm,sonar[3].cm,d.l,d.r,padStatus(),
        unsigned(reportedButtons),unsigned(reportedDpad),cmd,
        !servoReady?"ERROR":!pilot.armed?"OFF":pilot.aim==70?"70deg":"160deg",pulseUs);
    }
  }
  delay(1);
}

