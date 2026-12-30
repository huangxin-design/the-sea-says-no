// Isolated data and geometry checks. No game, renderer, or editor.
#include "Math/Vector.h"
inline FVector operator+(FVector A,FVector B){return {A.X+B.X,A.Y+B.Y,A.Z+B.Z};}
inline FVector operator*(FVector A,double S){return {A.X*S,A.Y*S,A.Z*S};}
#include "Ballistics.h"
#include "HitResponse.h"
#include "DockMix.h"
#include "Breakwater.h"
#include "Tide.h"
#include <cstdio>
#include <set>

#define CHECK(x) do{if(!(x)){std::printf("FAIL %d %s\n",__LINE__,#x);return __LINE__;}}while(false)
int main()
{
    using namespace DockHit;
    static_assert(DockPatrolCount+3+FTide::MaxBrood==DockTargetCount);
    static_assert(DockSFX::DentB==204 && DockSFX::Lift==211 && DockSFX::ContactArc==218);
    for(int i=197;i<=218;++i)
    {
        CHECK(DockMix::FixedPitch(i) && !DockMix::Priority(i) && DockMix::Gap(i)>0);
        CHECK(DockMix::Gain(i,true,1)<.5f);
    }
    int Spans=0,Tests=0;
    for(int gun=0;gun<7;++gun) for(int e=0;e<4;++e)
    {
        auto G=DockRoll(166+gun,EGunKind(gun),EElement(e),1);
        for(double D:{30.,140.,386.,599.,600.,600.001,989.})
        for(int Code=0;Code<=255;++Code)
        {
            FDockSalvo Volley{G};
            int Hits[2]={},Pops[2]={};
            for(int i=0;i<8;++i)
            {
                const int Target=(Code>>i)&1;
                ++Hits[Target];
                Pops[Target]+=Volley.Lift(Target?DockTargetCount-1:0,D);
            }
            for(int i=0;i<2;++i)
                CHECK(Pops[i]==int(G.Kind==EGunKind::Scatter && D<=600 && Hits[i]>=3));
            ++Tests;
        }
    }
    std::printf("spread=%d\n",Tests);
    for(int hz:{10,24,30,60,90,120,144,165,240})
    {
        std::set<int> Unique;
        for(int g=0;g<7;++g)
        {
            FMotion M,N;
            M.Strike(EGunKind(g),1,1); N.Strike(EGunKind(g),-1,1);
            float Maximum=0;
            for(int i=0;i<hz;++i)
            {
                M.Step(1.f/hz); N.Step(1.f/hz);
                auto A=M.Pose(1); auto B=N.Pose(1); auto C=M.Pose(.13f);
                CHECK(A.Yaw==-B.Yaw && A.Roll==-B.Roll && A.Pitch==B.Pitch);
                CHECK(std::abs(C.Pitch)<=std::abs(A.Pitch));
                Maximum=std::max(Maximum,std::abs(A.Pitch));
            }
            CHECK(Maximum>0 && M.Pose(1).Pitch==0);
            Unique.insert(int(Maximum*10000));
        }
        CHECK(Unique.size()==7);
        auto G=DockRoll(17,EGunKind::Tesla,EElement::Arc,0);
        FResidue State;
        FDockDefense HP; HP.Set(EDefense::Core,300,0);
        CHECK(!State.Apply(EElement::Arc,&G) && !State.Apply(EElement::Arc,&G));
        CHECK(State.Apply(EElement::Arc,&G));
        State.SurgeDelay=2.6f;
        FMotion M;
        M.Zap(.62f);
        float Roll=0;
        int Reversals=0;
        for(int i=0;i<hz;++i)
        {
            M.Step(1.f/hz);
            State.Tick(HP,1.f/hz);
            if(i==hz/5 || i==hz/3){M.Zap(.19f);CHECK(!State.Apply(EElement::Arc,&G));}
            const auto P=M.Pose(1);
            CHECK(std::abs(P.Roll)<13.01f && std::abs(P.Pitch)<6.01f);
            if(P.Roll*Roll<0) ++Reversals;
            Roll=P.Roll;
        }
        CHECK((hz<24 || Reversals>=8) && Roll==0 && M.Shock==0);
        for(int Stack=1;Stack<=3;++Stack)
        {
            auto Burner=DockRoll(9,EGunKind::Kiln,EElement::Heat,0);
            Burner.Mods[0]={EAffix::Furnace,0};
            for(auto& Mod:Burner.Mods) Mod.Units=0;
            State=FResidue{}; HP.Set(EDefense::Core,300,0);
            for(int i=0;i<(Stack==3?9:Stack);++i)State.Apply(EElement::Heat,&Burner);
            CHECK(State.Stacks==Stack);
            int Ticks=0;
            for(int i=0;i<4*hz;++i)if(State.Tick(HP,1.f/hz)>0)++Ticks;
            CHECK(Ticks==6 && State.Heat==0 && State.Stacks==0 && HP.HP==300-36*Stack);
        }
        for(bool Crab:{false,true}) for(float Power:{.42f,.816f,1.f,1.14f,1.32f})
        {
            FThrow Path;
            const auto Clear=[](FVector,FVector,double){return true;};
            FVector Pos{5560,0,Crab?27.:40.5};
            CHECK(Path.Plan(Pos,{3,4,-.1},Power,!Crab,Crab,Clear));
            CHECK(!Path.Plan(Pos,{-1,0,0},Power,!Crab,Crab,Clear));
            CHECK(Path.Tuck()==0);
            int Landed=0;
            for(int i=0;i<hz;++i)
            {
                Landed+=Path.Advance(1.f/hz,Pos);
                CHECK(Path.Tuck()>=0 && Path.Tuck()<=1.00001f);
                CHECK(Quay::Inside(Pos.X,Pos.Y,Pos.Z));
            }
            CHECK(Landed==1 && !Path.Active() && DockSpider::DistanceSq(Path.To,Pos)<.0001);
            CHECK(std::abs(std::hypot(Pos.X-5560.,Pos.Y)-(Crab?168.:238.)*Power)<.01);
            ++Spans;
        }
    }
    FThrow Path;
    const FVector P{1200,0,40.5};
    auto Block=[](FVector,FVector,double){return false;};
    CHECK(!Path.Plan(P,{1,0,0},1,true,false,Block) && !Path.Active());
    std::printf("poses=7 rates=9 flight=%d fire_ticks=6 arc=3\n",Spans);
    for(int i=0;i<7;++i)
    {
        FMotion Hit;
        Hit.Strike(EGunKind(i),1,1);
        if(i==3)Hit.Zap(.62f);
        for(int frame=0;frame<=180;++frame)
        {
            if(i==4 && frame==96)Hit.Scald=.2f;
            const auto R=Hit.Pose(1);
            std::printf("POSE %d %d %.5f %.5f %.5f\n",i,frame,R.Pitch,R.Yaw,R.Roll);
            Hit.Step(1.f/240);
        }
    }
    return 0;
}
