#pragma once
#include "Arsenal.h"
#include "SpiderRoute.h"
#include <algorithm>
#include <cmath>

namespace DockHit
{
// Pitch lifts the nose along -X. Yaw and roll reverse with the side that was struck.
struct FKnock { float Pitch,Yaw,Roll,Rise,End; };
inline constexpr FKnock Feel[]={
    {-4.4f, 3.7f, 6.4f, .030f,.143f}, // automatic, short shoulder tap
    {-19.f, 5.2f,11.5f, .074f,.333f}, // buckshot caves in the front
    {-8.5f,17.5f, 9.0f, .036f,.298f}, // penetrator twists the housing
    {-3.1f,-2.3f, 2.4f, .024f,.131f}, // interrupter, followed by motor chatter
    { 3.7f, 1.1f,-2.0f, .090f,.262f}, // heat makes the unit curl in
    {-6.8f,-4.8f,10.8f, .045f,.211f}, // short, sideways snap
    {-23.f, 9.0f,18.0f, .099f,.439f}  // blast tips the chassis
};

struct FPose {float Pitch=0,Yaw=0,Roll=0;};
struct FMotion
{
    EGunKind Kind=EGunKind::Carbine;
    float Age=1,Gain=0,Side=1,Scald=0,Shock=0,Length=0,Recovery=0;
    bool Alternate=false;

    void Strike(EGunKind Gun,float Tilt,float Weight)
    {
        Kind=Gun; Age=0; Gain=Weight; Side=Tilt;
        Alternate=!Alternate;
    }
    void Zap(float Duration)
    {
        // Repeated shots must not restart the long overload at its first frame.
        if(Shock<Duration && (Shock<=0 || Duration>Length)) Shock=Length=Duration;
    }
    void Step(float Dt)
    {
        Age=std::min(1.f,Age+Dt);
        Shock=std::max(0.f,Shock-Dt);
        Scald=std::max(0.f,Scald-Dt);
        Recovery=std::max(0.f,Recovery-Dt);
    }
    FPose Pose(float Mass) const
    {
        const auto& K=Feel[int(Kind)];
        const float U=Age<K.Rise?Age/K.Rise:std::max(0.f,(K.End-Age)/(K.End-K.Rise));
        const float Kick=Gain*U*U*(3-2*U);
        float Jerk=0;
        if(Shock>0)
        {
            const float T=Length-Shock;
            const float Pulse=.62f+.38f*std::sin(37.f*T);
            Jerk=std::sin(67.f*T)*Pulse*std::min(1.f,Shock*14)*(Length>.25f?1.f:.61f);
        }
        const float Curl=Scald>0?std::sin(Scald*15.707963f):0.f;
        return {Mass*(Kick*K.Pitch-6*Jerk+5*Curl),Mass*Side*(Kick*K.Yaw+4*Jerk),
                Mass*Side*(Kick*K.Roll+13*Jerk-3*Curl)};
    }
};

// Plan once, then move the actual target, its sights and its weak point together.
// The 12 swept chords have at most 1 cm of error on the highest permitted arc.
struct FThrow
{
    FVector From{0,0,0},To{0,0,0};
    float Time=0,Duration=0,Height=0;
    bool Active() const {return Time<Duration;}
    FVector At(double U) const
    {
        auto P=From+(To-From)*U;
        P.Z+=4*Height*U*(1.-U);
        return P;
    }
    float Tuck() const
    {
        if(!Active()) return 0;
        const float U=Time/Duration;
        return 4*U*(1-U);
    }
    bool Advance(float Dt,FVector& P)
    {
        if(!Active()) return false;
        Time=std::min(Duration,Time+Dt);
        P=At(Time/Duration);
        return !Active();
    }
    template<class Sweep>
    bool Plan(FVector Start,FVector Away,float Force,bool Spider,bool Brood,const Sweep& Clear,const FVector* ReturnLane=nullptr)
    {
        if(Active() || Force<=0) return false;
        const double L=std::hypot(Away.X,Away.Y);
        if(L<.001) return false;
        Force=std::min(1.32f,Force);
        const double R=Brood?19.:Spider?FSpiderRoute::Radius:42.;
        const double Distance=(Brood?168.:238.)*Force;
        From=Start;
        for(double Fraction:{1.,.64,.31,0.})
        {
            To=Start+FVector{Away.X,Away.Y,0}*(Fraction*Distance/L);
            if(Spider || Brood)
            {
                To=DockSpider::Floor(To);
                if(Brood) To.Z=27;
            }
            if(!Quay::Inside(To.X,To.Y,To.Z) || Quay::Pit(To.X,To.Y)) continue;
            if(Brood && (To.X<4840 || To.X>7380 || To.Y< -429 || To.Y>429)) continue;
            if(ReturnLane && !Clear(To,*ReturnLane,R)) continue;
            if(!Clear(Start,To,R) || !Clear(To,To+FVector{0,0,1},R+1.)) continue;
            Height=(Brood?67.f:106.f)*Force*(Fraction==0?.49f:1.f);
            auto A=Start;
            int Chord=1;
            for(;Chord<=12;++Chord)
            {
                const auto B=At(Chord/12.);
                if(!Clear(A,B,R+1.)) break;
                A=B;
            }
            if(Chord!=13) continue;
            Duration=Brood?.40f:.52f;
            Time=0;
            return true;
        }
        return false;
    }
};
}
