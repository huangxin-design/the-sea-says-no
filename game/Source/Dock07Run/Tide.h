#pragma once

enum class ESeaMove : unsigned char { None, Nest, Breaker, Condenser, Cutter, Barrage };

// Only one deck-wide instruction can be live. Separate the jump and crouch checks from proximity fuses.
struct FTide
{
    ESeaMove Move=ESeaMove::None;
    int Next=0;
    float Rest=0, Time=0, DrawIn=0;
    bool Hit=false;

    static constexpr float Lead=1.04f, Travel=1.48f, Fuse=2.85f;
    static constexpr float Waterline=585, Width=1170;
    static constexpr int MaxBrood=3;
    bool Sweep() const { return Move==ESeaMove::Breaker || Move==ESeaMove::Cutter; }
    bool Busy() const { return Move!=ESeaMove::None; }
    float Duration() const { return Sweep()?Lead+Travel:Fuse; }
    float Y(float T) const
    {
        const float F=(T-Lead)/Travel;
        return Waterline-Width*(F<=0?0:F>=1?1:F);
    }
    float ETA(double X,double PlayerY) const
    {
        // The 34 cm capsule can graze either end of the 1 cm probe.
        const int Pad=35+(Move==ESeaMove::Cutter?9:14);
        if(Hit || !Sweep() || X<4780-Pad || X>8220+Pad || PlayerY< -Waterline || PlayerY>Waterline) return -1;
        return Lead+Travel*(Waterline-float(PlayerY))/Width-Time;
    }
    // Use relative motion so neither a fast strafe nor a slow frame can skip the hit.
    bool Crossed(float Before,float After,float PastY,float NowY) const
    {
        if(!Sweep() || Hit || After<Lead) return false;
        return (PastY-Y(Before))*(NowY-Y(After))<=0;
    }
    void Stop(float Delay)
    {
        Move=ESeaMove::None; Time=0; DrawIn=0; Hit=false; Rest=Delay;
    }
    static bool Marked(const auto& Zones)
    {
        for(const auto& Zone:Zones) if(Zone.Left>0) return true;
        return false;
    }
    ESeaMove Schedule(int Stage,float Dt,bool Suppress,bool Firing=false)
    {
        if(Busy() || Suppress) return ESeaMove::None;
        Rest-=Dt;
        // Keep the next move due while the cannon finishes its visible tell.
        if(Rest>0 || (Firing && Next!=0)) return ESeaMove::None;
        const int Step=Next;
        Next=(Next+1)%(Stage==1?2:3);
        if(Step==0){ Rest=Stage==3?2.35f:3.1f; return ESeaMove::Nest; }
        if(Step==2){ Rest=Stage==3?1.23f:1.62f; return ESeaMove::Barrage; }
        Move=Stage==1?ESeaMove::Breaker:Stage==2?ESeaMove::Condenser:ESeaMove::Cutter;
        Time=0; Hit=false; DrawIn=0;
        return Move;
    }
};

// Two direct hits from blind cover may prime one fixed, avoidable deck discharge.
struct FDeckRetort
{
    static constexpr float Fuse=1.48f;
    float Recent=0, Occluded=0, Cooldown=0;
    int Hits=0;
    void Mark()
    {
        if(Cooldown>0) return;
        Recent=2.7f;
        if(Hits<2) ++Hits;
    }
    bool Ready(float Dt,bool Blind,bool Free)
    {
        Cooldown-=Dt;
        Recent-=Dt;
        if(Recent<=0) Hits=0;
        Occluded=Blind && Hits>=2?Occluded+Dt:0;
        if(!Free || Occluded<.36f) return false;
        Hits=0; Occluded=0; Cooldown=3.65f;
        return true;
    }
};

struct FCrabClock
{
    static constexpr float Landing=.84f, Prime=.86f, Restore=154, FrostTime=1.6f;
    static constexpr float Endurance=11.f, Grab=.46f;
    float Age=0, Fuse=0, Health=0, Wire=0;
    bool Repair=false, Frost=false, Delayed=false;
    float Duration() const { return Prime+(Delayed?.32f:0.f); }
    float Full() const { return Repair?68.f:Frost?56.f:48.f; }
    bool Live() const { return Health>0; }
    void Start(int Slot)
    {
        Repair=Slot==1; Frost=Slot==2;
        Age=Fuse=Wire=0; Delayed=false; Health=Full();
    }
    float Radius() const { return Frost?254.f:216.f; }
    float Harm(float Distance,bool Rage) const
    {
        if(Repair || Distance>=Radius()) return 0;
        if(Frost) return 12;
        const float Center=Rage?48.f:41.f;
        if(Distance<=90) return Center;
        return 16+(Center-16)*(Radius()-Distance)/(Radius()-90);
    }
    bool Linked() const { return Repair && Live() && Wire>=Grab; }
    void Reel(bool Sight,float Range,float Dt)
    {
        if(!Repair || !Live() || !Sight || Range>(Wire>0?615:510)) Wire=0;
        else Wire+=Dt;
    }
    float Pace(float Chill) const { return Chill>0?.36f:Linked()?.57f:1.f; }
    float Strike(float Damage,bool Battery)
    {
        const float Loss=Damage*(Battery?2.f:1.f);
        const float Taken=Loss<Health?Loss:Health;
        Health-=Taken;
        return Taken;
    }
    bool Charge(bool Close,bool Hold,float Dt,bool Frozen=false)
    {
        if(Hold){Fuse=0; Delayed=false; return false;}
        if(!Close && Fuse<=0) return false;
        if(Frozen && !Frost && !Repair) Delayed=true;
        Fuse+=Dt;
        return Fuse>=Duration();
    }
    float Mend(float Guard,float Limit) const
    {
        return Guard+Restore<Limit?Guard+Restore:Limit;
    }
};
