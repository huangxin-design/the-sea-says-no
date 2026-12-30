#pragma once
#include "Handling.h"
#include <algorithm>
#include <cmath>

namespace DockHammer
{
// The sight moves once per discharge. The moving parts can reverse without
// sending the player's aim backwards. Times are seconds after ignition.
struct FTiming { float Peak,Hold,Drive; };
inline constexpr FTiming Time[]={
    {.026f,.044f,1.13f}, {.066f,.114f,1.18f}, {.022f,.075f,1.17f},
    {.035f,.052f,1.67f}, {.108f,.119f,2.04f}, {.041f,.063f,1.38f}, {.152f,.197f,1.14f}
};
inline float Travel(int Slot,float T)
{
    if(Slot==6) return .26f*DockEase(T,0,.037f)+.74f*DockEase(T,.042f,Time[Slot].Peak);
    return DockEase(T,0,Time[Slot].Peak);
}

struct FStroke { float Back=0, Lift=0, Roll=0, Action=0; };
struct FState
{
    float Up=0, Side=0, ReturnUp=0, ReturnSide=0;
    float Load=0, Twist=0, Pressure=0;
    void Strike(int Slot,int Shot,float Recoil,const FGunFeel& Feel,float Aim,bool Crouched,bool Driven,float Jitter)
    {
        const int N=Shot-1;
        float Gain=1, Lateral=0;
        switch(Slot)
        {
        case 0: // First three walk to the right, then sweep back across.
        {
            constexpr float Pattern[]={.29f,.60f,.79f,.38f,-.49f,-.84f,-.53f,.15f};
            Lateral=Pattern[N%8]; Gain=.73f+.105f*std::min(4,N); break;
        }
        case 1: Lateral=-.49f; Gain=1.04f; break;
        case 2: Lateral=.12f; Gain=.97f; break;
        case 3: Lateral=(N&1)?-1.56f:1.56f; Gain=.76f; break;
        case 4: Lateral=(N%6-2.5f)*.16f; Gain=.65f+.108f*std::min(5,N); break;
        case 5: Lateral=.52f; Gain=1.20f; break;
        case 6: Lateral=-.29f; break;
        }
        const float Power=Recoil*Feel.KickScale*(1-.38f*Aim)*(Crouched?.75f:1.f)*(Driven?Time[Slot].Drive:1.f);
        Up=Power*Gain;
        Side=Power*Feel.Side*(Lateral+.18f*Jitter);
        Load=Driven?1.14f:Slot==0?.82f+.06f*std::min(4,N):1.f;
        Twist=Lateral;
        Pressure=Slot==4 && N>0 && !Driven?.74f:0.f;
    }
    // Evaluate the exact part of the stroke crossed by this frame. At the
    // pitch limit, recover only the angle actually applied to the camera.
    struct FDelta { float Pitch,Yaw; };
    FDelta Advance(int Slot,float A,float B,float Pitch,const FGunFeel& Feel)
    {
        const float Amount=Travel(Slot,B)-Travel(Slot,A);
        const float Rise=std::min(Up*Amount,std::max(0.f,88.f-Pitch));
        const float Yaw=Side*Amount;
        ReturnUp+=Rise*Feel.Recovery;
        ReturnSide+=Yaw*Feel.Recovery;
        const float Release=B-std::max(A,Time[Slot].Hold);
        const float Fraction=Release>0?1-std::exp(-Release*Feel.ReturnHz):0.f;
        const float Drop=std::min(ReturnUp*Fraction,std::max(0.f,88.f+Pitch+Rise));
        const float Drift=ReturnSide*Fraction;
        ReturnUp-=Drop;
        ReturnSide-=Drift;
        if(ReturnUp<.00001f || Pitch+Rise-Drop<=-88.f) ReturnUp=0;
        if(std::abs(ReturnSide)<.00001f) ReturnSide=0;
        return {Rise-Drop,Yaw-Drift};
    }
    FStroke Pose(int Slot,float T,float Aim) const
    {
        if(T>=.68f || Load==0) return {};
        auto Push=[T](float Peak,float End){return DockEase(T,0,Peak)-DockEase(T,Peak,End);};
        auto Tap=[T](float Start,float Peak,float End){return DockEase(T,Start,Peak)-DockEase(T,Peak,End);};
        FStroke P;
        switch(Slot)
        {
        case 0: // Bolt closes just before the next shot.
            P={Push(.019f,.091f),Push(.036f,.126f),Twist*1.74f*Push(.028f,.112f),Push(.029f,.084f)};
            break;
        case 1: // Extractor opens and locks against two metal contacts.
        {
            const float Pump=Tap(.124f,.227f,.314f);
            P={Push(.041f,.247f)+.27f*Pump,Push(.079f,.302f)-.12f*Tap(.244f,.314f,.40f),
               -3.1f*Push(.089f,.293f)+1.6f*Pump,Pump};
            break;
        }
        case 2: // Side ratchet returns after the sight has settled.
        {
            const float Rack=Tap(.080f,.201f,.282f);
            P={Push(.023f,.171f)+.10f*Rack,.81f*Push(.042f,.217f),.51f*Push(.041f,.125f)-1.5f*Rack,Rack};
            break;
        }
        case 3: // The alternating contact rebounds against the opposite pole.
        {
            const float Snap=Push(.024f,.084f),Echo=Tap(.043f,.079f,.135f);
            P={.66f*Snap+.28f*Echo,.60f*Push(.036f,.126f),Twist*(1.76f*Snap-.82f*Echo),Snap+.36f*Echo};
            break;
        }
        case 4: // Maintain nozzle pressure between pulses, bleed after release.
        {
            const float Jet=Pressure+(1-Pressure)*DockEase(T,0,.091f)-.26f*DockEase(T,.091f,.155f)-.74f*DockEase(T,.210f,.362f);
            P={Jet,.77f*Jet,Twist*2*Jet,Jet};
            break;
        }
        case 5:
            P={.77f*Push(.019f,.090f),1.42f*Push(.049f,.168f)-.14f*Tap(.127f,.169f,.207f),
               2.28f*Push(.052f,.175f),Push(.021f,.096f)};
            break;
        case 6: // Initial tube jolt, then shoulder load from the booster.
            P={.56f*Push(.030f,.153f)+.90f*Tap(.053f,.143f,.468f),
               .19f*Push(.041f,.165f)+Tap(.047f,.181f,.61f),-2.27f*Push(.16f,.52f),Push(.093f,.38f)};
            break;
        }
        P.Back=std::min(1.f,P.Back*Load)*(1-.37f*Aim);
        P.Lift*=Load*(1-(Slot==5?.92f:Slot==2?.88f:.72f)*Aim);
        P.Roll*=Load*(1-.83f*Aim);
        return P;
    }
};
}
