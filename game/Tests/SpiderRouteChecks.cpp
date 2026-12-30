// Independent geometry test. Run Tests/SpiderRouteBake.py --hulls hulls.txt,
// then compile with /std:c++20 /ITests/EnemyShot /ISource/Dock07Run, no UE.
#include "Math/Vector.h"
inline FVector operator+(FVector A,FVector B) {return {A.X+B.X,A.Y+B.Y,A.Z+B.Z};}
inline FVector operator*(FVector A,double S) {return {A.X*S,A.Y*S,A.Z*S};}
#include "SpiderRoute.h"
#include "Tide.h"
#include "Squad.h"
#include "HitResponse.h"
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
#include <random>

using namespace DockSpider;
#define CHECK(F) do{if(!(F)){std::printf("FAILED line %d %s\n",__LINE__,#F);return __LINE__;}}while(false)
struct Plane {double X,Y,Z,H;};
struct Hull
{
    unsigned Bit;
    std::vector<Plane> Planes;
    bool Hits(const FVector& A,const FVector& D,double R) const
    {
        double Enter=0,Exit=1;
        for(auto P:Planes)
        {
            const double Dist=P.H+R-P.X*A.X-P.Y*A.Y-P.Z*A.Z;
            const double Rate=P.X*D.X+P.Y*D.Y+P.Z*D.Z;
            if(Rate>1.e-9) Exit=std::min(Exit,Dist/Rate);
            else if(Rate< -1.e-9) Enter=std::max(Enter,Dist/Rate);
            else if(Dist<0) return false;
            if(Enter>Exit) return false;
        }
        return true;
    }
};
std::vector<Hull> Hulls;
constexpr unsigned Initial=175;
struct World
{
    unsigned Live=Initial;
    bool operator()(const FVector& A,const FVector& B,double R) const
    {
        for(const auto& H:Hulls)
            if((!H.Bit || (H.Bit&Live)) && H.Hits(A,B-A,R)) return false;
        return true;
    }
};
bool InRange(FVector A,FVector B,const World& Map)
{
    B.Z+=96.-40.5; // actual player capsule centre above the same floor
    return std::hypot(A.X-B.X,A.Y-B.Y)<=124. && std::abs(A.Z-B.Z)<180. && Map(A,B,0);
}

// Before 056, a spider tried forward+bias, forward and two side steps.
bool OldGround(FVector A,FVector B,int Side)
{
    World Map;
    for(int I=0;I<60*26;++I)
    {
        if(InRange(A,B,Map)) return true;
        FVector To=B-A;
        To.Z=0;
        const double Dist=std::hypot(To.X,To.Y);
        if(Dist<=117) return false;
        To=To*(1/Dist);
        const FVector Across{-To.Y*Side,To.X*Side,0};
        for(const auto D:{To+Across*(Dist<420?0.:.33),To,Across,Across*(-1.)})
        {
            auto P=A+D*(382./60/std::hypot(D.X,D.Y));
            P.Z=40.5;
            if(P.X<72 || P.X>7070 || std::abs(P.Y)>433 || !Map(A,P,32)) continue;
            A=P;break;
        }
    }
    return false;
}

