#pragma once
#include "Math/Vector.h"
#include "Threat.h"
#include <cmath>

class UStaticMeshComponent;

// Each launched projectile keeps its own aim, lifetime and previous player position.
struct FEnemyShot
{
    UStaticMeshComponent* Mesh=nullptr;
    UStaticMeshComponent* Trim=nullptr;
    FVector Origin{}, Direction{}, PreviousPlayer{};
    EDockPayload Payload=EDockPayload::Plain;
    bool Disc=false, PassedEar=false, Returning=false;
    float Damage=0, TrailIn=0, Turn=0;
    static constexpr double Range=3960.;
    static constexpr double BlastRadius=165., ShearHeight=153., ShearHalfWidth=218.;
    static constexpr float ShearRadius=9.f, TurnTime=.42f;
    double Distance=Range, Limit=Range;

    static constexpr double Speed(bool Saw) { return Saw?1540.:1340.; }
    static constexpr float Radius(bool Saw) { return Saw?42.f:17.f; }
    static double Lead(bool Saw,double DistanceCm,double Wind,EDockPayload Load=EDockPayload::Plain)
    {
        const bool Slag=Load==EDockPayload::Slag;
        const double Offset=(Wind+DistanceCm/Speed(Saw))*(Saw?.72:Slag?.70:.46);
        const double Cap=Saw?.68:Slag?.86:.46;
        return Offset<Cap?Offset:Cap;
    }
    static float Splash(float Power,double Miss)
    {
        return Miss<BlastRadius?Power*.84f*float(1.-Miss/BlastRadius):0.f;
    }
    void Launch(EDockPayload Load,double Aim)
    {
        Payload=Load;
        Returning=PassedEar=false;
        Distance=TrailIn=Turn=0;
        // Limit overshoot on downward shots to keep the pivot above the deck.
        const double Extra=Direction.Z<-.2?54./-Direction.Z:270.;
        const double End=Load==EDockPayload::Slag?Aim:Load==EDockPayload::Return?Aim+Extra:Range;
        Limit=End<Range?End:Range;
    }
    bool Active() const { return Distance<Limit; }
    bool TurnBack()
    {
        if(Payload!=EDockPayload::Return || Active() || Returning) return false;
        Returning=true;
        Turn=TurnTime;
        PassedEar=false;
        Distance=TrailIn=0;
        return true;
    }
    double Advance(double dt)
    {
        if(Turn>0)
        {
            Turn=Turn>dt?Turn-float(dt):0.f;
            return 0.;
        }
        const double Step=Speed(Disc)*dt;
        const double Left=Limit-Distance;
        if(Step<=Left){ Distance+=Step; return 1.; }
        Distance=Limit;
        return Left/Step;
    }

    // First contact along a relative-motion segment with the upright capsule.
    // Both end caps count, and 2 denotes no intersection in the current frame.
    static double Contact(const FVector& A,const FVector& B,double Shaft,double Reach)
    {
        const FVector V=B-A;
        const auto Entry=[&](double Z,double DZ)
        {
            const double C=A.X*A.X+A.Y*A.Y+Z*Z-Reach*Reach;
            if(C<=0) return 0.;
            const double Dot=A.X*V.X+A.Y*V.Y+Z*DZ;
            if(Dot>=0) return 2.;
            const double Delta=Dot*Dot-C*(V.X*V.X+V.Y*V.Y+DZ*DZ);
            if(Delta<0) return 2.;
            const double T=C/(-Dot+std::sqrt(Delta));
            return T<=1.?T:2.;
        };
        double First=Entry(0,0);
        if(std::abs(A.Z+First*V.Z)>Shaft) First=2.;
        const double Head=Entry(A.Z-Shaft,V.Z), Feet=Entry(A.Z+Shaft,V.Z);
        if(Head<First) First=Head;
        return Feet<First?Feet:First;
    }
};
