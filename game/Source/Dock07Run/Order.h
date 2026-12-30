#pragma once

#include "Arsenal.h"

// Self-contained resource and damage rules used by the pawn and the balance checks.
struct FDockWeapon
{
    FGunRoll Gun{};
    int Loaded=0, Reserve=0;
    bool Owned=false;

    void Equip(const FGunRoll& NewGun)
    {
        Gun=NewGun; Loaded=Gun.MagSize; Reserve=Gun.MagSize*4+int(Gun.Kind==EGunKind::Rocket); Owned=true;
    }
    bool Spend()
    {
        if(!Owned || Loaded<=0) return false;
        --Loaded;
        return true;
    }
    bool CanLoad() const { return Owned && Reserve>0 && Loaded<Gun.MagSize; }
    void Load(int Limit=1000)
    {
        if(!CanLoad()) return;
        int Missing=Gun.MagSize-Loaded;
        int N=Missing<Reserve ? Missing : Reserve;
        if(N>Limit) N=Limit;
        Reserve-=N;
        Loaded+=N;
    }
    bool NeedsAmmo() const { return Owned && Reserve<Gun.MagSize*7; }
    bool Restock(int Magazines)
    {
        if(!NeedsAmmo() || Magazines<=0) return false;
        Reserve+=Magazines*Gun.MagSize;
        if(Reserve>Gun.MagSize*7) Reserve=Gun.MagSize*7;
        return true;
    }
};

struct FDockDefense
{
    EDefense Plating=EDefense::Core;
    float HP=0, MaxHP=0, Guard=0, MaxGuard=0;

    void Set(EDefense Type,float Body,float Layer)
    {
        Plating=Type;
        HP=MaxHP=Body;
        Guard=MaxGuard=Type==EDefense::Core ? 0.f : Layer;
    }
    EDefense Layer() const { return Guard>0 ? Plating : EDefense::Core; }

    // A single shot can cross a layer. Only its unspent fraction uses the core multiplier.
    float Impact(float AgainstGuard,float AgainstCore)
    {
        if(HP<=0) return 0;
        const float Old=HP+Guard;
        if(Guard>0)
        {
            if(AgainstGuard<=0) return 0;
            if(AgainstGuard<Guard) { Guard-=AgainstGuard; return AgainstGuard; }
            AgainstCore*=1.f-Guard/AgainstGuard;
            Guard=0;
        }
        if(AgainstCore>0) HP=AgainstCore<HP ? HP-AgainstCore : 0.f;
        return Old-HP-Guard;
    }
};

struct FDockKit
{
    static constexpr float RechargeDelay=4.8f, RechargeRate=16.f;
    float HP=100, Shield=65;
    int Medkits=2, Grenades=3;
    bool Heal()
    {
        if(HP<=0 || HP>=100 || Medkits<=0) return false;
        --Medkits; HP=HP>40 ? 100 : HP+60;
        return true;
    }
    float Harm(float Damage)
    {
        if(Damage<=0 || HP<=0) return 0;
        float Old=HP+Shield;
        if(Shield>=Damage){ Shield-=Damage; return Damage; }
        Damage-=Shield; Shield=0;
        HP=HP>Damage ? HP-Damage : 0;
        return Old-HP;
    }
    bool CanSalvage(const FDockWeapon& Active,int Grade,int Charge) const
    {
        return Charge<100 || Active.NeedsAmmo() || (Grade>=2 && Grenades<5);
    }
    bool Salvage(FDockWeapon& Active,int Grade,int Charge)
    {
        if(!CanSalvage(Active,Grade,Charge)) return false;
        Active.Restock(1+Grade);
        if(Grade>=2 && Grenades<5) ++Grenades;
        return true;
    }
    void Restore()
    {
        HP=100; Shield=65;
        if(Grenades<1) Grenades=1;
        if(Medkits<1) Medkits=1;
    }
};

struct FImpactReadback
{
    float Armor=0, Life=0;
    bool Broke=false, Critical=false;
    void Record(const FDockKit& Was,const FDockKit& Now)
    {
        Armor=Was.Shield-Now.Shield; Life=Was.HP-Now.HP;
        Broke=Was.Shield>0 && Now.Shield==0;
        Critical=Now.HP>0 && Now.HP<=25;
    }
};

struct FDockPack
{
    FDockWeapon Belt[DockCarry];

