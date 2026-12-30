// Standalone arithmetic tests. No engine, actors, assets or event loop.
#include <cassert>
#include <cmath>
#include <initializer_list>
#include <cstdio>
#include "Order.h"
#include "FieldRepair.h"
#include "Ballistics.h"
#include "Breakwater.h"
#include "Tide.h"
#include "Handling.h"
#include "SpiderFuse.h"
#include "DockSound.h"
static bool near(float x,float y) { return std::abs(x-y)<.001f; }
static int copies[int(EAffix::Count)]={};

static void Rolls()
{
    unsigned long long checks=0;
    for(int k=0;k<DockSlots;++k) for(int e=0;e<4;++e) for(int g=0;g<4;++g)
    for(unsigned s=0;s<8192;++s)
    {
        auto kind=EGunKind(k);
        auto G=DockRoll(s,kind,EElement(e),g);
        auto Again=DockRoll(s,kind,EElement(e),g);
        assert(G.Range>6 && G.Interval>.089f && G.Reload>1 && G.Reload<3);
        assert(G.HipSpread>=G.AimSpread && G.AimSpread>0 && G.Recoil>0);
        assert(G.Crit>1);
        if(kind==EGunKind::Rocket)
            assert(G.MagSize>=2 && G.MagSize<=4 && G.Damage>=209 && G.Damage<=281 && !G.Bonus(EAffix::Closer));
        else assert(G.MagSize>=6 && G.MagSize<48 && G.Damage>=12 && G.Damage<=100);
        assert(G.Grade==g && G.Kind==kind && G.Damage==Again.Damage);
        assert(G.Element==(k==3?EElement::Arc:k==4 || k==6?EElement::Heat:EElement(e)));
        assert(G.Automatic()==(k==0 || k==3 || k==4));
        if(k==3 || k==4) assert(G.Mods[0].Type==(k==3?EAffix::Conduit:EAffix::Furnace));
        bool seen[int(EAffix::Count)]={};
        for(int i=0;i<4;++i)
        {
            auto& M=G.Mods[i];
            if(i>g){assert(!M.Units && M.Type==EAffix::None);continue;}
            assert(!seen[int(M.Type)] && M.Units>0 && M.Type!=EAffix::None);
            assert(M.Type==Again.Mods[i].Type && M.Units==Again.Mods[i].Units);
            if(M.Type>=EAffix::Hammer) assert(int(M.Type)-int(EAffix::Hammer)==int(G.Element));
            if(M.Type==EAffix::Sniper) assert(k!=4);
            seen[int(M.Type)]=true;
            ++copies[int(M.Type)];
        }
        for(int j=0;j<3;++j)
        {
            EDefense layer=EDefense(j);
            float d=DockDamage(G,layer,false,6),c=DockDamage(G,layer,true,6);
            assert(d>0 && near(c/d,G.Crit));
            const float beyond=DockDamage(G,layer,false,G.Range*2.5f);
            assert(k==4?beyond==0:beyond>0);
            FDockDefense T;
            T.Set(layer,1000,d*.5f);
            const float core=DockDamage(G,EDefense::Core,false,6);
            const float loss=T.Impact(d,core);
            assert(near(loss,j==2?core:(d+core)*.5f));
            ++checks;
        }
    }
    for(int i=1;i<int(EAffix::Count);++i)assert(copies[i]>0);
    std::printf("%llu rolls, %llu layer / critical / range checks, 24 traits covered\n",checks/3,checks);
}

