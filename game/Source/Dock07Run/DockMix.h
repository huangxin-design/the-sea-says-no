#pragma once
#include "DockSound.h"
#include <algorithm>
#include <cmath>

// Only the attack of a warning gets priority. A long motor or a PA tail must not mute the gun.
namespace DockMix
{
inline bool Priority(int Id)
{
    using namespace DockSFX;
    return Id==36 || (Id>=39 && Id<=42) || Id==46 || (Id>=CRT && Id<=Medic) ||
        Id==Pounce || Id==Countdown || Id==FireNear || Id==SawNear ||
        (Id>=Claws && Id<=Scuttle) || Id==DockSFX::Freeze || Id==DockSFX::Cast || Id==Bite || Id==Snap ||
        Id==ClipOut || Id==LeadOn || Id==LeadOff || Id==Iris || Id==Flaps || Id==Stake || Id==Guillotine ||
        Id==CryoVent || Id==PrimerTick;
}
inline bool FixedPitch(int Id)
{
    return (Id>=DockSFX::CycleA && Id<=DockSFX::LastCue) || Id==DockSFX::Flame ||
        Priority(Id) || Id==DockSFX::Fix || Id==DockSFX::Winch || Id==DockSFX::Rebound;
}
inline float Protect(int Id)
{
    using namespace DockSFX;
    if(!Priority(Id)) return 0;
    if(Id==40 || Id==Lock || Id==Countdown || Id==CryoVent || Id==PrimerTick || Id==Claws || Id==Sweep) return .38f;
    if(Id==39 || Id==42) return .11f;
    return .23f;
}
inline float Gap(int Id)
{
    using namespace DockSFX;
    if(Id>=DentA && Id<Lift) return .065f;
    if(Id>=Lift && Id<=LastCue) return Id==AshA || Id==AshB || Id==Etch?.24f:.115f;
    if(Id==Deny) return .23f;
    if(Id==Skitter || Id==BrassA || Id==BrassB || Id==Hull) return .075f;
    if(Id==8 || Id==9 || Id==27 || Id==31 || Id==Spill || (Id>=Glass && Id<=PodDrop) ||
       Id==Cinder || Id==CutPlate || Id==Collapse || Id==Die) return .048f;
    return 0;
}
inline float Gain(int Id,bool PA,float Focus)
{
    using namespace DockSFX;
    if(Priority(Id)) return Id>=39 && Id<=42?.84f:1.f;
    if(Id>=PackOpen && Id<=ThrowSwitch) return .91f;
    if(Id>=DentA && Id<=LastCue) return (PA?.79f:1.f)*(1-.47f*Focus);
    if(Id>=ReloadStart && Id<=SeatedP8) return (PA?.80f:1.f)*(1-.34f*Focus);
    if((Id>=K7 && Id<=RocketV) || (Id>=CycleA && Id<=LastP8)) return (PA?.81f:1.f)*(1-.23f*Focus);
    if(Id==Winch || Id==Rebound || Id==GuardLock || Id==Disarm || Id==Interrupt)
        return (PA?.92f:1.f)*(1-.11f*Focus);
    if((Id>=Gravel && Id<=Chains) || Id==Skitter || (Id>=BrassA && Id<=Hull) ||
       (Id>=Tarp && Id<=Land && Id!=Wash)) return (PA?.66f:1.f)*(1-.56f*Focus);
    const float Trim=Id>=43 && Id<=48?.78f:1.f;
    return Trim*(PA?.77f:1.f)*(1-.38f*Focus);
}
// The intake is audible from both banks and the two ends of the cut.
struct FWaterline { double X,Y; float Edge; };
inline FWaterline NearestWater(double X,double Y)
{
    const double Sea=X>=0?967.:X< -8250?1580.:X< -3920?2140.:1440.;
    const double CanalX=std::clamp(X,-7510.,-4700.);
    const double CanalY=std::clamp(Y,-753.,-51.);
    const double Distance=std::hypot(X-CanalX,Y-CanalY);
    const bool Canal=Distance<std::abs(Y-Sea);
    const double Gap=Canal?Distance:std::abs(Y-Sea);
    return {Canal?CanalX:X,Canal?CanalY:Sea,std::clamp(float((1517.-Gap)/1060.),0.f,1.f)};
}
inline bool Grating(double X,double Y){ return Y<-620 && X>600 && X<3700; }
inline float Voice(bool Muted,float Focus){ return Muted?.0001f:.79f*(1-.32f*Focus); }
inline float Envelope(float Hold){ return Hold<=0?0:Hold>=.22f?1.f:Hold/.22f; }
}
