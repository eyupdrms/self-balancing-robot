/* DengeRobotu V2.7 | V1.6 pulse timer and V2.0 filter.
 * No autonomous start. Wi-Fi and flash writes are outside the IMU task.
 */
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_arduino_version.h>
#include <soc/soc.h>
#include <soc/gpio_reg.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <Preferences.h>
#include <stdarg.h>
#include "Dashboard.h"
#include "Drive27.h"
#if !defined(CONFIG_IDF_TARGET_ESP32S3) || ESP_ARDUINO_VERSION_MAJOR < 3
#error Select ESP32-S3 and install Arduino-ESP32 3.x
#endif

constexpr uint8_t LP=4, LD=5, RP=6, RD=7, SDA_PIN=8, SCL_PIN=9, INT_PIN=14;
constexpr uint8_t MPU=0x68;
constexpr int PPR=1600, ISR_HZ=20000, MAX_HZ=8000;
constexpr int STEP_IDLE=0; // verify actual driver wiring; 1 for active-low pulse if needed
constexpr uint32_t LEASE_TICKS=ISR_HZ/25; // 40 ms, not a certified watchdog
constexpr uint32_t WEB_TIMEOUT_MS=3000;
constexpr uint32_t IMU_PAUSE_US=25000, IMU_TIMEOUT_US=100000;
constexpr float INNOVATION_DEG=1.5f;
constexpr int TRAVEL_STEPS=320; // net signed STEP displacement per wheel, not odometry
const char *AP_NAME="DengeRobotu-V2", *AP_PASS="REPLACE_BEFORE_USE"; // change before use
WebServer server(80);

hw_timer_t *pulseTimer=nullptr;
portMUX_TYPE motorMux=portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE dataMux=portMUX_INITIALIZER_UNLOCKED;
struct PulseMotor { int target=0; uint32_t phase=0; int dir=0; uint8_t guard=0; bool high=false; int64_t count=0; };
PulseMotor pm[2];
uint32_t lease=0; bool inhibited=true, leaseTrip=false, stopRequested=false;
volatile uint32_t intCount=0;

static inline __attribute__((always_inline)) void outPin(uint8_t p, bool level) {
  if(level) REG_WRITE(GPIO_OUT_W1TS_REG, 1UL<<p);
  else REG_WRITE(GPIO_OUT_W1TC_REG, 1UL<<p);
}
static inline __attribute__((always_inline)) void pulseTick(PulseMotor &m,uint8_t step,uint8_t dir,int target){
  bool wasHigh=m.high;
  if(wasHigh){outPin(step,STEP_IDLE); m.high=false;}
  if(!target){m.phase=0; return;}
  int sign=target>0?1:-1;
  if(m.dir!=sign){
    m.phase=0;
    if(wasHigh) return; // full pulse + low interval before changing DIR
    outPin(dir,sign>0); m.dir=sign; m.guard=2; return;
  }
  if(m.guard){--m.guard; return;}
  m.phase += (target>0?target:-target);
  if(!wasHigh && m.phase>=ISR_HZ){
    m.phase-=ISR_HZ; outPin(step,!STEP_IDLE); m.high=true; m.count+=sign;
  }
}
void ARDUINO_ISR_ATTR onPulse(){
  portENTER_CRITICAL_ISR(&motorMux);
  if(!inhibited){
    if(lease) {
      --lease;
      // Freeze targets after 25 ms without a fresh update, even if Wire stalls.
      if(lease<=LEASE_TICKS-ISR_HZ/40)pm[0].target=pm[1].target=0;
    }
    else {leaseTrip=true; inhibited=true; pm[0].target=pm[1].target=0;}
  }
  pulseTick(pm[0],LP,LD,inhibited?0:pm[0].target);
  pulseTick(pm[1],RP,RD,inhibited?0:pm[1].target);
  portEXIT_CRITICAL_ISR(&motorMux);
}
void ARDUINO_ISR_ATTR onImuInt(){ intCount=intCount+1; } // diagnostics; actual reads check DATA_RDY
void inhibit(bool request=false){
  portENTER_CRITICAL(&motorMux);
  inhibited=true; pm[0].target=pm[1].target=0; lease=0;
  if(request) stopRequested=true;
  portEXIT_CRITICAL(&motorMux);
}
bool consumeStop(){portENTER_CRITICAL(&motorMux); bool b=stopRequested; stopRequested=false; portEXIT_CRITICAL(&motorMux);return b;}
bool enablePulses(){portENTER_CRITICAL(&motorMux); bool ok=!stopRequested&&!leaseTrip; if(ok){lease=LEASE_TICKS;inhibited=false;} portEXIT_CRITICAL(&motorMux);return ok;}
void clearLease(){portENTER_CRITICAL(&motorMux); leaseTrip=false;portEXIT_CRITICAL(&motorMux);}
bool leaseFailed(){portENTER_CRITICAL(&motorMux);bool b=leaseTrip;portEXIT_CRITICAL(&motorMux);return b;}
void sendPulses(int l,int r){
  portENTER_CRITICAL(&motorMux);
  if(!inhibited&&!stopRequested&&!leaseTrip){pm[0].target=l;pm[1].target=r;lease=LEASE_TICKS;}
  portEXIT_CRITICAL(&motorMux);
}
void readPulses(int &l,int &r,int64_t &cl,int64_t &cr){
  portENTER_CRITICAL(&motorMux);l=inhibited?0:pm[0].target;r=inhibited?0:pm[1].target;cl=pm[0].count;cr=pm[1].count;portEXIT_CRITICAL(&motorMux);
}

// Profile and lifecycle are independent. BALANCE and DIAGNOSTIC share one tuning.
enum Profile {BENCH=0,BALANCE=1,DIAGNOSTIC=2,DRIVE=3,DRIVE_DIAG=4};
bool isDrive(Profile p){return p==DRIVE || p==DRIVE_DIAG;}
bool isDry(Profile p){return p==DIAGNOSTIC || p==DRIVE_DIAG;}
bool protectedMotion(Profile p){return p==BALANCE || p==DRIVE;}
constexpr uint32_t DRIVE_TTL=350;
struct DriveInput {
  uint32_t run=0,rev=0,n=0,at=0;
  int v=0,w=0;
};
DriveInput mailbox,request;
uint32_t driveEpoch=0; // dataMux protects this generation and the mailbox
drive27::Controller drive;
float virtualSteps=0;
bool driveFresh=false;
uint32_t driveAge=0;