static void Conditions()
{
    using A=EAffix;
    auto G=DockRoll(344,EGunKind::Carbine,EElement::Kinetic,0);
    G.MagSize=10;G.Damage=100;G.Range=24;
    for(int i=int(A::ShieldBane);i<=int(A::Grit);++i)
    {
        G.Mods[0]={EAffix(i),20};
        const auto def=i<=int(A::CoreBane)?EDefense(i-int(A::ShieldBane)):EDefense::Armor;
        assert(near(DockDamage(G,def,false,12),i<=int(A::CoreBane)?120.f:100.f));
        const float m=i==int(A::Breach)?9.f:i==int(A::Sniper)?16.f:12.f;
        FShotState S{i==int(A::Opener)?10:3,true,true,true};
        assert(near(DockDamage(G,def,false,m,S),120.f));
    }
    G.Mods[0]={A::Hammer,30};
    assert(near(DockDamage(G,EDefense::Core,false,14,{6,false,false,true}),130.f));
    assert(near(DockDamage(G,EDefense::Core,false,14),100.f));
    G.Mods[0]={A::Conduit,50};
    assert(near(DockArcJump(G,1),72.f) && near(DockArcJump(G,2),43.5f));
    G.Mods[0]={A::Solvent,14};
    FResidue R;
    R.Apply(EElement::Acid,&G);
    assert(near(R.Etch(),1.25f));
    FDockDefense T;T.Set(EDefense::Armor,200,130);
    for(int i=0;i<160;++i)R.Tick(T,1.f/60);
    assert(near(T.Guard,88.f) && near(R.Etch(),1.f));
    for(int hz:{30,60,120})
    {
        G.Mods[0]={A::Furnace,25};R=FResidue{};
        T.Set(EDefense::Core,300,0);
        for(int i=0;i<5;++i)R.Apply(EElement::Heat,&G);
        assert(R.Stacks==3);
        for(int i=0;i<3*hz;++i)R.Tick(T,1.f/hz);
        assert(near(T.HP,165.f) && R.Stacks==0);
        for(int i=0;i<6;++i)assert(R.Apply(EElement::Arc,&G)==(i==2));
        for(int i=0;i<2*hz;++i)R.Tick(T,1.f/hz);
        assert(!R.Apply(EElement::Arc,&G));
        for(int i=0;i<2*hz;++i)R.Tick(T,1.f/hz);
        assert(R.Charges==0);
    }
    FDockWeapon W;
    G.Mods[0]={A::Siphon,13};G.Mods[1]={A::Scavenge,3};G.Mods[2]={A::Surgeon,5};
    W.Equip(G);W.Loaded=2;
    FDockKit K;K.Shield=11;K.HP=29;float t=0;
    DockRecovery(W,K,true,true,t);
    assert(W.Loaded==5 && W.Reserve==37 && K.HP==34 && K.Shield==24 && t==1.5f);
    DockRecovery(W,K,true,false,t);assert(K.HP==34 && K.Shield==24);
    std::puts("Guard / core and conditional boosts, 2 jumps, 3 stacks, cooldowns, ammo conservation: OK");
}

static void Backpack()
{
    FDockPack P;
    FDockKit Kit;
    static_assert(DockCarry==2 && sizeof(P.Belt)/sizeof(*P.Belt)==DockCarry);
    P.Belt[0].Equip(DockRoll(34,EGunKind::Carbine,EElement::Arc,0));
    P.Belt[1].Equip(DockRoll(35,EGunKind::Pistol,EElement::Kinetic,1));
    for(int Slot=0;Slot<DockCarry;++Slot)
    for(int Model=0;Model<DockSlots;++Model)
    {
        FDockWeapon Item;
        Item.Equip(DockRoll(100+Model,EGunKind(Model),EElement::Heat,3));
        Item.Loaded=0; Item.Reserve=1; Item.Gun.Socket=2;
        const auto Old=P.Belt[Slot], Other=P.Belt[1-Slot];
        P.Exchange(Slot,Item);
        assert(Item.Gun.Seed==Old.Gun.Seed && P.Belt[Slot].Loaded==0);
        assert(P.Belt[1-Slot].Gun.Seed==Other.Gun.Seed && &P.ShotOwner(Other.Gun)==&P.Belt[1-Slot]);
        P.Exchange(Slot,Item);
        assert(Item.Gun.Socket==2 && Item.Reserve==1 && Item.Loaded==0);
        assert(P.Belt[Slot].Loaded==Old.Loaded && P.Belt[Slot].Reserve==Old.Reserve);
    }
    assert(Kit.Salvage(P.Belt[0],2,100) && Kit.Grenades==4);
    Kit.Grenades=5; P.Belt[0].Restock(7);
    assert(!Kit.Salvage(P.Belt[0],2,100));
    std::puts("Two carried guns, seven models, persistent ground swap and salvage: OK");
}

