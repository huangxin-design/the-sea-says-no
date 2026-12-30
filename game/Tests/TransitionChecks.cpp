// Timing, progress and resource rules only. Does not instantiate a level or a character.
#include "Tide.h"
#include "Breakwater.h"
#include "Ballistics.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <initializer_list>

int main()
{
    unsigned cases=0;
    for(unsigned mask=0;mask<(1u<<DockLeadCount);++mask)
    {
        const int point=DockCheckpoint(mask);
        assert(point==((mask&(7u<<13))?4:(mask&(7u<<16))?5:(mask&(7u<<19))?6:
            (mask&7)?0:(mask&248)?1:mask?2:3));
        for(int i=0;i<DockLeadCount;++i)
        {
            const int after=DockCheckpoint(mask&~(1u<<i));
            assert(DockWave(after)>=DockWave(point) && DockWave(after)<=7);
            ++cases;
        }
    }
    assert(DockCheckpoint(1u<<8)==2 && DockCheckpoint(0)==3);
    for(int i=0;i<DockPatrolCount;++i) for(int j=0;j<DockPatrolCount;++j)
    {
        FDockTargets Live;
        Live[i]=Live[j]=true;
        assert(DockWave(DockCheckpoint(Live))==1+std::min(DockSector(i),DockSector(j)));
        Live[i]=false;
        assert(DockWave(DockCheckpoint(Live))==(i==j?7:1+DockSector(j)));
    }
    for(int i=0;i<DockTargetCount;++i)
    {
        FMetalFlight Shot;
        Shot.Start(EGunKind::Marksman,1,true);
        assert(Shot.Pierce(i,false) && Shot.Passed[i] && Shot.Passed.count()==1);
        Shot.Start(EGunKind::Marksman,1,true);
        assert(Shot.Passed.none());
    }
    int timers=0, extensions=0;
    for(int hz:{10,15,24,30,60,90,120,144,240})
    {
        const float dt=1.f/hz;
        for(int slot=0;slot<3;++slot) for(int ice=0;ice<3;++ice)
        {
            FCrabClock c;
            c.Start(slot);
            int extra=0;
            for(int n=0;n<2*hz;++n)
            {
                const bool early=c.Fuse<FCrabClock::Prime;
                if(c.Charge(n==0,false,dt,ice==1 || (ice==2 && n==hz/2))) break;
                if(early && c.Delayed && c.Fuse>=FCrabClock::Prime) ++extra;
            }
            assert(extra==int(slot==0 && ice!=0));
            extensions+=extra;
            const float want=slot==0 && ice?1.18f:.86f;
            assert(std::abs(c.Duration()-want)<.0001f && c.Fuse>=want-.0001f && c.Fuse<want+dt+.0001f);
            assert(!c.Charge(true,true,dt,true) && !c.Delayed && c.Fuse==0);
            assert(std::abs(c.Duration()-.86f)<.0001f);
            ++timers;
        }
        FDeckRetort r;
        r.Mark();
        for(int n=0;n<hz;++n) assert(!r.Ready(dt,true,true));
        r.Mark();
        for(int n=0;n<hz;++n) assert(!r.Ready(dt,false,true));  // clear muzzle
        for(int n=0;n<hz;++n) assert(!r.Ready(dt,true,false));  // active sweep / stun
        assert(r.Ready(dt,true,true));
        for(int n=0;n<hz*3;++n){ r.Mark(); assert(!r.Ready(dt,true,true)); }
        for(int n=0;n<hz;++n) assert(!r.Ready(dt,true,true));
        r.Mark(); r.Mark();
        for(int n=0;n<hz*3;++n) assert(!r.Ready(dt,false,true));
        assert(!r.Ready(.5f,true,true)); // no stored attack if the player stopped shooting
        r.Mark(); r.Mark();
        assert(!r.Ready(.34f,true,true) && r.Ready(.03f,true,true));
        assert(298.f*(FDeckRetort::Fuse-.28f)>207.f);
        FCrabClock Slow; Slow.Start(1); Slow.Reel(true,170,.6f);
        assert(Slow.Pace(1.f)==.36f && Slow.Pace(0)==.57f);
        const float formerly=(216-124)/(298*.36f);
        assert(FCrabClock::Prime-formerly<.003f);
        assert(298*.36f*(1.18f-.2f-dt)>216-124);
    }
    auto gun=DockRoll(339,EGunKind::Pistol,EElement::Kinetic,1);
    FDockWeapon p; p.Equip(gun); p.Loaded=1;
    FDockKit k; k.HP=18; k.Shield=0;
    float wait=0;
    FDockSalvo s; s.Roll=gun;
    FDockWeapon other; other.Equip(DockRoll(97,gun.Kind,EElement::Arc,2)); other.Loaded=3;
    assert(s.Settle(other,k,true,false,true,wait)==0 && other.Loaded==3);
    assert(k.Harm(FDockRocket::Self(46.5f))==18 && k.HP==0);
    assert(s.Settle(p,k,true,true,false,wait)==0 && p.Loaded==1 && k.HP==0);
    k.Restore(); assert(k.HP==100 && k.Shield==65);
    assert(extensions==18);
    std::printf("one extra burst for all %d extended fuses, zero for normal fuses\n",extensions);
    std::printf("checkpoint transitions=%u, fuses=%d, retorts=9 cadences, lethal rocket & delayed rewards PASS\n",cases,timers);
}
