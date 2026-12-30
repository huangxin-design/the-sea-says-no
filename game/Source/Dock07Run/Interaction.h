#pragma once

#include "Order.h"

enum class EDockLoot : unsigned char { Weapon, Ammo, Aid, Grenade };

struct FPauseChoice
{
    char Key=0;
    double Since=0;
    char Prompt(double Now) const { return Now-Since<2.5?Key:0; }
    bool Press(char Action,double Now)
    {
        if(Action!=Prompt(Now))
        {
            Key=Action;
            Since=Now;
            return false;
        }
        if(Now-Since<.18) return false;
        Key=0;
        return true;
    }
};

inline bool DockHandsFree(bool Aiming,bool Firing,float ADS)
{
    return !Aiming && !Firing && ADS<=.29f;
}

inline bool DockCanTake(EDockLoot Kind,const FDockPack& Pack,const FDockKit& Kit)
{
    if(Kind==EDockLoot::Aid) return Kit.Medkits<4;
    if(Kind==EDockLoot::Grenade) return Kit.Grenades<5;
    if(Kind==EDockLoot::Ammo)
    {
        for(const auto& W:Pack.Belt) if(W.NeedsAmmo()) return true;
        return false;
    }
    return true;
}

// Compare aim first. An unusable object can explain why it is blocked, never displace a usable one.
inline double DockFocusScore(double Distance,double Dot,bool Usable,bool Switch)
{
    if(Distance<2 || Distance>328 || Dot<(Switch?.77:Distance<182?.31:.834)) return -10;
    return Dot-.00046*Distance+(Usable?2.:0.);
}

inline bool DockNeedsSupply(const FDockPack& Pack,const FDockKit& Kit)
{
    return Kit.Grenades<5 || Kit.Medkits<4 || DockCanTake(EDockLoot::Ammo,Pack,Kit);
}

inline bool DockSupply(FDockPack& Pack,FDockKit& Kit)
{
    bool Changed=false;
    for(auto& W:Pack.Belt) Changed|=W.Restock(4);
    if(Kit.Grenades<5){ ++Kit.Grenades; Changed=true; }
    if(Kit.Medkits<4){ ++Kit.Medkits; Changed=true; }
    return Changed;
}

inline int DockFallback(const FDockPack& Pack,int Current)
{
    const auto& Other=Pack.Belt[1-Current];
    return Other.Owned && (Other.Loaded>0 || Other.CanLoad())?1-Current:-1;
}