static void Fight()
{
    FBreakwater B;
    assert(!B.Wake(DockPatrolCount-1) && !B.Fighting() && !B.Exposed(DockPatrolCount));
    assert(B.Wake(DockPatrolCount) && !B.Wake(DockPatrolCount));
    const int Target[]={DockPatrolCount,DockPatrolCount+2,DockPatrolCount+1};
    float last=1;
    for(int i=0;i<3;++i)
    {
        assert(B.Fighting() && B.Phase()==i+1 && B.Rage()==(i==2));
        assert(B.Locks()==(i==0?0:i==1?2:3) && B.Fuse()>.9f);
        for(int j=DockPatrolCount;j<DockPatrolCount+3;++j) if(j!=Target[i]) assert(!B.Exposed(j) && !B.Sever(j));
        assert(B.Exposed(Target[i]) && B.Interval()>0 && B.Windup()>.5f);
        for(int n=FBreakwater::Segment;n>=0;--n)
        {
            float now=B.Fraction(float(n));assert(now<=last);last=now;
        }
        assert(B.Sever(Target[i]));assert(!B.Sever(Target[i]));
        assert(near(last,B.Fraction(FBreakwater::Segment)));
    }
    assert(!B.Fighting() && B.Total(0)==0 && B.Target()==-1 && last==0);
    for(int k=0;k<DockSlots;++k)
    {
        auto Start=DockFeed(k,0),End=DockFeed(k,1),Withdraw=DockFeed(k,.305f),Seat=DockFeed(k,DockSeat(k));
        assert(Start.Pull==0&&Start.Reach==0&&Start.Roll==0&&End.Reach==0&&End.Roll==0&&End.Pull==0);
        assert(near(Withdraw.Pull,1) && near(Seat.Pull,0) && near(Seat.Seat,1));
        auto F=DockFeel(k);assert(F.FOV>=32 && F.FOV<90);
        for(int hz:{30,60,120})for(int frames=23;frames<310;++frames)
        {
            int seats=0;
            float length=float(frames)/hz, threshold=length*(1-DockSeat(k));
            for(int n=1;n<=frames;++n)
            {
                const float t=float(n)/frames;
                auto p=DockFeed(k,t);
                assert(p.Reach>=0 && p.Pull>=0 && p.Pull<=1 && p.Roll<=1 && p.Roll>=0);
                if(float(frames-n+1)/hz>threshold && float(frames-n)/hz<=threshold)++seats;
            }
            assert(seats==1);
        }
    }
    std::puts("5403 boss HP positions, three relays, one enrage, 6027 feed timings: OK");
}
static void Rescue()
{
    int Cans=0;
    for(int i=0;i<5;++i) if(DockKeepCan(i)) ++Cans;
    assert(Cans==3 && DockKeepCan(0) && DockKeepCan(2) && DockKeepCan(4));
    bool Roles[8]={};
    for(int k=0;k<DockPatrolCount;++k) Roles[int(DockRoster[k])]=true;
    for(bool Used:Roles) assert(Used);
    assert(DockPredecessor(1)==0 && DockArrives(1,118,0,true));
    assert(!DockArrives(1,118,0,false) && DockPredecessor(7)==2);
    for(int i=2;i<DockLeadCount;++i)
    {
        assert(i==DockPierCount?DockPredecessor(i)==-1:(DockPredecessor(i)>=0 && DockPredecessor(i)<i && DockPredecessor(i)!=7));
        assert(!DockArrives(i,i<DockPierCount?405:-11901,0,true) && !DockArrives(i,DockEarly[i]-1,0,true));
        assert(DockArrives(i,DockEarly[i],1,true) && DockEarly[i]<=DockApproach[i]);
        assert(!DockArrives(i,DockApproach[i]-1,1,false) && DockArrives(i,DockApproach[i],1,false));
    }
    for(auto Team:DockTeams)
    {
        assert(DockRoster[Team.Guard]==EBot::Guard && DockRoster[Team.Sniper]==EBot::Spire && DockRoster[Team.Spider]==EBot::Spider);
        assert(DockApproach[Team.Guard]==DockApproach[Team.Sniper] && DockApproach[Team.Guard]==DockApproach[Team.Spider]);
        for(int i:{Team.Guard,Team.Spider,Team.Sniper})
        {
            assert(Team.Includes(i) && !DockArrives(i,8550,2,true));
            assert(DockPredecessor(i)==(DockLane(i)==1?2:6));
            assert(DockEarly[i]==(DockLane(i)==1?1540:3100));
            assert(DockArrives(i,DockApproach[i],1,false));
        }
    }
    for(auto Kind:{EBot::Scout,EBot::Heavy,EBot::Ray,EBot::Mill,EBot::Spire,EBot::Spider})
    {
        const auto A=DockAttack(Kind);
        assert(A.Damage>=14 && A.Gap>1 && A.Wind>.5f);
        assert(A.Wind>DockFreeze(Kind));
    }
    assert(near(DockFreeze(EBot::Spire),.42f));
    bool Used[7]={};
    for(auto Kind:DockRoster) Used[int(DockStyle(Kind))]=true;
    for(bool Skill:Used) assert(Skill);
    assert(DockStyle(EBot::Guard)==EPortAttack::Support && DockStyle(EBot::Mill)==EPortAttack::Winch);
    assert(DockStyle(EBot::Ray)==EPortAttack::Rain && DockStyle(EBot::Spire)==EPortAttack::Beam);
    assert(DockStyle(EBot::Scout)==EPortAttack::Fireball && DockStyle(EBot::Heavy)==EPortAttack::Disc);
    assert(DockStyle(EBot::Medic)==EPortAttack::Support && DockLane(7)==1 && DockRoster[7]==EBot::Medic);
    for(auto Model:{EBot::Medic,EBot::Guard})
    {
        const auto A=DockAttack(Model);
        assert(A.Damage==0 && A.Gap==0 && A.Wind==0);
    }
    for(int hz:{10,24,30,48,60,90,120,144,240})
    {
        const float dt=1.f/hz;
        FDockDefense Hull;
        Hull.Set(EDefense::Shield,220,150);
        FFieldRepair Medic;
        assert(FFieldRepair::Missing(Hull)==0);
        Hull.Guard=73;
        Medic.Begin(4);
        int pulses=0;
        for(int i=0;i<2*hz && Medic.Patient>=0;++i)
        {
            if(Medic.Pulse(Hull,dt)) ++pulses;
            if((i+1)*dt<.3799f) assert(!pulses);
        }
        assert(pulses==4 && Hull.Guard==129 && Hull.HP==220 && near(Medic.Cooldown,3.2f));
        Hull.Guard=0; Hull.HP=192;
        Medic.Cooldown=0; Medic.Begin(4);
        for(int i=0;i<hz*2;++i) if(Medic.Pulse(Hull,dt)) {Medic.Cancel(2.6f);break;}
        assert(Hull.HP==206 && !Hull.Guard && Medic.Patient<0 && near(Medic.Cooldown,2.6f));
        for(int i=0;i<hz;++i) assert(!Medic.Pulse(Hull,dt) && Hull.HP==206);
        Hull.HP=217; Medic.Cooldown=0; Medic.Begin(4);
        for(int i=0;i<hz && Medic.Patient>=0;++i) Medic.Pulse(Hull,dt);
        assert(Hull.HP==220 && !Hull.Guard && Medic.Patient<0);
        Hull.HP=0; Medic.Begin(4); assert(!Medic.Pulse(Hull,dt) && !Hull.HP && Medic.Patient<0);
    }
    FDockKit Player;
    FImpactReadback Mark;
    auto Strike=[&](float n)
    {
        const auto Was=Player;
        Player.Harm(n);
        Mark.Record(Was,Player);
    };
    Strike(9);
    assert(Mark.Armor==9 && !Mark.Broke && Mark.Life==0 && !Mark.Critical);
    Strike(56);
    assert(Mark.Armor==56 && Mark.Broke && Mark.Life==0 && !Mark.Critical);
    Strike(22);
    assert(Mark.Armor==0 && !Mark.Broke && Mark.Life==22 && !Mark.Critical);
    Player.Restore();
    Strike(85);
    assert(Mark.Armor==65 && Mark.Broke && Mark.Life==20 && !Mark.Critical);
    Strike(55);
    assert(Mark.Life==55 && Mark.Critical && Player.HP==25);
    Strike(99);
    assert(Mark.Life==25 && !Mark.Critical && Player.HP==0);
    assert(DockAttack(EBot::Heavy,3).Gap<DockAttack(EBot::Heavy,2).Gap);
    for(int hz:{10,30,60,90,120,144,240})
    {
        FSalvageCrane C;
        assert(!C.Ready(-1,311) && !C.Ready(.46f,311) && C.Ready(.45f,311));
        assert(.45f-C.Land/2.56f<=.25f && C.Ready(.85f,0));
        assert(!C.Step(.1f) && C.Height()==410 && C.Shoot() && !C.Shoot());
        assert(!C.Ready(0,311) && !C.Ready(0,0));
        int Hits=0;
        for(int k=0;k<6*hz;++k)
        {
            if(C.Step(1.f/hz)){++Hits;assert(C.Height()==130);}
            assert(C.Height()>=129.99f && C.Height()<=410.01f);
        }
        assert(Hits==1 && C.Height()==410 && !C.Shoot());
    }
    std::puts("Eight roles, two teams, six attacks, guard/medic support, repair caps, interruption, broken shields and crane: OK");
}

