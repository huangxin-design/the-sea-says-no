#pragma once
#include "Math/Vector.h"
#include "Quay.h"
#include <algorithm>
#include <cmath>

namespace DockSpider
{
#include "SpiderRoute.inl"

inline double DistanceSq(const FVector& A,const FVector& B)
{
    const auto D=A-B;
    return D.X*D.X+D.Y*D.Y+D.Z*D.Z;
}

// These are the two 1:4 ramps and raised warehouse deck in SM_Run_Pier.
inline FVector Floor(FVector P)
{
    if(P.X<0)
    {
        P.X=std::max(P.X,-11819.);
        P.Y=std::clamp(P.Y,-2187.,2020.);
        P.Z=40.5+Quay::Height(P.X,P.Y);
        return P;
    }
    P.X=std::min(P.X,8518.);
    P.Y=std::clamp(P.Y,-1180.,562.);
    P.Z=40.5+(P.Y< -620 ? std::clamp(std::min(P.X-600.,3700.-P.X)*.25,0.,200.) : 0.);
    return P;
}

inline FVector Node(int Index)
{
    return Floor({double(X0+Index%Cols*Step),double(Y0+Index/Cols*Step),0.});
}
}

struct FSpiderRoute
{
    static constexpr float Radius=32.f,Height=81.f;
    FVector Via{0.,0.,0.},LastGoal{0.,0.,0.};
    unsigned Mask=0;
    float Retry=0;

    template<class Sweep>
    static bool Walk(FVector A,const FVector& B,const Sweep& Clear)
    {
        if(A.X<0 || B.X<0)
        {
            const int Direction=A.X<B.X ? 1 : -1;
            for(int i=0;i<3;++i)
            {
                const auto& Bank=Quay::Banks[Direction>0?i:2-i];
                if(std::max(A.X,B.X)<Bank.Low || std::min(A.X,B.X)>Bank.High ||
                   std::max(A.Y,B.Y)<Bank.Left || std::min(A.Y,B.Y)>Bank.Right) continue;
                for(int Edge:{Bank.Left,Bank.Right})
                {
                    if((A.Y-Edge)*(B.Y-Edge)>=0) continue;
                    if(Bank.Height(A.X+(B.X-A.X)*(Edge-A.Y)/(B.Y-A.Y))>0.) return false;
                }
                const int Cuts[]={Bank.Low,Bank.Rise,Bank.Drop,Bank.High};
                for(int j=0;j<4;++j)
                {
                    const double X=Cuts[Direction>0?j:3-j];
                    if((X-A.X)*Direction<=0 || (B.X-X)*Direction<=0) continue;
                    const auto P=DockSpider::Floor(A+(B-A)*((X-A.X)/(B.X-A.X)));
                    if(!Clear(A,P,Radius)) return false;
                    A=P;
                }
            }
        }
        if((A.X>0 || B.X>0) && (A.Y< -620 || B.Y< -620))
        {
            if((A.Y< -620)!=(B.Y< -620))
            {
                const double Cross=A.X+(B.X-A.X)*((-620.-A.Y)/(B.Y-A.Y));
                if(Cross>600 && Cross<3700) return false; // no climbing the side rail
            }
            // Trace along the surface, not through the crest of the ramp.
            const int Direction=A.X<B.X ? 1 : -1;
            constexpr double Cuts[]={600,1400,2900,3700};
            for(int i=0;i<4;++i)
            {
                const double X=Cuts[Direction>0 ? i : 3-i];
                if((X-A.X)*Direction<=0 || (B.X-X)*Direction<=0) continue;
                const auto P=DockSpider::Floor(A+(B-A)*((X-A.X)/(B.X-A.X)));
                if(!Clear(A,P,Radius)) return false;
                A=P;
            }
        }
        return Clear(A,B,Radius);
    }

    template<class Sweep>
    static bool CanLeap(const FVector& A,FVector& B,const Sweep& Clear)
    {
        auto Prev=A;
        B=DockSpider::Floor(B);
        if(Quay::Pit(B.X,B.Y)) return false;
        // Maximum in-game step is .10 s / .40 s. All finer chords lie
        // within Height/16 (5.07 cm) of these four swept segments.
        for(int i=1;i<=4;++i)
        {
            const double T=i*.25;
            auto P=A+(B-A)*T;
            P.Z+=4*T*(1-T)*Height;
            if(!Clear(Prev,P,Radius+6.f)) return false;
            Prev=P;
        }
        return true;
    }

