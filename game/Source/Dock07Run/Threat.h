#pragma once
#include <array>
#include <bitset>

enum class EBot : unsigned char { Scout, Heavy, Ray, Spire, Mill, Guard, Spider, Medic };

enum class EPortAttack : unsigned char { Beam, Fireball, Disc, Rain, Winch, Pounce, Support };
enum class EDockPayload : unsigned char { Plain, Slag, Return, Harpoon, Shear };

// Commit at the start of the warning. Early machines teach the basic attack first.
inline constexpr EDockPayload DockPayload(EBot Kind,int Phase,int Salvos,bool Pier,double Range,double Height)
{
    if(Phase>0) return Salvos%2?EDockPayload::Shear:EDockPayload::Plain;
    if(Kind==EBot::Mill && (Range>1740 || Height>157)) return EDockPayload::Harpoon;
    if((Salvos+int(Pier))%2)
    {
        if(Kind==EBot::Scout) return EDockPayload::Slag;
        if(Kind==EBot::Heavy) return EDockPayload::Return;
    }
    return EDockPayload::Plain;
}

inline constexpr EPortAttack DockStyle(EBot Kind)
{
    switch(Kind)
    {
    case EBot::Guard: case EBot::Medic: return EPortAttack::Support;
    case EBot::Scout: return EPortAttack::Fireball;
    case EBot::Heavy: return EPortAttack::Disc;
    case EBot::Ray: return EPortAttack::Rain;
    case EBot::Mill: return EPortAttack::Winch;
    case EBot::Spider: return EPortAttack::Pounce;
    default: return EPortAttack::Beam;
    }
}

struct FAttackPattern
{
    float Wind, Gap, Damage;
};

inline FAttackPattern DockAttack(EBot Kind,int Phase=0)
{
    static constexpr FAttackPattern Attacks[]={
        {.77f,1.26f,27}, {.93f,2.15f,41}, {1.08f,2.90f,21},
        {1.14f,1.62f,54}, {.98f,1.88f,26}, {0,0,0}, {.56f,1.94f,33}, {0,0,0}
    };
    static constexpr FAttackPattern Cannon[]={
        {.97f,1.46f,37}, {.91f,1.32f,42}, {.79f,1.05f,46}
    };
    return Phase>=1 && Phase<=3?Cannon[Phase-1]:Attacks[int(Kind)];
}

inline constexpr float DockFreeze(EBot Kind)
{
    return Kind==EBot::Spire?.42f:Kind==EBot::Mill?.34f:.31f;
}

struct FStrikeTeam
{
    int Guard, Spider, Sniper, Predecessor;
    bool Includes(int Id) const { return Id==Guard || Id==Spider || Id==Sniper; }
};
// The mill and the heavy signal reinforcements. The medic is not a wave trigger.
inline constexpr FStrikeTeam DockTeams[]={{3,4,5,2},{10,8,11,6}};
// The 13 original pier sockets stay in FBX order. Append the earlier approach sectors before the boss.
inline constexpr int DockPierCount=13;
inline constexpr EBot DockLeaders[]={EBot::Scout,EBot::Ray,EBot::Mill,
    EBot::Guard,EBot::Spider,EBot::Spire,EBot::Heavy,EBot::Medic,
    EBot::Spider,EBot::Mill,EBot::Guard,EBot::Spire,EBot::Heavy,
    EBot::Scout,EBot::Heavy,EBot::Spider,
    EBot::Guard,EBot::Spire,EBot::Medic,
    EBot::Mill,EBot::Spider,EBot::Heavy};
inline constexpr int DockApproach[]={0,520,1060,1740,1740,1740,3170,1740,3830,4380,3830,3830,5380,
    -11900,-10610,-9920,-8610,-8610,-8130,-4080,-3930,-4080};
// Earliest X after a kill. Only the acid ray can follow the scout at the entrance.
inline constexpr int DockEarly[]={0,0,940,1540,1540,1540,2350,1540,3100,4380,3100,3100,4571,
    -11900,-11040,-10220,-9030,-9030,-8570,-4430,-4190,-4430};