static void TideAndCrabs()
{
    static_assert(FTide::MaxBrood==3);
    int crossings=0;
    for(int hz:{10,30,60,90,120,144,240})
    {
        const float dt=1.f/hz;
        for(int phase:{1,2,3})
        {
            FTide Deck;
            assert(Deck.Schedule(phase,dt,true)==ESeaMove::None);
            assert(Deck.Schedule(phase,dt,false)==ESeaMove::Nest);
            assert(Deck.Schedule(phase,dt,true)==ESeaMove::None);
            const auto special=phase==1?ESeaMove::Breaker:phase==2?ESeaMove::Condenser:ESeaMove::Cutter;
            assert(Deck.Schedule(phase,4.f,false)==special);
            assert(Deck.Schedule(phase,40.f,false)==ESeaMove::None);
            if(phase==2)
            {
                assert(!Deck.Sweep() && near(Deck.Duration(),2.85f));
                assert(!Deck.Crossed(0,4,10,-6));
            }
            else
            {
                for(int y=-420;y<=420;y+=7)
                {
                    for(int speed:{-330,0,330})
                    {
                        Deck.Hit=false;
                        int count=0;
                        float old=float(y);
                        for(int i=0;i<=int(Deck.Duration()*hz)+1;++i)
                        {
                            float p=old+speed*dt;
                            p=p>440?440:p<-440?-440:p;
                            if(Deck.Crossed(i*dt,(i+1)*dt,old,p))
                            {
                                assert((i+1)*dt>=FTide::Lead);
                                ++count; ++crossings;
                                Deck.Hit=true;
                            }
                            old=p;
                        }
                        assert(count==1);
                    }
                }
            }
            Deck.Stop(.94f);
            assert(!Deck.Busy() && !Deck.Hit);
            assert(Deck.Schedule(phase,.8f,false)==ESeaMove::None);
            assert(Deck.Schedule(phase,.2f,false)==(phase==1?ESeaMove::Nest:ESeaMove::Barrage));
            FCrabClock C;
            C.Start(phase>1);
            assert(C.Health==C.Full() && C.Live() && C.Repair==(phase>1));
            assert(!C.Charge(false,false,11));
            assert(!C.Charge(true,false,.54f) && C.Fuse>0);
            assert(!C.Charge(true,true,10.f) && C.Fuse==0);
            for(int i=0;i<2*hz;++i)
            {
                bool fired=C.Charge(i==0,false,dt);
                if(fired){ assert(C.Fuse>=.86f && C.Fuse<.861f+dt);break; }
            }
            assert(C.Fuse>=.86f && C.Mend(641,690)==690 && C.Mend(0,770)==154);
            C.Health=0;
            assert(!C.Live());
        }
    }
    std::printf("Boss order and brood priority, 7 cadences, %d moving crossings exactly once, repair cap and interrupt: OK\n",crossings);
}

