// Pure distance, projection, reload and sound checks. No engine, map or game instance.
#include "WeaponFX.h"
#include "Ballistics.h"
#include "Handling.h"
#include "DockMix.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

using FSpan=std::pair<float,float>;
static std::vector<FSpan> Marks(EGunKind Gun,float Hit,int Hz,bool Driven)
{
    FMetalFlight F;
    F.Start(Gun,1,Driven);
    std::vector<FSpan> Result;
    const float Stop=std::min(F.Limit,Hit);
    while(F.Distance<Stop)
    {
        const float A=F.Distance;
        const float B=std::min(F.Advance(1.f/Hz),Stop);
        DockForge::Trace(A,B,B==Stop,[&](float L,float R)
        {
            assert(L==(Result.empty()?0:Result.back().second));
            assert(L<R && R<=Stop && R>A && R<=B);
            Result.emplace_back(L,R);
        });
    }
    assert(Result.back().second==Stop);
    return Result;
}

static void CheckLoad(const FGunRoll& Item,int Hz,bool Empty,bool Fast)
{
    FDockWeapon W;
    W.Equip(Item);
    W.Loaded=Empty?0:1;
    const int Slot=int(Item.Kind),Ammo=W.Loaded+W.Reserve;
    FRecycler Cell;
    Cell.BeginReload();
    const float Release=Item.Reload*(1-DockRelease(Slot)),Seat=Item.Reload*(1-DockSeat(Slot));
    const float Rack=Seat-.096f*Item.Reload;
    float Left=Item.Reload;
    int Events=0;
    while(Left>0)
    {
        float T=1-Left/Item.Reload;
        if(Fast && !Cell.Tried && T>=.34f) assert(Cell.Seat(T));
        const float Last=Left;
        Left=std::max(Left-Cell.FeedRate()/Hz,0.f);
        if(Last>Release && Left<=Release) { assert(Events==0); ++Events; }
        if(Last>Seat && Left<=Seat)
        {
            assert(Events==1 && W.Loaded==(Empty?0:1));
            W.Load(); ++Events;
            Cell.Add(Cell.FinishReload(true));
        }
        if(Last>Rack && Left<=Rack) { assert(Events==2 && W.Loaded==Item.MagSize); ++Events; }
        assert(Ammo==W.Loaded+W.Reserve);
        if(Left>Seat) assert(Cell.Level==45 && W.Loaded==(Empty?0:1));
    }
    assert(Events==3 && Cell.Level==(Fast?63:45));
}

// At rest, a spent case should stay in the zoomed 16:9 frustum for at least three
// 24 Hz samples and clear the central aim region. No obstruction or camera motion.
static int CheckPort(int Slot,DockForge::FPort Port)
{
    const float Eye=Slot==5?29.7f:26.f;
    const float Half=std::tan(DockFeel(Slot).FOV*.00872664626f);
    const float Side=.19f*Half/std::tan(60.9f*.00872664626f);
    const float Push=DockForge::CaseImpulse(1,Half);
    assert(DockForge::CaseImpulse(0,Half)==1 && Push>=.5f && Push<=1);
    int Samples=0;
    for(int Hz:{24,30,60,120,240}) for(float Y:{.85f,1.f,1.15f}) for(float Z:{.88f,1.f,1.12f})
    {
        int Frames=0;
        for(int i=0;i<=int(Hz*.15f);++i)
        {
            const float T=float(i)/Hz;
            const float X=.19f*(Eye+Port.Forward)+174*T;
            const float R=Side*Port.Side+Port.Throw*Push*Y*T;
            const float H=Side*Port.Height+Port.Lift*Push*Z*T-490.5f*T*T;
            if(R>=Half*X || std::abs(H)>=.5625f*Half*X) break;
            assert(std::hypot(R,H)>.2f*Half*X);
            ++Frames;
        }
        assert(Frames>=3 && Frames>=Hz*.09f);
        ++Samples;
    }
    return Samples;
}