    template<class Sweep>
    static FVector Settle(const FVector& P,const FVector& Takeoff,const Sweep& Clear)
    {
        // If a leap is interrupted above cover, retreat toward its proven start
        // until there is room to drop to the floor on this side of the wall.
        for(int i=0;i<12;++i)
        {
            const auto Candidate=DockSpider::Floor(P+(Takeoff-P)*(i/12.));
            if(!Quay::Pit(Candidate.X,Candidate.Y) && Clear(P,Candidate,Radius) && Clear(Candidate,Candidate+FVector{0.,0.,1.},Radius+1.f))
                return Candidate;
        }
        return Takeoff;
    }

    template<class Sweep>
    static FVector Detour(const FVector& A,const FVector& B,unsigned Live,const Sweep& Clear)
    {
        using namespace DockSpider;
        constexpr int Count=Rows*Cols;
        static_assert(Count<32767);
        // -1 unseen, -2 solid. The same scratch queue stores the reverse path.
        short Prev[Count],Queue[Count];
        std::fill_n(Prev,Count,short(-1));
        for(const auto& R:Rects) if(!R[4] || (Live&R[4]))
            for(int Y=R[1];Y<=R[3];++Y)
                std::fill_n(Prev+Y*Cols+R[0],R[2]-R[0]+1,short(-2));
        const int X=int((A.X-X0)/Step+.5),Y=int((A.Y-Y0)/Step+.5);
        int Seed=-1;
        double BestSq=1.e12;
        for(int j=std::max(0,Y-2);j<=std::min(Rows-1,Y+2);++j)
            for(int i=std::max(0,X-2);i<=std::min(Cols-1,X+2);++i)
            {
                const int Id=j*Cols+i;
                if(Prev[Id]!=-1) continue;
                const double Sq=DistanceSq(Node(Id),A);
                if(Sq<BestSq && (Sq<.01 || Walk(A,Node(Id),Clear))) {Seed=Id;BestSq=Sq;}
            }
        if(Seed<0) return A;

        Queue[0]=Prev[Seed]=short(Seed);
        int Tail=1,Best=Seed;
        BestSq=DistanceSq(Node(Seed),B);
        for(int Head=0;Head<Tail;++Head)
        {
            const int Id=Queue[Head];
            const double Sq=DistanceSq(Node(Id),B);
            if(Sq<BestSq)
            {
                Best=Id;BestSq=Sq;
                if(Sq<=Step*Step*.25) break;
            }
            auto Visit=[&](int N)
            {
                if(Prev[N]==-1) {Prev[N]=short(Id);Queue[Tail++]=short(N);}
            };
            if(Id%Cols>0) Visit(Id-1);
            if(Id%Cols<Cols-1) Visit(Id+1);
            if(Id>=Cols) Visit(Id-Cols);
            if(Id<Count-Cols) Visit(Id+Cols);
        }
        int N=0;
        for(int I=Best;I!=Seed;I=Prev[I]) Queue[N++]=short(I);
        for(int I=std::max(0,N-8);I<N;++I)
            if(Walk(A,Node(Queue[I]),Clear)) return Node(Queue[I]);
        return Node(Seed);
    }

    template<class Sweep>
    FVector Advance(const FVector& A,const FVector& Target,unsigned Live,float Speed,float Dt,const Sweep& Clear)
    {
        using namespace DockSpider;
        const auto B=Floor(Target);
        const bool Direct=Walk(A,B,Clear);
        if(Direct) {Via.Z=0;Retry=0;}
        else
        {
            Retry-=Dt;
            if(Live!=Mask || DistanceSq(LastGoal,B)>160.*160.) {Via.Z=0;Retry=0;}
            if(!Via.Z || DistanceSq(A,Via)<.1)
            {
                if(Retry>0) return A;
                Via=Detour(A,B,Live,Clear);
                LastGoal=B;Mask=Live;
                if(DistanceSq(A,Via)<.1) {Retry=.24f;return A;}
            }
        }
        const auto Dest=Direct?B:Via;
        const double Length=std::sqrt(DistanceSq(A,Dest));
        const double Remaining=Length-(Direct?76.:0.);
        if(Remaining<=0) return A;
        const auto P=Floor(A+(Dest-A)*(std::min(Remaining,double(Speed*Dt))/Length));
        if(!Walk(A,P,Clear)) {Via.Z=0;Retry=.12f;return A;}
        return P;
    }
};