static void Drive()
{
    using E=EElement;
    for(int slot=0;slot<DockSlots;++slot)
    {
        auto G=DockRoll(7091,EGunKind(slot),E::Arc,1);
        assert(G.Socket>=0 && G.Socket<=2);
        G.Socket=0;
        FRecycler C;
        assert(C.Level==45 && !C.Fire());
        C.Credit(G,true,true);
        const int Boost=C.Level;
        const float Base=FRecycler::Power(G);
        G.Socket=1;
        C.Level=45; C.Credit(G,true,true);
        assert(C.Level<Boost && near(FRecycler::Power(G),Base*1.30f));
        G.Socket=2;
        assert(near(FRecycler::Shield(G,52.f),65.f) && near(FRecycler::Shield(G,4.f),24.f));
        C.Add(87);
        assert(C.Level==100 && C.Fire() && !C.Fire() && C.Level==0);
        for(int n=0;n<=100;++n)
        {
            FRecycler Gate;
            bool OK=(n>=33 && n<=50);
            assert(Gate.Seat(n/100.f)==OK);
            assert(!Gate.Seat(.4f) && !Gate.Seated && Gate.Level==45);
            Gate.Add(Gate.FinishReload(true));
            assert(Gate.Seated==OK && Gate.Level==(OK?63:45));
            assert(Gate.FinishReload(true)==0);
        }
        // Cancelling before insertion leaves the same missing round, even after six attempts.
        FDockWeapon W; W.Equip(G);
        assert(W.Spend() && DockSeat(slot)>FRecycler::End);
        const int Clip=W.Loaded, Stock=W.Reserve;
        for(int i=0;i<6;++i)
        {
            C.BeginReload();
            assert(W.CanLoad() && C.Seat(.4f) && C.Level==0 && !C.Seated);
        }
        assert(!C.Fire() && W.Loaded==Clip && W.Reserve==Stock);
        C.BeginReload();
        assert(!C.FinishReload(true)); // New automatic reload must not inherit the last success.
        C.BeginReload();
        assert(C.Seat(.4f));
        W.Load(1); // Another reward can fill the magazine before insertion.
        const int Full=W.Loaded;
        W.Load();
        assert(!C.FinishReload(W.Loaded>Full) && !C.Seated && !C.FinishReload(true));
        C.Level=94;
        C.BeginReload();
        assert(W.Spend() && C.Seat(.4f));
        W.Load();
        C.Add(C.FinishReload(W.Loaded>Clip));
        assert(C.Level==100 && C.Seated && W.Reserve==Stock-2 && !C.FinishReload(true));
    }
    const E Types[]={E::Arc,E::Acid,E::Heat};
    for(auto First:Types) for(auto Second:Types)
    {
        FResidue R;
        auto G=DockRoll(73,EGunKind::Carbine,First,0);
        assert(R.Mix(First)==ECross::None);
        R.Apply(First,&G);
        const auto Want=First==Second?ECross::None:First!=E::Arc && Second!=E::Arc?ECross::Steam:
            First!=E::Acid && Second!=E::Acid?ECross::Flash:ECross::Short;
        assert(R.Mix(Second)==Want && R.Mix(Second)==ECross::None);
        FDockDefense T;
        T.Set(EDefense::Armor,120,44);
        for(int i=0;i<15;++i) R.Tick(T,.1f);
        assert(R.PairDelay==0);
    }
    std::puts("Seven discharge families, three sockets, six mix orders, reload gate and charge cap: OK");
}