const char *profileName(Profile p){return p==BENCH?"BENCH":p==BALANCE?"BALANCE":p==DRIVE?"DRIVE":p==DRIVE_DIAG?"DRIVE_DIAG":"DIAGNOSTIC";}
struct Tune {
  float kp=200,ki=80,kd=20,kv=0,maxF=1200,maxA=3000;
  float iCap=60,dMs=0,pMs=0,iAssist=0;
};
Tune benchDefaults(){
  Tune t;t.kp=200;t.ki=80;t.kd=20;t.iCap=300;t.iAssist=0;t.dMs=t.pMs=0;return t;
}
Tune legacyBench(){Tune t=benchDefaults();t.kp=80;t.ki=0;t.kd=5;t.maxA=4000;return t;}
Tune benchTune=benchDefaults(),balanceTune;
float oldRef=0,oldTau=1,oldCut=6,driveTrim=0;
struct Config: Tune {float ref=0,tau=1.f,cut=6;int f=1,u=3;bool invL=false,invR=true;};
enum Mode {IDLE,CALIBRATION,READY,MOTOR_TEST,BALANCE_ACTIVE,FAULT};
enum Action {NONE,CAL,CONFIRM,ARM,TEST,CLEAR,GAINS,CONFIG,SELECT_PROFILE};
struct Cmd {
  Action action=NONE;
  Config cfg;
  Profile profile=DIAGNOSTIC;
  int motor=0,sign=1;
  uint32_t id=0,revision=0;
};
Profile selected=DIAGNOSTIC;
bool satF=false,satA=false;
float targetHz=0;
uint32_t revision=1,sequenceNumber=0;
bool stoppedForGap=false;
bool inRange(float x,float a,float b){return isfinite(x)&&x>=a&&x<=b;}
bool validTune(const Tune& t,bool bench){
  return inRange(t.kp,0,2000)&&inRange(t.ki,0,bench?100:1000)&&inRange(t.kd,0,bench?500:100)&&
         inRange(t.iCap,0,300)&&inRange(t.dMs,0,100)&&inRange(t.pMs,0,50)&&
         t.iAssist==0&&t.kv==0&&inRange(t.maxF,100,bench?MAX_HZ:1200)&&
         inRange(t.maxA,100,bench?20000:4000);
}
struct Sample {float a[3]={0,0,0},g[3]={0,0,0},temp=0;};
struct Telemetry {
  uint32_t driveSeq=0,driveAge=0,epoch=0;
  float quietSeconds=0;
  bool driveFresh=false,driveBlocked=false;
  float driveRef=0,turnHz=0,cmdL=0,cmdR=0,pathError=0;
  int driveRequest=0,turnRequest=0;
  Profile profile=DIAGNOSTIC;
  bool satF=false,satA=false;
  float target=0;
  uint32_t revision=0,seq=0,traceId=0,traceN=0,traceCap=0;
  int travel=0;float filteredRate=0;
  Config cfg;
  Mode mode=IDLE;
  bool imu=false,cal=false,verified=false,accUsed=false,timerOK=false;
  float zeroAngle=0,rawAngle=0,angle=0,accAngle=0,rate=0,norm=0,dtMs=0,hz=0,p=0,i=0,d=0,accel=0,vel=0,feedback=0;
  Sample s;
  float bias[3]={0,0,0};
  int l=0,r=0;
  int64_t cl=0,cr=0;
  uint32_t ms=0,errors=0,missed=0,ints=0,calN=0;
  char msg[100]="Boot",armReason[120]="Boot",lastArm[120]="Henuz denenmedi",lastFault[100]="Yok";
  uint32_t balanceCycles=0,armAck=0,faultCount=0,faultAt=0,sampleAge=0,heartbeatAge=0,faultSampleAge=0,faultWebAge=0;
  bool dry=false,imuPaused=false;
  uint32_t imuRecoveries=0,shortRecoveries=0,imuPauseCount=0,maxGapUs=0;
  bool imuGrace=false;
  int busCode=0,busReg=0;
  char faultFrom[24]="-";
  float peakF=0,faultAngle=0,faultRate=0,faultDt=0,faultF=0;};
bool commandBusy=false;
Config cfg; Telemetry snap; Cmd queued; uint32_t lastWeb=0;
Mode mode=IDLE; bool imuOK=false,calOK=false,verified=false,filterOK=false,timerOK=false,accUsed=false;
Sample sample; float bias[3]={},angle=0,accAngle=0,rate=0,norm=0,dtMs=0,hz=0;
float pTerm=0,iTerm=0,dTerm=0,accCmd=0,velCmd=0,integral=0;
float rateLP1=0,pLP1=0,pLP2=0,cmdFeedback=0;
int64_t startLeft=0,startRight=0;
int travel=0;
float zeroAngle=0,calSin=0,calCos=0;
float sum[3]={},sumSq[3]={}; uint32_t calN=0,errors=0,missed=0,lastSample=0,lastInit=0,lastPublish=0,calStart=0,testStart=0;
int testMotor=0,testSign=1;
char message[100]="Motorlar duruyor; kalibrasyon yapin.";
char lastArm[120]="Henuz denenmedi",lastFault[100]="Yok";
uint32_t balanceCycles=0,armAck=0,faultCount=0,faultAt=0,faultSampleAge=0,faultWebAge=0;
uint32_t nextArmId=0; // web task only
bool dryRun=true;char faultFrom[24]="-";
float peakF=0,faultAngle=0,faultRate=0,faultDt=0,faultF=0;

const char *modeName(Mode m){switch(m){case IDLE:return "IDLE";case CALIBRATION:return "CALIBRATION";case READY:return "READY";case MOTOR_TEST:return "MOTOR_TEST";case BALANCE_ACTIVE:return "RUNNING";case FAULT:return "FAULT";default:return "UNKNOWN";}}
void msg(const char *s){snprintf(message,sizeof(message),"%s",s);}
float bound(float x,float lo,float hi){return fminf(hi,fmaxf(lo,x));}
float wrap(float x){if(!isfinite(x))return NAN;while(x>180)x-=360;while(x<-180)x+=360;return x;}
float axis(const float *v,int n){return (n>0?1.f:-1.f)*v[abs(n)-1];}
float pitchGyro(const float *v){float u[3]={},f[3]={};u[abs(cfg.u)-1]=cfg.u>0?1:-1;f[abs(cfg.f)-1]=cfg.f>0?1:-1;return (u[1]*f[2]-u[2]*f[1])*v[0]+(u[2]*f[0]-u[0]*f[2])*v[1]+(u[0]*f[1]-u[1]*f[0])*v[2];}
uint8_t lastBusReg=0; int lastBusCode=0; uint32_t imuRecoveries=0,shortRecoveries=0,imuPauseCount=0,maxGapUs=0; bool imuPaused=false,imuGrace=false;
bool wr(uint8_t reg,uint8_t value){Wire.beginTransmission(MPU);Wire.write(reg);Wire.write(value);return Wire.endTransmission()==0;}
bool rd(uint8_t reg,uint8_t *b,size_t n){
  Wire.beginTransmission(MPU);Wire.write(reg);int code=Wire.endTransmission(false);
  if(code!=0){lastBusReg=reg;lastBusCode=code;return false;}
  size_t got=Wire.requestFrom((uint8_t)MPU,n,true);
  if(got!=n){lastBusReg=reg;lastBusCode=100+int(got);while(Wire.available())Wire.read();return false;}
  for(size_t i=0;i<n;i++){int v=Wire.read();if(v<0){lastBusReg=reg;lastBusCode=200;return false;}b[i]=(uint8_t)v;}return true;
}
bool initImu(){uint8_t id=0;if(!rd(0x75,&id,1)||id!=0x68)return false;
  if(!wr(0x6B,0x01))return false;
  vTaskDelay(pdMS_TO_TICKS(100));
  return wr(0x6C,0)&&wr(0x1A,3)&&wr(0x19,4)&&wr(0x1B,0x08)&&wr(0x1C,0x08)&&wr(0x37,0)&&wr(0x38,1);
}
int16_t be16(const uint8_t *b){return (int16_t)((uint16_t(b[0])<<8)|b[1]);}
// -1 = bus error; 0 = no new sample; 1 = fresh sample
int getSample(){uint8_t status=0,b[14];if(!rd(0x3A,&status,1))return -1;if(!(status&1))return 0;
  if(!rd(0x3B,b,sizeof(b)))return -1;
  for(int j=0;j<3;j++){sample.a[j]=be16(b+2*j)/8192.f;sample.g[j]=be16(b+8+2*j)/65.5f;}sample.temp=be16(b+6)/340.f+36.53f;return 1;
}
float relativeAngle(float absolute){return wrap(absolute-zeroAngle);}
#include "FlightLog.h"
void resetControl(){
  portENTER_CRITICAL(&dataMux);mailbox=DriveInput{};portEXIT_CRITICAL(&dataMux);
  drive=drive27::Controller{};request=DriveInput{};virtualSteps=0;driveFresh=false;driveAge=0;
  satF=satA=false;targetHz=0;
  integral=velCmd=pTerm=iTerm=dTerm=accCmd=rateLP1=pLP1=pLP2=cmdFeedback=0;
}
void halt(Mode next,const char *s){inhibit();flight.finish(next,s);resetControl();mode=next;++revision;msg(s);}
uint32_t webAge();
void fault(const char *s){
  if(mode==FAULT)return; // keep the first cause, not subsequent symptoms
  snprintf(lastFault,sizeof(lastFault),"%s",s);
  snprintf(faultFrom,sizeof(faultFrom),"%s",modeName(mode));faultAt=millis();++faultCount;faultSampleAge=lastSample?uint32_t(micros()-lastSample)/1000:0;faultWebAge=webAge();
  faultAngle=relativeAngle(angle);faultRate=rate;faultDt=dtMs;faultF=velCmd;
  halt(FAULT,s);
}
uint32_t webAge(){portENTER_CRITICAL(&dataMux);uint32_t t=lastWeb;portEXIT_CRITICAL(&dataMux);return millis()-t;}
const char *armBlock(){
  if(mode!=READY)return "Önce READY durumuna geçin.";
  if(!timerOK||leaseFailed())return "Darbe zamanlayıcısı hazır değil.";
  if(!imuOK||!filterOK||imuPaused||!lastSample||uint32_t(micros()-lastSample)>=IMU_PAUSE_US)return "Taze IMU verisi bekleniyor.";
  if(!calOK)return "Kalibrasyon gerekli.";
  if(!isfinite(angle)||!isfinite(rate)||!isfinite(norm))return "Geçersiz IMU verisi.";
  if(!isDry(selected)&&!verified)return "Motor ve IMU yönlerini doğrulayın.";
  if(protectedMotion(selected) && fabsf(cfg.ref)>1)return "Denge ince ayar sınırı ±1°.";
  if(protectedMotion(selected)&&(fabsf(relativeAngle(angle))>1 || fabsf(wrap(relativeAngle(angle)-cfg.ref))>1))return "Başlangıç açısı 1° üzerinde.";
  if(webAge()>WEB_TIMEOUT_MS)return "Panel bağlantısı kesik.";
  return nullptr;
}
void publish(){Telemetry t;
  t.epoch=driveEpoch;t.quietSeconds=drive.quietSeconds;
  t.driveSeq=request.n;t.driveAge=driveAge;t.driveFresh=driveFresh;
  t.driveRequest=driveFresh?request.v:0;t.turnRequest=driveFresh?request.w:0;
  t.driveRef=drive.ref;t.turnHz=drive.yaw;t.pathError=drive.error;t.driveBlocked=drive.blocked;
  t.cmdL=isDrive(selected)?drive.left:velCmd;t.cmdR=isDrive(selected)?drive.right:velCmd;
  t.profile=selected;t.satF=satF;t.satA=satA;t.target=targetHz;
  t.revision=revision;
  t.traceId=flight.id;t.traceN=flight.total;t.traceCap=flight.capacity;
  t.travel=travel;t.filteredRate=selected==BENCH?rate:rateLP1;
  t.seq=sequenceNumber;
  t.cfg=cfg;
  t.mode=mode;
  t.imu=imuOK;
  t.cal=calOK;
  t.verified=verified;
  t.accUsed=accUsed;
  t.timerOK=timerOK;
  t.zeroAngle=zeroAngle;
  t.rawAngle=angle;
  t.angle=relativeAngle(angle);
  t.accAngle=relativeAngle(accAngle);
  t.rate=rate;
  t.norm=norm;
  t.dtMs=dtMs;
  t.hz=imuOK&&lastSample?hz:0;
  t.p=pTerm;
  t.i=iTerm;
  t.d=dTerm;
  t.accel=accCmd;
  t.vel=velCmd;
  t.feedback=cmdFeedback;
  t.s=sample;
  memcpy(t.bias,bias,sizeof(bias));
  t.ms=millis();
  t.errors=errors;
  t.missed=missed;
  t.ints=intCount;
  t.calN=calN;
  readPulses(t.l,t.r,t.cl,t.cr);
  if(cfg.invL){t.l=-t.l;
  t.cl=-t.cl;}if(cfg.invR){t.r=-t.r;
  t.cr=-t.cr;}snprintf(t.msg,sizeof(t.msg),"%s",message);
  const char *block=armBlock();
  snprintf(t.armReason,sizeof(t.armReason),"%s",block?block:"HAZIR - baslatilabilir");
  snprintf(t.lastArm,sizeof(t.lastArm),"%s",lastArm);
  snprintf(t.lastFault,sizeof(t.lastFault),"%s",lastFault);
  t.balanceCycles=balanceCycles;
  t.armAck=armAck;
  t.dry=isDry(selected);
  t.imuPaused=imuPaused;
  t.imuRecoveries=imuRecoveries;
  t.shortRecoveries=shortRecoveries;
  t.imuPauseCount=imuPauseCount;
  t.maxGapUs=maxGapUs;
  t.imuGrace=imuGrace;
  t.busCode=lastBusCode;
  t.busReg=lastBusReg;
  t.faultCount=faultCount;
  t.faultAt=faultAt;
  t.sampleAge=lastSample?uint32_t(micros()-lastSample)/1000:0;
  t.heartbeatAge=webAge();
  t.faultSampleAge=faultSampleAge;
  t.faultWebAge=faultWebAge;
  snprintf(t.faultFrom,sizeof(t.faultFrom),"%s",faultFrom);
  t.peakF=peakF;
  t.faultAngle=faultAngle;
  t.faultRate=faultRate;
  t.faultDt=faultDt;
  t.faultF=faultF;
  portENTER_CRITICAL(&dataMux);
  snap=t;
  portEXIT_CRITICAL(&dataMux);}
