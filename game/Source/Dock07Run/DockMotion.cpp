#include "FirstShift.h"
#include "Hardpoints.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

void ADockRunner::StepCamera(float dt)
{
    if(FinishTime>0) return;
    auto* Move=GetCharacterMovement();
    const auto& Tuning=Feel[Current];
    const float Previous=LastShot;
    LastShot+=dt;
    if(LastShot<=.235f+dt)
        Weapon->SetScalarParameterValueOnMaterials(TEXT("Pulse"),FMath::Square(FMath::Max(0.f,1-LastShot/.235f)));
    if(Offline<=0 && Controller && (Previous<.2f || Recoil.ReturnUp!=0 || Recoil.ReturnSide!=0))
    {
        FRotator Rot=GetControlRotation();
        const float Pitch=FRotator::NormalizeAxis(Rot.Pitch);
        const auto Step=Recoil.Advance(Current,Previous,LastShot,Pitch,Tuning);
        if(Step.Pitch!=0 || Step.Yaw!=0)
        {
            Rot.Pitch=Pitch+Step.Pitch;
            Rot.Yaw+=Step.Yaw;
            Controller->SetControlRotation(Rot);
        }
    }
    if(Move->IsFalling()) AirTime+=dt;
    else if(AirTime>0)
    {
        Landing=FMath::Min(1.f,AirTime*2.6f);
        if(AirTime>.14f && Playing())
        {
            const FVector Foot=GetActorLocation();
            const bool OnSteel=DockMix::Grating(Foot.X,Foot.Y) || Quay::Grating(Foot.X,Foot.Y);
            Cue(DockSFX::Land,OnSteel?.36f:.29f+.48f*Landing);
            if(OnSteel) Cue(DockSFX::GrateB,.26f+.53f*Landing);
        }
        AirTime=0;
    }
    Landing=FMath::Max(0.f,Landing-5*dt);
    GripYaw=FMath::FInterpTo(GripYaw,0.f,dt,11);
    GripPitch=FMath::FInterpTo(GripPitch,0.f,dt,11);
    const float Speed=GetVelocity().Size2D();
    const float ForwardMotion=FVector::DotProduct(GetVelocity(),GetActorForwardVector());
    const bool Running=bSprint && !bIsCrouched && ForwardMotion>55 && !bAim && !bTrigger && Loading<=0 && Playing();
    const float Pace=Crabs[1].Clock.Pace(Chill);
    Move->MaxWalkSpeed=Pace*(Running?708.f:bAim?298.f:485.f);
    Move->MaxWalkSpeedCrouched=Pace*230.f;
    SprintAmount=FMath::FInterpTo(SprintAmount,Running?1.f:0.f,dt,12);
    const bool Aim=bAim && Playing() && Loading<=0 && Throwing<=0 && Change<=0;
    ADS=FMath::FInterpConstantTo(ADS,Aim?1.f:0.f,dt,1.f/Tuning.ADS);
    const float Blend=ADS*ADS*(3-2*ADS);
    const float TargetFOV=Tuning.FOV;
    Camera->SetFieldOfView(FMath::Lerp(float(Desk.Options.Value[DockLedger::Angle])+SprintAmount*5,TargetFOV,Blend));
    int Width=0,Height=0;
    if(auto* PC=Cast<APlayerController>(Controller)) PC->GetViewportSize(Width,Height);
    const float Aspect=Height>0?float(Width)/Height:1.778f;
    const float ArmFov=FMath::Clamp(FMath::RadiansToDegrees(2*FMath::Atan(Aspect*.39386f)),68.f,103.f);
    Camera->SetFirstPersonFieldOfView(FMath::Lerp(ArmFov,ArmFov*.87f,Blend));
    CrouchEye=FMath::FInterpTo(CrouchEye,bIsCrouched?1.f:0.f,dt,20.f);
    // Capsule half height changes by 39 cm immediately. Smooth only the eye offset.
    Camera->SetRelativeLocation(FVector(0,0,69+(bIsCrouched?39:0)-CrouchEye*49));
    Walk+=Speed*.021f*dt;
    const float Weight=FMath::Min(1.f,Speed/485)*(Move->IsFalling()?.06f:1.f)*(1-Blend*.975f);
    const float Shake=FMath::Sin(2*Walk)*Weight, Sway=FMath::Sin(Walk)*Weight;
    const float LoadP=Loading>0 ? 1-Loading/Gun().Gun.Reload : 0;
    const auto Feed=DockFeed(Current,LoadP);
    const auto Raise=DockPresent(Current,Feed,Loading>0 && bEmptyReload);
    const float Relax=1-Blend;
    const float Stow=FMath::Clamp(FMath::Max3(Change/.29f,Throwing/.37f,
        FinishTime>0||Offline>0?1.f:0.f),0.f,1.f);
    const FWeaponPose& Pose=DockPose(Current);
    const auto GunStroke=Recoil.Pose(Current,LastShot,Blend);
    Kick=GunStroke.Action;
    FVector Handle=FMath::Lerp(Pose.Hip,FVector(Pose.Eye,0,0),Blend);
    Handle+=FVector(-GunStroke.Back*Tuning.Rear+Raise.X,.64*Sway+Raise.Y+SprintAmount*3.2+.43*GripYaw*Relax,
        .52*Shake+GunStroke.Lift*.33+Raise.Z-37*Stow-5*SprintAmount-.73*Landing+.12*FMath::Sin(2.7f*Age)*Relax);
    const FRotator Angle(Relax*(Pose.Pitch+GripPitch)+GunStroke.Lift*Tuning.Rise+Shake*.27-16*Stow-8*SprintAmount+Raise.Pitch-Landing,
        (Pose.Yaw+GripYaw)*Relax+.38*Sway+Raise.Yaw-16*SprintAmount,
        GunStroke.Roll+Raise.Roll-12*SprintAmount);
    const float Flinch=FMath::Max(0.f,(Hurt-.32f)/.22f)*(.18f+.82f*Relax);
    const float ImpactScale=Flinch*(Loss.Life>0?1.f:Loss.Broke?.84f:.48f);
    Handle+=FVector(-1.2,-FMath::Sin(DamageBearing)*1.6f,-1.13)*ImpactScale;
    Weapon->SetRelativeLocationAndRotation(Handle,Angle+FRotator(-ImpactScale*1.24f,0,-ImpactScale*FMath::Sin(DamageBearing)*3.1f));
    StepHands(LoadP);
}

