// Local arithmetic checks only. No UE process, components or input injection.
#include "Interaction.h"
#include "Quay.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

static void Menus()
{
    FPauseChoice M;
    for(char A:{'Q','R'})
    {
        const char B=A=='Q'?'R':'Q';
        assert(!M.Press(A,1.) && M.Prompt(1.)==A);
        assert(!M.Press(A,1.07));                   // accidental repeat
        assert(!M.Press(B,1.2) && !M.Press(A,1.45));
        assert(!M.Prompt(4.) && !M.Press(A,4.));
        M={};                                       // Esc then pause again
        assert(!M.Press(A,4.3) && M.Press(A,4.65) && !M.Prompt(4.66));
    }
    for(int n=0;n<4;++n) for(int aim=0;aim<=100;++aim)
        assert(DockHandsFree(n&1,n&2,aim/100.f)==(n==0 && aim<=29));
}

static void Focus()
{
    // A full medical kit 1.8 m away used to mask the gun directly under the reticle.
    double d=std::hypot(230.,131.);
    double cos=(108.*230+144.*131)/(180*d);
    assert(cos-.0011*180>1-.0011*d);
    double gun=DockFocusScore(d,1,true,false);
    assert(gun>DockFocusScore(180,cos,false,false));
    assert(gun>DockFocusScore(180,cos,true,false));
    assert(gun>DockFocusScore(148,-.99,true,true));
    assert(DockFocusScore(148,.76,true,true)<-1);
    assert(DockFocusScore(148,1,true,true)>gun);
    assert(DockFocusScore(329,1,true,false)<-1);
    assert(DockFocusScore(328,.834,true,false)>DockFocusScore(4,1,false,false));
    assert(DockFocusScore(182,.8,true,false)<-1);
}

static void Inventory()
{
    int supplies=0, swaps=0, salvage=0;
    for(int slot=0;slot<DockCarry;++slot) for(int held=0;held<DockSlots;++held)
    for(int second=0;second<DockSlots;++second) for(int incoming=0;incoming<DockSlots;++incoming)
    {
        FDockPack P{};
        P.Belt[slot].Equip(DockRoll(82,EGunKind(held),EElement::Heat,2));
        assert(DockFallback(P,slot)==-1);
        const int Next=1-slot;
        P.Belt[Next].Equip(DockRoll(1,EGunKind(second),EElement::Arc,1));
        assert(DockFallback(P,slot)==Next);
        for(int grade=0;grade<4;++grade)
        {
            auto Q=P;
            Q.Belt[slot].Spend();
            auto old=Q.Belt[slot];
            FDockWeapon item;
            item.Equip(DockRoll(187,EGunKind(incoming),EElement::Arc,grade));
            Q.Exchange(slot,item);
            assert(Q.Belt[slot].Gun.Seed==187);
            assert(item.Owned && item.Gun.Kind==old.Gun.Kind && item.Loaded==old.Loaded);
            assert(Q.Belt[Next].Gun.Seed==1 && Q.Belt[Next].Loaded==P.Belt[Next].Loaded);
            Q.Exchange(slot,item);
            const auto& X=Q.Belt[slot];
            assert(X.Gun.Seed==old.Gun.Seed && X.Loaded==old.Loaded && X.Reserve==old.Reserve);
            ++swaps;
            for(int state=0;state<8;++state)
            {
                auto S=P;
                FDockKit K;
                K.Medkits=(state&1)?3:4;
                K.Grenades=(state&2)?4:5;
                S.Belt[Next].Restock(10);
                if(!(state&4)) S.Belt[slot].Restock(10);
                assert(DockCanTake(EDockLoot::Aid,S,K)==bool(state&1));
                assert(DockCanTake(EDockLoot::Grenade,S,K)==bool(state&2));
                assert(DockCanTake(EDockLoot::Ammo,S,K)==bool(state&4));
                assert(DockCanTake(EDockLoot::Weapon,S,K));
                auto test=K;
                auto gun=S.Belt[slot];
                bool reward=test.CanSalvage(gun,grade,100);
                assert(reward==test.Salvage(gun,grade,100));
                assert(reward==bool((state&4) || ((state&2) && grade>=2)));
                ++salvage;
                bool need=DockNeedsSupply(S,K);
                assert(need==(state!=0) && DockSupply(S,K)==need);
                assert(!DockSupply(S,K) && !DockNeedsSupply(S,K));
                ++supplies;
            }
        }
    }
    auto old=DockRoll(14,EGunKind::Pistol,EElement::Kinetic,1);
    auto now=DockRoll(1,EGunKind::Pistol,EElement::Kinetic,1);
    assert(old.HipSpread>now.HipSpread && old.AimSpread<now.AimSpread);
    std::printf("swaps=%d supply=%d dismantle=%d hands=404, pause, aim, selection and mixed optics PASS\n",swaps,supplies,salvage);
}