void setLogical(float l,float r){if(isDry(selected))return;int li=lroundf(bound(l,-cfg.maxF,cfg.maxF)),ri=lroundf(bound(r,-cfg.maxF,cfg.maxF));sendPulses(cfg.invL?-li:li,cfg.invR?-ri:ri);}
bool isMoving(){return mode==BALANCE_ACTIVE||mode==MOTOR_TEST;}
void resetCalWindow(){calN=0;calSin=calCos=0;memset(sum,0,sizeof(sum));memset(sumSq,0,sizeof(sumSq));}
// Called only with a fresh sample; average the gravity angle circularly to handle +/-180 wrap.
void calibrationStep(){
  bool still=isfinite(accAngle)&&norm>.92f&&norm<1.08f;
  for(int j=0;j<3;j++)if(!isfinite(sample.g[j])||fabsf(sample.g[j])>8)still=false;
  if(!still){resetCalWindow();msg("Kalibrasyon: hareket var; sabit tutun, tekrar olculuyor.");return;}
  for(int j=0;j<3;j++){sum[j]+=sample.g[j];sumSq[j]+=sample.g[j]*sample.g[j];}
  float rad=accAngle/RAD_TO_DEG;calSin+=sinf(rad);calCos+=cosf(rad);++calN;
  if(calN<400)return;
  bool ok=true;float means[3];
  for(int j=0;j<3;j++){means[j]=sum[j]/calN;float var=fmaxf(0,sumSq[j]/calN-means[j]*means[j]);if(var>.49f)ok=false;}
  // Resultant length close to 1 indicates stable pitch; about 0.7 deg circular std max.
  float resultant=hypotf(calSin,calCos)/calN;
  if(!isfinite(resultant)||resultant<.999925f)ok=false;
  if(!ok){resetCalWindow();msg("Kalibrasyon: aci / gyro degisken; sabit tutun.");return;}
  memcpy(bias,means,sizeof(bias));zeroAngle=atan2f(calSin,calCos)*RAD_TO_DEG;cfg.ref=oldRef=driveTrim=0;
  angle=zeroAngle;rate=pitchGyro(sample.g)-pitchGyro(bias);filterOK=true;calOK=true;
  halt(READY,"Gyro bias ve mevcut denge acisi kaydedildi: 0 derece.");
}

