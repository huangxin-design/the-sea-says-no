// Standalone arithmetic. Add /ITests/EnemyShot and /ISource/Dock07Run.
#include "EnemyShot.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using Shot=FEnemyShot;
static bool Near(double A,double B) { return std::abs(A-B)<1.e-7; }

static void Capsule(bool Saw)
{
    const double R=34+Shot::Radius(Saw);
    const double Height=62+R;
    assert(Near(Shot::Contact({-90,0,0},{90,0,0},62,R),(90-R)/180));
    assert(Near(Shot::Contact({-90,R,0},{90,R,0},62,R),.5));
    assert(Shot::Contact({-90,R+.01,0},{90,R+.01,0},62,R)>1);
    assert(Shot::Contact({0,0,0},{0,0,0},62,R)==0);
    assert(Shot::Contact({0,0,Height+1},{0,0,Height+1},62,R)>1);
    for(int Sign:{-1,1})
        assert(Near(Shot::Contact({0,0,Sign*(Height+40)},{0,0,Sign*(Height-40)},62,R),.5));
    // A crossing between samples counts even if neither end of the shot is inside.
    const FVector A{-100,0,0}, B{100,0,0};
    const double T=Shot::Contact(A-FVector{0,-60,0},B-FVector{0,60,0},62,R);
    assert(Near(T,.5-R/std::sqrt(54400.)));
    // Moving the same direction at the same velocity keeps separation fixed.
    assert(Shot::Contact(A-FVector{0,0,0},B-FVector{200,0,0},62,R)>1);
    assert(Shot::Contact(A,B,62,R)<.4); // player in front of a wall at 40% of sweep
    assert(Shot::Contact(A,B,62,R)>.1); // wall at 10% intercepts first
}

static void Flight(bool Saw,int Hz)
{
    Shot S;
    assert(!S.Active());
    S.Disc=Saw;
    S.Distance=0;
    const double Speed=S.Speed(Saw), R=34+S.Radius(Saw), Dt=1./Hz;
    double Seconds=0, First=-1;
    while(S.Active())
    {
        const double Old=S.Distance;
        const double Frame=S.Advance(Dt);
        assert(Frame>0 && Frame<=1 && S.Distance>Old && S.Distance<=Shot::Range);
        const double T=Shot::Contact({Old-1000,0,0},{S.Distance-1000,0,0},62,R);
        if(T<=1 && First<0) First=Seconds+T*Dt*Frame;
        Seconds+=Dt*Frame;
    }
    assert(Near(First,(1000-R)/Speed));
    assert(Near(Seconds,Shot::Range/Speed));
    assert(S.Distance==Shot::Range);
    assert(Shot::Lead(Saw,1000,.31)>0 && Shot::Lead(Saw,6000,.31)<.7);
    // A standing target at 6 m has time to step clear at ADS speed after release.
    assert((600-R)/Speed>R/298.);
}

static void Variants()
{
    using P=EDockPayload;
    for(bool Pier:{false,true})
    for(int Count=0;Count<8;++Count)
    {
        const bool Second=(Count+int(Pier))%2!=0;
        assert(DockPayload(EBot::Heavy,0,Count,Pier,875,36)==(Second?P::Return:P::Plain));
        assert(DockPayload(EBot::Scout,0,Count,Pier,875,36)==(Second?P::Slag:P::Plain));
        for(auto Role:{EBot::Guard,EBot::Medic})
            assert(DockPayload(Role,0,Count,Pier,2600,500)==P::Plain && DockAttack(Role).Damage==0);
        for(int Stage:{1,2,3}) assert(DockPayload(EBot::Heavy,Stage,Count,Pier,875,36)==(Count%2?P::Shear:P::Plain));
    }
    assert(DockPayload(EBot::Mill,0,0,false,1740,157)==P::Plain);
    assert(DockPayload(EBot::Mill,0,0,false,1741,157)==P::Harpoon);
    assert(DockPayload(EBot::Mill,0,0,false,1740,158)==P::Harpoon);
    // Sample the same wire against the camera pawn's rounded standing and crouched capsules.
    for(int Floor=-4;Floor<=4;++Floor)
    for(int X=-200;X<=200;++X)
    for(double Height:{96.,57.})
    {
        const double Z=Shot::ShearHeight-Height-Floor;
        const FVector Left{-Shot::ShearHalfWidth-X,0,Z}, Right{Shot::ShearHalfWidth-X,0,Z};
        const double R=34+Shot::ShearRadius;
        assert((Shot::Contact(Left,Right,Height-34,R)<=1)==(Height==96));
        const FVector Step{0,44,0};
        assert(Shot::Contact(Left-Step,Right-Step,Height-34,R)>1);
    }
    for(int Miss=0;Miss<=240;++Miss)
    {
        const float Loss=Shot::Splash(27,Miss);
        assert(Loss>=0 && Loss<27 && (Loss>0)==(Miss<Shot::BlastRadius));
        assert(Loss>=Shot::Splash(27,Miss+1));
    }
}

