// Deterministic shot / supply worksheet. No actors, engine, input or game execution.
#include "Breakwater.h"
#include "Interaction.h"
#include "FieldGuide.h"
#include "Handling.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>

static void Rules()
{
    for(int Slot=0;Slot<DockSlots;++Slot)
    for(int Reserve=0;Reserve<=7;++Reserve)
    {
        FDockPack P;
        const int Active=Slot%2;
        auto& W=P.Belt[Active];
        auto& K=P.Belt[1-Active];
        K.Equip(DockRoll(1,EGunKind::Carbine,EElement::Arc,0));
        W.Equip(DockRoll(72,EGunKind(Slot),EElement::Arc,0));
        const int N=W.Gun.MagSize;
        K.Reserve=Reserve*K.Gun.MagSize; W.Reserve=Reserve*N;
        P.ReturnCell(Active);
        const int Added=Reserve<3 && Slot!=6?2:1;
        assert(W.Loaded==N && W.Reserve==std::min(7,Reserve+Added)*N);
        assert(K.Reserve==(Reserve+int(Reserve<2))*K.Gun.MagSize);
        W.Reserve=Reserve*N;
        assert(P.Recover(Active,2)==(Reserve<3?(Slot==6?1:2):0)*N);
        K.Reserve=Reserve*K.Gun.MagSize;
        assert(P.Recover(1-Active,2)==(Reserve<3?2:0)*K.Gun.MagSize);
        assert(K.Loaded==K.Gun.MagSize);
    }
    for(int Slot=0;Slot<DockSlots;++Slot)
    for(float Hz:{10.f,24.f,30.f,60.f,90.f,120.f,240.f})
    for(float Press:{.15f,.33f,.42f,.50f,.51f})
    {
        FRecycler Cell;
        const bool Fast=Press>=.33f && Press<=.50f;
        Cell.BeginReload();
        assert(Cell.Seat(Press)==Fast && !Cell.Seat(.40f));
        const float Total=DockRoll(14,EGunKind(Slot),EElement::Arc,0).Reload;
        const float Mark=DockSeat(Slot);
        float P=Press;
        int Seats=0,Locks=0,Steps=0;
        while(P<1)
        {
            float Old=P;
            P+=Cell.FeedRate()/(Total*Hz);
            ++Steps;
            if(Old<Mark && P>=Mark){ ++Seats; Cell.Add(Cell.FinishReload(true)); }
            if(Old<Mark+.096f && P>=Mark+.096f){ assert(Seats==1); ++Locks; }
            assert(Steps<1200);
        }
        assert(Seats==1 && Locks==1 && Cell.Level==(Fast?63:45));
        assert(!Fast || Press*Total+Steps/Hz<.8f*Total);
        Cell.BeginReload(); assert(Cell.FeedRate()==1);
    }
    for(int Remaining=0;Remaining<=31;++Remaining)
    {
        FDockWeapon K;
        K.Equip(DockRoll(Remaining,EGunKind::Carbine,EElement::Arc,0));
        K.Reserve=Remaining;
        K.Loaded=Remaining%K.Gun.MagSize;
        const int Was=K.Loaded;
        K.Load(K.Gun.MagSize/2);
        assert(K.Loaded+K.Reserve==Was+Remaining);
        assert(K.Loaded-Was==std::min({K.Gun.MagSize-Was,Remaining,K.Gun.MagSize/2}));
    }
    FFieldGuide H;
    for(int L=1;L<FFieldGuide::Count;++L)
    {
        H.Step(1,L==1,L==2,L==3,L==4,L==5,L==6,L==7);
        assert(H.Active==L);
        H.Step(5,false,false,false,false,false,false,false);
        assert(H.Active==FFieldGuide::None);
    }
    H.Step(1,true,true,true,true,true,true,true);
    assert(H.Active==FFieldGuide::None);
    H.Toggle(); H.Step(2,true,true,true,true,true,true,true);
    assert(!H.Enabled && H.Active==FFieldGuide::None);
    H.Toggle(); H.Step(.1f,true,true,true,true,true,true,true);
    assert(H.Active==FFieldGuide::Aim);
    H.Step(.1f,false,true,false,false,false,false,false);
    H.Step(.9f,false,true,false,false,false,false,false);
    assert(H.Active==FFieldGuide::Intercept);
}