void ADockRunner::StepHands(float Progress)
{
    const auto Feed=DockFeed(Current,Progress);
    // Both meshes retain the sight origin. Rotate the glove around its own palm.
    static const float Hand[]={35.f,30.9f,37.7f,34.7f,30.7f,6.2f,31.4f};
    static const float Well[]={13.1f,11.4f,11.7f,12.1f,12.2f,0.f,18.7f};
    static const float GripZ[]={-23.f,-20.3f,-21.6f,-22.4f,-24.f,-23.37f,-21.84f};
    const FVector Palm(Hand[Current],Current==6?-2.3:Current==5?.34:0.,Current==6?-18.5:Current==5?-13.1:-12.6);
    const FVector Socket(Well[Current],Current==6?-7.16:0.,GripZ[Current]);
    const auto Mag=DockCartridge(Current,Feed);
    const FRotator Tilt(Mag.Pitch,Mag.Yaw,Mag.Roll);
    Magazine->SetRelativeLocationAndRotation(Socket-Tilt.RotateVector(Socket)+FVector(Mag.X,Mag.Y,Mag.Z),Tilt);
    const auto Grip=DockPalm(Current,Feed,Mag,Loading>0 && bEmptyReload);
    const FVector Catch=FMath::Lerp(Palm,Socket,Feed.Reach)+FVector(Grip.X,Grip.Y,Grip.Z);
    const FRotator Wrist(Grip.Pitch,Grip.Yaw,Grip.Roll);
    Support->SetRelativeLocationAndRotation(Catch-Wrist.RotateVector(Palm),Wrist);
    StepReceiver(Progress);
}

