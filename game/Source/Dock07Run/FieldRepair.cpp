#include "FieldRepair.h"
#include "FirstShift.h"
#include "Components/StaticMeshComponent.h"

void ADockRunner::StepRepair(FDroneState& Medic,float dt)
{
    auto& Repair=Medic.Repair;
    auto*& Ampoule=Medic.Trim[0];
    if(Ampoule) Ampoule->SetVisibility(false);
    Repair.Cooldown=FMath::Max(0.f,Repair.Cooldown-dt);
    const FVector Nozzle=Medic.Pos+Medic.Facing.RotateVector(DockShape(Medic.Model).Cannon);
    if(Medic.Inbound>.08f || Medic.Stagger>0 || Protection>0 || Offline>0 || Repair.Cooldown>0)
    {
        if(Repair.Patient>=0) Repair.Cancel(1.2f);
        return;
    }
    auto CanReach=[&](const FDroneState& Ally)
    {
        return Ally.Lane==Medic.Lane && Ally.Model!=EBot::Medic && !Ally.Anchored &&
            Ally.Inbound>=0 && Ally.Inbound<.08f && FFieldRepair::Missing(Ally.Armor)>0 &&
            FVector::DistSquared(Nozzle,Ally.Pos)<FMath::Square(FFieldRepair::Reach) && Clear(Nozzle,Ally.Pos);
    };
    if(Repair.Patient<0)
    {
        int Id=-1;
        float Best=0;
        for(int i=0;i<DockPatrolCount;++i)
        {
            const auto& Ally=Drones[i];
            if(!CanReach(Ally)) continue;
            const float Need=FFieldRepair::Missing(Ally.Armor)/(Ally.Armor.Guard>0?Ally.Armor.MaxGuard:Ally.Armor.MaxHP);
            if(Need>Best){ Best=Need; Id=i; }
        }
        if(Id<0){ Repair.Cooldown=.11f; return; }
        Medic.Alert=true;
        Repair.Begin(Id);
        Medic.MoveIn=0;
        Cue(DockSFX::Medic,.73f,Nozzle);
    }
    auto& Target=Drones[Repair.Patient];
    if(!CanReach(Target)){ Repair.Cancel(.76f); return; }
    const double Travel=DockLine::Unit(1.-Repair.Delay/(Repair.Pulses==4?.38:.30));
    const FVector Path=Target.Pos-Nozzle;
    const FVector Injection=Nozzle+Path*Travel+FVector(0,0,116*Travel*(1.-Travel));
    Fit(Ampoule,TEXT("H_Injector"),Injection,FRotationMatrix::MakeFromZ(Path+FVector(0,0,116*(1.-2.*Travel))).ToQuat(),1.05);
    const FLinearColor Mint(.023f,1.f,.42f);
    if((Repair.Sparks-=dt)<=0)
    {
        Repair.Sparks=.062f;
        const FVector Span=Target.Pos-Nozzle;
        const FVector Right=GetControlRotation().RotateVector(FVector::RightVector);
        const int Links=FMath::Clamp(int(Span.Size()/142),3,7);
        const float Start=FMath::Frac(Age*3.85f);
        for(int i=0;i<Links;++i)
        {
            const double U=(Start+i)/Links;
            const FVector A=Nozzle+Span*U;
            const FVector B=Nozzle+Span*FMath::Min(1.,U+.41/Links);
            Event(EFireFX::Trail,A,B,Mint,.074f,1.45f);
            if((i==1 || i==Links-2) && U<.91)
            {
                const FVector Cross=(A+B)*.5;
                for(FVector Axis:{Right,FVector::UpVector})
                    Event(EFireFX::Trail,Cross-Axis*11,Cross+Axis*11,Mint,.079f,5.7f);
            }
        }
    }
    if(Repair.Pulse(Target.Armor,dt))
    {
        Ampoule->SetVisibility(false);
        Cue(DockSFX::Injector,.52f,Target.Pos);
        Cue(DockSFX::Fix,.46f,Target.Pos);
        const FVector Mark=Target.Pos+FVector(0,0,DockShape(Target.Model).Half.Z+37);
        Event(EFireFX::Star,Nozzle,FVector::ZeroVector,Mint,.16f,54);
        for(FVector Axis:{GetControlRotation().RotateVector(FVector::RightVector),FVector::UpVector})
            Event(EFireFX::Trail,Mark-Axis*21,Mark+Axis*21,Mint,.28f,8);
    }
}