struct FBudget
{
    int Done=0, Primary=0, Pistol=0, Bursts=0, Reloads=0, Cells=0, Spare=0, Resupply=0;
    float Clock=0, DryWait=0, Quay=0, Pier=0;
};

static FBudget Cost(int Seed,int Aim,int Plan)
{
    const bool R3=Plan!=0 && Plan!=3, Skills=Plan!=2;
    FDockPack P;
    FDockKit Kit;
    FRecycler Charge;
    auto& K=P.Belt[0];
    K.Equip(DockRoll(Seed,EGunKind::Carbine,EElement::Arc,0));
    auto& Side=P.Belt[1];
    Side.Equip(DockRoll(0x924f7321u+Seed,EGunKind::Pistol,EElement::Kinetic,1));
    if(!R3)
    {
        K.Gun.MagSize-=3; Side.Gun.MagSize-=2; K.Gun.Reload*=1.8f/1.52f;
        K.Equip(K.Gun); Side.Equip(Side.Gun);
    }
    FBudget B;
    // 185 m net travel at walking pace. Charge the whole route outside firing time.
    // +0.72 s to acquire each target, +2.5 s per sector to break contact, +3s to shut down.
    int Hits=0,Phase=Seed%100,BurstPhase=(Seed*13)%100,Slot=0;
    float Terminal=-18;
    auto Draw=[](int& Roll,int Odds){Roll+=Odds; if(Roll<100) return false; Roll-=100;return true;};
    auto Supply=[&](bool Final)
    {
        if(Final)
        {
            float Wait=std::max(0.f,Terminal+18-B.Clock);
            B.Clock+=Wait; B.DryWait+=Wait;
            Terminal=B.Clock;
        }
        if(DockSupply(P,Kit)){ ++B.Resupply; B.Clock+=1.1f; }
    };
    for(int i=0;i<DockPatrolCount+3;++i)
    {
        const bool Boss=i>=DockPatrolCount;
        const int Id=Boss?i:DockOrder(i);
        const int Stage=i-DockPatrolCount;
        if(i==0 || i==9 || i==18 || i==27 || i==36 || i==51 || i==66) B.Clock+=2.5f;
        B.Clock+=.72f+(i<27?115.f/27:i<66?54.f/39:16.f/3)/4.85f;
        if(i==27 || i==36 || i==51 || i==66) Supply(i==66);
        FDockDefense T;
        if(Boss)
        {
            const float Cover=Stage==0?690.f:Stage==1?770.f:380.f;
            T.Set(Stage?EDefense::Armor:EDefense::Shield,FBreakwater::Segment-Cover,Cover);
            B.Clock+=Stage?1.35f:1.f;
        }
        else T=DockPatrolArmor(Id);
        const bool Plate=!Boss && DockRoster[Id]==EBot::Guard;
        // An EMP at 3 m on the first guard, flank the second, meet the last head-on.
        if(Skills && (Id==16 || (Plan>=3 && (Id==10 || Id==DockPatrolCount))))
        {
            const float Raw=335*(1-.59f*300/755);
            --Kit.Grenades;
            T.Impact(Raw*3.2f,Raw*.47f);
            B.Clock+=.37f;
        }
        if(Skills && Id==3) B.Clock+=2;
        int SinceFull=0;
        while(T.HP>0)
        {
            const int Next=K.Loaded+K.Reserve>0?0:1;
            auto& W=P.Belt[Next];
            const auto& G=W.Gun;
            if(Slot!=Next){ Slot=Next; B.Clock+=.45f; }
            const bool Drive=Skills && Slot==0 && Charge.Level==100 && ++SinceFull>7;
            if(Drive)
            {
                assert(Charge.Fire());
                if(R3) K.Load(K.Gun.MagSize/2);
                ++B.Bursts; SinceFull=0;
                B.Clock+=.39f;
            }
            else
            {
                if(!W.Loaded && !W.Reserve)
                {
                    if(!Boss) return B;
                    Supply(true);
                    continue;
                }
                if(!W.Loaded)
                {
                    Charge.BeginReload();
                    if(Skills && (B.Reloads+Seed)%2==0) Charge.Seat(.42f);
                    B.Clock+=G.Reload*(.42f+.58f/(R3?Charge.FeedRate():1.f));
                    ++B.Reloads;
                    W.Load(); Charge.Add(Charge.FinishReload(true));
                }
                if(Slot) ++B.Pistol; else ++B.Primary;
                assert(W.Spend());
                B.Clock+=G.Interval;
            }
            assert(B.Primary+B.Pistol<6000 && B.Bursts<300);
            for(int J=0;J<(Drive?3:1) && T.HP>0;++J)
            {
                if(!(Drive?Draw(BurstPhase,Aim+12):Draw(Phase,Aim))) continue;
                const bool Block=Plate && T.Guard>0 && (!Skills || Id==10);
                const bool Weak=(Hits++ +Seed)%5==0 && !Block;
                auto Damage=[&](EDefense Layer)
                {
                    if(Drive) return FRecycler::Power(G)*(Weak?G.Crit:1.f)*DockMultiplier(G.Element,Layer);
                    return DockDamage(G,Layer,Weak,14,{W.Loaded+1});
                };
                if(R3 && Block) FDockPlate::Block(T,Damage(T.Layer()),G.Element);
                else
                {
                    T.Impact(Damage(T.Layer()),Damage(EDefense::Core));
                    if(!Drive) Charge.Credit(G,Weak,T.HP<=0);
                }
            }
        }
        ++B.Done;
        if(Boss)
        {
            if(R3 && Stage<2 && !P.Recover(Slot,2)) P.Recover(1-Slot,2);
            continue;
        }
        // Equal collection share in both versions. Ignore random drops, chain hits,
        // capacitor explosions, compactor/valve damage, new guns and brood refunds.
        if((Seed+i)%3)
        {
            ++B.Cells;
            Charge.Add(8);
            if(R3) P.ReturnCell(Slot);
            else P.Belt[Slot].Restock(1);
        }
        if(R3 && (Id==15 || Id==18))
        {
            K.Restock(2); Side.Restock(2);
            B.Clock+=.65f;
        }
        if(Id==13 || Id==17 || Id==2)
        {
            int Grade=Id==13?1:2;
            if(Kit.Salvage(P.Belt[Slot],Grade,Charge.Level)){ Charge.Add(32); B.Clock+=.55f; }
        }
        if(i==26) B.Quay=B.Clock;
        if(i==65) B.Pier=B.Clock-B.Quay;
    }
    B.Clock+=3;
    B.Spare=K.Loaded+K.Reserve;
    return B;
}

