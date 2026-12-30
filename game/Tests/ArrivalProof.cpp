// Original 22 anchor gates only. Wing arrivals are checked separately. No engine, clock or gameplay loop.
#include "Squad.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
// Advance only the admission arithmetic. Cover nonsequential kills and continuation
// records where either wing, or both, outlived the original leader.
static void Wings()
{
    static_assert(DockPatrolCount==66 && DockLeadCount==22);
    constexpr int Expected[]={9,9,9,9,15,15};
    int Counts[6]={},Peak[6]={};
    FDockTargets Unique;
    for(int n=0;n<66;++n)
    {
        int i=DockOrder(n);
        assert(i>=0 && i<66 && !Unique[i]);
        assert(n==0 || DockSector(i)>=DockSector(DockOrder(n-1)));
        Unique[i]=true;
        ++Counts[DockSector(i)];
        if(i>=DockLeadCount)
        {
            assert(DockPredecessor(i)==DockAnchor(i));
            assert(!DockSquad::Join(i,0,0,false,false,10,0));
            assert(!DockSquad::Join(i,0,2,true,false,10,0));
            assert(!DockSquad::Join(i,1,0,true,true,10,.01f));
            assert(DockSquad::Join(i,0,0,false,true,.25f,0));
        }
    }
    for(int s=0;s<6;++s)
    {
        assert(Counts[s]==Expected[s] && DockSquad::WarningGap(s)>=.3f);
        assert(DockSquad::CanWarn(s,1,false,0) && !DockSquad::CanWarn(s,0,true,0));
        assert(!DockSquad::CanWarn(s,0,false,.01f) && !DockSquad::CanWarn(s,s<4?2:3,false,0));
    }
    int Cases=0;
    for(int Hz:{10,30,60,144,240})
    for(int Seed=0;Seed<192;++Seed)
    {
        FDockTargets Alive,Active;
        float Delay[66]={},Gap=0,Fire=0;
        unsigned Noise=Seed+1;
        auto Pick=[&](){Noise=1664525u*Noise+1013904223u;return Noise>>8;};
        for(int i=0;i<66;++i)
        {
            Alive[i]=Seed<64 || (Seed<128?Pick()%3!=0:i==DockLeadCount+(Seed-128)%44);
            if(i==DockPierCount && Alive[i]) Active[i]=true;
        }
        float dt=1.f/Hz;
        int Left=0;
        for(int Frame=0;Frame<Hz*120 && Alive.any();++Frame)
        {
            const double X=Seed%2?8000.:std::min(8000.,-11552.+Frame*563./Hz);
            Gap=std::max(0.f,Gap-dt);
            int Prior[7]={};
            for(int i=0;i<66;++i) if(Alive[i]) ++Prior[DockSector(i)+1];
            for(int j=1;j<=6;++j) Prior[j]+=Prior[j-1];
            int Live=int(Active.count());
            for(int i=0;i<66;++i)
            {
                if(!Alive[i] || Active[i]) continue;
                const int Lead=DockPredecessor(i),Sector=DockSector(i);
                const bool Dead=Lead>=0 && !Alive[Lead];
                if(i>=DockLeadCount)
                {
                    if(Dead || Active[Lead]) Delay[i]+=dt;
                    if(!DockSquad::Join(i,Live,Prior[Sector],Active[Lead],Dead,Delay[i],Gap)) continue;
                    Gap=.38f;
                }
                else if(Live>=DockSquad::ActiveLimit(Sector) || !DockArrives(i,X,Prior[Sector],Dead)) continue;
                Active[i]=true;
                ++Live;
                assert(Live<=DockSquad::ActiveLimit(Sector));
                Peak[Sector]=std::max(Live,Peak[Sector]);
            }
            Fire-=dt;
            if(Fire<=0 && Live>0)
            {
                int Victim=Pick()%Live;
                for(int i=0;i<66;++i) if(Active[i] && Victim--==0)
                {
                    Alive[i]=false;
                    Active[i]=false;
                    ++Left;
                    break;
                }
                Fire=Seed%3?.51f:.16f;
            }
        }
        assert(Alive.none() && Active.none() && Left>0 && (Seed>=64 || Left==66));
        assert(DockCheckpoint(Alive)==3);
        ++Cases;
    }
    std::printf("escorts=44 rosters=%d blocked=0 peak=%d,%d,%d,%d,%d,%d\n",Cases,
        Peak[0],Peak[1],Peak[2],Peak[3],Peak[4],Peak[5]);
}
int main()
{
    Wings();
    constexpr int X[]={-11552,-11040,-10610,-10220,-9920,-9030,-8610,-8130,-4430,-4080,-3930,118,405,520,940,1060,1540,2350,3100,3170,3830,4380,4571,5380};
    constexpr int Expected[]={1,1,2,2,3,3,3,4,4,4,4,4,4,4,4,4,5,5,5,6,6,6,6,6};
    constexpr int Earliest[]={0,0,940,1540,1540,1540,2350,1540,3100,4380,3100,3100,4571,-11900,-11040,-10220,-9030,-9030,-8570,-4430,-4190,-4430};
    constexpr int After[]={-1,0,1,2,2,2,5,2,6,8,6,6,11,-1,13,14,15,15,15,17,17,17};
    static_assert(sizeof(After)/sizeof(*After)==DockLeadCount && sizeof(Expected)==sizeof(X));
    for(int i=0;i<DockLeadCount;++i)
    {
        assert(DockPredecessor(i)==After[i] && DockEarly[i]==Earliest[i]);
        assert(DockEarly[i]<=DockApproach[i] && DockArrives(i,DockEarly[i],0,true));
        assert(!DockArrives(i,DockEarly[i]-1,0,true) && !DockArrives(i,9999,2,true));
        assert(!DockArrives(i,DockApproach[i]-1,0,false) && DockArrives(i,DockApproach[i],1,false));
    }
    int visible=0,checks=0;
    for(int k=0;k<int(sizeof(X)/sizeof(X[0]));++k)
    {
        int peak=0;
        for(int mask=0;mask<(1<<DockLeadCount);++mask)
        {
            int left[6]={};
            auto dead=[&](int i){return i>=0 && (mask&(1<<i));};
            for(int i=0;i<DockLeadCount;++i) if(!dead(i)) ++left[DockSector(i)];
            for(int i=1;i<6;++i) left[i]+=left[i-1];
            int active=0,next=-1;
            bool legal=true;
            for(int n=0;n<DockLeadCount;++n)
            {
                const int i=DockLeadOrder(n),lane=DockSector(i);
                const bool arrives=DockArrives(i,X[k],lane?left[lane-1]:0,dead(DockPredecessor(i)));
                if(dead(i) && !arrives){legal=false;break;}
                if(!dead(i) && arrives) ++active;
                if(!dead(i) && !arrives && next<0) next=i;
            }
            ++checks;
            if(!legal) continue;
            peak=std::max(peak,active);
            if(!active && next>=0)
            {
                // The earliest pending area drives the HUD.
                assert((DockPredecessor(next)<0 || dead(DockPredecessor(next))) && DockEarly[next]>X[k]);
                assert(DockArrives(next,DockEarly[next],0,true));
                ++visible;
            }
        }
        assert(peak==Expected[k]);
        std::printf("%d/%d ",X[k],peak);
    }
    FSalvageCrane c;
    assert(!c.Ready(-1,311) && !c.Ready(.46f,311) && c.Ready(.45f,311));
    assert(.45f-c.Land/2.56f<=.25f && c.Ready(.85f,0));
    assert(c.Shoot() && !c.Ready(0,0) && !c.Ready(0,311));
    std::printf("\n%d boolean cases; %d valid guide cases. Crane thresholds OK.\n",checks,visible);
}
