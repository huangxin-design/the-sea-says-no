#pragma once
#include "Order.h"

// Four short pulses, with a visible lead before the first one. A broken layer stays broken.
struct FFieldRepair
{
    int Patient=-1, Pulses=0;
    float Delay=0, Cooldown=0, Sparks=0;
    static constexpr float Reach=1440.f;

    static float Missing(const FDockDefense& Hull)
    {
        if(Hull.HP<=0) return 0;
        return Hull.Guard>0?Hull.MaxGuard-Hull.Guard:Hull.MaxHP-Hull.HP;
    }
    void Cancel(float Rest)
    {
        Patient=-1; Pulses=0; Delay=Sparks=0;
        if(Rest>Cooldown) Cooldown=Rest;
    }
    void Begin(int Id)
    {
        Patient=Id; Pulses=4; Delay=.38f; Sparks=0;
    }
    bool Pulse(FDockDefense& Hull,float dt)
    {
        if(Patient<0 || Missing(Hull)<=0){ Cancel(.6f); return false; }
        Delay-=dt;
        if(Delay>0) return false;
        float& Part=Hull.Guard>0?Hull.Guard:Hull.HP;
        const float Need=Missing(Hull);
        Part+=Need<14?Need:14;
        Delay+=.30f;
        if(--Pulses==0 || Need<=14) Cancel(3.2f);
        return true;
    }
};