// Keep old sockets stable for loot, partners and saves. The two wings have independent bodies and routes.
struct FDockWing
{
    EBot Kind;
    int X,Y,Z;
};
inline constexpr FDockWing DockWings[]={
    {EBot::Scout,1040,284,263},
    {EBot::Spider,1630,-35,41},
    {EBot::Ray,2550,319,363},
    {EBot::Scout,3070,-276,322},
    {EBot::Ray,3800,-340,383},
    {EBot::Spider,4290,177,41},
    {EBot::Scout,4730,-264,269},
    {EBot::Heavy,4440,323,407},
    {EBot::Scout,4880,295,227},
    {EBot::Spider,5830,148,41},
    {EBot::Ray,5600,-302,398},
    {EBot::Heavy,6150,320,355},
    {EBot::Scout,6730,115,248},
    {EBot::Spider,-10181,231,41},
    {EBot::Scout,-9680,648,279},
    {EBot::Ray,-8820,658,350},
    {EBot::Spider,-7330,775,41},
    {EBot::Scout,-5620,881,293},
    {EBot::Heavy,-6100,-917,364},
    {EBot::Ray,-2268,823,364},
    {EBot::Scout,-2780,495,185},
    {EBot::Spider,-1850,-484,41},
    {EBot::Spider,1240,26,41},
    {EBot::Scout,1760,-368,360},
    {EBot::Heavy,2750,-292,304},
    {EBot::Spider,3460,201,41},
    {EBot::Scout,3680,320,269},
    {EBot::Scout,4180,-292,185},
    {EBot::Ray,4700,270,392},
    {EBot::Spire,4630,-50,414},
    {EBot::Ray,5200,288,372},
    {EBot::Scout,5900,-326,286},
    {EBot::Spider,5480,110,41},
    {EBot::Scout,6340,-299,214},
    {EBot::Spider,6711,-155,41},
    {EBot::Ray,-10170,-658,341},
    {EBot::Scout,-9510,-614,430},
    {EBot::Scout,-8620,-405,238},
    {EBot::Scout,-7030,-959,319},
    {EBot::Spire,-4800,853,390},
    {EBot::Scout,-6270,882,174},
    {EBot::Spider,-1620,271,41},
    {EBot::Heavy,-2550,-715,346},
    {EBot::Spire,-1400,531,377}
};
inline constexpr int DockLeadCount=sizeof(DockLeaders)/sizeof(*DockLeaders);
inline constexpr int DockPatrolCount=DockLeadCount+sizeof(DockWings)/sizeof(*DockWings);
static_assert(DockPatrolCount==3*DockLeadCount);
inline constexpr int DockTargetCount=DockPatrolCount+6; // three relays and three brood slots
using FDockTargets=std::bitset<DockTargetCount>;
inline constexpr auto DockRoster=[]{
    std::array<EBot,DockPatrolCount> Bots{};
    for(int i=0;i<DockPatrolCount;++i)
        Bots[i]=i<DockLeadCount?DockLeaders[i]:DockWings[i-DockLeadCount].Kind;
    return Bots;
}();
inline constexpr int DockAnchor(int Id){ return Id%DockLeadCount; }
inline constexpr bool DockFront(int Id){ return DockAnchor(Id)>=DockPierCount; }
inline constexpr int DockLane(int Id)
{
    const int Lead=DockAnchor(Id);
    return DockFront(Id)?(Lead-DockPierCount)/3:Lead<3?0:Lead<8?1:2;
}
inline constexpr int DockSector(int Id){ return DockLane(Id)+(DockFront(Id)?0:3); }
inline constexpr int DockLeadOrder(int N){ return (N+DockPierCount)%DockLeadCount; }
inline constexpr int DockOrder(int N){ return DockLeadOrder(N/3)+(N%3)*DockLeadCount; }
inline constexpr int DockWave(int Key){ return Key>=4?Key-3:Key+4; }
static_assert(DockLeadCount==sizeof(DockApproach)/sizeof(DockApproach[0]));
static_assert(sizeof(DockEarly)==sizeof(DockApproach));

inline int DockCheckpoint(const FDockTargets& Survivors)
{
    for(int n=0;n<DockPatrolCount;++n)
    {
        const int i=DockOrder(n);
        if(Survivors[i]) return DockLane(i)+(DockFront(i)?4:0);
    }
    return 3;
}

inline int DockPredecessor(int Id)
{
    if(Id>=DockLeadCount) return DockAnchor(Id);
    if(Id>=DockPierCount)
    {
        constexpr int Leads[]={-1,13,14,15,15,15,17,17,17};
        static_assert(sizeof(Leads)/sizeof(*Leads)==DockLeadCount-DockPierCount);
        return Leads[Id-DockPierCount];
    }
    if(DockRoster[Id]==EBot::Medic) return DockTeams[0].Predecessor;
    for(const auto& Team:DockTeams) if(Team.Includes(Id)) return Team.Predecessor;
    return Id-1;
}

inline bool DockArrives(int Id,double X,int PreviousLeft,bool VanguardDown)
{
    // A rushing player may bring one straggler forward, never the entire port.
    if(PreviousLeft>1) return false;
    Id=DockAnchor(Id);
    return X>=(VanguardDown?DockEarly[Id]:DockApproach[Id]);
}

inline constexpr bool DockKeepCan(int Index)
{
    return Index==0 || Index==2 || Index==4;
}

struct FSalvageCrane
{
    static constexpr float Radius=590, Land=.57f, Recover=3.42f, Rest=4.83f;
    float Time=0;
    bool Fired=false;
    bool Ready(float Inbound,float GuardHP) const
    {
        // A 0.57 s descent advances a heavy by 0.22 of its 2.56 s approach.
        return !Fired && Inbound>=0 && (GuardHP<=0 || Inbound<=.45f);
    }
    bool Shoot()
    {
        if(Fired) return false;
        Fired=true;
        return true;
    }
    bool Step(float dt)
    {
        if(!Fired || Time>=Rest) return false;
        const float Old=Time;
        Time+=dt;
        return Old<Land && Time>=Land;
    }
    float Height() const
    {
        if(Time<Land) return 410-280*(Time/Land)*(Time/Land);
        if(Time<Recover) return 130;
        if(Time>=Rest) return 410;
        const float T=(Time-Recover)/(Rest-Recover);
        return 130+280*T*T*(3-2*T);
    }
};
