#include "FirstShift.h"
#include "Gear.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

void ADockRunner::RigDock()
{
    auto* Pump=Part(TEXT("T_Pump"));
    Pump->SetWorldLocationAndRotation(FVector(2479,-362,0),FRotator(0,-37,0));
    Pump->SetCastShadow(true);
    LiftPlate=Part(TEXT("Lift"));
    LiftPlate->SetWorldLocation(FVector(2350,-220,1));
    LiftPlate->CreateDynamicMaterialInstance(0);
    LiftPlate->SetVectorParameterValueOnMaterials(TEXT("Accent"),FVector(.13,1,.89));
    const FVector Base(3790,280,0);
    auto* Mast=Part(TEXT("Hoist"));
    Mast->SetWorldLocation(Base);
    Mast->SetCastShadow(true);
    Magnet=Part(TEXT("Magnet"));
    Magnet->SetWorldLocation(Base+FVector(0,0,410));
    Magnet->SetCastShadow(true);
    Magnet->CreateDynamicMaterialInstance(0);
    Cable=Part(TEXT("Reel"));
    Cable->SetWorldLocation(Base+FVector(0,0,503));
    Cable->SetWorldScale3D(FVector(1,1,1.78));
    Part(TEXT("Chevron"))->SetWorldLocationAndRotation(FVector(450,-257,2.5),FRotator(0,-86,0));
    Part(TEXT("Chevron"))->SetWorldLocation(FVector(437,-915,2.5));
    RigPanels();
    RigShore();
}

bool ADockRunner::AtLift() const
{
    const FVector P=GetActorLocation();
    return LiftFlight<=0 && !bIsCrouched && GetCharacterMovement()->IsMovingOnGround() &&
        FMath::Abs(P.X-2350)<=90 && FMath::Abs(P.Y+220)<=48 && P.Z<126;
}

void ADockRunner::KickOff()
{
    if(Desk.Active()){ PageHold(); return; }
    if(!Playing() || Compression>0) return;
    if(!AtLift()){Jump();return;}
    GetCharacterMovement()->StopMovementImmediately();
    Compression=.16f;
    Cue(23,.62f);
}

void ADockRunner::StepLift(float dt)
{
    LiftFlight=FMath::Max(0.f,LiftFlight-dt);
    if(Compression<=0) return;
    if(!AtLift()){Compression=0;LiftPlate->SetWorldLocation(FVector(2350,-220,1));return;}
    // Center the spring while compressed. The ensuing ballistic flight clears the awning and the rail.
    const float U=FMath::Min(1.f,dt/Compression);
    AddActorWorldOffset(FVector(0,(-220-GetActorLocation().Y)*U,0),true);
    Compression=FMath::Max(0.f,Compression-dt);
    LiftPlate->SetWorldLocation(FVector(2350,-220,1-1.8*FMath::Sin(PI*Compression/.16f)));
    if(Compression>0) return;
    const FVector P=GetActorLocation();
    if(FMath::Abs(P.Y+220)>3)
    {
        Alert(TEXT("弹射受阻  /  站到蓝板中央再按空格"),1.3f);
        return;
    }
    constexpr double Time=1.355;
    FVector V=(FVector(2510,-1017,298)-P)/Time;
    V.Z-=.5*GetCharacterMovement()->GetGravityZ()*Time;
    LiftFlight=1.11f;
    LaunchCharacter(V,true,true);
    Cue(48,.9f);
    Announce(EPortCall::Lift);
    const FLinearColor Air(.36f,.88f,1);
    for(int i:{-1,1}) Event(EFireFX::Billow,P+FVector(59*i,0,-57),FVector(0,18,324),Air,.55f,135);
    Stroke(TEXT("X_Grit"),P-FVector(0,0,91),FVector::UpVector,FVector(2.9,2.9,2.1),.37f,0,FVector(0,0,82));
}

void ADockRunner::StepCrane(float dt)
{
    if(!Hoist.Fired || Hoist.Time>=FSalvageCrane::Rest) return;
    const bool Land=Hoist.Step(dt);
    const FVector P(3790,280,Hoist.Height());
    Magnet->SetWorldLocation(P);
    Cable->SetWorldLocation(P+FVector(0,0,93));
    Cable->SetWorldScale3D(FVector(1,1,(681-P.Z-93)*.01));
    if(!Land) return;
    const FLinearColor C=DockGear::Color(EElement::Arc);
    Magnet->SetVectorParameterValueOnMaterials(TEXT("Accent"),FVector(.002,.015,.018));
    Cue(23,1.f,P);
    Announce(EPortCall::Hoist);
    Event(EFireFX::Burst,P,FVector(0,0,59),C,.22f,311);
    BurstArt(EDockBlast::Arc,P,2.31f);
    Event(EFireFX::Spokes,P,FVector(0,0,42),C,.42f,643);
    int Struck=0;
    for(int i=0;i<DockPatrolCount;++i)
    {
        auto& E=Drones[i];
        if(E.Inbound>.25f || E.Inbound<0 || E.Armor.HP<=0 || FVector::Dist2D(P,E.Pos)>FSalvageCrane::Radius) continue;
        ++Struck;
        Arc(P,E.Pos,1.94f);
        Stun(E,2.76f);
        const bool Shield=E.Armor.Layer()==EDefense::Shield;
        Impact(i,Shield?E.Armor.Guard:97.f,86.f,EElement::Arc,false,E.Pos,EContact::Chain);
    }
    Alert(FString::Printf(TEXT("磁吊放电   /   截停 %d 台"),Struck),2.2f);
}