void ADockRunner::StepCarrier(float dt)
{
    const float Lift=FMath::Clamp(FinishTime*.57f,0.f,1.f);
    const float Leave=FMath::Clamp((FinishTime-1.f)*.26f,0.f,1.f);
    FVector P=CarrierHome.GetLocation()+CarrierHome.TransformVectorNoScale(FVector(184,365,0))*Leave;
    const float Anger=Boss.Rage()?1.f:Boss.Fighting()?.35f:0.f;
    const float Shock=FMath::Max(0.f,Boss.Handoff-.4f);
    P.Z+=FMath::Sin(Age*1.43f)*5+Lift*23+Anger*9*FMath::Sin(Age*3.5f)+Shock*23;
    Carrier->SetActorLocationAndRotation(P,CarrierHome.Rotator()+FRotator(Shock*6,Lift*15+Anger*3*FMath::Sin(Age*2.4f),1.6f*FMath::Sin(Age*.81f)+Anger*3*FMath::Sin(Age*3.24f)));
    const FTransform Rig=Carrier->GetActorTransform();
    const float Open=Boss.Fighting()?Boss.Rage()?1.f:Boss.Phase()==2?.61f:0.f:0.f;
    ShellOpen=FMath::FInterpConstantTo(ShellOpen,Open,dt,.76f);
    RedHeat=FMath::FInterpConstantTo(RedHeat,Boss.Rage()?1.f:0.f,dt,.94f);
    const float Raise=Tide.Move==ESeaMove::Breaker && Tide.Time<FTide::Lead?1.f:0.f;
    ClawDrive=FMath::FInterpConstantTo(ClawDrive,Raise,dt,Raise>0?1.7f:6.4f);
    Carcass->SetWorldTransform(Rig);
    Crown->SetWorldTransform(FTransform(FRotator(0,0,8*ShellOpen),FVector(50*ShellOpen,0,48*ShellOpen))*Rig);
    for(int k=0;k<2;++k)
    {
        const float Side=k?1.f:-1.f;
        const float Scale=k?.75f:1.06f;
        const float ClawAngle=(k?3:32)*ClawDrive+Lift*13+Anger*6*FMath::Sin(3.88f*Age+2*k);
        FTransform Arm(FRotator(-ClawAngle,Side*(-27-8*Anger-7*ClawDrive),Side*(16+Anger*15)),
                       FVector(-149,Side*310,259+ClawDrive*33),FVector(Scale));
        Claws[k]->SetWorldTransform(Arm*Rig);
        if(!k) Cuff->SetWorldTransform(FTransform(FRotator(0,9,-21),FVector(-118,-70,131),FVector(1.20))*Arm*Rig);
        if(Eyes[k]) Eyes[k]->SetRelativeRotation(EyeRest[k]+FRotator(0,Side*FMath::Sin(Age*1.52f)*5,-Side*Lift*10));
        const float Unfold=FMath::Min(1.f,ShellOpen*1.66f);
        Wings[k]->SetWorldTransform(FTransform(FRotator(0,-Side*8,Side*(4+78*ShellOpen)),
            FVector(-70,372*Side,344),FVector(1,Side,1))*Rig);
        Stays[k]->SetVisibility(Unfold>.04f);
        Aerials[k]->SetVisibility(Unfold>.04f);
        if(Unfold>.04f)
        {
            Aerials[k]->SetWorldTransform(FTransform(FRotator(0,-Side*21+14*FMath::Sin(Age*1.94f),Side*(32-21*Unfold+43*RedHeat)),
                FVector(55,Side*399,325+226*Unfold),FVector(Unfold))*Rig);
        }
        Furnaces[k]->SetVisibility(RedHeat>.04f);
        if(RedHeat>.04f)
            Furnaces[k]->SetWorldTransform(FTransform(FRotator(0,-Side*14,Side*11),
                FVector(94,Side*184,486+124*RedHeat),FVector(1.22,Side*1.22,RedHeat*1.22))*Rig);
    }
    if(FinishTime>0)
    {
        FinishTime+=dt;
        // The switch ends combat. The pier lip hides the trap doors from the console.
        const FVector Eye(7630,474,205);
        const float A=FMath::Clamp((FinishTime-(Returned?1.81f:.44f))/(Returned?1.12f:1.86f),0.f,1.f);
        const float S=A*A*(3.f-2.f*A);
        const FVector Target=FMath::Lerp(FVector(7730,940,-20),P+FVector(0,0,330),S);
        Camera->SetWorldLocationAndRotation(Eye,(Target-Eye).Rotation());
        Camera->SetFieldOfView(93.f+3.f*S);
    }
}

