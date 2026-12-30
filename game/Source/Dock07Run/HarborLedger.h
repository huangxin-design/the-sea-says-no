#pragma once
#include "Interaction.h"
#include "Breakwater.h"
#include <algorithm>
#include <cstddef>
#include <cstring>

// Windows save format. Use only 32-bit scalars, never engine objects or pointer addresses.
// The outer file includes a file type, schema version and a payload checksum.
namespace DockLedger
{
inline bool Between(int V,int A,int B){return V>=A && V<=B;}
inline bool InRange(float V,float A,float B){return V>=A && V<=B;}
enum Setting { Mouse, Master, Announcer, Angle, Captions, Invert, Turn, Size };
inline constexpr int Low[]={3,0,0,78,0,0,0};
inline constexpr int High[]={25,10,10,108,1,1,1};
inline constexpr int Default[]={10,10,10,93,1,0,1};
inline constexpr int Badges=8;

struct FProfile
{
    int Value[Size]={};
    int Medals=0;
    FProfile(){Reset();}
    void Reset(){ for(int i=0;i<Size;++i) Value[i]=Default[i]; }
    void Adjust(int Row,int Step)
    {
        if(Row<0 || Row>=Size) return;
        if(High[Row]==1){Value[Row]=1-Value[Row];return;}
        const int Next=Value[Row]+Step*(Row==Angle?3:1);
        Value[Row]=Next<Low[Row]?Low[Row]:Next>High[Row]?High[Row]:Next;
    }
    bool Valid() const
    {
        for(int i=0;i<Size;++i) if(!Between(Value[i],Low[i],High[i])) return false;
        return Between(Medals,0,(1<<Badges)-1);
    }
    int Earn(int Cells,int Salvaged,bool Controls,int Kills,int Nodes,bool Done,int Fish,int Deaths)
    {
        const bool Goals[]={Cells>0,Salvaged>=3,Controls,Kills==DockPatrolCount,Nodes==3,
            Done,Done && Fish>=4,Done && Deaths==0};
        static_assert(sizeof(Goals)/sizeof(bool)==Badges);
        const int Old=Medals;
        for(int i=0;i<Badges;++i) if(Goals[i]) Medals|=1<<i;
        return Medals^Old;
    }
};

struct FWeapon
{
    uint32_t Seed=0;
    int Kind=-1,Element=0,Grade=0,Socket=0,Loaded=0,Reserve=0;
    void Take(const FDockWeapon& W)
    {
        if(!W.Owned) return;
        Seed=W.Gun.Seed; Kind=int(W.Gun.Kind); Element=int(W.Gun.Element);
        Grade=W.Gun.Grade; Socket=W.Gun.Socket; Loaded=W.Loaded; Reserve=W.Reserve;
    }
    FDockWeapon Restore() const
    {
        FDockWeapon W;
        if(Kind<0) return W;
        W.Equip(DockRoll(Seed,EGunKind(Kind),EElement(Element),Grade));
        W.Gun.Socket=Socket;
        W.Loaded=Loaded; W.Reserve=Reserve;
        return W;
    }
    bool Valid() const
    {
        if(Kind==-1) return Loaded==0 && Reserve==0;
        if(!Between(Kind,0,DockSlots-1) || !Between(Element,0,3) || !Between(Grade,0,3) || !Between(Socket,0,2)) return false;
        const auto Gun=Restore().Gun;
        return int(Gun.Element)==Element && Between(Loaded,0,Gun.MagSize) && Between(Reserve,0,Gun.MagSize*7);
    }
};

struct FPoint
{
    float X=0,Y=0,Z=0;
    bool Valid() const {return InRange(X,-13500,9800) && InRange(Y,-3500,3500) && InRange(Z,-300,2000);}
};
struct FGear
{
    FPoint At;
    FWeapon Weapon;
    int Type=0, Counted=0;
};
struct FPile
{
    FPoint At;
    int Model=0, Cell=0;
};
struct FEnemy { float HP=0, Guard=0; };
inline constexpr int Machines=15;
struct FHeader
{
    uint32_t Magic, Version, Check;
    bool Accept(int Index,uint32_t Checksum,uint32_t Schema=1) const
    {
        return Magic==0x44303730u+uint32_t(Index) && Version==Schema && Check==Checksum;
    }
};
// Runtime cursor, separate from the binary save format.
struct FAutomatic
{
    int Area=4,Nodes=0;
    float RetryAfter=0;
    bool Due(int Where,int Stage,float Now) const
    {
        return (Area!=Where || Nodes!=Stage) && Now>=RetryAfter;
    }
    void Record(bool Saved,int Where,int Stage,float Now)
    {
        if(Saved) *this={Where,Stage};
        else RetryAfter=Now+8;
    }
};
// Keep the legacy record size for read-only import. A new save only uses the first two slots.
inline constexpr int LegacySpare=8;
// Only the original patrols roll gear. Allow for three lockers, the hoist reward and the starter bag.
inline constexpr int DropLimit=DockLeadCount+5;
template<int Count>
struct TRun
{
    static constexpr int Capacity=Count==DockLeadCount?DockLeadCount+4:DropLimit;
    int Day=0, Clock=0, Weapon=0, Spares=0, Lives=0, Cases=0, Recycled=0, Cells=0, Heard=0, Random=0;
    int Awakening=0, Nodes=0, KitMode=0, Kits=0, Grenades=0, Charge=0, Mask=0;
    float HP=0, Shield=0, Seconds=0, Claw=0, Hoist=-1;
    FWeapon Pack[DockSlots+LegacySpare];
    FEnemy Drones[Count+3];
    float Cover[3]={}, Cooldown[Machines]={};
    int GearCount=0, PileCount=0;
    FGear Gear[Capacity];
    FPile Piles[Count];

