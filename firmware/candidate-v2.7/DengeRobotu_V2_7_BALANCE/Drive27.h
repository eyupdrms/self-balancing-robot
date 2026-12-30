#pragma once
#include <math.h>

// Degrees, seconds and logical STEP. Positive pitch forward, positive yaw left.
// Shared by the ESP32 control task and the nonlinear optimization harness.
namespace drive27 {
constexpr int MAX_V=150, MAX_W=80, ERROR_LIMIT=1300;
constexpr float MAX_F=1200.f, MAX_A=3000.f, REF_RATE=300.f, YAW_RATE=400.f;
struct Gains {
  float kp=980.f, kd=223.f, kv=6.08f, kx=2.67f, dMs=14.5f;
  float boost=2200.f, knee=550.f;
};
constexpr Gains nominal{};
constexpr float limitBase=2650.f;
constexpr float CUT_DEG=7.f, PRIORITY_RATE=14.f;
constexpr float PRIORITY_DEG=2.5f, HOLD_DEG=1.7f, HOLD_STEPS=520.f;
constexpr float PRIORITY_STEPS=720.f;
inline float clip(float x,float lim){return fminf(lim,fmaxf(-lim,x));}
struct Controller {
  float f=0, yaw=0, ref=0, goal=0, error=0, lp=0, rate=0;
  float p=0,d=0,v=0,x=0,accel=0,left=0,right=0;
  float quietSeconds=0;
  bool satA=false,satF=false,blocked=false;
  // center: emitted signed pulses since ARM, averaged after DIR inversion.
  // Invalid inputs, stale commands and absolute angle cut are handled by caller.
  bool step(float e,float gyro,float dt,float center,float forward,float turn,
            const Gains& g=nominal){
    error=center-goal;
    if(fabsf(error)>=ERROR_LIMIT)return false;
    dt=fminf(.010f,dt);
    const float beta=dt/(dt+.001f*g.dMs);
    lp+=beta*(gyro-lp);
    rate+=beta*(lp-rate);
    // Freeze changes to the requested path during large pitch excursions.
    if(fabsf(e)>PRIORITY_DEG || fabsf(rate)>PRIORITY_RATE || fabsf(error)>PRIORITY_STEPS)blocked=true;
    else if(fabsf(e)<.65f && fabsf(rate)<4.f && fabsf(error)<240.f)blocked=false;
    // At rest a persistent pitch offset can cancel the path term.
    // Qualify this equilibrium without changing the stored path or the PD loop.
    const float residual=e+g.kx*error/g.kp;
    const bool holding=blocked && ref==0 && yaw==0 && fabsf(e)<HOLD_DEG &&
        fabsf(rate)<5.5f && fabsf(error)<HOLD_STEPS && fabsf(f)<115.f && fabsf(residual)<.45f;
    quietSeconds=holding?quietSeconds+dt:0;
    if(quietSeconds>=1.f){blocked=false;quietSeconds=0;}
    if(blocked)forward=turn=0;
    ref+=clip(clip(forward,MAX_V)-ref,REF_RATE*dt);
    p=g.kp*e; d=g.kd*rate;
    // Bound the combined path correction so a large existing speed cannot
    // suppress pitch braking. v is the remainder after the position term.
    const float limit=limitBase+g.boost*clip(fmaxf(0.f,(fabsf(f)-g.knee)/200.f),1.f);
    x=g.kx*error; v=clip(g.kv*(f-ref)+x,limit)-x;
    const float raw=p+d+v+x, budget=MAX_A*dt;
    // Preserve common-mode balance first. Both wheels obey both bounds:
    // |f|+|yaw| <= MAX_F and |df|+|dyaw| <= MAX_A*dt.
    // Release existing yaw even under common-mode saturation. Only this
    // unwind may reserve slew (at most 400 Hz/s); new turns use spare slew.
    const float oldYaw=yaw;
    if(yaw*turn<=0.f)yaw+=clip(-yaw,YAW_RATE*dt);
    const float released=fabsf(yaw-oldYaw);
    const float maxA=released>0?(budget-released)/dt:MAX_A;
    const float prev=f, available=MAX_F-fabsf(yaw);
    satA=fabsf(raw)>maxA;
    const float proposed=f+clip(raw,maxA)*dt;
    satF=fabsf(proposed)>available;
    f=clip(proposed,available);
    const float df=f-prev;
    accel=df/dt;
    const float room=fmaxf(0.f,budget-fabsf(df)-released);
    const float goalW=clip(turn,fminf(MAX_W,MAX_F-fabsf(f)));
    yaw+=clip(goalW-yaw,fminf(fmaxf(0.f,YAW_RATE*dt-released),room));
    left=f-yaw; right=f+yaw;
    goal+=ref*dt;
    return true;
  }
};
} // namespace drive27



