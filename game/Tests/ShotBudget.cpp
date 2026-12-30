// Offline damage worksheet, no actor, movement, input, map or world.
#include <cassert>
#include <algorithm>
#include <array>
#include <cstdio>
#include "Order.h"
#include "Breakwater.h"

static FDockDefense Pool(int i)
{
    using D=EDefense;
    FDockDefense P;
    if(i<DockPatrolCount) return DockPatrolArmor(DockOrder(i));
    else
    {
        FBreakwater B;
        B.Cleared=i-DockPatrolCount;
        const int Node=B.Target()-DockPatrolCount;
        const float Cover=Node==0?690.f:Node==2?770.f:380.f;
        P.Set(Node==0?D::Shield:D::Armor,FBreakwater::Segment-Cover,Cover);
    }
    return P;
}

// Count only primary hits with the starting K7 at 14 m. Ignore bonus sources.
// The empirical time of a run also depends on travel, evasion, switching and ammo.
int main()
{
    constexpr int Count=4096;
    std::array<float,Count> Seconds;
    std::array<int,Count> Shots;
    assert(Pool(DockPatrolCount).Guard==690 && Pool(DockPatrolCount+1).Guard==770 && Pool(DockPatrolCount+2).Guard==380);
    std::puts("scenario,targets,pool,hit_pct,weak_pct,shots50,t10,t50,t90");
    for(int Band=0;Band<8;++Band)
    {
        const int Bounds[]={0,9,18,27,36,51,DockPatrolCount,DockPatrolCount+3};
        const int First=Band<7?Bounds[Band]:0,End=Band<7?Bounds[Band+1]:Bounds[7];
        float PoolSum=0;
        for(int id=First;id<End;++id)
        {
            const auto Target=Pool(id);
            PoolSum+=Target.HP+Target.Guard;
        }
        if(Band==6)assert(PoolSum==5400);
        if(Band==7)assert(PoolSum>14114.29f && PoolSum<14114.37f);
        for(const int Rate:{100,65,45,35})
        {
            for(int seed=0;seed<Count;++seed)
            {
                const auto G=DockRoll(seed,EGunKind::Carbine,EElement::Arc,0);
                int rounds=0,hits=0;
                for(int id=First;id<End;++id)
                {
                    auto P=Pool(id);
                    while(P.HP>0)
                    {
                        const FShotState S={G.MagSize-rounds%G.MagSize};
                        const bool Hit=((rounds+1)*Rate+seed%100)/100!=(rounds*Rate+seed%100)/100;
                        ++rounds;
                        assert(rounds<5000);
                        if(!Hit) continue;
                        const bool Weak=(hits++ +seed)%5==0;
                        P.Impact(DockDamage(G,P.Layer(),Weak,14,S),DockDamage(G,EDefense::Core,Weak,14,S));
                    }
                }
                const int Reloads=(rounds-1)/G.MagSize;
                Shots[seed]=rounds;
                Seconds[seed]=(rounds-1-Reloads)*G.Interval+Reloads*G.Reload+1400.f/16000.f;
                assert(Seconds[seed]>0);
            }
            std::sort(Shots.begin(),Shots.end());
            std::sort(Seconds.begin(),Seconds.end());
            std::printf("%d,%d,%d,%d,20,%d,%.2f,%.2f,%.2f\n",Band,End-First,int(PoolSum+.5f),Rate,
                Shots[Count/2],Seconds[Count/10],Seconds[Count/2],Seconds[9*Count/10]);
        }
    }
}