// Called only by the control task. No HTML handling or flash operations here.
void handleCommand(const Cmd &c){
  if(c.action==NONE)return;
  if(c.revision!=revision){msg("Durum değişti. Komut iptal edildi.");return;}
  if(c.action==CLEAR){
    if(mode==FAULT){
      clearLease();
      halt(calOK?READY:IDLE,"Kilit kaldırıldı. Başlatma elle yapılır.");
    }
    return;
  }
  if(mode!=IDLE && mode!=READY){msg("Önce durdurun veya hata kilidini kaldırın.");return;}
  if(c.action==SELECT_PROFILE){
    if(c.profile!=BENCH && c.profile!=BALANCE && c.profile!=DIAGNOSTIC && !isDrive(c.profile))return;
    if(isDrive(selected)!=isDrive(c.profile)){
      // Never silently carry a bench trim, filter or enlarged cut into DRIVE.
      if(isDrive(c.profile)){
        oldRef=cfg.ref;oldTau=cfg.tau;oldCut=cfg.cut;
        cfg.ref=driveTrim;cfg.tau=1;cfg.cut=drive27::CUT_DEG;
      }else{
        driveTrim=cfg.ref;cfg.ref=oldRef;cfg.tau=oldTau;cfg.cut=oldCut;
      }
    }
    selected=c.profile;
    static_cast<Tune&>(cfg)=selected==BENCH?benchTune:isDrive(selected)?Tune{}:balanceTune;
    dryRun=isDry(selected);
    halt(mode,"Mod seçildi. Çıkışlar kapalı.");
    return;
  }
  if(c.action==GAINS || c.action==CONFIG){
    if(!validTune(c.cfg,selected==BENCH)){msg("Geçersiz kazanç veya sınır.");return;}
    if(c.action==CONFIG){
      bool axesChanged=cfg.f!=c.cfg.f||cfg.u!=c.cfg.u;
      if(axesChanged){calOK=false;filterOK=false;zeroAngle=0;}
      if(axesChanged||cfg.invL!=c.cfg.invL||cfg.invR!=c.cfg.invR)verified=false;
      cfg=c.cfg;
      if(axesChanged)cfg.ref=oldRef=driveTrim=0;
    }else static_cast<Tune&>(cfg)=c.cfg;
    if(!isDrive(selected))(selected==BENCH?benchTune:balanceTune)=cfg;
    halt(calOK?READY:IDLE,"Ayarlar RAM'de uygulandı. STEP kapalı.");
    return;
  }
  if(c.action==ARM){
    armAck=c.id;
    const char *why=armBlock();
    if(why){snprintf(lastArm,sizeof(lastArm),"RED: %.108s",why);msg(lastArm);return;}
    resetControl();
    dryRun=isDry(selected);
    if(dryRun)inhibit();
    else if(!enablePulses()){fault("STEP izni kapalı.");return;}
    int left,right;readPulses(left,right,startLeft,startRight);travel=0;
    balanceCycles=0;peakF=0;mode=BALANCE_ACTIVE;flight.beginRun(armAck);++revision;
    snprintf(lastArm,sizeof(lastArm),"#%lu %s",(unsigned long)c.id,profileName(selected));
    msg(dryRun?"Tanılama etkin. STEP kapalı.":selected==BENCH?"Sehpa hız PID etkin.":"Destekli denge etkin.");
    return;
  }
  if(!imuOK||!filterOK||!timerOK||!lastSample||uint32_t(micros()-lastSample)>=IMU_PAUSE_US){msg("IMU verisi veya zamanlayıcı hazır değil.");return;}
  if(c.action==CAL){
    inhibit();calOK=false;verified=false;resetCalWindow();calStart=millis();
    mode=CALIBRATION;++revision;msg("Mekanik denge açısında sabit tutun. 400 örnek alınıyor.");return;
  }
  if(!calOK){msg("Önce kalibrasyon yapın.");return;}
  if(c.action==CONFIRM){verified=true;++revision;msg("Yönler operatör tarafından doğrulandı.");return;}
  if(c.action==TEST && selected==BENCH && webAge()<=WEB_TIMEOUT_MS){
    resetControl();dryRun=false;testMotor=c.motor;testSign=c.sign;testStart=millis();
    if(!enablePulses()){fault("STEP izni kapalı.");return;}
    mode=MOTOR_TEST;++revision;msg("700 ms yön testi. Tekerler havada olmalı.");
  }
}

