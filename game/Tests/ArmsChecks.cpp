// Standalone projectile, resource and damage arithmetic only.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include "Ballistics.h"

static void RoundTrip()
{
    auto P=DockRoll(67,EGunKind::Pistol,EElement::Arc,1);
    auto R=DockRoll(42,EGunKind::Rocket,EElement::Acid,1);
    assert(!P.Automatic() && !R.Automatic() && P.Pellets==1 && R.Pellets==1);
    assert(P.Element==EElement::Arc && R.Element==EElement::Heat);
    P.Socket=R.Socket=2;
    assert(FRecycler::Gain(P,false,false)==12 && FRecycler::Gain(R,false,false)==22);
    assert(FRecycler::Power(P)==P.Damage*2.9f && FRecycler::Power(R)==R.Damage*1.75f);
    FDockWeapon W;
    FDockKit K;
    float Delay=0;
    for(int Clip=0;Clip<=P.MagSize;++Clip) for(int Spare=0;Spare<=5;++Spare)
    {
        FDockSalvo Shot{P};
        W.Equip(P); W.Loaded=Clip; W.Reserve=Spare;
        assert(!Shot.Settle(W,K,false,true,true,Delay) && W.Loaded==Clip);
        int Moved=0;
        while(Moved<3 && Moved<Spare && Clip+Moved<P.MagSize) ++Moved;
        for(int i=0;i<3;++i) assert(!Shot.Settle(W,K,true,true,true,Delay));
        assert(W.Loaded==Clip+Moved && W.Reserve==Spare-Moved);
    }
    // A replacement of the same type never receives the previous gun's refill.
    FDockSalvo Shot{P};
    W.Equip(P); ++W.Gun.Seed; W.Loaded=0;
    assert(!Shot.Settle(W,K,true,true,true,Delay) && W.Loaded==0);
    R.Mods[0]={EAffix::Scavenge,1}; R.Mods[1]={EAffix::Siphon,10};
    W.Equip(R); W.Loaded=0; K.Shield=5;
    FDockSalvo Blast{R};
    int Charge=0;
    for(int i=0;i<12;++i) Charge+=Blast.Settle(W,K,i==3,i%2==0,false,Delay);
    assert(Charge==36 && W.Loaded==1 && K.Shield==15);
    FDockSalvo Swapped{R};
    ++W.Gun.Seed;
    assert(Swapped.Settle(W,K,true,true,false,Delay)==36 && W.Loaded==1 && K.Shield==15);
    FDockSalvo Driven{R};
    W.Equip(R); W.Loaded=0;
    assert(!Driven.Settle(W,K,true,true,true,Delay) && W.Loaded==0 && K.Shield==15);
    K.HP=0;
    FDockSalvo Dead{R};
    assert(!Dead.Settle(W,K,true,true,false,Delay) && W.Loaded==0);
}

static void Rocket()
{
    using R=FDockRocket;
    assert(R::Drop(1200)==0 && R::Drop(4800)==170 && R::Drop(7400)>500);
    assert(R::Self(0)==36 && R::Self(122.5f)==18 && R::Self(245)==0 && R::Self(500)==0);
    for(bool Drive:{false,true})
    {
        const float Range=R::Radius(Drive);
        assert(Range==(Drive?620.f:410.f));
        assert(R::Scale(0,true,Drive)==1 && R::Scale(0,false,Drive)==.82f);
        assert(R::Scale(Range,false,Drive)==0 && R::Scale(Range+1,false,Drive)==0);
        for(int i=1;i<=int(Range);++i)
            assert(R::Scale(float(i),false,Drive)<R::Scale(float(i-1),false,Drive));
        for(int Hz:{10,24,30,48,60,90,120,144,240})
        for(float Gap:{0.f,.001f,45.f,359.99f,360.f,360.01f,1200.f,2900.f,7399.f,7400.f,8100.f})
        {
            FMetalFlight F;
            F.Start(EGunKind::Rocket,1,Drive);
            assert(F.Speed==3600 && F.Limit==7400);
            int Blasts=0;
            while(F.Active)
            {
                const float A=F.Distance, B=F.Advance(1.f/Hz);
                assert(B>A);
                const bool Contact=A<=Gap && Gap<=B;
                if(F.Detonate(Contact))
                {
                    ++Blasts;
                    assert(Contact==(Gap<=F.Limit));
                    if(!Contact) assert(B==F.Limit);
                    assert(!F.Detonate(true));
                }
            }
            assert(Blasts==1);
            F.Start(EGunKind::Pistol,1,Drive);
            assert(F.Distance==0 && F.Active==1 && F.Speed==19500 && F.Passed.none());
        }
    }
}

int main()
{
    RoundTrip(); Rocket();
    std::puts("Pistol weak refill, swap and death, single blast rewards, 198 rocket sweeps, falloff and pool reuse: OK");
}
