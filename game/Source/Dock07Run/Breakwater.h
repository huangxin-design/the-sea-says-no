#pragma once
#include "Threat.h"
#include "Order.h"

// The plate protects the firing lane, not the operator's back.
struct FDockPlate
{
    static constexpr float Yaw=23.f, Pitch=13.f;
    static constexpr float Pass(EElement Element) { return Element==EElement::Arc?.35f:.19f; }
    static float Block(FDockDefense& Armor,float Raw,EElement Element)
    {
        return Armor.Impact(Raw*Pass(Element),0.f);
    }
};

inline FDockDefense DockPatrolArmor(int Id)
{
    using D=EDefense;
    constexpr D GuardList[]={D::Core,D::Shield,D::Armor,D::Shield,D::Core,D::Armor,D::Armor,D::Core,D::Core,D::Armor,D::Shield,D::Core,D::Shield,
        D::Core,D::Armor,D::Core,D::Shield,D::Armor,D::Core,D::Armor,D::Core,D::Shield};
    static_assert(sizeof(GuardList)/sizeof(*GuardList)==DockLeadCount);
    const auto Kind=DockRoster[Id];
    const bool Heavy=Kind==EBot::Heavy || Kind==EBot::Mill || Kind==EBot::Guard;
    const int Lane=DockLane(Id);
    const float Scale=Id>=DockPierCount?.65f+.075f*Lane:1.f;
    FDockDefense Armor;
    if(Id>=DockLeadCount)
    {
        // A light escort costs one accurate burst. Saw carriers still wear a thin plate.
        const bool Plated=Kind==EBot::Heavy;
        const bool Screen=Kind==EBot::Ray || Kind==EBot::Spire;
        const float Body=Plated?51.f:Kind==EBot::Spider?33.f:Screen?31.f:27.f;
        Armor.Set(Plated?D::Armor:Screen?D::Shield:D::Core,Body+2*Lane,Plated?19.f:10.f);
        return Armor;
    }
    Armor.Set(GuardList[Id],Scale*(Heavy?265.f+Lane*46:165.f+Lane*14),Scale*(Heavy?142.f+Lane*53:89.f+Lane*22));
    return Armor;
}

// Every visible shell section and mounted gun spends the same active segment.
struct FBreakwater
{
    static constexpr int Segment=1800;
    bool Awake=false;
    int Cleared=0;
    float Handoff=0, Echo=1;
    int Phase() const { return Cleared+1; }
    bool Fighting() const { return Awake && Cleared<3; }
    bool Rage() const { return Fighting() && Cleared==2; }
    int Target() const { return Cleared<3?DockPatrolCount+(Cleared==1?2:Cleared==2?1:0):-1; }
    int Receiver(int Index) const { return Fighting() && Index>=DockPatrolCount?Target():Index; }
    bool Exposed(int Index) const { return Fighting() && Index==Target(); }
    float Total(float Remaining) const
    {
        return Cleared>=3?0.f:(2-Cleared)*float(Segment)+Remaining;
    }
    float Fraction(float Remaining) const { return Total(Remaining)/(Segment*3); }
    bool Wake(int Kills)
    {
        if(Awake || Kills<DockPatrolCount) return false;
        Awake=true; Handoff=1.f;
        return true;
    }
    bool Sever(int Index)
    {
        if(!Exposed(Index)) return false;
        ++Cleared;
        Handoff=1.35f;
        return true;
    }
    float Windup() const { return DockAttack(EBot::Heavy,Phase()).Wind; }
    float Interval() const { return DockAttack(EBot::Heavy,Phase()).Gap; }
    int Locks() const { return Rage()?3:Cleared==1?2:0; }
    float Fuse() const { return Rage()?.96f:1.28f; }
    float Radius() const { return Rage()?207.f:179.f; }
};