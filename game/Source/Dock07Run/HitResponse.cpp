#include "FirstShift.h"
#include "Gear.h"
#include "Components/StaticMeshComponent.h"

void ADockRunner::StrikeRig(FHitRig& Rig,const FVector& Local,const FVector& Point,const FGunRoll* Gun,
                             EElement Element,float Side,float Power,bool Block,bool Chain,bool Overload)
{
    auto& M=Rig.Motion;
    const EGunKind Kind=Gun?Gun->Kind:Element==EElement::Arc?EGunKind::Tesla:EGunKind::Carbine;
    M.Strike(Kind,Side,Power*(Chain?.65f:Block?.36f:1.f));
    if(Block)
    {
        Cue(DockSFX::Brace,.84f,Point);
        return;
    }
    if(Gun && !Chain)
    {
        const int Id=(M.Alternate?DockSFX::DentA:DockSFX::DentB)+int(Kind);
        Cue(Id,Kind==EGunKind::Rocket?.59f:Power>1.f?.89f:.78f,Point);
    }
    if(Element==EElement::Heat) Rig.Scorch=Local;
    if(Element==EElement::Arc || Overload)
    {
        Rig.Fault=Local;
        M.Zap(Overload?.62f:Chain?.14f:.19f);
        if(Overload)
        {
            Rig.ArcIn=0;
            Cue(DockSFX::ShortOut,.86f,Point);
        }
        else if(Chain || Kind!=EGunKind::Tesla) Cue(DockSFX::ContactArc,Chain?.53f:.65f,Point);
    }
}

void ADockRunner::StepBurn(FHitRig& Rig,const FResidue& State,const FVector& At,const FRotator& Facing,
                            bool Burned,float Size,float dt)
{
    const FVector Right=Facing.RotateVector(FVector::RightVector);
    if(Rig.Motion.Shock>0 && (Rig.ArcIn-=dt)<=0)
    {
        Rig.ArcIn=Rig.Motion.Length>.25f?.136f:.185f;
        // Keep the aftershock outside the housing as the struck panel tilts.
        const FVector Out=(View()-At).GetSafeNormal();
        const FVector A=At+Facing.RotateVector(Rig.Fault)+Out*((Rig.Fault.IsNearlyZero()?52.:5.)*Size);
        const FVector B=A+Right*(Rig.Motion.Side*Size*53);
        Stroke(TEXT("V_Fork"),A,Out,FVector(.57,.57,.62)*Size,.097f,0,FVector(0,0,28),1.7f,Noise.FRandRange(-PI,PI),true);
        if(Rig.Motion.Length>.25f)
        {
            Arc(A-Right*28*Size,B,.71f);
            Event(EFireFX::Chip,B,Noise.VRand()*159+FVector(0,0,145),FLinearColor(.29f,.74f,1),.17f,1.7f);
        }
    }
    if(State.Heat<=0 && Rig.Fire && Rig.Fire->IsVisible()) Rig.Fire->SetVisibility(false);
    if(State.Heat<=0 && State.Acid<=0 && !Burned) return;
    const FVector P=At+Facing.RotateVector(Rig.Scorch);
    if(Burned)
    {
        Rig.Motion.Scald=.20f;
        Rig.Ember=!Rig.Ember;
        Cue(Rig.Ember?DockSFX::AshA:DockSFX::AshB,.55f+.06f*State.Stacks,P);
        Event(EFireFX::Chip,P,Noise.VRand()*114+FVector(0,0,192),FLinearColor(1,.25f,.009f),.29f,1.85f);
    }
    if(State.Heat<=0)
    {
        if(State.Acid>0 && (Rig.SmokeIn-=dt)<=0)
        {
            Rig.SmokeIn=.22f;
            Event(EFireFX::Acid,At+Right*Noise.FRandRange(-23,23),FVector(0,0,58),DockGear::Color(EElement::Acid),.33f,39*Size);
        }
        return;
    }
    // Keep one mesh on the actual wound. Only embers and smoke stay in world space.
    if(!Rig.Fire) Rig.Fire=Part(TEXT("V_Crown"));
    const float Near=FMath::Clamp(float(FVector::Distance(View(),P)/236.),.31f,1.f);
    const float W=Size*Near*(.43f+.107f*State.Stacks)*FMath::Min(1.f,State.Heat*6);
    const double Wave=FMath::Sin(Age*19+Rig.Scorch.Y);
    Rig.Fire->SetWorldTransform(FTransform(FRotator(7*Wave,Age*172,5*Wave),
        P+FVector(0,0,3),FVector(W,W,W*(1.08+.21*Wave))));
    Rig.Fire->SetVisibility(true);
    if((Rig.SmokeIn-=dt)<=0)
    {
        Rig.SmokeIn=.143f-.016f*State.Stacks;
        const FVector Glow=P+Right*Noise.FRandRange(-16,16)*W;
        Event(EFireFX::Flame,Glow,FVector(6,0,157),DockGear::Color(EElement::Heat),.29f,74*W);
        if(State.Stacks>1)
            Event(EFireFX::Smoke,Glow+FVector(0,0,18),FVector(23,0,142),FLinearColor(.103f,.073f,.061f),.47f,71*W);
    }
}

bool ADockRunner::TossRig(FHitRig& Rig,const FVector& P,const FVector& Away,float Force,bool Spider,bool Crab,const FVector* ReturnLane)
{
    if(Rig.Motion.Recovery>0) return false;
    const bool Lifted=Rig.Flight.Plan(P,Away,Force,Spider,Crab,[this](const FVector& A,const FVector& B,double Radius)
    {
        FHitResult Wall;
        return !TraceWorld(A,B,Wall,nullptr,float(Radius));
    },ReturnLane);
    if(!Lifted) return false;
    Rig.Motion.Recovery=1.14f;
    Cue(DockSFX::Lift,.73f,P);
    Stroke(TEXT("V_Shards"),P,Away,FVector(.71,.71,1.14),.153f,0,Away.GetSafeNormal()*229,2.f,0,true);
    return true;
}

void ADockRunner::Toss(FDroneState& E,const FVector& Away,float Force)
{
    if(E.Heavy || E.Anchored || E.Inbound>.20f) return;
    const bool Spider=E.Model==EBot::Spider;
    if(!TossRig(E.Hit,E.Pos,Away,Force,Spider,false)) return;
    E.Inbound=0;
    if(E.Armor.HP<=0) return;
    Stun(E,E.Hit.Flight.Duration+.10f);
    if(Spider)
    {
        E.Leap=0;
        E.Route={};
        E.Recovery=FMath::Max(E.Recovery,E.Hit.Flight.Duration+.24f);
    }
}

bool ADockRunner::Fly(FHitRig& Rig,FVector& P,bool Ground,float dt,bool Wreck)
{
    if(!Rig.Flight.Active()) return false;
    if(Rig.Flight.Advance(dt,P))
    {
        if(Ground || !Wreck) Cue(Ground?DockSFX::LandHit:DockSFX::Rebound,Ground?.84f:.57f,P);
        if(Ground)
        {
            const FVector Base=P-FVector(0,0,25);
            Event(EFireFX::Billow,Base,FVector(8,0,58),FLinearColor(.52f,.38f,.21f),.28f,110);
            Stroke(TEXT("X_Sparks"),Base,FVector::UpVector,FVector(.78,.78,.63),.16f);
        }
    }
    return true;
}