// V1.6: angle error to Hz, then slew limit. No fall or distance cut in BENCH.
void benchStep(float dt){
  if(!isfinite(dt)||dt<=0||!isfinite(angle)||!isfinite(rate)){fault("Gecersiz kontrol verisi.");return;}
  dt=fminf(dt,.010f);
  float e=wrap(relativeAngle(angle)-cfg.ref);pTerm=cfg.kp*e;dTerm=cfg.kd*rate;
  float candidate=cfg.ki>0?bound(integral+e*dt,-.25f*cfg.maxF/cfg.ki,.25f*cfg.maxF/cfg.ki):0;
  float raw=pTerm+dTerm+cfg.ki*candidate;
  if(!((raw>cfg.maxF&&e>0)||(raw< -cfg.maxF&&e<0)))integral=candidate;
  // Clear I near neutral on bench so wheels do not continue due to residual I.
  if(fabsf(e)<.15f&&fabsf(rate)<1.f)integral=0;
  iTerm=cfg.ki*integral;
  satF=fabsf(pTerm+iTerm+dTerm)>cfg.maxF;
  cmdFeedback=0;targetHz=bound(pTerm+iTerm+dTerm,-cfg.maxF,cfg.maxF);
  if(fabsf(e)<.15f&&fabsf(rate)<1.f)targetHz=0;
  float delta=cfg.maxA*dt;
  satA=fabsf(targetHz-velCmd)>delta;
  const float previous=velCmd;
  velCmd=bound(velCmd+bound(targetHz-velCmd,-delta,delta),-cfg.maxF,cfg.maxF);
  accCmd=(velCmd-previous)/dt;
  ++balanceCycles;peakF=fmaxf(peakF,fabsf(velCmd));
  // Saturation and accumulated step count are not faults in a lifted-wheel bench test.
  if(mode==BALANCE_ACTIVE&&!dryRun)setLogical(velCmd,velCmd);
}
// Speed output PID. State and order match MATLAB/speed_pid22.m.
// P: Hz/degree, I contribution: Hz, D: Hz/(degree/s). No velocity feedback.
void balanceStep(float dt){
  if(!isfinite(dt)||dt<=0||!isfinite(angle)||!isfinite(rate)){fault("Geçersiz kontrol verisi.");return;}
  if(selected==BALANCE){
    int l,r;int64_t left,right;
    readPulses(l,r,left,right);
    const int dl=int(llabs(left-startLeft)), dr=int(llabs(right-startRight));
    travel=dl>dr?dl:dr;
    if(travel>=TRAVEL_STEPS){fault("Net STEP sınırı. Konumu ve desteği kontrol edin.");return;}
    if(fabsf(relativeAngle(angle))>=cfg.cut){fault("Düşme açısı sınırı. STEP kapalı.");return;}
  }
  dt=fminf(dt,.010f);
  const float e=wrap(relativeAngle(angle)-cfg.ref);
  // With filtering off, take the raw input exactly as benchStep does.
  if(cfg.dMs>0)rateLP1+=dt/(cfg.dMs*.001f+dt)*(rate-rateLP1);
  else rateLP1=rate;
  if(cfg.pMs>0){
    const float a=dt/(cfg.pMs*.001f+dt);
    pLP1+=a*(e-pLP1); pLP2+=a*(pLP1-pLP2);
  }else pLP1=pLP2=e;
  pTerm=cfg.kp*pLP2; dTerm=cfg.kd*rateLP1;
  const float pd=pTerm+dTerm, delta=cfg.maxA*dt;
  const float cap=fminf(cfg.iCap,.25f*cfg.maxF);
  const bool neutral=fabsf(e)<.15f && fabsf(rateLP1)<1.f;
  // Do not discard small trim on a gyro-only fluctuation. The 40 Hz
  // guard is just above the 38.03 Hz peak of the early 576 panel samples.
  const bool reverse=fabsf(pd)>=50.f && pd*integral<0 &&
                     (e*integral<0 || fabsf(integral)>=40.f);
  if(reverse)flight.pendingI|=8;
  if(reverse || neutral || cfg.ki==0 || cap==0)integral=0;
  if(!neutral && cfg.ki>0 && cap>0){
    const float trial=bound(integral+cfg.ki*e*dt,-cap,cap);
    const float raw=pTerm+trial+dTerm;
    const float requested=bound(raw,-cfg.maxF,cfg.maxF);
    const float changeI=trial-integral;
    // Allow unwinding even when tracking a rate-limited target.
    const bool blocked=(raw-requested)*changeI>0 ||
        (fabsf(requested-velCmd)>delta && (requested-velCmd)*changeI>0) ||
        (fabsf(pd)>=50.f && pd*changeI<0);
    if(!blocked || fabsf(trial)<fabsf(integral))integral=trial;
    else flight.pendingI|=16;
  }
  iTerm=integral;
  const float demand=pTerm+iTerm+dTerm;
  satF=fabsf(demand)>cfg.maxF;
  targetHz=neutral?0:bound(demand,-cfg.maxF,cfg.maxF);
  const float change=targetHz-velCmd,prev=velCmd;
  satA=fabsf(change)>delta;
  velCmd=bound(prev+bound(change,-delta,delta),-cfg.maxF,cfg.maxF);
  accCmd=(velCmd-prev)/dt;
  ++balanceCycles;peakF=fmaxf(peakF,fabsf(velCmd));
  if(mode==BALANCE_ACTIVE&&!dryRun)setLogical(velCmd,velCmd);
}
// DRIVE uses actual logical STEP edge counts. The dry twin integrates the
// previous commanded Hz and never modifies a pulse timer or its counters.
void driveStep(float dt){
  if(!isfinite(dt)||dt<=0||!isfinite(angle)||!isfinite(rate)){
    fault("Geçersiz sürüş verisi.");return;
  }
  const float tilt=relativeAngle(angle);
  if(fabsf(tilt)>=cfg.cut){fault("Düşme açısı sınırı. STEP kapalı.");return;}
  float center;
  if(dryRun){
    virtualSteps+=.5f*(roundf(drive.left)+roundf(drive.right))*dt;center=virtualSteps;
  }else{
    int l,r;int64_t left,right;readPulses(l,r,left,right);
    center=.5f*((cfg.invL?-1:1)*(left-startLeft)+(cfg.invR?-1:1)*(right-startRight));
  }
  portENTER_CRITICAL(&dataMux);request=mailbox;portEXIT_CRITICAL(&dataMux);
  driveAge=request.n?uint32_t(millis()-request.at):0;
  driveFresh=request.n && request.run==armAck && request.rev==revision &&
             driveAge<DRIVE_TTL && webAge()<=WEB_TIMEOUT_MS;
  const bool wasBlocked=drive.blocked;
  const bool ok=drive.step(wrap(tilt-cfg.ref),rate,dt,center,
                           driveFresh?request.v:0,driveFresh?request.w:0);
  travel=int(fabsf(drive.error));
  if(!ok){fault("Sürüş yolu takip sınırı. STEP kapalı.");return;}
  if(drive.blocked || !driveFresh){
    // A held packet must not reappear after a disturbance or timestamp wrap.
    portENTER_CRITICAL(&dataMux);
    if(drive.blocked&&!wasBlocked)++driveEpoch;
    if(drive.blocked||mailbox.n==request.n)mailbox.v=mailbox.w=0;
    portEXIT_CRITICAL(&dataMux);
    driveFresh=false;
  }
  pTerm=drive.p;dTerm=drive.d;iTerm=0;rateLP1=drive.rate;
  cmdFeedback=drive.v+drive.x;
  satF=drive.satF;satA=drive.satA;accCmd=drive.accel;
  targetHz=velCmd=drive.f;
  ++balanceCycles;peakF=fmaxf(peakF,fmaxf(fabsf(drive.left),fabsf(drive.right)));
  if(mode==BALANCE_ACTIVE&&!dryRun)setLogical(drive.left,drive.right);
}
// Transient transaction failures are not a disconnected sensor. For a brief gap,
// leave the last bounded STEP target and ramp state unchanged; do not calculate
// PID from stale data or renew the pulse lease with stale nonzero targets.
// At 25 ms since the last valid sample, zero STEP. At 100 ms, latch FAULT.
bool checkSampleHealth(int fresh,uint32_t now){
  if(!imuOK)return false;
  if(fresh<0)++errors;
  if(fresh==0)++missed; // no-new-data polling is normally expected
  if(!lastSample && fresh<0){imuOK=false;filterOK=false;imuGrace=false;return false;}
  uint32_t age=lastSample?uint32_t(now-lastSample):0;
  if(lastSample&&age>maxGapUs)maxGapUs=age;
  if(lastSample&&age>=IMU_TIMEOUT_US){
    bool active=isMoving()||mode==CALIBRATION||stoppedForGap;
    stoppedForGap=false;
    imuOK=false;calOK=false;verified=false;filterOK=false;imuPaused=false;imuGrace=false;
    if(active){char why[100];snprintf(why,sizeof(why),"IMU veri kaybi %lu ms; son I2C reg=0x%02X kod=%d",(unsigned long)(age/1000),lastBusReg,lastBusCode);fault(why);}
    else if(mode!=FAULT)halt(IDLE,"IMU veri kaybi; yeniden baglanti deneniyor.");
    return false;
  }
  // The old simulated 30 ms gap lost phase margin on automatic re-acceleration.
  // A stale physical command is stopped even when Wire returns a late valid frame.
  if(lastSample && age>=IMU_PAUSE_US && !imuPaused){
    imuPaused=true;imuGrace=false;++imuPauseCount;
    if(mode==CALIBRATION)resetCalWindow();
    if(isMoving()){
      stoppedForGap=true;
      halt(READY,"IMU arası ≥25 ms. STEP durdu. Tekrar başlatma elle.");
    }
  }
  if(fresh!=1){
    if(fresh<0&&!imuPaused)imuGrace=true;
    return false;
  }
  if(imuPaused){
    imuPaused=false;imuGrace=false;++imuRecoveries;
    if(stoppedForGap && mode!=FAULT)msg("IMU geri geldi. STEP kapalı. Tekrar başlatma elle.");
    stoppedForGap=false;
  }else if(imuGrace){imuGrace=false;++shortRecoveries;}
  return true;
}
// Reused verbatim by the offline CSV replay. Only fresh samples enter here.
void filterSample(float dt){
  norm=sqrtf(sample.a[0]*sample.a[0]+sample.a[1]*sample.a[1]+sample.a[2]*sample.a[2]);
  accAngle=atan2f(-axis(sample.a,cfg.f),axis(sample.a,cfg.u))*RAD_TO_DEG;
  float corrected[3];for(int j=0;j<3;j++)corrected[j]=sample.g[j]-bias[j];rate=pitchGyro(corrected);
  accUsed=norm>.85f&&norm<1.15f;
  if(!filterOK||dt>.05f){angle=accAngle;filterOK=true;}
  else {
    const float pred=wrap(angle+rate*dt);
    const float delta=bound(wrap(accAngle-pred),-INNOVATION_DEG,INNOVATION_DEG);
    angle=wrap(pred+(accUsed?dt/(cfg.tau+dt)*delta:0));
  }
  if(mode==CALIBRATION)calibrationStep();
}
void monitorControl(){
    if(leaseFailed()&&mode!=FAULT)fault("Kontrol görevi gecikti. STEP kilitlendi.");
    if(isMoving()&&selected!=DRIVE&&webAge()>WEB_TIMEOUT_MS)fault("Panel haberleşmesi 3 s kesildi.");
}
void controlTask(void *){
  TickType_t wake=xTaskGetTickCount();const TickType_t period=pdMS_TO_TICKS(2)>0?pdMS_TO_TICKS(2):1; // poll faster than 5 ms sensor cadence
  bool wireOK=Wire.begin(SDA_PIN,SCL_PIN,100000);Wire.setTimeOut(5);
  if(wireOK){imuOK=initImu();} lastInit=millis();wake=xTaskGetTickCount();
  if(!timerOK)fault("Donanim timer kurulamadi.");
  for(;;){
    bool stopped=consumeStop();if(stopped){portENTER_CRITICAL(&dataMux);queued.action=NONE;portEXIT_CRITICAL(&dataMux);if(mode!=FAULT)halt(calOK?READY:IDLE,"Operator durdurdu.");}
    monitorControl();
    if(mode==CALIBRATION&&millis()-calStart>12000){calOK=false;fault("Kalibrasyon zaman asimi.");}
    if(!imuOK&&!isMoving()&&millis()-lastInit>1000){lastInit=millis();if(!wireOK){wireOK=Wire.begin(SDA_PIN,SCL_PIN,100000);Wire.setTimeOut(5);}if(wireOK)imuOK=initImu();filterOK=false;imuPaused=false;imuGrace=false;lastSample=0;wake=xTaskGetTickCount();}
    int fresh=imuOK?getSample():-1;uint32_t now=micros();
    if(checkSampleHealth(fresh,now)){
      ++sequenceNumber;
      float dt=lastSample?uint32_t(now-lastSample)*1e-6f:.005f;lastSample=now;dtMs=dt*1000;
      hz=1.f/(hz>0?.95f/hz+.05f*dt:fmaxf(dt,.001f));
      filterSample(dt);
      if(isMoving()&&(!isfinite(angle)||!isfinite(rate)||!isfinite(norm)))fault("Gecersiz IMU verisi.");
      if(mode==BALANCE_ACTIVE){
        if(selected==BENCH)benchStep(dt);
        else if(isDrive(selected))driveStep(dt);
        else balanceStep(dt);
        if(mode==BALANCE_ACTIVE)flight.record();
      }
      if(mode==MOTOR_TEST){uint32_t t=millis()-testStart;if(t>=700)halt(READY,"Motor testi bitti.");else{float f=testSign*fminf(fminf(120.f,cfg.maxF),.001f*fminf(600.f,cfg.maxA)*fminf(t,700-t));
        velCmd=targetHz=f;setLogical(testMotor==2?0:f,testMotor==1?0:f);}}
    }
    if(mode==MOTOR_TEST&&millis()-testStart>=700)halt(READY,"Motor testi bitti.");
    Cmd c;portENTER_CRITICAL(&dataMux);c=queued;queued.action=NONE;portEXIT_CRITICAL(&dataMux);handleCommand(c);
    if(stopped||c.action!=NONE||millis()-lastPublish>=40){lastPublish=millis();publish();}
    if(stopped||c.action!=NONE){portENTER_CRITICAL(&dataMux);commandBusy=false;portEXIT_CRITICAL(&dataMux);}
    // Skip overdue periods instead of busy catch-up.
    if(xTaskGetTickCount()-wake>=period)wake=xTaskGetTickCount();
    vTaskDelayUntil(&wake,period);
  }
}