int main()
{
    int Cases=0;
    int Loads=0,Flights=0,FlashTests=0;
    std::set<int> Models;
    std::set<std::pair<float,float>> Reusable,Optics;
    for(int k=0;k<DockSlots;++k)
    {
        const EGunKind Kind=EGunKind(k);
        const auto Port=DockForge::Extractor(Kind);
        assert(Port.Ejects()==(k<=2 || k==5));
        if(Port.Ejects())
        {
            assert(Port.Side>0 && Port.Forward>0 && Port.Lift>100);
            Cases+=CheckPort(k,Port);
        }
        using namespace DockForge;
        auto Gun=Panel(k,EPart::Frame),Feed=Panel(k,EPart::Magazine),Glass=Panel(k,EPart::Sight);
        assert(Gun.U==Feed.U && Gun.V==Glass.V && Feed.DetailV==Gun.V+.375f);
        assert(Gun.Split==0 && Glass.Split==.5f && Feed.Split==1);
        assert(Gun.U+.25f<=1 && Feed.DetailV+.125f<=1 && Glass.DetailU>=.75f && Glass.DetailU+.125f<=1 && Glass.DetailV+.125f<=1);
        assert(Reusable.emplace(Feed.DetailU,Feed.DetailV).second);
        assert(Optics.emplace(Glass.DetailU,Glass.DetailV).second);
        for(bool Empty:{false,true})
        {
            const auto Foley=Reload(k,Empty);
            for(int Id:{Foley.Release,Foley.Seat,Foley.Lock}) assert(Id>=DockSFX::ReloadStart && Id<=DockSFX::SeatedP8 && !DockMix::Priority(Id));
            assert(Foley.Release==174+3*k && Foley.Seat==175+3*k);
            const bool Retain=!Empty && (k==0 || k==5);
            assert(Foley.Lock==(Retain?(k==0?195:196):176+3*k));
        }
        for(int j=0;j<4;++j)
        {
            const auto G=DockRoll(345+k,Kind,EElement(j),2);
            if(int(G.Element)!=j) continue;
            Models.insert(4*k+j);
            for(bool Driven:{false,true}) for(float Aim:{0.f,.25f,.5f,.75f,1.f})
            {
                const auto FX=Flash(Kind,G.Element,Aim,Driven);
                const auto Tail=TraceStyle(G.Element,Aim);
                if(G.Element==EElement::Kinetic) assert(Tail.Width==1);
                else
                {
                    assert(Tail.Width>.19f && Tail.Width<=1 && Tail.Life>.042f && Tail.Life<=.118f);
                    if(Aim==0) assert(Tail.Width==1);
                    if(Aim==1) assert(Tail.Width<.37f && Tail.Life<.057f);
                    if(Aim>0) assert(Tail.Width<TraceStyle(G.Element,Aim-.25f).Width && Tail.Life<TraceStyle(G.Element,Aim-.25f).Life);
                }
                assert(FX.Radius>0 && FX.Length>0 && FX.Life>1.f/24 && FX.Life<G.Interval);
                if(Aim==1)
                {
                    const float HalfWidth[]={22,14,12,19};
                    const float Bore[]={8.7f,9.1f,8.3f,6.9f,9.8f,5.35f,17.9f};
                    assert(FX.Radius*HalfWidth[j]/.19f<Bore[k]);
                }
                ++FlashTests;
            }
            int Paths=0;
            for(int i=0;i<G.Pellets;++i) if(TracePellet(i,G.Element)) ++Paths;
            assert(Paths==(k==1?(j==1?1:j==0?3:2):1));
        }
        for(int Hz:{24,30,50,60,90,120,144,240})
        {
            for(unsigned Seed=1;Seed<=96;Seed++) for(bool Empty:{false,true}) for(bool Fast:{false,true})
            {
                CheckLoad(DockRoll(Seed,Kind,EElement(Seed%4),3),Hz,Empty,Fast);
                ++Loads;
            }
            if(!Port.Ejects()) continue;
            for(float Hit:{12.f,27.f,85.99f,86.f,86.01f,143.f,238.f,295.f,514.f,621.f,1129.f,3589.f,7400.f,9001.f,13500.f})
                for(bool Driven:{false,true})
                {
                    assert(Marks(Kind,Hit,Hz,Driven)==Marks(Kind,Hit,1,Driven));
                    ++Flights;
                }
        }
    }
    assert(Models.size()==19 && Cases==180);
    assert(DockPistolSlide(1.f,0,0,false,false)==1);
    assert(DockPistolSlide(1.f,0,0,true,true)==0);
    float Prev=1;
    for(int j=1;j<=2000;++j)
    {
        const float T=j/2000.f;
        const float Slide=DockPistolSlide(1.f,T,0,true,T>=DockSeat(5));
        assert(Slide>=0 && Slide<=Prev);
        if(T<DockSeat(5)+.066f) assert(Slide==1);
        if(T>DockSeat(5)+.096f) assert(Slide==0);
        assert(DockPistolSlide(1,T,0,false,true)==0);
        Prev=Slide;
    }
    std::printf("PASS: %zu legal combinations, %d flash profiles, %d swept trails, %d reloads, 2000 slide samples per state, %d ejection paths.\n",Models.size(),FlashTests,Flights,Loads,Cases);
}