static void Metal()
{
    for(auto Gun:{EGunKind::Carbine,EGunKind::Scatter,EGunKind::Marksman,EGunKind::Pistol,EGunKind::Rocket})
    {
        for(int hz:{10,24,30,48,60,90,120,144,240})
        for(bool Drive:{false,true})
        {
            if(Gun==EGunKind::Scatter && Drive) continue;
            FMetalFlight F;
            F.Start(Gun,Gun==EGunKind::Scatter?8:1,Drive);
            assert(F.Active==(Gun==EGunKind::Scatter?255u:1u));
            const float dt=1.f/hz;
            float t=0; int contacts=0;
            while(F.Distance<F.Limit)
            {
                const float last=F.Distance;
                const float end=F.Advance(dt);
                t+=dt;
                for(float m:{.01f,21.f,800.f,1400.f,7399.99f,7400.f,7400.01f,13500.f})
                    if(m>last && m<=end) ++contacts;
                assert(end>last && end<=F.Limit && t<2.25f);
            }
            assert(contacts==(Drive || Gun==EGunKind::Rocket?6:8));
            assert(t+1.e-4f>=F.Limit/F.Speed && t<F.Limit/F.Speed+dt+.0001f);
            assert(!F.Pierce(8,true) && F.Passed.none());
            if(Drive && Gun==EGunKind::Marksman)
            {
                for(int i:{2,8,10}) assert(F.Pierce(i,false) && F.Passed[i]);
                assert(!F.Pierce(11,false));
            }
            else assert(!F.Pierce(2,false) && F.Passed.none());
        }
        for(int s=0;s<3;++s) for(int c=0;c<=8;++c) for(int k=0;k<=8;++k)
        {
            FDockSalvo Shot;
            auto G=DockRoll(98017,Gun,EElement::Arc,1);G.Socket=s;
            Shot.Roll=G;
            G=DockRoll(47,EGunKind::Kiln,EElement::Heat,0);
            int credit=0;
            for(int i=0;i<8;++i) credit+=Shot.Earn(c==i,k==i);
            assert(Shot.Roll.Seed==98017 && G.Seed!=Shot.Roll.Seed);
            assert(credit==FRecycler::Gain(Shot.Roll,c<8,k<8) && Shot.Earn(false,false)==0);
        }
    }
    std::puts("Flight intervals at 9 cadences, driven penetration, 1215 reward orders and roll snapshots: OK");
}