// Web API. Only control task owns config/mode; web sends mailbox commands.
Telemetry getSnap(){portENTER_CRITICAL(&dataMux);Telemetry t=snap;portEXIT_CRITICAL(&dataMux);return t;}
void jsonReply(int status,const char *body){server.sendHeader("Cache-Control","no-store");server.send(status,"application/json; charset=utf-8",body);}
bool authorized(){if(server.header("X-Robot-Control")!="1"){jsonReply(403,"{\"error\":\"Control header required\"}");return false;}return true;}
void beat(){portENTER_CRITICAL(&dataMux);lastWeb=millis();portEXIT_CRITICAL(&dataMux);}
void queueCmd(const Cmd &c){bool ok;portENTER_CRITICAL(&dataMux);ok=!commandBusy;if(ok){queued=c;commandBusy=true;}portEXIT_CRITICAL(&dataMux);if(ok){char b[80];snprintf(b,sizeof(b),"{\"queued\":true,\"id\":%lu}",(unsigned long)c.id);jsonReply(202,b);}else jsonReply(409,"{\"error\":\"Komut kuyrugu dolu\"}");}
bool numberArg(const char *key,float &out,float lo,float hi){if(!server.hasArg(key))return false;String a=server.arg(key);if(!a.length()||a.length()>24)return false;char *end=nullptr;float v=strtof(a.c_str(),&end);if(end==a.c_str()||*end||!isfinite(v)||v<lo||v>hi)return false;out=v;return true;}
bool intArg(const char *key,int &out,int lo,int hi){float v;if(!numberArg(key,v,lo,hi)||v!=truncf(v))return false;out=(int)v;return true;}

// Only the HTTP task uses this buffer. Never emit partial JSON or nan/inf.
struct StatusJson {
  char data[12288];
  size_t used=0;
  bool ok=true;
  void append(const char *fmt,...){
    if(!ok)return;
    va_list args;va_start(args,fmt);
    int n=vsnprintf(data+used,sizeof(data)-used,fmt,args);va_end(args);
    if(n<0||size_t(n)>=sizeof(data)-used){ok=false;return;}
    used+=size_t(n);
  }
  void num(const char *name,double value){
    if(isfinite(value))append(",\"%s\":%.10g",name,value);
    else append(",\"%s\":null",name);
  }
  void str(const char *name,const char *s){
    append(",\"%s\":\"",name);
    for(;*s&&ok;++s){
      unsigned char c=*s;
      if(c=='"'||c=='\\')append("\\%c",c);
      else if(c<32)append("\\u%04x",unsigned(c));
      else append("%c",c);
    }
    append("\"");
  }
};
StatusJson j;
void apiPing(){jsonReply(200,"{\"ok\":true,\"version\":\"2.7\"}");}
void apiStatus(){
  // Browser sends header only after decoding recent status successfully.
  if(server.header("X-Robot-Control")=="1")beat();
  const Telemetry t=getSnap();
  j.used=0;j.ok=true;
  j.append("{\"version\":\"2.7\",\"physicalValidated\":false");
  j.str("state",modeName(t.mode));j.str("profile",profileName(t.profile));
  j.str("msg",t.msg);j.str("armReason",t.armReason);j.str("lastArm",t.lastArm);
  j.str("lastFault",t.lastFault);j.str("faultFrom",t.faultFrom);
  const bool movingProfile=isDrive(t.profile);
  j.num("iCap",movingProfile?0:t.profile==BENCH?t.cfg.maxF*.25f:t.cfg.iCap);
  j.num("iAssist",t.cfg.iAssist); j.num("pMs",t.cfg.pMs); j.num("dMs",movingProfile?drive27::nominal.dMs:t.cfg.dMs);
  j.num("filteredRate",t.filteredRate); j.num("travel",t.travel); j.num("travelLimit",isDrive(t.profile)?drive27::ERROR_LIMIT:TRAVEL_STEPS);
  j.num("priorityRate",drive27::PRIORITY_RATE);j.num("priorityDeg",drive27::PRIORITY_DEG);j.num("holdDeg",drive27::HOLD_DEG);
  j.num("holdSteps",drive27::HOLD_STEPS);j.num("prioritySteps",drive27::PRIORITY_STEPS);
  j.num("driveEpoch",t.epoch);j.num("quietSeconds",t.quietSeconds);
  j.num("driveSeq",t.driveSeq);j.num("driveAge",t.driveAge);j.num("driveFresh",t.driveFresh);
  j.num("driveRequest",t.driveRequest);j.num("turnRequest",t.turnRequest);
  j.num("driveRef",t.driveRef);j.num("turnHz",t.turnHz);j.num("cmdL",t.cmdL);j.num("cmdR",t.cmdR);
  j.num("pathError",t.pathError);j.num("driveBlocked",t.driveBlocked);
  j.num("driveLimit",drive27::MAX_V);j.num("turnLimit",drive27::MAX_W);
  const auto &g=drive27::nominal;
  j.num("driveKp",g.kp);j.num("driveKd",g.kd);j.num("driveKv",g.kv);
  j.num("driveKx",g.kx);j.num("driveDms",g.dMs);
  j.num("traceId",t.traceId);j.num("traceN",t.traceN);j.num("traceCap",t.traceCap);
  j.num("ms",t.ms); j.num("seq",t.seq); j.num("revision",t.revision);
  j.num("imu",t.imu); j.num("cal",t.cal); j.num("verified",t.verified);
  j.num("timer",t.timerOK); j.num("accUsed",t.accUsed); j.num("zeroAngle",t.zeroAngle);
  j.num("rawAngle",t.rawAngle); j.num("angle",t.angle); j.num("accAngle",t.accAngle);
  j.num("rate",t.rate); j.num("norm",t.norm); j.num("dt",t.dtMs);
  j.num("hz",t.hz); j.num("ax",t.s.a[0]); j.num("ay",t.s.a[1]);
  j.num("az",t.s.a[2]); j.num("gx",t.s.g[0]); j.num("gy",t.s.g[1]);
  j.num("gz",t.s.g[2]); j.num("temp",t.s.temp); j.num("bx",t.bias[0]);
  j.num("by",t.bias[1]); j.num("bz",t.bias[2]); j.num("p",t.p);
  j.num("i",t.i); j.num("d",t.d); j.num("feedback",t.feedback);
  j.num("accel",t.accel); j.num("vel",t.vel); j.num("targetHz",t.target);
  j.num("satF",t.satF); j.num("satA",t.satA); j.num("left",t.l);
  j.num("right",t.r); j.num("cl",t.cl); j.num("cr",t.cr);
  j.num("errors",t.errors); j.num("missed",t.missed); j.num("ints",t.ints);
  j.num("calN",t.calN); j.num("kp",movingProfile?g.kp:t.cfg.kp); j.num("ki",movingProfile?0:t.cfg.ki);
  j.num("kd",movingProfile?g.kd:t.cfg.kd); j.num("kv",movingProfile?g.kv:t.cfg.kv); j.num("ref",t.cfg.ref);
  j.num("tau",t.cfg.tau); j.num("maxF",t.cfg.maxF); j.num("maxA",t.cfg.maxA);
  j.num("cut",t.cfg.cut); j.num("f",t.cfg.f); j.num("u",t.cfg.u);
  j.num("invL",t.cfg.invL); j.num("invR",t.cfg.invR); j.num("balanceCycles",t.balanceCycles);
  j.num("peakF",t.peakF); j.num("faultAngle",t.faultAngle); j.num("faultRate",t.faultRate);
  j.num("faultDt",t.faultDt); j.num("faultF",t.faultF); j.num("armAck",t.armAck);
  j.num("dry",t.dry); j.num("faultCount",t.faultCount); j.num("faultAt",t.faultAt);
  j.num("sampleAge",t.sampleAge); j.num("heartbeatAge",t.heartbeatAge); j.num("faultSampleAge",t.faultSampleAge);
  j.num("faultWebAge",t.faultWebAge); j.num("imuPaused",t.imuPaused); j.num("imuRecoveries",t.imuRecoveries);
  j.num("shortRecoveries",t.shortRecoveries); j.num("imuPauseCount",t.imuPauseCount); j.num("maxGapUs",t.maxGapUs);
  j.num("imuGrace",t.imuGrace); j.num("busCode",t.busCode); j.num("busReg",t.busReg);
  
  j.append("}");
  if(!j.ok){jsonReply(500,"{\"error\":\"Telemetri boyut siniri\"}");return;}
  jsonReply(200,j.data);
}

