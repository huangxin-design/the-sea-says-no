#pragma once

#include <stdint.h>

enum class EGunKind : unsigned char { Carbine, Scatter, Marksman, Tesla, Kiln, Pistol, Rocket };
enum class EElement : unsigned char { Kinetic, Arc, Acid, Heat };
enum class EDefense : unsigned char { Shield, Armor, Core };
enum class EAffix : unsigned char
{
    None, Precision, Rapid, Extended, Brutal, Handling, Loader, Choke, LongBarrel,
    ShieldBane, PlatingBane, CoreBane, Opener, Closer, Breach, Sniper, Braced, Grit,
    Siphon, Scavenge, Surgeon, Hammer, Conduit, Solvent, Furnace, Count
};

inline constexpr int DockSlots=7, DockCarry=2, DockMods=4;
struct FWeaponMod
{
    EAffix Type=EAffix::None;
    int Units=0;
};
struct FGunRoll
{
    EGunKind Kind;
    EElement Element;
    int Grade, MagSize, Pellets;
    // Per pellet, seconds, spread half-angles and kick in degrees, weak multiplier, meters.
    float Damage, Interval, Reload, HipSpread, AimSpread, Recoil, Crit, Range;
    FWeaponMod Mods[DockMods]={};
    int Socket=0;
    uint32_t Seed=0;
    int Bonus(EAffix Type) const
    {
        for(const auto& M:Mods) if(M.Type==Type) return M.Units;
        return 0;
    }
    bool Automatic() const { return Kind==EGunKind::Carbine || Kind==EGunKind::Tesla || Kind==EGunKind::Kiln; }
};

