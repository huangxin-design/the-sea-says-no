#pragma once
#include "Arsenal.h"
#include "DockSound.h"

namespace DockForge
{
enum class EPart { Frame, Magazine, Sight };
struct FPanel { float U,V,Split,DetailU,DetailV; };

// UV0: lower strip keeps the original optics, labels and lamp mask.
// Each magazine reads the spare strip of its own gun. Sights share the eighth panel.
inline constexpr FPanel Panel(int Slot,EPart Part)
{
    const float U=(Slot%4)*.25f, V=(Slot/4)*.5f;
    if(Part==EPart::Magazine) return {U,V,1.f,U,V+.375f};
    if(Part==EPart::Sight) return {U,V,.5f,.75f+(Slot%2)*.125f,.5f+(Slot/2)*.125f};
    return {U,V,0,U,V};
}

struct FClack { int Release, Seat, Lock; float Volume; };
inline constexpr FClack Reload(int Slot,bool EmptyMag)
{
    using namespace DockSFX;
    constexpr float Level[]={.75f,.82f,.86f,.71f,.82f,.78f,.88f};
    const int First=ReloadStart+Slot*3;
    const bool Retain=!EmptyMag && (Slot==0 || Slot==5);
    const int Close=Retain?(Slot==0?SeatedK7:SeatedP8):First+2;
    return {First,First+1,Close,Retain?.50f:Level[Slot]};
}

// Distances are in cm along the simulated shot, not time since the last Draw.
// The last span is truncated by a hit, even when that hit came on the first update.
inline constexpr int MaxArt=56;
inline constexpr float Crossings[]={86,238,514,970,1600,2450,3600,5250,7400,9800,13500};
inline constexpr bool TracePellet(int Pellet,EElement Element)
{
    return Pellet==0 || (Pellet==3 && Element!=EElement::Arc) ||
           (Pellet==6 && Element==EElement::Kinetic);
}
template<class F>
inline void Trace(float Start,float End,bool Stopped,F&& Emit)
{
    float Prev=0;
    for(float Mark:Crossings)
    {
        if(End<Mark)
        {
            if(Stopped && End>Prev && End>Start) Emit(Prev,End);
            break;
        }
        if(Start<Mark) Emit(Prev,Mark);
        Prev=Mark;
    }
}

// Front-to-back overlap increases as the eye moves in line with the bore.
struct FTraceStyle { float Width, Life; };
inline constexpr FTraceStyle TraceStyle(EElement Element,float Aim)
{
    switch(Element)
    {
        case EElement::Arc:  return {1-.68f*Aim,.081f-.037f*Aim};
        case EElement::Heat: return {1-.80f*Aim,.099f-.050f*Aim};
        case EElement::Acid: return {1-.64f*Aim,.118f-.062f*Aim};
        default:             return {1,0}; // Short kinetic streaks have a fixed life per load.
    }
}

struct FPort
{
    float Forward, Side, Height, Lift, Throw;
    bool Ejects() const { return Throw>0; }
};
inline constexpr FPort Extractor(EGunKind Kind)
{
    switch(Kind)
    {
        case EGunKind::Carbine: return {18,6.3f,-5,119,137};
        case EGunKind::Scatter: return {12,7.9f,-5.7f,143,124};
        case EGunKind::Marksman: return {14,6.7f,-4.4f,132,158};
        case EGunKind::Pistol: return {8,3.2f,-4.5f,154,111};
        default: return {};
    }
}

// A narrow optic would put fast brass outside the frame after the first tick.
// Dampen the port impulse only. Forward motion, player velocity and gravity stay in world units.
inline constexpr float CaseImpulse(float Aim,float TanHalfFOV)
{
    const float K=1.25f*TanHalfFOV;
    return 1.f-Aim*(1.f-(K<.5f?.5f:K>1.f?1.f:K));
}

struct FFlash
{
    float Radius, Length, Life;
};
inline constexpr FFlash Flash(EGunKind Gun,EElement Element,float Aim,bool Driven)
{
    const float Size=Gun==EGunKind::Scatter?1.24f:Gun==EGunKind::Rocket?1.38f:
                     Gun==EGunKind::Pistol?.72f:Gun==EGunKind::Marksman?1.1f:1.f;
    const float K=Size*(Driven?1.16f:1.f);
    const float W=K*(1-.75f*Aim), L=K*(1-.47f*Aim);
    switch(Element)
    {
        case EElement::Arc:  return {.139f*W,.27f*L,.063f};
        case EElement::Heat: return {.119f*W,.386f*L,.098f};
        case EElement::Acid: return {.165f*W,.25f*L,.074f};
        default:             return {.117f*W,.159f*L,.053f};
    }
}
}
