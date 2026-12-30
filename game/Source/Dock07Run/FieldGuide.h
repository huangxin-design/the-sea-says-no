#pragma once

// One card at a time. A cue that has gone stale must not wait in a queue.
struct FFieldGuide
{
    enum Lesson { None, Aim, Intercept, Flank, Cell, Feed, Burst, Crate, Count };
    static constexpr float Duration=4.8f;
    Lesson Active=None;
    unsigned Seen=0;
    float Left=0;
    bool Enabled=true;

    void Toggle()
    {
        Enabled=!Enabled;
        Left=0; Active=None;
        if(Enabled) Seen=0;
    }
    void Step(float Dt,bool Aiming,bool RepairCrab,bool BluePlate,bool Battery,bool Reload,bool Charged,bool Loot)
    {
        if(!Enabled) return;
        const bool Show[]={false,Aiming,RepairCrab,BluePlate,Battery,Reload,Charged,Loot};
        static_assert(sizeof(Show)/sizeof(*Show)==Count);
        Left-=Dt;
        if(Active!=None && (Left<=0 || !Show[Active]))
        {
            if(Left>Duration-1.f) Seen&=~(1u<<Active);
            Active=None;
            Left=.85f;
        }
        if(Left>0) return;
        for(int i=1;i<Count;++i)
        {
            if(!Show[i] || (Seen&(1u<<i))) continue;
            Seen|=1u<<i;
            Active=Lesson(i);
            Left=Duration;
            break;
        }
    }
};