static void SpiderAndSound()
{
    static_assert(DockSFX::RocketBoom==113);
    static_assert(DockSFX::Weapon(0)==61 && DockSFX::Weapon(6,true)==74);
    for(int i=0;i<DockSlots;++i)
    {
        assert(DockSFX::Weapon(i,true)==DockSFX::Weapon(i)+DockSlots);
        assert(DockSFX::Weapon(i,true)<DockSFX::Empty);
    }
    using F=FSpiderFuse;
    for(int hz : {15,24,30,45,60,75,90,120,144,165,240})
    {
        const float dt=1.f/hz;
        F armed{F::Delay};
        int n=0, blasts=0;
        for(int frame=1;frame<=2*hz;++frame)
        {
            if(armed.Step(dt)){++blasts;n=frame;}
        }
        assert(!armed.Active() && blasts==1 && n*dt>=F::Delay-.0002f && n*dt<F::Delay+dt+.0002f);
        for(int cut=0;cut<n;++cut)
        {
            F interrupted{F::Delay};
            for(int frame=0;frame<cut;++frame) assert(!interrupted.Step(dt));
            interrupted.Time=0;
            assert(!interrupted.Step(2.f) && !interrupted.Active());
        }
        assert((485.f*F::Delay)>F::Radius/2 && (708.f*F::Delay)>2*F::Radius);
    }
    assert(F::Damage(0,0)==74 && F::Damage(110,179)==74);
    for(int cm=111;cm<315;++cm)
        assert(F::Damage(float(cm),0)<F::Damage(float(cm-1),0) && F::Damage(float(cm),0)>24);
    assert(F::Damage(315,0)==0 && F::Damage(0,180)==0);
    std::puts("Spider timer and cancellation at 11 cadences, damage edges and 14 weapon sounds: OK");
}