inline FGunRoll DockRoll(unsigned int Seed, EGunKind Kind, EElement Element, int Grade)
{
    Grade=Grade<0?0:Grade>3?3:Grade;
    if(Kind==EGunKind::Tesla) Element=EElement::Arc;
    if(Kind==EGunKind::Kiln || Kind==EGunKind::Rocket) Element=EElement::Heat;
    uint32_t State=Seed;
    const auto Draw=[&State](uint32_t Count)
    {
        State+=0x9e3779b9u;
        uint32_t X=State;
        X=(X^(X>>16))*0x85ebca6bu;
        X=(X^(X>>13))*0xc2b2ae35u;
        return (X^(X>>16))%Count;
    };
    const auto Vary=[&Draw](uint32_t Percent)
    {
        return static_cast<float>(100u-Percent+Draw(2u*Percent+1u))*.01f;
    };
    const FGunRoll Models[]={
        //                   Mag   N    Dmg    Cycle   Reload   Hip    ADS   Kick   Crit   Range
        {Kind,Element,Grade,  22,  1, 19.00f, 1.f/9,  1.52f, 1.65f, 0.24f, 0.70f, 1.70f, 28.f},
        {Kind,Element,Grade,   6,  8, 13.25f, 0.55f,  2.35f, 4.60f, 2.80f, 3.90f, 1.35f,  8.f},
        {Kind,Element,Grade,   7,  1, 70.00f, 0.50f,  2.10f, 2.50f, 0.08f, 2.65f, 2.50f, 58.f},
        {Kind,Element,Grade,  15,  1, 27.50f, 1.f/5.5f,2.04f,1.15f, 0.21f, 0.54f, 1.55f, 23.f},
        {Kind,Element,Grade,  32,  1, 28.00f, 1.f/6,  2.38f, 1.43f, 0.57f, 0.32f, 1.30f, 14.f},
        {Kind,Element,Grade,  10,  1, 39.00f, 0.245f, 1.45f, 0.98f, 0.11f, 1.18f, 2.35f, 25.f},
        {Kind,Element,Grade,   2,  1,216.00f, 1.10f,  2.66f, 1.50f, 0.23f, 4.30f, 1.20f, 36.f}
    };
    FGunRoll Gun=Models[static_cast<unsigned>(Kind)];
    Gun.Seed=Seed;
    Gun.MagSize+=int(Draw(Kind==EGunKind::Scatter || Kind==EGunKind::Rocket?2u:3u));
    Gun.Damage*=Vary(3)*(1.f+.045f*Grade);
    Gun.Interval*=Vary(3);
    Gun.Reload*=Vary(5);
    Gun.HipSpread*=Vary(5);
    Gun.AimSpread*=Vary(5);
    Gun.Recoil*=Vary(5);
    Gun.Range*=Vary(5);

    // Partial shuffle without replacement. Only the matching elemental mod is eligible.
    EAffix Pool[int(EAffix::Count)];
    int N=0;
    for(int i=1;i<int(EAffix::Hammer);++i)
    {
        if(Kind==EGunKind::Kiln && i==int(EAffix::Sniper)) continue;
        if(Kind==EGunKind::Rocket && i==int(EAffix::Closer)) continue; // A 2-3 round tube never reaches 30%.
        Pool[N++]=EAffix(i);
    }
    Pool[N++]=EAffix(int(EAffix::Hammer)+int(Element));
    for(int i=0;i<=Grade;++i)
    {
        const bool Signature=i==0 && (Kind==EGunKind::Tesla || Kind==EGunKind::Kiln);
        const int Pick=Signature?N-1:int(Draw(N));
        const EAffix Trait=Pool[Pick];
        Pool[Pick]=Pool[--N];
        const int Rank=Grade+int(Draw(4));
        int V=0;
        switch(Trait)
        {
        case EAffix::Precision: V=8+2*Rank; Gun.Crit*=1+.01f*V; break;
        case EAffix::Rapid: V=6+2*Rank; Gun.Interval/=1+.01f*V; break;
        case EAffix::Extended: V=1+Gun.MagSize*(12+2*Rank)/100; Gun.MagSize+=V; break;
        case EAffix::Brutal: V=5+Rank; Gun.Damage*=1+.01f*V; break;
        case EAffix::Handling: V=12+3*Rank; Gun.Recoil*=1-.01f*V; break;
        case EAffix::Loader: V=9+2*Rank; Gun.Reload*=1-.01f*V; break;
        case EAffix::Choke: V=11+3*Rank; Gun.HipSpread*=1-.01f*V; Gun.AimSpread*=1-.01f*V; break;
        case EAffix::LongBarrel: V=14+4*Rank; Gun.Range*=1+.01f*V; break;
        case EAffix::ShieldBane: case EAffix::PlatingBane: case EAffix::CoreBane: V=12+2*Rank; break;
        case EAffix::Opener: V=25+5*Rank; break;
        case EAffix::Closer: V=15+3*Rank; break;
        case EAffix::Breach: case EAffix::Sniper: V=11+3*Rank; break;
        case EAffix::Braced: V=8+2*Rank; break;
        case EAffix::Grit: V=19+4*Rank; break;
        case EAffix::Siphon: V=9+2*Rank; break;
        case EAffix::Scavenge: V=1+Rank/2; break;
        case EAffix::Surgeon: V=3+Rank; break;
        case EAffix::Hammer: V=19+4*Rank; break;
        case EAffix::Conduit: V=21+5*Rank; break;
        case EAffix::Solvent: V=7+2*Rank; break;
        case EAffix::Furnace: V=20+5*Rank; break;
        default: break;
        }
        Gun.Mods[i]={Trait,V};
    }
    Gun.Socket=Grade>0?int(Draw(3)):0;
    // Added after the roll so existing affix values survive an import from the previous build.
    static constexpr int Extra[]={3,1,1,2,4,2,0};
    Gun.MagSize+=Extra[int(Kind)];
    return Gun;
}

// Charge belongs to the recycler. The selected circuit travels with each rolled weapon.
struct FRecycler
{
    int Level=45;
    bool Tried=false, Pending=false, Seated=false;
    static constexpr float Start=.33f, End=.50f;

