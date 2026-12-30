// Offline 60 Hz pressure budget from clear sight, with a standing, fully shielded target.
// One attacker. No input, world, cover, healing items, player attacks or interruptions.
// Fixed phase clocks reserve their normal slots. Only the boss cannon inflicts damage.
#include "EnemyShot.h"
#include "Breakwater.h"
#include "Tide.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>

struct Lane
{
    const char* Name;
    EBot Role;
    int Phase;
    FAttackPattern R2;
};

struct Exposure
{
    float First=0, Broken=0, Down=0;
    int Hits=0;
};

static Exposure Budget(Lane L,bool Old,float Jitter)
{
    const auto Pattern=Old?L.R2:DockAttack(L.Role,L.Phase);
    assert(Pattern.Wind==L.R2.Wind && Pattern.Damage<65);
    const int Range=L.Role==EBot::Mill?2000:1400;
    if(L.Role==EBot::Mill && Old) return {}; // Outside the old winch limit.
    if(L.Role==EBot::Mill) assert(DockPayload(L.Role,0,0,false,Range,0)==EDockPayload::Harpoon);
    const bool Saw=L.Role==EBot::Heavy;
    const bool Flight=!L.Phase && (Saw || L.Role==EBot::Scout);
    const float Recharge=Old?3.75f:FDockKit::RechargeDelay;
    const float Rate=Old?21.f:FDockKit::RechargeRate;
    constexpr float Dt=1.f/60;
    Exposure R;
    FDockKit Kit;
    FBreakwater Boss;
    Boss.Cleared=L.Phase-1;
    FTide Deck;
    struct {float Left=0;} Marks[3];
    float Gap=L.Phase?.41f+.13f*(Boss.Target()-DockPatrolCount):0;
    float Wind=0,Cool=0,Pool=0,Tick=0;
    int Incoming=0;
    for(int Frame=1;Frame<=60*60;++Frame)
    {
        if(Cool>0) Cool=std::max(0.f,Cool-Dt);
        else Kit.Shield=std::min(65.f,Kit.Shield+Dt*Rate);
        if(L.Phase)
        {
            const auto Move=Deck.Schedule(L.Phase,Dt,FTide::Marked(Marks),Wind>0);
            if(Move==ESeaMove::Nest) Gap=std::max(.67f,Gap);
            if(Move==ESeaMove::Barrage)
                for(int i=0;i<Boss.Locks();++i) Marks[i].Left=Boss.Fuse()+.39f*i;
            if(Deck.Busy() && (Deck.Time+=Dt)>=Deck.Duration())
            {
                Deck.Stop(Boss.Rage()?.86f:1.42f);
                Gap=.41f;
            }
            for(auto& Mark:Marks) if(Mark.Left>0) Mark.Left-=Dt;
            if(Deck.Busy()) continue;
            if(FTide::Marked(Marks)){ Gap=std::max(0.f,Gap-Dt); continue; }
        }
        bool Hit=Incoming>0 && --Incoming==0;
        Gap-=Dt;
        if(Wind<=0 && Gap<=0) Wind=Pattern.Wind;
        if(Wind>0 && (Wind-=Dt)<=0)
        {
            Gap=Pattern.Gap+Jitter;
            if(Flight)
            {
                assert(!Incoming);
                const double Travel=Range-34-FEnemyShot::Radius(Saw);
                Incoming=int(std::ceil(Travel/(FEnemyShot::Speed(Saw)*Dt)));
            }
            else if(L.Role==EBot::Ray){ Pool=2.42f; Tick=0; }
            else Hit=true;
        }
        if(Pool>0 && (Pool-=Dt)>0 && (Tick-=Dt)<=0){ Hit=true; Tick=.55f; }
        if(!Hit) continue;
        ++R.Hits;
        Kit.Harm(Pattern.Damage);
        Cool=Recharge;
        if(!R.First) R.First=Frame*Dt;
        if(!R.Broken && !Kit.Shield) R.Broken=Frame*Dt;
        if(!Kit.HP){ R.Down=Frame*Dt; break; }
    }
    return R;
}

int main()
{
    constexpr Lane Group[]={
        {"scout",EBot::Scout,0,{.77f,1.48f,22}},{"saw",EBot::Heavy,0,{.93f,2.84f,36}},
        {"acid",EBot::Ray,0,{1.08f,3.67f,19}},{"sniper",EBot::Spire,0,{1.14f,2.29f,49}},
        {"cable_20m",EBot::Mill,0,{.98f,2.49f,21}},
        {"cannon_1",EBot::Heavy,1,{.97f,1.46f,32}},{"cannon_2",EBot::Heavy,2,{.91f,1.32f,36}},
        {"cannon_3",EBot::Heavy,3,{.79f,1.05f,39}}};
    std::puts("lane,r2_first_s,r3_first_s,r2_break_s,r3_break_s,r2_down_s,r3_down_s,r2_hits,r3_hits,r3_min_s,r3_max_s");
    for(auto L:Group)
    {
        std::array<Exposure,13> Before,After;
        for(int i=0;i<13;++i)
        {
            Before[i]=Budget(L,true,i*.02f);
            After[i]=Budget(L,false,i*.02f);
            assert(L.Role==EBot::Mill?!Before[i].Hits:Before[i].Down>0);
            assert(After[i].Hits>=4 && After[i].Broken>After[i].First && After[i].Down>After[i].Broken);
        }
        auto Earlier=[](Exposure A,Exposure B){ return A.Down<B.Down; };
        std::sort(Before.begin(),Before.end(),Earlier);
        std::sort(After.begin(),After.end(),Earlier);
        const auto& A=Before[6];
        const auto& B=After[6];
        assert((!A.Hits && L.Role==EBot::Mill) || B.Down<A.Down);
        if(!A.Hits)
            std::printf("%s,,%.2f,,%.2f,,%.2f,0,%d,%.2f,%.2f\n",L.Name,B.First,B.Broken,B.Down,B.Hits,After.front().Down,After.back().Down);
        else
            std::printf("%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%d,%.2f,%.2f\n",L.Name,A.First,B.First,A.Broken,B.Broken,
                A.Down,B.Down,A.Hits,B.Hits,After.front().Down,After.back().Down);
    }
}