    int Kills() const
    {
        int N=0;
        for(int i=0;i<Count;++i) if(Drones[i].HP<=0) ++N;
        return N;
    }
    int Stop() const
    {
        FDockTargets Alive;
        for(int i=0;i<Count;++i) if(Drones[i].HP>0) Alive[i]=true;
        return DockCheckpoint(Alive);
    }
    int SecondGun() const
    {
        int Best=-1;
        for(int i=0;i<DockSlots+Spares;++i)
        {
            if(i==Weapon || Pack[i].Kind<0) continue;
            if(Best<0 || Pack[i].Grade>Pack[Best].Grade) Best=i;
        }
        return Best;
    }
    bool Valid(bool Legacy=false) const
    {
        if(!Between(Day/100,1,12) || !Between(Day%100,1,31) || !Between(Clock,0,2359) || Clock%100>=60) return false;
        if(Legacy)
        {
            if(!Between(Weapon,0,DockSlots-1) || !Between(Spares,0,LegacySpare) || Pack[Weapon].Kind!=Weapon) return false;
            for(int i=0;i<DockSlots+Spares;++i)
                if(!Pack[i].Valid() || (i<DockSlots?(Pack[i].Kind>=0 && Pack[i].Kind!=i):Pack[i].Kind<0)) return false;
            for(int i=0;i<Spares;++i)
            {
                const int Slot=Pack[DockSlots+i].Kind;
                if(Pack[Slot].Kind!=Slot) return false;
            }
            int OldCount=0;
            for(int i=0;i<DockSlots+Spares;++i) OldCount+=Pack[i].Kind>=0;
            if(OldCount<DockCarry || GearCount>Capacity-(OldCount-DockCarry)) return false;
        }
        else
        {
            if(!Between(Weapon,0,DockCarry-1) || Spares!=0) return false;
            for(int i=0;i<DockSlots+LegacySpare;++i)
                if(!Pack[i].Valid() || (i<DockCarry)!=(Pack[i].Kind>=0)) return false;
        }
        if(!Between(Cells,0,Count) || !Between(Charge,0,100) || !Between(Kits,0,4) || !Between(Grenades,0,5)
            || !Between(KitMode,0,1) || !Between(Awakening,0,1) || !Between(Nodes,0,3) || !Between(Mask,0,(1<<Machines)-1)) return false;
        if(Lives<0 || Cases<0 || Recycled<0 || Heard<0 || !InRange(Seconds,0,1.e8f) || !(HP>0 && HP<=100)
            || !InRange(Shield,0,65) || !InRange(Claw,0,3) || !InRange(Hoist,-1,5)) return false;
        if(bool(Mask&(1<<14))!=(Claw>0)) return false;
        for(const auto& E:Drones)
            if(!InRange(E.HP,0,FBreakwater::Segment) || !InRange(E.Guard,0,FBreakwater::Segment)) return false;
        if((Awakening && Kills()!=Count) || (Nodes && !Awakening)) return false;
        constexpr int Order[]={0,2,1};
        for(int i=0;i<3;++i) if((Drones[Count+Order[i]].HP<=0)!=(i<Nodes)) return false;
        for(float V:Cover) if(!InRange(V,0,68)) return false;
        for(float V:Cooldown) if(!InRange(V,0,18)) return false;
        if(!Between(GearCount,0,Capacity) || !Between(PileCount,0,Kills())) return false;
        for(int i=0;i<GearCount;++i)
        {
            const auto& Item=Gear[i];
            if(!Item.At.Valid() || !Item.Weapon.Valid() || !Between(Item.Type,0,int(EDockLoot::Grenade)) ||
               !Between(Item.Counted,0,1) || ((Item.Weapon.Kind>=0)!=(Item.Type==int(EDockLoot::Weapon)))) return false;
        }
        int Sum=Cells;
        for(int i=0;i<PileCount;++i)
        {
            const auto& W=Piles[i];
            if(!W.At.Valid() || !Between(W.Model,0,int(EBot::Medic)) || !Between(W.Cell,0,1)) return false;
            Sum+=W.Cell;
        }
        return Sum==PileCount;
    }
};

using FPriorRun=TRun<DockLeadCount>;
using FRun=TRun<DockPatrolCount>;

// Import old formations in place. Never reopen an eliminated patrol or a cleared boss phase.
inline FRun Upgrade(const FPriorRun& Old)
{
    static_assert(offsetof(FPriorRun,Drones)==offsetof(FRun,Drones));
    FRun Next;
    std::memcpy(&Next,&Old,offsetof(FRun,Drones));
    std::copy_n(Old.Drones,DockLeadCount,Next.Drones);
    std::copy_n(Old.Drones+DockLeadCount,3,Next.Drones+DockPatrolCount);
    for(int i=DockLeadCount;i<DockPatrolCount;++i)
    {
        if(Old.Drones[DockAnchor(i)].HP<=0) continue;
        const auto Armor=DockPatrolArmor(i);
        Next.Drones[i]={Armor.HP,Armor.Guard};
    }
    std::copy_n(Old.Cover,3,Next.Cover);
    std::copy_n(Old.Cooldown,Machines,Next.Cooldown);
    Next.GearCount=Old.GearCount;
    Next.PileCount=Old.PileCount;
    std::copy_n(Old.Gear,Next.GearCount,Next.Gear);
    std::copy_n(Old.Piles,Next.PileCount,Next.Piles);
    return Next;
}
}
