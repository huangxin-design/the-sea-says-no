#pragma once
#include "Threat.h"
#include "Quay.h"
#include "Math/Vector.h"
#include <cmath>

namespace DockSquad
{
inline constexpr int ActiveLimit(int Sector)
{
    constexpr int Caps[]={5,6,6,6,7,8};
    return Caps[Sector];
}

inline bool Join(int Id,int Live,int Previous,bool Ready,bool LeadDead,float Delay,float Gap)
{
    // After loading, a dead leader has no arrival animation. Its surviving wing must still enter.
    if(!Ready && !LeadDead) return false;
    if(Previous>1 || Live>=ActiveLimit(DockSector(Id)) || Gap>0) return false;
    const float Wait=Id<2*DockLeadCount?.62f+.11f*(DockAnchor(Id)%3):1.78f+.15f*(DockAnchor(Id)%4);
    return Delay>=Wait || (LeadDead && Live<2 && Delay>=.24f);
}

inline constexpr float WarningGap(int Sector)
{
    constexpr float Gap[]={.46f,.38f,.36f,.34f,.31f,.30f};
    return Gap[Sector];
}
inline constexpr bool CanWarn(int Sector,int Busy,bool Conflict,float Gap)
{
    return Gap<=0 && !Conflict && Busy<(Sector<4?2:3);
}

inline constexpr int Flank(int Id)
{
    return ((DockAnchor(Id)&1) != (Id>=2*DockLeadCount))?1:-1;
}

struct FMove
{
    FVector Goal;
    float Hold,Speed;
};
// Consider a firing position in the player's frame. Every leg has a pause, not a continuous orbit.
inline FMove Plan(int Id,int Beat,int Shots,bool Loading,const FVector& Home,const FVector& Eye)
{
    const auto Kind=DockRoster[Id];
    const bool Front=DockFront(Id);
    const double X=Eye.X-Home.X,Y=Eye.Y-Home.Y;
    const double Dist=std::max(1.,std::sqrt(X*X+Y*Y));
    const int Step=(Id+Beat)%4;
    const double Side=Flank(Id)*(Step<2?1.:-1.);
    double Depth=0,Across=0,Lift=0;
    float Hold=1.05f,Speed=384.f;
    if(Kind==EBot::Ray)
    {
        const bool Dive=Step%2==0;
        Across=Side*(Dive?135.:Front?531.:344.);
        Depth=Dive?331.:-127.;
        Lift=Dive?-121.:105.;
        Hold=Dive?.91f:1.26f; Speed=563;
    }
    else if(Kind==EBot::Spire)
    {
        Across=Flank(Id)*(Shots%2?-1.:1.)*(Front?276.:147.);
        Depth=Shots%2?-154.:38.;
        Lift=Shots%2?112.:26.;
        Hold=1.43f; Speed=323;
    }
    else if(Kind==EBot::Heavy)
    {
        Depth=Step==3?-69.:137.+104*Step;
        Across=Side*(Front?232.:133.);
        Lift=Step%2?46.:-71.;
        Hold=1.49f; Speed=218;
    }
    else if(Kind==EBot::Medic)
    {
        Depth=-111.; Across=Side*177.; Lift=Step%2?85.:-22.;
        Hold=1.15f; Speed=293;
    }
    else
    {
        // CRT outriders push on a reload, then break across the sightline.
        Depth=Loading?467.:Step%2?-141.:197.;
        Across=Side*(Loading?89.:Step%2?(Front?393.:265.):151.);
        Lift=Loading?-73.:Step%2?73.:-36.;
        Hold=Loading?.84f:1.12f; Speed=Loading?481.f:382.f;
    }
    Depth=std::min(Depth,std::max(-186.,Dist-322.));
    const double PX=Home.X+(Depth*X-Across*Y)/Dist;
    const double PY=Home.Y+(Depth*Y+Across*X)/Dist;
    const double H=std::clamp(Home.Z+Lift,157.,485.);
    return {{PX,std::clamp(PY,Front?-1055.:-425.,Front?1195.:424.),H},Hold,Speed};
}

template<class Sweep>
FVector Entry(int Id,const FVector& Home,const Sweep& Clear)
{
    for(int k=0;k<3;++k)
    {
        const int Side=k==2?0:k==0?Flank(Id):-Flank(Id);
        const FVector P{Home.X+(Side?126.:0.),Home.Y+Side*(DockFront(Id)?353.:202.),Home.Z+(Side?138.:249.)};
        if(Quay::Inside(P.X,P.Y,P.Z) && (P.X<0 || P.Y<=490) && Clear(Home,P)) return P;
    }
    return Home;
}
}
