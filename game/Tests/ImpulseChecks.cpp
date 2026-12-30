// Math only. No engine, audio device, game executable or world.
#include "Impulse.h"
#include "DockMix.h"
#include "WeaponFX.h"
#include <cstdio>
#include <cstdlib>
#include <set>
#include <vector>

static int Assertions=0;
#define CHECK(X) do { ++Assertions; if(!(X)){std::printf("failure at %d: %s\n",__LINE__,#X);std::exit(1);} }while(false)
static bool Near(float A,float B,float E=.0003f){return std::abs(A-B)<E;}
using DockHammer::FState;
constexpr float Recoil[]={.70f,3.90f,2.65f,.54f,.32f,1.18f,4.30f};
constexpr float Period[]={1.f/9,.55f,.5f,1.f/5.5f,1.f/6,.245f,1.1f};
constexpr int Rates[]={24,30,60,90,120,144,240};
static void Cues()
{
    using namespace DockSFX;
    static_assert(CycleA==158 && CycleB==165 && LastK7==172 && LastP8==173 && ReloadStart==174 && SeatedP8==196 && DentA==197 && LastCue==218);
    std::set<int> Seen;
    for(int k=0;k<7;++k)
    {
        for(bool EmptyNow:{false,true})
        {
            const auto G=DockForge::Reload(k,EmptyNow);
            for(int Id:{G.Release,G.Seat,G.Lock}) Seen.insert(Id);
            for(int n=1;n<=50;++n)
            {
                const int Id=Shot(k,n,EmptyNow);
                const bool Hold=EmptyNow && (k==0 || k==5);
                CHECK(Id==(Hold?(k?173:172):n==1?61+k:(n%2?165:158)+k));
                Seen.insert(Id);
            }
        }
        Seen.insert(Weapon(k,true));
    }
    CHECK(Seen.size()==53);
    for(int Id:Seen)
    {
        CHECK((Id>=61 && Id<=74) || (Id>=158 && Id<=196));
        CHECK(!DockMix::Priority(Id) && DockMix::Gap(Id)==0 && DockMix::Protect(Id)==0);
        CHECK(DockMix::Gain(Id,false,0)==1);
        CHECK(DockMix::Gain(Id,true,1)>.5f && DockMix::Gain(Id,true,1)<DockMix::Gain(Id,true,0));
        if(Id>=158 || Id==65) CHECK(DockMix::FixedPitch(Id));
    }
}
static void Single(int k)
{
    auto F=DockFeel(k);
    for(int Hz:Rates) for(bool Crouch:{false,true}) for(float Aim:{0.f,.5f,1.f})
    for(bool Driven:{false,true}) for(float Pitch:{0.f,87.94f,-88.f,88.f})
    {
        FState R;
        R.Strike(k,1,Recoil[k],F,Aim,Crouch,Driven,.5f);
        FState Base;
        Base.Strike(k,1,Recoil[k],F,0,false,false,.5f);
        CHECK(Near(R.Up,Base.Up*(Crouch?.75f:1.f)*(1-.38f*Aim)*(Driven?DockHammer::Time[k].Drive:1.f)));
        const float Limit=std::min(88.f-Pitch,R.Up);
        float Y=0,P=Pitch;
        for(int i=1;i<=3*Hz;++i)
        {
            const auto D=R.Advance(k,float(i-1)/Hz,float(i)/Hz,P,F);
            P+=D.Pitch;
            Y+=D.Yaw;
            CHECK(std::isfinite(Y) && P>=-88.0001f && P<=88.0001f);
        }
        CHECK(Near(P-Pitch,Limit*(1-F.Recovery)));
        CHECK(Near(Y,R.Side*(1-F.Recovery)));
        CHECK(R.ReturnUp==0 && R.ReturnSide==0);
    }
}
static void Burst(int k)
{
    const auto F=DockFeel(k);
    for(unsigned int seed=0;seed<64;++seed) for(int Hz:Rates)
    {
        const auto G=DockRoll(seed,EGunKind(k),EElement::Kinetic,3);
        FState R;
        float Pitch=0,Yaw=0,T=0,Wait=0;
        int N=0;
        const int Count=G.Automatic()?G.MagSize:std::min(5,G.MagSize);
        float Expected=0;
        const float dt=1.f/Hz;
        for(int i=0;i<Hz*(3+Count*2);++i)
        {
            if(N<Count && Wait<=0)
            {
                CHECK(!N || T>=DockHammer::Time[k].Peak);
                T=0;
                R.Strike(k,++N,G.Recoil,F,0,false,false,0);
                Expected+=R.Up*(1-F.Recovery);
                Wait+=G.Interval;
            }
            const auto Motion=R.Pose(k,T,0);
            CHECK(Motion.Back>=-.00001f && Motion.Back<=1 && std::abs(Motion.Roll)<=3.6f);
            CHECK(Motion.Action>-.00001f && Motion.Action<=1.0001f);
            const auto D=R.Advance(k,T,T+dt,Pitch,F);
            T+=dt;
            Wait-=dt;
            Pitch+=D.Pitch;
            Yaw+=D.Yaw;
            CHECK(std::abs(Yaw)<3 && Pitch<12.f);
            if(N==Count && T>=3) break;
        }
        CHECK(N==Count && Near(Pitch,Expected,.0015f));
        CHECK(!R.ReturnUp && !R.ReturnSide);
        R={};
        const auto D=R.Advance((k+1)%7,1,1.1f,0,F);
        CHECK(D.Pitch==0 && D.Yaw==0 && R.Pose(k,0,0).Back==0);
    }
}
static void Trace(int k,FILE* Out)
{
    // Reproduce the R4 exponential and shared animation with no aim input,
    // bloom, camera shake or random drift. R4 rendered the previous frame's grip.
    const auto F=DockFeel(k);
    FState R,Drive;
    R.Strike(k,1,Recoil[k],F,0,false,false,0);
    Drive.Strike(k,1,Recoil[k],F,0,false,true,0);
    float Pitch=0,Yaw=0,P4=0,Debt=0,Left=Recoil[k]*F.KickScale,Kick=0;
    constexpr int Hz=240;
    for(int i=0;i<=Hz;++i)
    {
        const float T=float(i)/Hz;
        if(i)
        {
            const auto D=R.Advance(k,float(i-1)/Hz,T,Pitch,F);
            Pitch+=D.Pitch;
            Yaw+=D.Yaw;
            const float Rise=Left*(1-std::exp(-80.f/Hz));
            const float Drop=T>.061f?Debt*(1-std::exp(-F.ReturnHz/Hz)):0.f;
            Left-=Rise; Debt+=Rise*F.Recovery-Drop;
            P4+=Rise-Drop;
        }
        const auto P=R.Pose(k,T,0);
        const auto Aim=R.Pose(k,T,1.f);
        const auto D=Drive.Pose(k,T,0);
        CHECK(k!=5 || std::abs(Drive.Pose(k,T,1).Lift)*F.Rise<.44f);
        CHECK(std::abs(Aim.Lift)<=std::abs(P.Lift)*.29f && std::abs(Aim.Roll)<=std::abs(P.Roll)*.18f);
        std::fprintf(Out,"%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n",
            k,T,P4,Kick*F.Rear,Kick*F.Rise,Pitch,Yaw,P.Back*F.Rear,P.Lift*F.Rise,P.Roll,P.Action,Aim.Lift*F.Rise,
            D.Back*F.Rear,D.Lift*F.Rise,D.Roll);
        const float Phase=T/std::clamp(Period[k]*1.22f,.135f,.36f);
        Kick=DockEase(Phase,0,.19f)-1.065f*DockEase(Phase,.19f,.82f)+.065f*DockEase(Phase,.82f,1.f);
    }
}
int main()
{
    Cues();
    FILE* Out=nullptr;
    CHECK(fopen_s(&Out,"Impulse.csv","wt")==0);
    std::fputs("slot,t,r4_pitch,r4_rear,r4_lift,pitch,yaw,rear,lift,roll,action,ads_lift,drive_rear,drive_lift,drive_roll\n",Out);
    std::set<float> Peaks;
    for(int k=0;k<7;++k)
    {
        CHECK(Peaks.insert(DockHammer::Time[k].Peak).second);
        Single(k);
        Burst(k);
        Trace(k,Out);
    }
    CHECK(std::fclose(Out)==0);
    FState A,B;
    for(int k=0;k<7;++k)
    {
        A.Strike(k,1,Recoil[k],DockFeel(k),0,false,false,0);
        B.Strike(k,6,Recoil[k],DockFeel(k),0,false,false,0);
        if(k==0) CHECK(A.Up<B.Up && A.Side>0 && B.Side<0);
        if(k==1) CHECK(A.Pose(k,.227f,0).Action>.99f);
        if(k==2) CHECK(A.Pose(k,.201f,0).Action>.99f);
        if(k==3) CHECK(A.Side>0 && Near(A.Side,-B.Side));
        if(k==4) CHECK(B.Up>A.Up && B.Pose(k,0,0).Back>.7f && Near(B.Pose(k,.4f,0).Back,0));
        if(k==5) CHECK(A.Pose(k,.05f,0).Lift>1.4f);
        if(k==6) CHECK(DockHammer::Travel(k,.04f)<.27f && DockHammer::Travel(k,.15f)>.99f);
    }
    std::printf("%d checks / 53 cues / 2352 single and 3136 burst traces / 24 30 60 90 120 144 240 Hz\n",Assertions);
}