void ADockRunner::DamagePlayer(float Damage,const FVector& From)
{
    if(!Playing() || Protection>0) return;
    const auto Was=Kit;
    if(Kit.Harm(Damage)<=0) return;
    Loss.Record(Was,Kit);
    PriorShield=FMath::Max(PriorShield,Was.Shield);
    PriorLife=FMath::Max(PriorLife,Was.HP);
    ChipTime=.34f;
    Recharge=FDockKit::RechargeDelay;
    DamageBearing=FMath::DegreesToRadians(FRotator::NormalizeAxis((From-View()).Rotation().Yaw-GetControlRotation().Yaw));
    Hurt=.54f;
    if(Loss.Broke){PlateBreak=.88f;Cue(40,.94f);}
    else if(Loss.Armor>0) Cue(39,.79f);
    if(Loss.Life>0) Cue(41,Loss.Broke?.84f:.97f);
    if(Loss.Critical && Was.HP>25) HeartIn=0;
    if(Kit.HP<=0)
    {
        Offline=2.15f; ++Deaths;
        ClearEnemyShots(); ClearMetal();
        for(auto& Unit:Drones){ EndAttack(Unit); DisarmSpider(Unit); Unit.Wind=0; }
        ReleaseLine(Crabs[1].Line,true,true);
        Crabs[1].Clock.Wire=0;
        for(auto& Unit:Drones) Unit.Repair.Cancel(1.f);
        ClearKeys(); Loading=0; Volley=0; VolleyIn=0;
        GetCharacterMovement()->StopMovementImmediately();
    }
}

void ADockRunner::Respawn()
{
    const FVector Locations[]={FVector(118,-118,101),FVector(3034,2,101),FVector(4571,0,101),FVector(6694,423,101),
        FVector(-11552,-118,101),FVector(-8160,53,101),FVector(-3880,-12,101)};
    const FRotator Facing(0,Checkpoint==3?49.f:Checkpoint==0?-1.694f:0.f,0);
    ClearKeys();
    SetActorLocationAndRotation(Locations[Checkpoint],Facing,false,nullptr,ETeleportType::TeleportPhysics);
    if(Controller) Controller->SetControlRotation(Facing);
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->ClearAccumulatedForces();
    AimDrop=AimFixture=-1; Focus={};
    for(auto& Unit:Drones) if(Unit.Model==EBot::Mill) ReleaseLine(Unit.Line,false,true);
    ReleaseLine(Crabs[1].Line,true,true);
    Crabs[1].Clock.Wire=0;
    LiftFlight=Compression=0;
    LiftPlate->SetWorldLocation(FVector(2350,-220,1));
    if(Kit.HP>0)
    {
        // A boundary return is a teleport, not a death or a sweep through the level.
        LastSweepY=GetActorLocation().Y;
        for(auto& S:EnemyShots) S.PreviousPlayer=GetActorLocation();
        for(auto& E:Drones) if(E.AttackTime>0) EndAttack(E);
        Alert(TEXT("返回检查点   /   生命与弹药保留"));
        return;
    }
    ClearEnemyShots(); ClearMetal();
    for(auto& Unit:Drones) Unit.Repair.Cancel(1.f);
    Kit.Restore();
    for(auto& W:Pack.Belt)
    {
        if(!W.Owned) continue;
        if(W.Reserve<W.Gun.MagSize*2) W.Restock(2);
        W.Load();
    }
    for(auto& Shot:Rounds)
    {
        Shot.Shape->DestroyComponent();
        if(Shot.Trail) Shot.Trail->DestroyComponent();
    }
    Rounds.Reset();
    for(auto& E:Drones)
    {
        EndAttack(E);
        if(E.Leap>0) SettleSpider(E);
        E.Wind=E.Leap=0;
        E.Charge->SetVisibility(false);
    }
    ClearPools();
    ResetDeck(true);
    Loss={}; PriorShield=Kit.Shield; PriorLife=Kit.HP;
    HeartIn=ChipTime=0;
    Recoil={};
    Loading=ADS=Offline=Recharge=Hurt=0;
    Volley=BurstIndex=0;
    VolleyIn=FireDelay=Confirm=Landing=AirTime=0;
    Cell.BeginReload();
    Kick=Bloom=Change=Throwing=PlateBreak=0; LastShot=1;
    Protection=3.f;
    Announce(EPortCall::Rebuilt);
    Alert(TEXT("检查点  /  装备与击毁进度已保留"));
}

