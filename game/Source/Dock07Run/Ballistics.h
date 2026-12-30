#pragma once
#include "Order.h"
#include "Threat.h"

// Per trigger, even if a shotgun connects on several frames or the player swaps weapons.
struct FDockSalvo
{
    FGunRoll Roll{};
    FShotState State{};
    FDockTargets Struck;
    bool Sound=false, Linked=false, Crit=false, Killed=false;
    int Paid=0;
    uint8_t Close[DockTargetCount]={};

    // Per target, across flight steps. Call only for accepted, unblocked hits.
    bool Lift(int Target,double Distance)
    {
        return Roll.Kind==EGunKind::Scatter && Distance<=600. && ++Close[Target]==3;
    }

    int Earn(bool Weak,bool Kill)
    {
        Crit|=Weak; Killed|=Kill;
        const int Value=FRecycler::Gain(Roll,Crit,Killed);
        const int Extra=Value-Paid;
        Paid=Value;
        return Extra;
    }

    int Settle(FDockWeapon& Weapon,FDockKit& Kit,bool Weak,bool Kill,bool Driven,float& AidDelay)
    {
        if(Kit.HP<=0) return 0;
        const bool Equipped=Weapon.Gun.Seed==Roll.Seed;
        if(Driven)
        {
            if(Equipped && Roll.Kind==EGunKind::Pistol && Weak && !Crit) Weapon.Load(3);
            Crit|=Weak;
            return 0;
        }
        if(Equipped) DockRecovery(Weapon,Kit,Weak && !Crit,Kill && !Killed,AidDelay);
        return Earn(Weak,Kill);
    }
};

struct FDockRocket
{
    static constexpr float Speed=3600.f;
    static float Radius(bool Driven) { return Driven?620.f:410.f; }
    static float Drop(float Travel)
    {
        // A short powered flight before the warhead starts to fall.
        const float Seconds=Travel>1200.f?(Travel-1200.f)/Speed:0.f;
        return 170.f*Seconds*Seconds;
    }
    static float Scale(float Distance,bool Direct,bool Driven)
    {
        if(Direct) return 1.f;
        const float R=Radius(Driven);
        return Distance<R?.82f*(1.f-Distance/R):0.f;
    }
    static float Self(float Distance)
    {
        return Distance<245.f?36.f*(1.f-Distance/245.f):0.f;
    }
};

struct FMetalFlight
{
    static constexpr int MaxPellets=8;
    float Distance=0, Limit=0, Speed=0;
    uint32_t Active=0;
    FDockTargets Passed;
    int Through=0;
    bool Driven=false;

    void Start(EGunKind Gun,int Count,bool Drive)
    {
        Driven=Drive;
        Distance=0;
        Limit=Drive || Gun==EGunKind::Rocket?7400.f:13500.f;
        Speed=Gun==EGunKind::Scatter?10800.f:Gun==EGunKind::Marksman?26000.f:
              Gun==EGunKind::Pistol?19500.f:Gun==EGunKind::Rocket?FDockRocket::Speed:16000.f;
        Active=(1u<<Count)-1;
        Passed.reset();
        Through=Drive && Gun==EGunKind::Marksman?4:1;
    }
    float Advance(float dt)
    {
        const float Next=Distance+Speed*dt;
        Distance=Next<Limit?Next:Limit;
        return Distance;
    }
    bool Detonate(bool Contact)
    {
        if(!Active || (!Contact && Distance<Limit)) return false;
        Active=0;
        return true;
    }
    bool Pierce(int Id,bool Blocked)
    {
        if(Blocked || --Through<=0) return false;
        Passed[Id]=true;
        return true;
    }
};