static void Reversal(double dt,double Lane,double Rise)
{
    const double Aim=std::hypot(Lane,Rise);
    Shot S;
    S.Disc=true;
    S.Direction={Lane/Aim,0,-Rise/Aim};
    S.Launch(EDockPayload::Return,Aim);
    assert(S.Limit>Aim && S.Limit<=Aim+270 && 129+(S.Limit-Aim)*S.Direction.Z>=74.99);
    assert(!S.TurnBack());
    double Elapsed=0;
    while(S.Active()) Elapsed+=S.Advance(dt)*dt;
    assert(Near(Elapsed,S.Limit/Shot::Speed(true)));
    assert(S.TurnBack() && S.Returning && S.Active());
    double Wait=0,Travel=0;
    bool Late=false,Clear=false;
    while(S.Active())
    {
        const double Old=S.Distance;
        const double Fraction=S.Advance(dt);
        if(!Fraction){assert(!S.Distance && !Travel);Wait+=dt;continue;}
        Travel+=Fraction*dt;
        const auto Relative=[&](double D)
        {
            const double Beyond=S.Limit-Aim-D;
            return FVector{Beyond*S.Direction.X,0,33+Beyond*S.Direction.Z};
        };
        const FVector A=Relative(Old),B=Relative(S.Distance),Side{0,90,0};
        Late|=Shot::Contact(A,B,62,76)<=1;
        Clear|=Shot::Contact(A-Side,B-Side,62,76)<=1;
    }
    assert(Wait>=Shot::TurnTime-1.e-5 && Wait<=Shot::TurnTime+dt+1.e-5);
    assert(Near(Elapsed,Travel) && Late && !Clear && !S.TurnBack());
    // Reuse the slot for a plain disc. It must fly past the turn point.
    S.Launch(EDockPayload::Plain,Aim);
    assert(!S.Returning && !S.Turn && S.Limit==Shot::Range && !S.PassedEar);
    Shot Slag;
    Slag.Launch(EDockPayload::Slag,Aim);
    double Time=0;
    while(Slag.Active()) Time+=Slag.Advance(dt)*dt;
    assert(Near(Time,Aim/Shot::Speed(false)) && !Slag.TurnBack());
}

int main()
{
    for(bool Saw:{false,true})
    {
        Capsule(Saw);
        for(int Hz:{10,24,30,45,60,90,120,144,240}) Flight(Saw,Hz);
    }
    std::puts("Enemy shot arithmetic passed: 2 radii, 9 cadences, swept moving capsule, contact ordering, ADS dodge and range cutoff");
    Variants();
    int Paths=0;
    for(int Hz:{10,24,30,45,60,90,120,144,240})
    for(int Lane=500;Lane<=3300;Lane+=200)
    for(int Rise:{0,60,170,300,460,650}) {Reversal(1./Hz,Lane,Rise);++Paths;}
    std::printf("R3 disc returns and slag bursts: %d paths each. Shear: 3609 standing + 3609 crouched sites. Payload and reuse checks passed.\n",Paths);
}
