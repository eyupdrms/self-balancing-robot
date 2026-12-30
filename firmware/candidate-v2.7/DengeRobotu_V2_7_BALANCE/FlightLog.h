#pragma once
// Single writer (control task). HTTP may only read a completed run.
// No formatting, allocation or flash operations during sampling.
struct FlightRow {
  uint32_t ms,seq,errors;
  float angle,rate,filtered,p,i,d,target,vel,accel;
  int32_t cl,cr;
  uint8_t flags;
  uint32_t n,age;
  float requestV,requestW,refHz,turnHz,left,right,pathError,feedback;
  float dtMs,accAngle,norm,yawDps;
};
struct FlightLog {
  FlightRow fallback[400];
  FlightRow *rows=fallback;
  uint32_t capacity=400, total=0, id=0;
  Config tuning;
  Profile profile=DIAGNOSTIC;
  Mode endMode=IDLE;
  char reason[100]="";
  uint8_t pendingI=0; // events since previous recorded sample
  bool active=false;
  void init(){
#ifdef ARDUINO_ARCH_ESP32
    if(psramFound()){
      auto p=static_cast<FlightRow*>(ps_calloc(12000,sizeof(FlightRow)));
      if(p){rows=p;capacity=12000;}
    }
#endif
  }
  void beginRun(uint32_t ack){
    pendingI=0;tuning=cfg;profile=selected;total=0;id=ack;active=true;reason[0]=0;
  }
  void record(bool terminal=false){
    if(!active || (!terminal && !(balanceCycles&1)))return;
    int l,r;int64_t cl,cr;
    readPulses(l,r,cl,cr);
    const uint8_t flags=pendingI|(satF?1:0)|(satA?2:0)|(terminal?4:0)|
                        (driveFresh?32:0)|(drive.blocked?64:0)|(accUsed?128:0);
    const bool activeDrive=isDrive(selected);
    rows[total%capacity]={millis(),sequenceNumber,errors,relativeAngle(angle),rate,
      selected==BENCH?rate:rateLP1,pTerm,iTerm,dTerm,targetHz,velCmd,accCmd,
      int32_t(cfg.invL?-cl:cl),int32_t(cfg.invR?-cr:cr),flags,request.n,driveAge,
      driveFresh?float(request.v):0.f,driveFresh?float(request.w):0.f,drive.ref,drive.yaw,
      activeDrive?drive.left:velCmd,activeDrive?drive.right:velCmd,drive.error,cmdFeedback,
      dtMs,relativeAngle(accAngle),norm,axis(sample.g,cfg.u)-axis(bias,cfg.u)};
    pendingI=0;++total;
  }
  void finish(Mode m,const char *why){
    if(!active)return;
    endMode=m;snprintf(reason,sizeof(reason),"%s",why);
    record(true);active=false;
  }
} flight;