int main()
{
    Rules();
    constexpr int N=4096;
    std::puts("mode,hit_pct,seeds,full_clear,quay_clear,k7_p50,p8_p50,bursts_p50,reloads_p50,cells_p50,spare_k7_p50,stations_p50,terminal_wait_p50,outer_p50,pier_p50,boss_p50,clear_p10,clear_p50,clear_p90");
    for(int Mode:{0,1,2,3,4})
    for(int Accuracy:{25,35,40,45,50,65})
    {
        int Count=0,Approach=0;
        std::array<std::array<float,N>,12> X{};
        for(int Seed=0;Seed<N;++Seed)
        {
            auto R=Cost(Seed,Accuracy,Mode);
            Approach+=R.Done>=27;
            if(R.Done!=DockPatrolCount+3) continue;
            for(int k=0;k<7;++k)
            {
                const int A[]={R.Primary,R.Pistol,R.Bursts,R.Reloads,R.Cells,R.Spare,R.Resupply};
                X[k][Count]=float(A[k]);
            }
            X[7][Count]=R.DryWait;
            X[8][Count]=R.Quay;
            X[9][Count]=R.Pier;
            X[10][Count]=R.Clock-R.Quay-R.Pier;
            X[11][Count++]=R.Clock;
        }
        const char* Names[]={"R2_loadout","R6","R6_no_burst_or_fast_reload_or_flank","R2_loadout_three_EMP","R6_three_EMP"};
        std::printf("%s,%d,%d,%d,%d",Names[Mode],Accuracy,N,Count,Approach);
        for(int k=0;k<12;++k)
        {
            auto& Samples=X[k];
            std::sort(Samples.begin(),Samples.begin()+Count);
            if(k<11) std::printf(",%.2f",Count?Samples[Count/2]:-1.f);
            else for(int Pct:{10,50,90}) std::printf(",%.2f",Count?Samples[Count*Pct/100]:-1.f);
        }
        std::puts("");
    }
}