// Sample stationary players on the flat boss deck. Sweep through both states of its capacitor.
int BroodPaths()
{
    constexpr FVector Return{6650,378,27};
    int Total=0;
    for(unsigned Active:{Initial,Initial&~128u})
    {
        const World Clear{Active};
        for(int X=5380;X<=7380;X+=50) for(int Y=-400;Y<=400;Y+=50)
        {
            const FVector Self{double(X),double(Y),96};
            if(!Clear(Self,Self+FVector{0,0,-61},34)) continue;
            for(int i:{0,1,2})
            {
                const bool Carry=i==1;
                const double Start=std::clamp(Self.X+(Carry?342:i==2?470:-309),5270.,7005.);
                FVector A{};
                for(double Offset:{0.,-127.,148.,-242.,283.,6712.-Start})
                {
                    const FVector P{Start+Offset,Carry?-322.:i==2?-115.:328.,27};
                    const auto Foot=Floor(P);
                    if(!Clear(P,P+FVector{0,0,20},24) || !Clear(P+FVector{0,0,85},P,0)) continue;
                    if(Carry ? !Clear(P,Return,19) : !Clear(Foot,Foot+FVector{0,0,1},FSpiderRoute::Radius)) continue;
                    A=P;break;
                }
                CHECK(A.X>0);
                const auto B=Carry?Return:Self;
                FSpiderRoute Route;
                bool Ready=false;
                constexpr float Dt=1.f/30;
                for(float T=FCrabClock::Landing;T<FCrabClock::Endurance;T+=Dt)
                {
                    const auto Range=std::hypot(B.X-A.X,B.Y-A.Y);
                    if(Range<(Carry?77:i==2?148:124) && (Carry || Clear(A,B,0))) {Ready=true;break;}
                    auto P=Carry?A+(B-A)*(152.*Dt/Range):Route.Advance(Floor(A),B,Active,262,Dt,Clear);
                    P.Z=27;
                    CHECK(Clear(A,P,19));
                    A=P;
                }
                CHECK(Ready);
                ++Total;
            }
        }
    }
    std::printf("Brood: %d clear red, repair and frost approaches at 30 Hz\n",Total);
    CHECK(Total==3762);
    return 0;
}