void bad(){jsonReply(400,"{\"error\":\"Parametre veya mod geçersiz\"}");}
void locked(){jsonReply(409,"{\"error\":\"Önce durdurun ve güncel durumu bekleyin\"}");}
bool requestSnapshot(Cmd& c,Telemetry& t,bool clear=false){
  portENTER_CRITICAL(&dataMux);
  bool busy=commandBusy;
  t=snap;
  portEXIT_CRITICAL(&dataMux);
  int rev;
  if(busy || (!clear && t.mode!=IDLE && t.mode!=READY) ||
      !intArg("rev",rev,1,16777215) || uint32_t(rev)!=t.revision ||
      !(server.arg("profile")==profileName(t.profile))){
    locked();return false;
  }
  c.cfg=t.cfg;c.profile=t.profile;c.revision=t.revision;
  return true;
}
// Read the 32-bit status clock exactly. float conversion loses ms after 4.66 h.
bool clockArg(uint32_t &out){
  String s=server.arg("ms");
  if(!s.length()||s.length()>10)return false;
  uint64_t v=0;
  for(const char* p=s.c_str();*p;p++){
    if(*p<'0'||*p>'9')return false;
    v=v*10+(*p-'0');
  }
  if(v>UINT32_MAX)return false;
  out=uint32_t(v);return true;
}
void apiDrive(){
  if(!authorized())return;
  int rev,run,n,v,w,epoch=0;uint32_t stamp;
  if(!intArg("rev",rev,1,16777215)||!intArg("run",run,1,16777215)||
     !intArg("n",n,1,16777215)||!clockArg(stamp)||
     !intArg("v",v,-drive27::MAX_V,drive27::MAX_V)||
     !intArg("w",w,-drive27::MAX_W,drive27::MAX_W))return bad();
  if((v||w)&&!intArg("epoch",epoch,0,16777215))return bad();
  const Telemetry t=getSnap();
  const uint32_t now=millis();
  if(!isDrive(t.profile)||t.mode!=BALANCE_ACTIVE||t.armAck!=uint32_t(run)||
     t.revision!=uint32_t(rev)||server.arg("profile")!=profileName(t.profile)||
     ((v||w)&&(now-stamp>=DRIVE_TTL||t.driveBlocked||t.imuPaused||t.imuGrace||!t.imu||
             !t.timerOK||!t.cal||webAge()>WEB_TIMEOUT_MS)))return locked();
  // A late packet cannot replace a release or carry across a stop / re-arm.
  portENTER_CRITICAL(&dataMux);
  bool ok=!commandBusy && snap.mode==BALANCE_ACTIVE && snap.revision==t.revision &&
          snap.armAck==t.armAck && uint32_t(n)>mailbox.n &&
          ((!v&&!w)||uint32_t(epoch)==driveEpoch);
  if(ok)mailbox={t.armAck,t.revision,uint32_t(n),(v||w)?stamp:now,v,w};
  portEXIT_CRITICAL(&dataMux);
  if(ok)jsonReply(200,"{\"accepted\":true}");
  else locked();
}
void apiAction(){
  if(!authorized())return;
  String a=server.arg("action");
  if(a=="stop"){
    portENTER_CRITICAL(&dataMux);queued.action=NONE;commandBusy=true;portEXIT_CRITICAL(&dataMux);
    inhibit(true);
    jsonReply(200,"{\"stopped\":true}");return;
  }
  Cmd c;Telemetry t;
  if(!requestSnapshot(c,t,a=="clear"))return;
  if(a=="cal")c.action=CAL;
  else if(a=="confirm")c.action=CONFIRM;
  else if(a=="clear" && t.mode==FAULT)c.action=CLEAR;
  else if(a=="mode"){
    c.action=SELECT_PROFILE;String s=server.arg("next");
    if(s=="BENCH")c.profile=BENCH;
    else if(s=="BALANCE")c.profile=BALANCE;
    else if(s=="DRIVE")c.profile=DRIVE;
    else if(s=="DRIVE_DIAG")c.profile=DRIVE_DIAG;
    else if(s=="DIAGNOSTIC")c.profile=DIAGNOSTIC;
    else return bad();
  }else if(a=="arm" && t.mode==READY){
    if(!isDry(t.profile) && !(server.arg("support")=="1"))return bad();
    if(protectedMotion(t.profile) && !(server.arg("limits")=="1"))return bad();
    if(t.profile==BENCH && !(server.arg("lifted")=="1"))return bad();
    c.action=ARM;c.id=++nextArmId;
  }else if(a=="test" && t.profile==BENCH && t.mode==READY){
    if(!(server.arg("lifted")=="1") || !intArg("motor",c.motor,0,2) ||
       !intArg("sign",c.sign,-1,1) || !c.sign)return bad();
    c.action=TEST;
  }else return bad();
  queueCmd(c);
}
void apiConfig(){
  if(!authorized())return;
  Cmd c;Telemetry t;if(!requestSnapshot(c,t))return;
  c.action=CONFIG;
  int il,ir;
  if(isDrive(t.profile)){
    if(!numberArg("ref",c.cfg.ref,-1,1)||!intArg("f",c.cfg.f,-3,3)||!intArg("u",c.cfg.u,-3,3)||
       !c.cfg.f||!c.cfg.u||abs(c.cfg.f)==abs(c.cfg.u)||
       !intArg("invL",il,0,1)||!intArg("invR",ir,0,1))return bad();
    c.cfg.invL=il;c.cfg.invR=ir;queueCmd(c);return;
  }
  if(!numberArg("kp",c.cfg.kp,0,2000)||!numberArg("ki",c.cfg.ki,0,1000)||
     !numberArg("iCap",c.cfg.iCap,0,t.profile==BENCH?2000:300)||
     !numberArg("iAssist",c.cfg.iAssist,0,0)||!numberArg("dMs",c.cfg.dMs,0,100)||!numberArg("pMs",c.cfg.pMs,0,50)||
     !numberArg("kd",c.cfg.kd,0,500)||!numberArg("kv",c.cfg.kv,0,5)||
     !numberArg("maxF",c.cfg.maxF,100,MAX_HZ)||!numberArg("maxA",c.cfg.maxA,100,20000)||
     
     !numberArg("ref",c.cfg.ref,-5,5)||!numberArg("tau",c.cfg.tau,.05f,2)||
     !numberArg("cut",c.cfg.cut,3,15)||!intArg("f",c.cfg.f,-3,3)||!intArg("u",c.cfg.u,-3,3)||
     !c.cfg.f||!c.cfg.u||abs(c.cfg.f)==abs(c.cfg.u)||
     !intArg("invL",il,0,1)||!intArg("invR",ir,0,1))return bad();
  if(t.profile==BENCH){
    c.cfg.iCap=300;c.cfg.iAssist=0;c.cfg.dMs=c.cfg.pMs=0;
  }
  if(!validTune(c.cfg,t.profile==BENCH))return bad();
  c.cfg.invL=il;c.cfg.invR=ir;queueCmd(c);
}