static void HullAndBrood()
{
    int samples=0;
    for(int slot=0;slot<DockSlots;++slot) for(int grade=0;grade<=3;++grade)
    for(int element=0;element<4;++element) for(int seed=1;seed<=32;++seed)
    {
        const FGunRoll Gun=DockRoll(seed,EGunKind(slot),EElement(element),grade);
        FBreakwater B;
        assert(!B.Fighting() && B.Wake(DockPatrolCount));
        for(int phase=1;phase<=3;++phase)
        {
            for(int i=0;i<DockPatrolCount;++i) assert(B.Receiver(i)==i);
            for(int i=0;i<3;++i) assert(B.Receiver(DockPatrolCount+i)==B.Target());
            const float Guard=phase==1?690.f:phase==2?770.f:380.f;
            const auto Type=phase==1?EDefense::Shield:EDefense::Armor;
            FDockDefense Armor;
            Armor.Set(Type,FBreakwater::Segment-Guard,Guard);
            int shots=0;
            while(Armor.HP>0 && shots<500)
            {
                const float Old=B.Total(Armor.HP+Armor.Guard);
                const float Body=DockDamage(Gun,Armor.Layer(),false,9);
                const float Weak=DockDamage(Gun,Armor.Layer(),true,9);
                assert(Body>0 && Weak>Body);
                assert(Armor.Impact(Body,DockDamage(Gun,EDefense::Core,false,9))>0);
                assert(B.Total(Armor.HP+Armor.Guard)<Old);
                ++shots;
            }
            assert(Armor.HP==0 && B.Sever(B.Target()));
            ++samples;
        }
        assert(B.Cleared==3 && B.Total(0)==0 && !B.Fighting());
    }
    for(int hz:{10,24,30,48,60,75,90,120,144,165,240})
    {
        const float dt=1.f/hz;
        FCrabClock Red,Green,Blue;
        Red.Start(0);Green.Start(1);Blue.Start(2);
        assert(!Red.Frost && !Red.Repair && Green.Repair && Blue.Frost);
        for(const auto* Unit:{&Red,&Green,&Blue})
        {
            auto a=*Unit,b=*Unit;
            assert(a.Strike(11,false)==11 && b.Strike(11,true)==22 && a.Health>b.Health);
            const float Left=a.Health;
            assert(a.Strike(190,true)==Left && !a.Live() && a.Strike(190,true)==0);
        }
        assert(Red.Harm(90,false)==41 && Red.Harm(90,true)==48 && Red.Harm(215,true)>16 && !Red.Harm(216,true));
        assert(Blue.Harm(253,true)==12 && !Blue.Harm(254,true) && !Green.Harm(20,true));
        Green.Reel(true,511,dt);
        assert(Green.Wire==0 && Green.Pace(0)==1);
        for(int i=0;i<hz;++i)
        {
            if(Green.Wire<FCrabClock::Grab) assert(!Green.Linked());
            Green.Reel(true,i?571.f:510.f,dt);
        }
        assert(Green.Linked() && near(Green.Pace(0),.57f) && near(Green.Pace(.1f),.36f));
        Green.Reel(false,310,dt);
        assert(!Green.Linked() && Green.Pace(0)==1);
        Green.Reel(true,350,.5f);Green.Reel(true,616,dt);
        assert(!Green.Linked());
        Green.Reel(true,305,.5f);
        assert(Green.Linked());
        Green.Strike(100,false);
        assert(!Green.Linked() && Green.Pace(0)==1);
        assert(485*.57*FCrabClock::Prime>Blue.Radius()-148);
        assert(485*.36*FCrabClock::Prime>Red.Radius()-90);
    }
    std::printf("%d active segments cleared with body shots only. Weak hits stronger at every layer. Crab controls at 11 cadences: OK\n",samples);
}

int main()
{
    Rolls();Conditions();Backpack();Fight();Rescue();Metal();TideAndCrabs();Drive();SpiderAndSound();HullAndBrood();return 0;
}