int main(int argc,char** argv)
{
    std::ifstream Input(argc>1?argv[1]:"hulls.txt");
    int Count=0;
    Input>>Count;
    CHECK(Count==322);
    Hulls.resize(Count);
    for(auto& H:Hulls)
    {
        int N=0;
        std::string Name;
        Input>>Name>>H.Bit>>N;
        H.Planes.resize(N);
        for(auto& P:H.Planes) Input>>P.X>>P.Y>>P.Z>>P.H;
        CHECK(Input && N>=6);
    }
    int Entries=0,ClearMoves=0,Plans=0;
    for(int i=DockLeadCount;i<DockPatrolCount;++i)
    {
        const auto& Slot=DockWings[i-DockLeadCount];
        const bool Spider=Slot.Kind==EBot::Spider;
        const FVector Home{double(Slot.X),double(Slot.Y),double(Slot.Z)};
        const double Radius=Spider?34.:Slot.Kind==EBot::Heavy?72.:49.;
        auto Clear=[&](FVector P,FVector Q){return World{Initial}(P,Q,Radius);};
        CHECK(Clear(Home,Home) && !Quay::Pit(Home.X,Home.Y));
        if(Spider) continue;
        const auto Entry=DockSquad::Entry(i,Home,Clear);
        CHECK(DistanceSq(Entry,Home)>10000 && Clear(Home,Entry));
        ++Entries;
        int Moved=0;
        for(int k=0;k<8;++k)
        {
            const auto A=DockSquad::Plan(i,k,k,k>3,Home,{Home.X-1235,0,165});
            CHECK(A.Speed>=200 && A.Speed<=600 && A.Hold>.8f && A.Hold<1.6f);
            const auto B=A.Goal;
            if(Quay::Inside(B.X,B.Y,B.Z) && !Quay::Pit(B.X,B.Y) && Clear(Home,B)) ++Moved;
            ++Plans;
        }
        if(!Moved) std::printf("no clear leg for %d\n",i);
        CHECK(Moved>0);
        ClearMoves+=Moved;
    }
    std::printf("wing starts=44 fly-ins=%d clear legs=%d of %d proposed\n",Entries,ClearMoves,Plans);
    int Throws=0,Shortened=0,Refused=0;
    for(unsigned Active:{Initial,0u})
    {
        const World W{Active};
        for(int X=-11500;X<7700;X+=374) for(int Y=-1280;Y<1650;Y+=231)
        for(int Type=0;Type<3;++Type)
        {
            const bool Brood=Type==2,Spider=Type==1;
            auto Start=Floor({double(X),double(Y),0});
            if(Brood)
            {
                if(X<4840 || X>7380 || std::abs(Y)>429) continue;
                Start.Z=27;
            }
            if(!Spider && !Brood) Start.Z+=143.;
            const double Radius=Brood?19.:Spider?32.:42.;
            if(!Quay::Inside(Start.X,Start.Y,Start.Z) || Quay::Pit(X,Y) || !W(Start,Start,Radius+1)) continue;
            for(double Angle:{0.,.69,1.58,2.79,3.14,4.75})
            {
                DockHit::FThrow Path;
                if(!Path.Plan(Start,{std::cos(Angle),std::sin(Angle),.14},1.32f,Spider,Brood,W))
                {++Refused; CHECK(!Path.Active()); continue;}
                if(std::hypot(Start.X-Path.To.X,Start.Y-Path.To.Y)<(Brood?210.:300.))++Shortened;
                CHECK(Quay::Inside(Path.To.X,Path.To.Y,Path.To.Z) && !Quay::Pit(Path.To.X,Path.To.Y));
                if(Spider) CHECK(DistanceSq(Path.To,Floor(Path.To))<.001);
                if(Brood) CHECK(Path.To.Z==27 && std::abs(Path.To.Y)<=429);
                FVector Last=Start;
                for(int j=1;j<=37;++j)
                {
                    const auto Next=Path.At(j/37.);
                    CHECK(W(Last,Next,Radius));
                    Last=Next;
                }
                ++Throws;
            }
        }
    }
    std::printf("swept arcs %d shortened %d refused %d\n",Throws,Shortened,Refused);
    CHECK(Throws>1500 && Shortened>0);
    World Map;
    int Edges=0;
    for(unsigned Active:{Initial,0u})
    {
        World W{Active};
        bool Solid[Rows*Cols]={};
        for(const auto& R:Rects) if(!R[4] || (Active&R[4]))
            for(int Y=R[1];Y<=R[3];++Y)
                for(int X=R[0];X<=R[2];++X) Solid[Y*Cols+X]=true;
        for(int Id=0;Id<Rows*Cols;++Id) if(!Solid[Id])
        {
            CHECK(W(Node(Id),Node(Id),37));
            for(int J:{Id+1,Id+Cols})
            {
                if(J>=Rows*Cols || (J==Id+1 && J%Cols==0) || Solid[J]) continue;
                CHECK(FSpiderRoute::Walk(Node(Id),Node(J),W));
                CHECK(W(Node(Id),Node(J),33));
                ++Edges;
            }
        }
    }
    std::printf("edges %d clear\n",Edges);
    const FVector A{4560,-244,40.5},B{5060,-244,40.5},Gap{4772,-244,40.5};
    CHECK(Map(Gap,Gap,27) && !Map(Gap,Gap,32));
    const auto Rescue=FSpiderRoute::Settle(Gap,A,Map);
    CHECK(Map(Rescue,Rescue,32));
    auto Land=B;
    CHECK(!FSpiderRoute::CanLeap(A,Land,Map));
    CHECK(FSpiderRoute::CanLeap(A,Land,World{Initial&~2u}));
    CHECK(!FSpiderRoute::Walk(A,B,Map));
    CHECK(FSpiderRoute::Walk(A,B,World{Initial&~2u}));
    // The same shortcut becomes clear when its individual blocker goes away.
    struct Gate {unsigned Bit; FVector P,Q;};
    for(const auto G:std::vector<Gate>{
        {1,{2600,-690,0},{3000,-690,0}},{2,A,B},{4,{490,160,0},{750,160,0}},
        {8,{2235,245,0},{2435,245,0}},{32,{3890,330,0},{4090,330,0}},
        {128,{5598,189,0},{5798,189,0}}})
    {
        const auto P=Floor(G.P),Q=Floor(G.Q);
        CHECK(!FSpiderRoute::Walk(P,Q,Map));
        CHECK(FSpiderRoute::Walk(P,Q,World{Initial&~G.Bit}));
    }
    std::printf("reopened 6 blockers and leap/settle checks pass\n");
    const FVector Spawn[]={{3810,81,41},{5100,-75,41}};
    const FVector Targets[]={{110,-118,0},{510,160,0},{1920,-245,0},{2759,-827,0},
        {2510,-1017,0},{3100,-1080,0},{4560,-244,0},{5060,-244,0},{4370,117,0},
        {6570,-121,0},{6694,423,0},{4300,541,0},{4015,-721,0},{3717,18,0}};
    int Attempts=0,Misses=0,OldMisses=0,OldCases=0;
    auto Run=[&](FVector From,FVector Goal,int Fps,float Speed,unsigned Live,bool Remove=false)
    {
        World W{Live};
        FSpiderRoute Route;
        auto Pos=From;
        ++Attempts;
        for(int I=0;I<Fps*(From.X<0?46:26);++I)
        {
            if(Remove && I==Fps/5) W.Live=0;
            if(InRange(Pos,Goal,W)) return;
            const auto Prev=Pos;
            Pos=Route.Advance(Pos,Goal,W.Live,Speed,1.f/Fps,W);
            if(!W(Pos,Pos,32) || !FSpiderRoute::Walk(Prev,Pos,W))
            {
                std::printf("Collision at %.1f %.1f %.1f\n",Pos.X,Pos.Y,Pos.Z);break;
            }
        }
        ++Misses;
        if(Misses<=8) std::printf("stuck %dHz mask %u: %.0f %.0f -> %.0f %.0f ends %.1f %.1f %.1f\n",
            Fps,Live,From.X,From.Y,Goal.X,Goal.Y,Pos.X,Pos.Y,Pos.Z);
    };
    for(int I=0;I<2;++I)
    {
        CHECK(Map(Spawn[I],Spawn[I],37));
        for(auto T:Targets)
        {
            const auto G=Floor(T);
            CHECK(Map(G,G,34));
            ++OldCases;
            if(!OldGround(Spawn[I],G,I?-1:1)) ++OldMisses;
            for(int Fps:{10,30,60,120})
                for(float Speed:{520.f,650.f})
                    Run(Spawn[I],G,Fps,Speed,Initial);
        }
    }
    int CrawlerRoutes=0;
    for(const auto& Slot:DockWings)
    {
        if(Slot.Kind!=EBot::Spider) continue;
        const FVector Point{double(Slot.X),double(Slot.Y),double(Slot.Z)};
        const FVector Goal=Floor({Slot.X< -8250?-11552.:Slot.X< -3900?-8160.:Slot.X<0?-3880.:
            Slot.X<3000?118.:Slot.X<4900?3034.:4571.,Slot.X< -8250?-118.:0.,0.});
        CHECK(Map(Goal,Goal,34));
        for(int Fps:{10,30,60,120}) for(float Speed:{520.f,606.f,650.f})
        {
            Run(Point,Goal,Fps,Speed,Initial);
            ++CrawlerRoutes;
        }
    }
    CHECK(!Misses && CrawlerRoutes==132);
    std::printf("wing crawlers=%d blocked=%d\n",CrawlerRoutes,Misses);
    Run(A,B,60,520,Initial,true);
    std::mt19937 Random(5607);
    for(int I=0;I<2000;++I)
    {
        const unsigned Live=Random()&Initial;
        auto Point=[&]()
        {
            FVector P{};
            do P=Floor({74.+Random()%8440,-1180.+Random()%1743,0}); while(!World{Live}(P,P,34));
            return P;
        };
        const auto Start=Point(),Target=Point();
        Run(Start,Target,I%2?12:40,I%2?520.f:650.f,Live);
    }

    // Both banks, the crossing and the two new pursuit starts, including recovery through the old gate.
    const int Earlier=Attempts;
    for(auto At:std::vector<FVector>{{-8980,131,41},{-2510,-28,41}})
    {
        CHECK(Map(At,At,37));
        for(auto T:std::vector<FVector>{{-11552,-118,0},{-10474,-1360,0},{-8650,763,0},
            {-7590,-990,0},{-6090,-490,0},{-6172,-1311,0},{-6636,1759,0},{-5603,761,0},
            {-3959,147,0},{-2170,-1440,0},{-873,611,0},{-151,-67,0},{306,93,0}})
        {
            const auto Goal=Floor(T);
            CHECK(Map(Goal,Goal,34));
            for(int fps:{12,30,90}) Run(At,Goal,fps,520,Initial);
        }
    }
    for(int I=0;I<400;++I)
    {
        auto Point=[&](){
            FVector P{};
            do P=Floor({-11725.+Random()%11634,-1713.+Random()%2923,0});
            while(Quay::Pit(P.X,P.Y) || !Map(P,P,36));
            return P;
        };
        const auto A0=Point(),B0=Point();
        Run(A0,B0,18,520.f,Initial);
    }
    std::printf("frontage chases %d\n",Attempts-Earlier);
    int Moving=0;
    for(const auto& Lane:std::vector<std::pair<FVector,FVector>>{
        {{1260,-25,0},{3350,-25,0}},{{1560,-875,0},{2600,-875,0}},
        {{200,-140,0},{200,300,0}},{{4500,-360,0},{4500,100,0}},{{5150,-30,0},{6000,-30,0}}})
    {
        const FVector First=Floor(Lane.first),Last=Floor(Lane.second);
        CHECK(Map(First,Last,34));
        for(auto Pos0:Spawn) for(int Fps:{10,60})
        {
            auto Pos=Pos0;
            FSpiderRoute Route;
            bool Caught=false;
            for(int I=0;I<26*Fps;++I)
            {
                const double Phase=std::fmod(I*320./Fps/std::sqrt(DistanceSq(First,Last)),2.);
                const auto Goal=First+(Last-First)*(1-std::abs(Phase-1.));
                if(InRange(Pos,Goal,Map)) {Caught=true;break;}
                const auto Prev=Pos;
                Pos=Route.Advance(Pos,Goal,Initial,520,1.f/Fps,Map);
                CHECK(FSpiderRoute::Walk(Prev,Pos,Map));
            }
            CHECK(Caught);
            ++Moving;
        }
    }
    int Approved=0,Denied=0,Interrupted=0;
    for(int I=0;I<4000;++I)
    {
        const auto Start=Floor({74.+Random()%8440,-1180.+Random()%1743,0});
        auto Goal=Floor(Start+FVector{double(Random()%1201)-600,double(Random()%1201)-600,0});
        if(!Map(Start,Start,33) || DistanceSq(Start,Goal)>789.*789.) continue;
        if(!FSpiderRoute::CanLeap(Start,Goal,Map)) {++Denied;continue;}
        ++Approved;
        for(double Dt:{.25,.18,.081,.04})
        {
            auto Prev=Start;
            for(double T=Dt;T<1+Dt;T+=Dt)
            {
                const double U=std::min(T,1.);
                auto P=Start+(Goal-Start)*U;
                P.Z+=4*U*(1-U)*FSpiderRoute::Height;
                CHECK(Map(Prev,P,32));
                const auto Result=FSpiderRoute::Settle(P,Start,Map);
                CHECK(Map(Result,Result,32));
                if(U>=1) CHECK(DistanceSq(Result,Goal)<.001);
                else ++Interrupted;
                Prev=P;
            }
        }
    }
    std::printf("moving %d permitted %d blocked %d interrupted %d\n",Moving,Approved,Denied,Interrupted);
    CHECK(Approved>500 && Denied>100);
    std::printf("attempts %d failed %d old_stuck %d old_total %d\n",Attempts,Misses,OldMisses,OldCases);
    CHECK(!Misses && OldMisses>0);
    return BroodPaths();
}