// Only the other gun can replace an empty one.
static void Empty()
{
    int tries=0;
    for(int slot=0;slot<DockCarry;++slot)
    for(int type=0;type<DockSlots;++type)
    for(int loaded=0;loaded<2;++loaded)
    for(int ammo=0;ammo<2;++ammo)
    {
        FDockPack P{};
        auto& W=P.Belt[1-slot];
        W.Equip(DockRoll(17,EGunKind(type),EElement::Kinetic,2));
        W.Loaded=loaded; W.Reserve=ammo;
        assert(DockFallback(P,slot)==((loaded||ammo)?1-slot:-1));
        ++tries;
    }
    for(int level=0;level<=100;++level)
    {
        FRecycler C;
        C.Level=level;
        C.BeginReload();
        assert(C.Seat(.39f));
        const int bonus=C.FinishReload(true);
        assert(C.Seated && bonus==(level>82?100-level:18));
        C.Add(bonus);
        assert(C.Level-level==bonus && C.FinishReload(true)==0);
    }
    std::printf("empty hints=%d capped charge=101 PASS\n",tries);
}
static void Crossings()
{
    int checked=0;
    for(int x=-6210;x<=-5980;x+=10) for(int y=-780;y<0;y+=10)
    {
        double gx=-4430,gy=y;
        Quay::Guide(x,y,gx,gy);
        assert(gx==-6100 && gy==124 && !Quay::Pit(gx,gy));
        ++checked;
    }
    for(int y=-800;y<0;y+=10)
    {
        double gx=-4430,gy=y;
        Quay::Guide(-7720,y,gx,gy);
        assert(gx<=-7720 && (gy>=100 || gy<=-900));
        ++checked;
    }
    for(int y=-1220;y<=1190;y+=10)
    {
        double gx=0,gy=y;
        Quay::Guide(-510,y,gx,gy);
        assert(gx<0 || (y>=-240 && y<=205));
        for(int i=0;i<2 && gx<0;++i)
        {
            const double cx=gx,cy=gy;
            gx=0;
            Quay::Guide(cx,cy,gx,gy);
        }
        assert(gx==118 && gy==-30);
        ++checked;
    }
    double x=940,y=-74;
    Quay::Guide(732,y,x,y);
    assert(x==940 && y==-74);
    std::printf("crossing bearings %d PASS\n",checked);
}
static void SalvageCharge()
{
    int cases=0,denied=0;
    for(int charge=0;charge<=100;++charge)
    for(int grade=0;grade<4;++grade)
    for(int mask=0;mask<4;++mask)
    {
        FDockPack P{};
        FDockKit K;
        auto& W=P.Belt[0];
        W.Equip(DockRoll(19,EGunKind::Carbine,EElement::Acid,0));
        P.Belt[1].Equip(DockRoll(59,EGunKind::Carbine,EElement::Heat,grade));
        W.Reserve=W.Gun.MagSize*7-(mask&1);
        K.Grenades=(mask&2)?4:5;
        const bool expected=charge<100 || (mask&1) || ((mask&2) && grade>=2);
        auto ground=K;
        auto gun=W;
        const bool shown=ground.CanSalvage(gun,grade,charge);
        const bool taken=ground.Salvage(gun,grade,charge);
        const bool paid=K.Salvage(W,grade,charge);
        if(expected && !taken) ++denied;
        assert(shown==taken && taken==paid && P.Belt[1].Gun.Seed==59);
        assert(W.Reserve==gun.Reserve && K.Grenades==ground.Grenades);
        assert(!taken || W.Reserve==W.Gun.MagSize*7);
        assert(K.Grenades==5-((mask&2) && grade<2));
        FRecycler cell;
        cell.Level=charge;
        if(taken) cell.Add(32);
        assert(cell.Level==(taken && charge<68?charge+32:taken?100:charge));
        assert(P.Belt[1].Loaded==P.Belt[1].Gun.MagSize);
        assert(!taken || expected);
        ++cases;
    }
    std::printf("Salvage on deck with the second gun untouched: %d combinations, missing charge denied %d\n",cases,denied);
    assert(denied==0);
}
int main()
{
    SalvageCharge();
    Crossings();
    Empty();
    Menus();
    Focus();
    Inventory();
}