    void Add(int N) { Level=Level+N>100?100:Level+N; }
    static int Gain(const FGunRoll& G,bool Crit,bool Kill)
    {
        static constexpr int Base[]={8,22,19,11,10,12,22};
        const int Value=Base[int(G.Kind)]+(Crit?5:0)+(Kill?9:0);
        return Value+(G.Socket==0?Value/3:0);
    }
    void Credit(const FGunRoll& G,bool Crit,bool Kill) { Add(Gain(G,Crit,Kill)); }
    bool Fire()
    {
        if(Level<100) return false;
        Level=0;
        return true;
    }
    void BeginReload() { Tried=Pending=Seated=false; }
    // Speed up the remainder only. The magazine and bolt still cross their normal marks.
    float FeedRate() const { return Pending || Seated?2.6f:1.f; }
    bool Seat(float Progress)
    {
        if(Tried) return false;
        Tried=true;
        Pending=Progress>=Start && Progress<=End;
        return Pending;
    }
    int FinishReload(bool Transferred)
    {
        if(!Pending) return 0;
        Pending=false;
        Seated=Transferred;
        return Seated?(Level>82?100-Level:18):0;
    }
    static float Power(const FGunRoll& G)
    {
        static constexpr float Scale[]={3.28f,1.68f,3.1f,4.23f,5.08f,2.9f,1.75f};
        return G.Damage*G.Pellets*Scale[int(G.Kind)]*(G.Socket==1?1.30f:1.f);
    }
    static float Shield(const FGunRoll& G,float Current)
    {
        if(G.Socket!=2) return Current;
        return Current>45?65:Current+20;
    }
};

enum class ECross : unsigned char { None, Steam, Flash, Short };

inline float DockMultiplier(EElement E,EDefense Layer)
{
    static constexpr float Factors[][3]={
        {1.00f,1.00f,1.00f},{1.50f,0.80f,1.00f},{0.80f,1.50f,1.00f},{0.85f,0.85f,1.40f}
    };
    return Factors[int(E)][int(Layer)];
}

struct FShotState
{
    int Before=0;
    bool Braced=false, Wounded=false, Interrupt=false;
};

inline float DockDamage(const FGunRoll& Gun,EDefense Layer,bool Weak,float Meters,FShotState S={})
{
    using A=EAffix;
    int Boost=Gun.Bonus(A(int(A::ShieldBane)+int(Layer)));
    if(S.Before==Gun.MagSize) Boost+=Gun.Bonus(A::Opener);
    if(S.Before>0 && S.Before*10<=Gun.MagSize*3) Boost+=Gun.Bonus(A::Closer);
    if(Meters<=9) Boost+=Gun.Bonus(A::Breach);
    if(Meters>=16) Boost+=Gun.Bonus(A::Sniper);
    if(S.Braced) Boost+=Gun.Bonus(A::Braced);
    if(S.Wounded) Boost+=Gun.Bonus(A::Grit);
    if(S.Interrupt) Boost+=Gun.Bonus(A::Hammer);
    float Damage=Gun.Damage*DockMultiplier(Gun.Element,Layer)*(1+.01f*Boost);
    if(Weak) Damage*=Gun.Crit;
    if(Meters<=Gun.Range) return Damage;
    if(Gun.Kind==EGunKind::Kiln) return 0;
    const float Floor=Gun.Kind==EGunKind::Scatter?.2f:Gun.Kind==EGunKind::Marksman?.7f:.55f;
    if(Meters>=2*Gun.Range) return Damage*Floor;
    return Damage*(1-(Meters-Gun.Range)/Gun.Range*(1-Floor));
}

inline float DockArcJump(const FGunRoll& Gun,int Hop)
{
    // One chain budget per trigger, including the shotgun. No jump can start a new chain.
    return Gun.Damage*Gun.Pellets*(Hop==1?.48f:.29f)*(1+.01f*Gun.Bonus(EAffix::Conduit));
}