// Three named slots per control law. No writes during setup, editing, load or run.
// Store gains and limits only. Calibration, operator permissions and DIR stay in RAM.
struct SavedTune {uint32_t schema=0x56323331;Tune tune;};
void apiProfile(){
  if(!authorized())return;
  Cmd c;Telemetry t;if(!requestSnapshot(c,t))return;
  if(isDrive(t.profile))return bad();
  String op=server.arg("op");
  bool bench=t.profile==BENCH;
  if(op=="legacy" && bench){
    c.action=GAINS;static_cast<Tune&>(c.cfg)=legacyBench();queueCmd(c);return;
  }
  if(op=="defaults"){
    c.action=GAINS;static_cast<Tune&>(c.cfg)=bench?benchDefaults():Tune{};
    queueCmd(c);return;
  }
  int slot;
  if(!intArg("slot",slot,1,3))return bad();
  char key[12];snprintf(key,sizeof(key),"%c%d",bench?'b':'a',slot);
  Preferences prefs;
  SavedTune record;
  if(op=="save"){
    record.tune=t.cfg;
    bool ok=prefs.begin("dengeV23",false) && prefs.putBytes(key,&record,sizeof(record))==sizeof(record);
    prefs.end();
    if(ok)jsonReply(200,"{\"saved\":true}");
    else jsonReply(500,"{\"error\":\"Profil yazılamadı\"}");
    return;
  }
  if(!(op=="load"))return bad();
  bool ok=prefs.begin("dengeV23",true) && prefs.getBytesLength(key)==sizeof(record) &&
          prefs.getBytes(key,&record,sizeof(record))==sizeof(record);
  prefs.end();
  if(!ok || record.schema!=0x56323331 || !validTune(record.tune,bench)){
    jsonReply(404,"{\"error\":\"Profil boş veya geçersiz\"}");return;
  }
  c.action=GAINS;static_cast<Tune&>(c.cfg)=record.tune;queueCmd(c);
}

// Only the web task can queue ARM. While serving a stopped-run page,
// no control task can start a new capture (pending commands are rejected).
void apiTrace(){
  if(!authorized())return;
  portENTER_CRITICAL(&dataMux);
  const bool lockedOut=commandBusy || snap.mode==BALANCE_ACTIVE || snap.mode==MOTOR_TEST;
  const uint32_t id=snap.traceId;
  portEXIT_CRITICAL(&dataMux);
  if(lockedOut || !id || flight.active || flight.id!=id)return locked();
  int run,offset;
  const uint32_t total=flight.total, n=total<flight.capacity?total:flight.capacity;
  if(!intArg("id",run,1,16777215)||uint32_t(run)!=id||
     !intArg("offset",offset,0,n)||uint32_t(offset)>=n)return bad();
  Config c=flight.tuning;
  if(isDrive(flight.profile)){
    const auto &g=drive27::nominal;
    c.kp=g.kp;c.kd=g.kd;c.kv=g.kv;c.dMs=g.dMs;c.ki=c.iCap=0;
  }
  j.used=0;j.ok=true;
  if(!offset)j.append("version,run,row,profile,state,ms,seq,angle,rate,filteredRate,p,i,d,targetHz,vel,accel,satF,satA,cl,cr,errors,kp,ki,kd,kv,maxF,maxA,ref,iCap,dMs,pMs,iAssist,cut,iReset,iBlocked,terminal,reason,driveSeq,driveAge,driveFresh,driveBlocked,driveRequest,turnRequest,driveRef,turnHz,cmdL,cmdR,pathError,feedback,dtMs,accAngle,norm,yawDps,accUsed,driveKp,driveKd,driveKv,driveKx,driveDms\n");
  for(uint32_t k=offset;k<n && k<uint32_t(offset)+16;k++){
    const auto &v=flight.rows[(total-n+k)%flight.capacity];
    const bool end=v.flags&4;
    j.append("2.7,%u,%u,%s,%s,%u,%u",unsigned(id),unsigned(total-n+k),profileName(flight.profile),
             end?modeName(flight.endMode):"RUNNING",unsigned(v.ms),unsigned(v.seq));
    for(float z:{v.angle,v.rate,v.filtered,v.p,v.i,v.d,v.target,v.vel,v.accel}){
      if(isfinite(z))j.append(",%.8g",z);else j.append(",");
    }
    j.append(",%d,%d,%d,%d,%u,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%.7g,%d,%d,%d,\"%s\"",
      int(v.flags&1),int((v.flags>>1)&1),int(v.cl),int(v.cr),unsigned(v.errors),
      c.kp,c.ki,c.kd,c.kv,c.maxF,c.maxA,c.ref,flight.profile==BENCH?.25f*c.maxF:c.iCap,
      c.dMs,c.pMs,c.iAssist,c.cut,int((v.flags>>3)&1),int((v.flags>>4)&1),int(end),end?flight.reason:"");
    j.append(",%u,%u,%d,%d",unsigned(v.n),unsigned(v.age),int(bool(v.flags&32)),int(bool(v.flags&64)));
    for(float z:{v.requestV,v.requestW,v.refHz,v.turnHz,v.left,v.right,v.pathError,v.feedback,
                 v.dtMs,v.accAngle,v.norm,v.yawDps}){
      if(isfinite(z))j.append(",%.8g",z);else j.append(",");
    }
    const auto &g=drive27::nominal;
    j.append(",%d,%.7g,%.7g,%.7g,%.7g,%.7g\n",int(bool(v.flags&128)),g.kp,g.kd,g.kv,g.kx,g.dMs);
  }
  if(!j.ok){jsonReply(500,"{\"error\":\"CSV page too large\"}");return;}
  server.sendHeader("Cache-Control","no-store");
  server.send(200,"text/csv; charset=utf-8",j.data);
}

// Pinned to core 0. The 200 Hz task on core 1 exchanges only a snapshot and one command.
void registerRoutes(){
  const char *headers[]={"X-Robot-Control"};server.collectHeaders(headers,1);
  server.on("/",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html; charset=utf-8",DASHBOARD);});
  server.on("/api/status",HTTP_GET,apiStatus);
  server.on("/api/ping",HTTP_GET,apiPing);
  server.on("/api/drive",HTTP_POST,apiDrive);
  server.on("/api/action",HTTP_POST,apiAction);
  server.on("/api/config",HTTP_POST,apiConfig);
  server.on("/api/profile",HTTP_POST,apiProfile);
  server.on("/api/trace",HTTP_POST,apiTrace);
}
void webTask(void *){
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  if(!WiFi.softAP(AP_NAME,AP_PASS,1,0,1)){
    Serial.println("AP failed; motion unavailable");
    for(;;)vTaskDelay(pdMS_TO_TICKS(1000));
  }
  registerRoutes();server.begin();
  Serial.println("DengeRobotu V2.7");Serial.println(WiFi.softAPIP());
  for(;;){server.handleClient();vTaskDelay(1);}
}
void robotSetup(){
  // Set safe outputs before Wi-Fi or I2C. External resistors / hardware inhibit still required on reset.
  pinMode(LP,OUTPUT);pinMode(RP,OUTPUT);digitalWrite(LP,STEP_IDLE);digitalWrite(RP,STEP_IDLE);pinMode(LD,OUTPUT);pinMode(RD,OUTPUT);digitalWrite(LD,LOW);digitalWrite(RD,LOW);
  pinMode(INT_PIN,INPUT);attachInterrupt(digitalPinToInterrupt(INT_PIN),onImuInt,RISING);
  flight.init();
  Serial.begin(115200);pulseTimer=timerBegin(1000000);if(pulseTimer){timerAttachInterrupt(pulseTimer,onPulse);timerAlarm(pulseTimer,50,true,0);timerOK=true;}
  if(xTaskCreatePinnedToCore(controlTask,"balance",8192,nullptr,4,nullptr,1)!=pdPASS){inhibit();Serial.println("Control task failed");return;}
  if(xTaskCreatePinnedToCore(webTask,"panel",12288,nullptr,1,nullptr,0)!=pdPASS){
    inhibit();Serial.println("HTTP task failed");
  }
}
void robotLoop(){delay(1000);}