void ADockRunner::Tick(float Delta)
{
    Super::Tick(Delta);
    if(!Controller || !bReady) return;
    if(!bDeskReady) StartDesk();
    if(Desk.Active()) return;
    const float dt=FMath::Min(Delta,.1f);
    StepRadio(dt);
    StepSound(dt);
    Age+=dt;
    for(float* Timer : {&Hurt,&Protection,&Confirm,&ToastTime,&SpareTime,&Change,&Throwing,&AidDelay,&PlateBreak,&Deny,&ShoutTime,&Chill})
        *Timer=FMath::Max(0.f,*Timer-dt);
    StepEffects(dt);
    StepPanels(dt);
    StepCarrier(dt);
    StepShore(dt);
    StepCamera(dt);
    NoteProgress(dt);
    if(FinishTime>0) return;
    if(Offline>0)
    {
        Offline-=dt;
        if(Offline<=0) Respawn();
        return;
    }
    const FVector Pos=GetActorLocation();
    if(!Quay::Inside(Pos.X,Pos.Y,Pos.Z)) { Respawn(); return; }
    if(Recharge>0)
    {
        Recharge=FMath::Max(0.f,Recharge-dt);
        if(Recharge==0 && Kit.Shield<65) Cue(19,.67f);
    }
    else Kit.Shield=FMath::Min(65.f,Kit.Shield+dt*FDockKit::RechargeRate);
    if((ChipTime-=dt)<=0)
    {
        PriorShield=FMath::Max(Kit.Shield,PriorShield-98*dt);
        PriorLife=FMath::Max(Kit.HP,PriorLife-78*dt);
    }
    if(Kit.HP<=25 && Kit.Shield<=0 && (HeartIn-=dt)<=0)
    {
        HeartIn=.90f;
        Cue(42,.54f);
    }
    StepQuay(dt);
    if(Offline>0) return;
    StepLift(dt);
    StepBoss(dt);
    if(Offline>0) return;
    StepEnemyShots(dt);
    if(Offline>0) return;
    StepDrones(dt);
    if(Offline>0) return;
    StepCrane(dt);
    StepGun(dt);
    if(Offline>0) return;
    StepMetal(dt);
    if(Offline>0 || FinishTime>0) return;
    StepShots(dt);
    if(Offline>0) return;
    StepPools(dt);
    if(Offline>0) return;
    StepLoot(dt);
    StepCells(dt);
    Focus=Query(View(),Dir());
    const bool Box=Drops.IsValidIndex(AimDrop) && Drops[AimDrop].Kind==EDockLoot::Weapon;
    Guide.Step(dt,Age<7 && ADS<.6f && !Kills,
        Boss.Fighting() && Crabs[1].Clock.Live(),Focus.Deflected,
        Returned==0 && Kills>0 && Kills<=3,Loading>0 || (Kills<4 && Gun().Loaded*2<=Gun().Gun.MagSize),
        Cell.Level==100 && !Boss.Awake,Box && !Looted && !RecycledGuns);
}
