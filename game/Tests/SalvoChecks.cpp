// The isolated cannon and deck clocks in StepBoss -> StepDrones order.
// Steady line of sight, undisturbed mine, no phase change or external stun.
#include "Tide.h"
#include "Breakwater.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main()
{
    int Positions=0;
    for(auto Move:{ESeaMove::Cutter,ESeaMove::Breaker})
    {
        FTide W; W.Move=Move;
        for(int X:{4680,4731,4736,4780,6500,8220,8264,8269,8270})
        for(int Y=-700;Y<=700;++Y)
        {
            const int Margin=Move==ESeaMove::Breaker?49:44;
            const bool InLane=X>=4780-Margin && X<=8220+Margin && Y>=-585 && Y<=585;
            W.Hit=false;
            const float Due=W.ETA(X,Y);
            assert((Due>0)==InLane);
            if(InLane) assert(W.Crossed(Due-.01f,Due+.01f,float(Y),float(Y)));
            W.Hit=true;
            assert(W.ETA(X,Y)<0);
            ++Positions;
        }
    }
    std::printf("sweep warning samples=%d\n",Positions);
    for(int Phase=1;Phase<=3;++Phase)
    {
        int Tests=0,Conflict=0,Hidden=0,Cancelled=0,Shots=0,Salvos=0,Specials=0;
        FBreakwater B;
        B.Awake=true;
        B.Cleared=Phase-1;
        for(int Hz:{10,15,24,30,45,60,75,90,120,144,165,240})
        for(int Jitter=0;Jitter<=12;++Jitter)
        for(float Delay:{0.f,.55f,1.6f})
        {
            ++Tests;
            const float Dt=1.f/Hz;
            FTide Water;
            float Wind=0,Gap=.41f+.13f*(B.Target()-DockPatrolCount)+Delay;
            struct {float Left=0;} Marks[3];
            bool Overlap=false;
            int Fired=0,Wide=0,Lines=0;
            for(int Frame=0;Frame<60*Hz;++Frame)
            {
                const auto Start=Water.Schedule(Phase,Dt,FTide::Marked(Marks),Wind>0);
                if(Start==ESeaMove::Nest) Gap=std::max(Gap,.67f);
                if(Start==ESeaMove::Barrage)
                {
                    for(int i=0;i<B.Locks();++i) Marks[i].Left=B.Fuse()+i*.39f;
                    ++Lines;
                }
                if(Water.Busy() && (Water.Time+=Dt)>=Water.Duration())
                {
                    Water.Stop(B.Rage()?.86f:1.42f);
                    Gap=.41f;
                    ++Wide;
                }
                for(auto& M:Marks) if(M.Left>0) M.Left-=Dt;
                const bool Signed=FTide::Marked(Marks);
                Gap-=Water.Busy()?0:Dt;
                if(Water.Busy() || Signed)
                {
                    if(Wind>0) { ++Cancelled; Overlap=true; }
                    Wind=0;
                    continue;
                }
                if(Wind<=0 && Gap<=0) Wind=B.Windup();
                if(Wind<=0) continue;
                if(Signed) Overlap=true;
                Wind=std::max(0.f,Wind-Dt);
                if(Wind<=0)
                {
                    if(Signed) ++Hidden;
                    ++Fired;
                    Gap=B.Interval()+.02f*Jitter;
                }
            }
            assert(Fired>=8 && Wide>=4 && (Phase==1?Lines==0:Lines>=4));
            Shots+=Fired; Specials+=Wide; Salvos+=Lines; Conflict+=Overlap;
        }
        std::printf("phase=%d trials=%d conflicts=%d hidden=%d cancelled=%d shots=%d specials=%d barrages=%d\n",
                    Phase,Tests,Conflict,Hidden,Cancelled,Shots,Specials,Salvos);
        assert(!Conflict && !Hidden && !Cancelled);
    }
}