    // The case itself receives the displaced gun, including its loaded rounds and circuit.
    void Exchange(int Slot,FDockWeapon& Item)
    {
        const FDockWeapon Old=Belt[Slot];
        Belt[Slot]=Item;
        Item=Old;
    }
    void ReturnCell(int Slot)
    {
        auto& Active=Belt[Slot];
        auto& Other=Belt[1-Slot];
        Active.Restock(Active.Gun.Kind!=EGunKind::Rocket && Active.Reserve<3*Active.Gun.MagSize?2:1);
        if(Other.Reserve<2*Other.Gun.MagSize) Other.Restock(1);
    }
    // A low gun can recover from the brood, even after both starting weapons were traded.
    int Recover(int Slot,int Magazines)
    {
        auto& W=Belt[Slot];
        const int Before=W.Reserve;
        if(Before<3*W.Gun.MagSize) W.Restock(W.Gun.Kind==EGunKind::Rocket?1:Magazines);
        return W.Reserve-Before;
    }
    FDockWeapon& ShotOwner(const FGunRoll& Roll)
    {
        // Settle also checks the seed. Neither gun is credited if the original is on the ground.
        return Belt[Belt[1].Gun.Seed==Roll.Seed?1:0];
    }
};

// One recovery event per trigger, independent of the pellet count and jump count.
inline void DockRecovery(FDockWeapon& Weapon,FDockKit& Kit,bool Crit,bool Killed,float& Cooldown)
{
    if(Kit.HP<=0) return;
    const auto& G=Weapon.Gun;
    if(Killed)
    {
        Kit.Shield+=G.Bonus(EAffix::Siphon);
        if(Kit.Shield>65) Kit.Shield=65;
        Weapon.Load(G.Bonus(EAffix::Scavenge));
    }
    const int Aid=G.Bonus(EAffix::Surgeon);
    if(Crit && Aid && Cooldown<=0 && Kit.HP<100)
    {
        Kit.HP+=Aid;
        if(Kit.HP>100) Kit.HP=100;
        Cooldown=1.5f;
    }
}

struct FResidue
{
    float Heat=0, Acid=0, Voltage=0, Period=0, SurgeDelay=0, PairDelay=0;
    ECross Mix(EElement Incoming)
    {
        if(PairDelay>0) return ECross::None;
        ECross Effect=ECross::None;
        if((Incoming==EElement::Heat && Acid>0) || (Incoming==EElement::Acid && Heat>0)) Effect=ECross::Steam;
        else if((Incoming==EElement::Arc && Heat>0) || (Incoming==EElement::Heat && Voltage>0)) Effect=ECross::Flash;
        else if((Incoming==EElement::Arc && Acid>0) || (Incoming==EElement::Acid && Voltage>0)) Effect=ECross::Short;
        if(Effect!=ECross::None) PairDelay=1.36f;
        return Effect;
    }
    int Stacks=0, Charges=0, AcidExtra=0, FireExtra=0;
    float Etch() const { return Acid>0?1.11f+.01f*AcidExtra:1.f; }
    // Called once per target, not once per pellet. Extra damage belongs to the firing weapon.
    bool Apply(EElement Element,const FGunRoll* Source)
    {
        if(Element==EElement::Acid)
        {
            Acid=2.5f;
            AcidExtra=Source?Source->Bonus(EAffix::Solvent):0;
        }
        if(Element==EElement::Heat)
        {
            Heat=2.4f;
            if(Stacks<3) ++Stacks;
            FireExtra=Source?Source->Bonus(EAffix::Furnace):0;
        }
        if(Element==EElement::Arc && Source && SurgeDelay<=0)
        {
            Voltage=1.2f;
            if(++Charges==3)
            {
                Charges=0; Voltage=0; SurgeDelay=1.6f;
                return true;
            }
        }
        return false;
    }
    float Tick(FDockDefense& Armor,float Dt)
    {
        if((PairDelay-=Dt)<0) PairDelay=0;
        if((SurgeDelay-=Dt)<0) SurgeDelay=0;
        if((Voltage-=Dt)<=0){ Voltage=0; Charges=0; }
        if(Heat<=0 && Acid<=0){ Period=0; return 0; }
        Period+=Dt;
        float Damage=0;
        if(Period>=.4f-.00001f)
        {
            Period-=.4f;
            const float Rust=Acid>0?7.f:0.f;
            const float Burn=Heat>0?6.f*Stacks*(1+.01f*FireExtra):0.f;
            Damage=Armor.Impact(Rust+Burn*.38f,Burn+Rust*.55f);
        }
        if((Heat-=Dt)<.00001f){Heat=0;Stacks=0;}
        if((Acid-=Dt)<.00001f) Acid=0;
        return Damage;
    }
};
