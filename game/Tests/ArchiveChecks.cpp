// Deterministic records only. No game, pawn or engine world.
#include "HarborLedger.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <type_traits>
#include <limits>
#include <initializer_list>
using namespace DockLedger;
static_assert(sizeof(FHeader)==12 && sizeof(FProfile)==32 && sizeof(FWeapon)==28);
static_assert(std::is_trivially_copyable_v<FRun> && std::is_trivially_copyable_v<FProfile>);
static void Same(const FDockWeapon& W,const FDockWeapon& R)
{
    assert(W.Owned==R.Owned && W.Loaded==R.Loaded && W.Reserve==R.Reserve);
    const auto& A=W.Gun;const auto& B=R.Gun;
    assert(A.Kind==B.Kind && A.Socket==B.Socket && A.Element==B.Element && A.Grade==B.Grade && A.Seed==B.Seed);
    assert(A.Damage==B.Damage && A.Range==B.Range && A.Interval==B.Interval && A.Crit==B.Crit && A.MagSize==B.MagSize);
    assert(A.Reload==B.Reload && A.Recoil==B.Recoil && A.AimSpread==B.AimSpread && A.HipSpread==B.HipSpread);
    for(int m=0;m<DockMods;++m) assert(A.Mods[m].Type==B.Mods[m].Type && A.Mods[m].Units==B.Mods[m].Units);
}
static void Writes()
{
    // Only successful writes advance the checkpoint. A failed write must not retry per frame.
    static_assert(sizeof(FPriorRun)==2476,"Keep the R1 save layout");
    static_assert(sizeof(FRun)==3756,"Schema 3");
    FAutomatic A;
    assert(!A.Due(4,0,12));
    int attempts=0;
    for(int key:{5,6,0,1,2,3,3,3,3})
    {
        const int phase=attempts<6?0:attempts-5;
        const float now=float(15*attempts);
        assert(A.Due(key,phase,now));
        A.Record(false,key,phase,now);
        for(int frame=0;frame<480;++frame)
            assert(!A.Due(key,phase,now+frame/60.f));
        assert(A.Due(key,phase,now+8));
        A.Record(true,key,phase,now+8);
        assert(!A.Due(key,phase,now+60));
        ++attempts;
    }
    A={4,0};
    A.Record(false,5,0,142);
    assert(!A.Due(6,0,146) && A.Due(6,0,150));
    A.Record(true,6,0,150);
    assert(!A.Due(6,0,152));
    std::puts("R1 layout; failed write, throttle and recovery at all 9 transitions; newer checkpoint supersedes pending save");
}
int main()
{
    Writes();
    FHeader H={0x44303731u,1,0xb123u};
    assert(H.Accept(1,0xb123u) && !H.Accept(0,0xb123u) && !H.Accept(1,0xb122u));
    H.Version=0;assert(!H.Accept(1,0xb123u));
    FProfile Options;
    assert(Options.Valid());
    assert(Options.Earn(0,0,false,0,0,false,0,0)==0);
    assert(Options.Earn(1,3,true,DockPatrolCount,3,false,1,0)==31);
    assert(Options.Earn(2,3,true,DockPatrolCount,3,false,1,0)==0);
    assert(Options.Earn(2,3,true,DockPatrolCount,3,true,3,1)==32);
    assert(Options.Earn(4,3,true,DockPatrolCount,3,true,4,0)==192);
    Options.Reset();assert(Options.Medals==255 && Options.Valid());
    Options.Medals=256;assert(!Options.Valid());
    int Samples=0;
    for(int g=0;g<DockSlots;++g) for(int e=0;e<4;++e) for(int rare=0;rare<4;++rare) for(int j=0;j<1024;++j)
    {
        FDockWeapon W;
        W.Equip(DockRoll(3045410211u*unsigned(j),EGunKind(g),EElement(e),rare));
        W.Loaded=j%(W.Gun.MagSize+1); W.Reserve=(7*j)%(W.Gun.MagSize*7+1);
        W.Gun.Socket=j%3;
        FWeapon A; A.Take(W); assert(A.Valid());
        Same(W,A.Restore());
        ++Samples;
    }
    FRun R;
    R.Day=112; R.Clock=2359; R.HP=23; R.Charge=100; R.Kits=1; R.Grenades=5; R.Shield=0;
    R.Seconds=102.4f;R.Random=-1234;R.Weapon=0;
    FDockPack Belt;
    for(int k=0;k<DockCarry;++k)
    {
        Belt.Belt[k].Equip(DockRoll(k+50,EGunKind::Rocket,EElement::Heat,k));
        Belt.Belt[k].Spend();
    }
    FDockWeapon Incoming;
    Incoming.Equip(DockRoll(73,EGunKind::Rocket,EElement::Heat,3));
    Belt.Exchange(0,Incoming);
    R.Gear[0].Weapon.Take(Incoming); R.Gear[0].Counted=1;
    R.Gear[0].At={-7297.f,213.f,39.f}; R.GearCount=1;
    for(int j=0;j<DockCarry;++j) R.Pack[j].Take(Belt.Belt[j]);
    for(auto& Enemy:R.Drones) Enemy={99,34};
    assert(R.Valid() && R.Stop()==4 && R.Kills()==0);
    FPriorRun Old;
    Old.Day=R.Day;Old.Clock=R.Clock;Old.HP=R.HP;
    Old.Pack[0]=R.Pack[0];Old.Pack[1]=R.Pack[1];
    Old.Gear[0]=R.Gear[0];Old.GearCount=1;
    Old.Cover[2]=57;Old.Cooldown[3]=7;
    for(auto& D:Old.Drones) D={91,35};
    for(int j=0;j<=DockLeadCount;++j)
    {
        if(j) Old.Drones[DockLeadOrder(j-1)]={};
        assert(Old.Valid());
        auto N=Upgrade(Old);
        assert(N.Valid() && N.Kills()==3*j && N.Stop()==Old.Stop());
        assert(N.Gear[0].At.Y==213 && N.Pack[1].Seed==R.Pack[1].Seed);
        assert(N.Cover[2]==57 && N.Cooldown[3]==7);
        for(int i=DockLeadCount;i<DockPatrolCount;++i)
            assert(N.Drones[i].HP==(Old.Drones[DockAnchor(i)].HP?DockPatrolArmor(i).HP:0));
    }
    Old.Awakening=1;Old.Nodes=2;
    Old.Piles[0].Model=int(EBot::Heavy);Old.Piles[0].Cell=1;Old.PileCount=1;
    Old.Drones[DockLeadCount]=Old.Drones[DockLeadCount+2]={};
    assert(Old.Valid() && Upgrade(Old).Valid() && Upgrade(Old).Drones[DockPatrolCount+1].HP==91);
    for(int k=0;k<DockPatrolCount;++k)
    {
        int i=DockOrder(k);
        R.Drones[i]={0,0}; R.Piles[k].Model=int(DockRoster[i]); R.Piles[k].Cell=k%2;
        if(i<DockLeadCount) R.Gear[R.GearCount++].Type=int(EDockLoot::Ammo);
        ++R.PileCount;if(!R.Piles[k].Cell) ++R.Cells;
        assert(R.Kills()==k+1 && R.Valid());
        const int K=k+1;
        int Stop=K<9?4:K<18?5:K<27?6:K<36?0:K<51?1:K<66?2:3;
        assert(R.Stop()==Stop);
    }
    R.GearCount=DropLimit;
    for(int i=23;i<DropLimit;++i) R.Gear[i].Type=int(EDockLoot::Grenade);
    R.Mask=0x7fff; R.Claw=.81f; R.Hoist=4.89f; R.Awakening=1;
    for(int i=0;i<3;++i)
    {
        R.Drones[DockPatrolCount+(i==1?2:i==2?1:0)]={0,0};++R.Nodes;
        assert(R.Valid());
        unsigned char Bytes[sizeof(R)];
        std::memcpy(Bytes,&R,sizeof(R));
        FRun Restored;
        std::memcpy(&Restored,Bytes,sizeof(Restored));
        assert(Restored.Valid() && Restored.Nodes==i+1 && Restored.Random==-1234 && Restored.Gear[0].Counted);
        for(int k=0;k<DockCarry;++k) Same(Belt.Belt[k],Restored.Pack[k].Restore());
        Same(R.Gear[0].Weapon.Restore(),Restored.Gear[0].Weapon.Restore());
        assert(Restored.Cells==33 && Restored.PileCount==66 && Restored.GearCount==27);
    }
    for(int Equipped=0;Equipped<DockSlots;++Equipped)
    for(int Count=0;Count<=LegacySpare;++Count)
    {
        auto Legacy=R;
        Legacy.Spares=Count; Legacy.Weapon=Equipped;
        Legacy.GearCount=DropLimit-(DockSlots+Count-DockCarry);
        for(int i=0;i<DockSlots+Count;++i)
        {
            FDockWeapon W;
            W.Equip(DockRoll(170+i,EGunKind(i%DockSlots),EElement::Kinetic,i%4));
            Legacy.Pack[i].Take(W);
        }
        assert(Legacy.Valid(true) && !Legacy.Valid());
        const int Second=Legacy.SecondGun();
        assert(Second!=Equipped && Legacy.Pack[Second].Kind>=0);
        for(int j=0;j<DockSlots+Count;++j)
            if(j!=Equipped) assert(Legacy.Pack[j].Grade<=Legacy.Pack[Second].Grade);
        ++Legacy.GearCount;
        assert(!Legacy.Valid(true));
    }
    FRun Bad;
    Bad=R; Bad.Weapon=7;assert(!Bad.Valid());
    Bad=R; Bad.Pack[5].Kind=0;assert(!Bad.Valid());
    Bad=R; Bad.Pack[1]=FWeapon{}; Bad.Pack[DockSlots]=R.Pack[1];assert(!Bad.Valid());
    Bad=R; Bad.Pack[0].Element=4;assert(!Bad.Valid());
    Bad=R; Bad.Pack[0].Reserve=900;assert(!Bad.Valid());
    Bad=R; ++Bad.Cells;assert(!Bad.Valid());
    Bad=R; Bad.Piles[0].Model=8;assert(!Bad.Valid());
    Bad=R; Bad.Nodes=2;assert(!Bad.Valid());
    Bad=R; Bad.HP=std::numeric_limits<float>::quiet_NaN();assert(!Bad.Valid());
    Bad=R; Bad.Gear[4].At.X=50000000.f;assert(!Bad.Valid());
    Bad=R; Bad.GearCount=30;assert(!Bad.Valid());
    Bad=R; Bad.Mask=0;assert(!Bad.Valid());
    Bad=R; Bad.PileCount=-1;assert(!Bad.Valid());
    Bad=R; Bad.Awakening=0;assert(!Bad.Valid());
    Bad=R; Bad.Hoist=25;assert(!Bad.Valid());
    std::printf("archive %zu bytes, %d seeded weapons, two slots, same model rolls, legacy import limits, 27 pickups, 66 piles, 23 prior checkpoints, 7 checkpoints, 3 relays, 8 awards, invalid fields rejected\n",sizeof(R),Samples);
}
