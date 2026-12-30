#include "FirstShift.h"
#include "Gear.h"
#include "WeaponFX.h"
#include "Hardpoints.h"
#include "StrikeHull.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

bool ADockRunner::TraceWorld(const FVector& A,const FVector& B,FHitResult& Hit,AActor* Ignored,float Radius) const
{
    FCollisionQueryParams Mask(SCENE_QUERY_STAT(DockCombat),false,this);
    if(Ignored) Mask.AddIgnoredActor(Ignored);
    if(Carrier) Mask.AddIgnoredActor(Carrier);
    if(Radius>0) return GetWorld()->SweepSingleByChannel(Hit,A,B,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(Radius),Mask);
    return GetWorld()->LineTraceSingleByChannel(Hit,A,B,ECC_Visibility,Mask);
}
bool ADockRunner::Clear(const FVector& A,const FVector& B,AActor* Ignored) const
{
    FHitResult Obstacle;
    return !TraceWorld(A,B,Obstacle,Ignored);
}

FVector ADockRunner::WeakSpot(const FDroneState& E) const
{
    if(E.Model==EBot::Spider && E.Recovery>0) return E.Pos+E.Facing.RotateVector(FVector(-13,0,31));
    return E.Pos+E.Facing.RotateVector(E.Anchored?FVector(-14.9,0,0):DockShape(E.Model).Socket);
}

// Trace the exposed geometry in each moving part's local space. No per-frame physics bodies.
template<class F> void ADockRunner::EachShell(F Visit) const
{
    using namespace DockContact;
    Visit(Carcass,T_Leviathan);
    Visit(Crown,T_Carapace);
    Visit(Cuff,S_Cuff);
    if(Eyes[0]) Visit(Eyes[0],F_Eye_L);
    if(Eyes[1]) Visit(Eyes[1],F_Eye_R);
    for(int k=0;k<2;++k)
    {
        Visit(Claws[k],T_Crusher);
        Visit(Wings[k],S_Carapace);
        if(Aerials[k]->IsVisible()) Visit(Aerials[k],S_Dish);
        if(Furnaces[k]->IsVisible()) Visit(Furnaces[k],S_Furnace);
    }
}

FVector ADockRunner::BlastTarget(const FDroneState& E,const FVector& Origin) const
{
    FVector Closest=E.Pos;
    if(!E.Anchored) return Closest;
    double Best=FVector::DistSquared(Origin,Closest);
    EachShell([&](const USceneComponent* Part,const auto& Boxes)
    {
        const FTransform& T=Part->GetComponentTransform();
        const FVector P=T.InverseTransformPosition(Origin);
        for(int k=0;k<int(UE_ARRAY_COUNT(Boxes));++k)
        {
            const auto& B=Boxes[k];
            const FVector Local(FMath::Clamp(P.X,B.X*.1,B.U*.1),FMath::Clamp(P.Y,B.Y*.1,B.V*.1),FMath::Clamp(P.Z,B.Z*.1,B.W*.1));
            const FVector Point=T.TransformPosition(Local);
            const double D=FVector::DistSquared(Point,Origin);
            if(!k){ if(D>=Best) return; continue; }
            if(D<Best){ Best=D; Closest=Point; }
        }
    });
    return Closest;
}

// Small articulated joints have their own local boxes, including the spider's extended legs.
double ADockRunner::PartHit(const UStaticMeshComponent* Part,const FVector& A,const FVector& D,float Radius)
{
    constexpr double Miss=13501.;
    if(!Part || !Part->IsVisible() || !Part->GetStaticMesh()) return Miss;
    const FTransform& T=Part->GetComponentTransform();
    FVector P,N; float Time=0;
    const FVector Margin=FVector(Radius)/T.GetScale3D().GetAbs().ComponentMax(FVector(.001));
    return FMath::LineExtentBoxIntersection(Part->GetStaticMesh()->GetBoundingBox().ExpandBy(Margin),
        T.InverseTransformPosition(A),T.InverseTransformPosition(A+D*13500.),FVector::ZeroVector,P,N,Time)
        ?13500.*Time:Miss;
}

FShotQuery ADockRunner::Query(const FVector& Origin,const FVector& Direction,const FDockTargets& Passed,float Radius) const
{
    FShotQuery Out;
    const double Range=13500;
    Out.Pos=Origin+Direction*Range;
    Out.Distance=Range;
    FHitResult Hit;
    if(TraceWorld(Origin,Out.Pos,Hit,nullptr,Radius))
    {
        Out.Blocking=true;
        Out.Pos=Radius>0?Hit.Location:Hit.ImpactPoint; Out.Normal=Hit.ImpactNormal; Out.Distance=Hit.Distance;
        Out.Device=Fixtures.IndexOfByPredicate([&Hit](const FFixture& F){return !F.Used && F.Owner==Hit.GetActor();});
    }
    if(Hoist.Ready(Drones[3].Inbound,Drones[3].Armor.HP))
    {
        const FVector C(3790,280,458), Extent(88+Radius,88+Radius,49+Radius);
        FVector P,N; float Time=0;
        if(FMath::LineExtentBoxIntersection(FBox(C-Extent,C+Extent),Origin,Origin+Direction*Range,FVector::ZeroVector,P,N,Time)
           && Time*Range<Out.Distance)
        {
            Out.Crane=Out.Blocking=true; Out.Device=-1;
            Out.Pos=P; Out.Normal=N; Out.Distance=Time*Range;
        }
    }
    auto Skin=[&](const USceneComponent* Part,const auto& Boxes,double Limit)
    {
        const FTransform& T=Part->GetComponentTransform();
        const auto P=T.InverseTransformPosition(Origin),D=T.InverseTransformVector(Direction);
        const auto R=FVector(Radius)/T.GetScale3D().GetAbs().ComponentMax(FVector(.001));
        const DockContact::FRay Ray{{P.X,P.Y,P.Z},{D.X,D.Y,D.Z},{R.X,R.Y,R.Z}};
        return Ray.Trace(Boxes,Limit);
    };
    for(int i=0;i<Drones.Num();++i)
    {
        const auto& Enemy=Drones[i];
        if(Enemy.Armor.HP<=0 || Enemy.Inbound<0 || Passed[Boss.Receiver(i)]) continue;
        const FQuat Facing=Enemy.Facing.Quaternion();
        const FVector Start=Facing.UnrotateVector(Origin-Enemy.Pos);
        const FVector LocalRay=Facing.UnrotateVector(Direction);
        const auto& Shape=DockShape(Enemy.Model);
        const bool Exposed=Enemy.Model==EBot::Spider && Enemy.Recovery>0;
        const FVector Socket=Facing.UnrotateVector(WeakSpot(Enemy)-Enemy.Pos);
        const FVector Aperture=Exposed?FVector(24,22,13):Enemy.Anchored?FVector(9,47,47):Shape.WeakHalf;
        auto Intersect=[&](FVector C,FVector H,bool Cell=false)
        {
            if(!Cell) H+=FVector(Radius);
            FVector P,N;
            float Time=0;
            return FMath::LineExtentBoxIntersection(FBox(C-H,C+H),Start,Start+LocalRay*Range,FVector::ZeroVector,P,N,Time)
                ? Range*Time : Range+1;
        };
        // The same ray tests the hull, the visible core and the physical occluder.
        double Body=Range+1;
        if(Enemy.Anchored)
        {
            if(i==DockPatrolCount) Body=Skin(Enemy.Mount,DockContact::F_Rack_1,Body);
            else if(i==DockPatrolCount+1) Body=Skin(Enemy.Mount,DockContact::F_Rack_2,Body);
            else Body=Skin(Enemy.Mount,DockContact::F_Rack_3,Body);
        }
        else
        {
            if(Enemy.Model==EBot::Heavy) Body=Skin(Enemy.Hull,DockContact::F_Heavy,Body);
            else if(Enemy.Model==EBot::Ray) Body=Skin(Enemy.Hull,DockContact::T_Ray,Body);
            else if(Enemy.Model==EBot::Spire) Body=Skin(Enemy.Hull,DockContact::T_Spire,Body);
            else Body=FMath::Min(Intersect(Shape.Hull,Shape.Half),PartHit(Enemy.Hull,Origin,Direction,Radius));
            if(Enemy.Model==EBot::Spider)
            {
                for(auto* Jaw:Enemy.Jaws) Body=FMath::Min(Body,PartHit(Jaw,Origin,Direction,Radius));
                for(auto* Leg:Enemy.Legs) Body=FMath::Min(Body,PartHit(Leg,Origin,Direction,Radius));
                Body=FMath::Min(Body,PartHit(Enemy.Mask,Origin,Direction,Radius));
            }
        }
        const double Weak=Intersect(Socket,Aperture,true);
        double First=FMath::Min(Body,Weak);
        if(!Enemy.Anchored && Enemy.Model!=EBot::Spider)
        {
            const FVector Hub=Enemy.Model==EBot::Mill?FVector(18,39,42):Enemy.Model==EBot::Ray?FVector(13,21,21):
                Enemy.Model==EBot::Spire?FVector(18,18,12):Enemy.Heavy?FVector(34,35,19):FVector(13,12,13);
            First=FMath::Min3(First,Intersect(Shape.RotorL,Hub),Intersect(Shape.RotorR,Hub));
            for(auto* Rotor:Enemy.Rotors) First=FMath::Min(First,PartHit(Rotor,Origin,Direction,Radius));
            for(USceneComponent* Bar:Enemy.Hull->GetAttachChildren())
                First=FMath::Min(First,PartHit(Cast<UStaticMeshComponent>(Bar),Origin,Direction,Radius));
        }
        bool Blocked=false;
        if(Enemy.Frame && Enemy.Deploy>0 && Enemy.Armor.Guard>0 && Enemy.Stagger<=0)
        {
            const FTransform Panel=Enemy.Frame->GetComponentTransform();
            const FVector Front=Panel.InverseTransformPosition(Origin);
            const FVector End=Panel.InverseTransformPosition(Origin+Direction*Range);
            FVector P,N;
            float Time=0;
            const FVector Edge=FVector(13,163,108)+FVector(Radius)/Panel.GetScale3D().ComponentMax(FVector(.001));
            if(FMath::LineExtentBoxIntersection(FBox(-Edge,Edge),Front,End,FVector::ZeroVector,P,N,Time)
                && Time*Range<First){ First=Time*Range; Blocked=true; }
        }
        if(First>=Out.Distance) continue;
        Out.Crane=false;
        Out.Deflected=Blocked;
        Out.Rotor=!Blocked && First<Body && First<Weak;
        Out.Crit=!Blocked && !Out.Rotor && (!Enemy.Anchored || Boss.Exposed(i)) && Weak<Out.Distance && Weak<=Body+(Enemy.Anchored?36:12)+Radius && LocalRay.X>.15;
        if(Out.Crit && (Enemy.Model==EBot::Heavy || Enemy.Model==EBot::Guard || Enemy.Model==EBot::Spider || Enemy.Model==EBot::Spire || Enemy.Model==EBot::Medic || Enemy.Anchored))
        {
            const FVector Delta=Start+LocalRay*((Socket.X-Start.X)/LocalRay.X)-Socket;
            Out.Crit=Delta.Y*Delta.Y+Delta.Z*Delta.Z<=Aperture.Y*Aperture.Y;
        }
        if(Exposed) Out.Crit=Weak<Out.Distance && Weak<=Body+10+Radius;
        Out.Enemy=Boss.Receiver(i); Out.Device=-1;
        Out.Distance=First; Out.Blocking=true; Out.Pos=Origin+Direction*First; Out.Normal=-Direction;
    }
    if(Boss.Fighting())
    {
        const int Target=Boss.Target();
        if(!Passed[Target])
        {
            double Nearest=Out.Distance;
            EachShell([&](const USceneComponent* Piece,const auto& Boxes){ Nearest=Skin(Piece,Boxes,Nearest); });
            for(auto* Rod:Stays) Nearest=FMath::Min(Nearest,PartHit(Rod,Origin,Direction,Radius));
            if(Nearest<Out.Distance)
            {
                Out=FShotQuery{};
                Out.Enemy=Target; Out.Blocking=true;
                Out.Distance=Nearest; Out.Pos=Origin+Direction*Nearest; Out.Normal=-Direction;
            }
        }
        QueryBrood(Origin,Direction,Out,Radius);
    }
    if(Hit.bBlockingHit && !Out.Crane && Out.Enemy<0 && Out.Crab<0 && !Out.Mine) Out.Wall=BreachIndex(Hit.GetActor());
    return Out;
}

void ADockRunner::Equip(int Index)
{
    if(Index<0 || Index>=DockCarry || !Pack.Belt[Index].Owned) return;
    EquippedSlot=Index;
    const int Slot=int(Gun().Gun.Kind);
    Current=Slot;
    FlashLeft=0;
    MuzzleFlash->SetVisibility(false);
    FireLight->SetIntensity(0);
    Weapon->SetStaticMesh(Meshes.FindRef(Slot==5?FName(TEXT("V_P8Base")):DockGear::Model(Slot)));
    PistolSlide->SetStaticMesh(Slot==5?Meshes.FindRef(TEXT("V_P8Top")).Get():nullptr);
    Sight->SetRelativeLocation(FVector::ZeroVector);
    Magazine->SetStaticMesh(Meshes.FindRef(DockGear::Model(Slot,1)));
    Support->SetStaticMesh(Meshes.FindRef(DockGear::Model(Slot,2)));
    const FLinearColor Accent=DockGear::Color(Gun().Gun.Element);
    static const TCHAR* Units[]={TEXT("T_K7"),TEXT("T_Choke"),TEXT("T_Survey"),TEXT("T_Inductor"),TEXT("T_Radiator")};
    static const FVector Mounts[]={FVector(10.2,-7.44,-7.3),FVector(33.1,-6.62,-9),FVector(21.2,-6.92,-4.25),FVector(28.7,-7.16,-8.27),FVector(23.1,-8.51,-8.52)};
    static const TCHAR* Sights[]={TEXT("AimK7"),TEXT("Aim12"),TEXT("AimM42"),TEXT("AimT9"),TEXT("AimF6"),TEXT("AimP8"),TEXT("AimR4")};
    auto* Iron=Meshes.FindRef(FName(Sights[Slot])).Get();
    Sight->SetStaticMesh(Iron);
    auto Finish=[&](UStaticMeshComponent* Part,DockForge::EPart Region)
    {
        const auto UV=DockForge::Panel(Slot,Region);
        if(auto* M=Part->CreateDynamicMaterialInstance(0,ForgeMetal))
        {
            M->SetVectorParameterValue(TEXT("ForgeOffset"),FLinearColor(UV.U,UV.V,UV.Split));
            M->SetVectorParameterValue(TEXT("ForgeDetail"),FLinearColor(UV.DetailU,UV.DetailV,0));
            M->SetVectorParameterValue(TEXT("Accent"),Accent);
            M->SetScalarParameterValue(TEXT("CellGain"),Slot==3 || Slot==4?2.71f:2.28f);
        }
    };
    if(Iron) Finish(Sight,DockForge::EPart::Sight);
    Finish(Magazine,DockForge::EPart::Magazine);
    if(Slot<5) Finish(Weapon,DockForge::EPart::Frame);
    else if(auto* M=Weapon->CreateDynamicMaterialInstance(0,Weapon->GetStaticMesh()->GetMaterial(0)))
    {
        M->SetVectorParameterValue(TEXT("Accent"),Accent);
        if(Slot==5) PistolSlide->SetMaterial(0,M);
    }
    UStaticMesh* Module=Slot<5?Meshes.FindRef(FName(Units[Slot])).Get():nullptr;
    Attachment->SetStaticMesh(Module);
    Attachment->SetVisibility(Module!=nullptr);
    if(Module) Attachment->SetRelativeLocation(Mounts[Slot]);
    if(Module)
        if(auto* M=Attachment->CreateDynamicMaterialInstance(0,Module->GetMaterial(0)))
            M->SetVectorParameterValue(TEXT("Accent"),Accent);
    auto* Glove=Slot<3?ToolMetal.Get():Slot<5?CellMetal.Get():Support->GetStaticMesh()->GetMaterial(0);
    if(auto* M=Support->CreateDynamicMaterialInstance(0,Glove))
        M->SetVectorParameterValue(TEXT("Accent"),Accent);
    Support->SetRelativeTransform(FTransform::Identity);
    FiringHand->SetStaticMesh(Slot<6?Meshes.FindRef(TEXT("V_Grip")).Get():nullptr);
    FiringHand->SetRelativeTransform(Slot==5?FTransform::Identity:
        FTransform(FQuat::Identity,FVector(-4.47,0,-3.3),FVector(.87,1.15,1)));
    BurstIndex=0;
    Magazine->SetRelativeTransform(FTransform::Identity);
    Volley=0;
    Loading=0; Change=.29f; Kick=Bloom=0; bTap=false; LastShot=1;
    Recoil={};
    FireDelay=FMath::Max(FireDelay,.15f);
    Cue(6,.58f);
}
void ADockRunner::Choose(int Slot)
{
    if((!Playing() && !bReadout) || Slot<0 || Slot>=DockCarry) return;
    if(bReadout){ Selection=Slot; PackNotice.Empty(); }
    if(EquippedSlot!=Slot) Equip(Slot);
}
void ADockRunner::Slot1(){ Choose(0); }
void ADockRunner::Slot2(){ Choose(1); }
void ADockRunner::Browse(int)
{
    if(bReadout)
    {
        Selection=1-Selection;
        PackNotice.Empty();
    }
    else if(Playing()) Equip(1-EquippedSlot);
}
void ADockRunner::BagUp(){ if(Desk.Active()) Desk.Move(-1); else if(bReadout) Browse(-1); }
void ADockRunner::BagDown(){ if(Desk.Active()) Desk.Move(1); else if(bReadout) Browse(1); }
void ADockRunner::CycleNext(){ if(Desk.Active()) Desk.Move(1); else Browse(1); }
void ADockRunner::CyclePrev(){ if(Desk.Active()) Desk.Move(-1); else Browse(-1); }

void ADockRunner::PressReload()
{
    if(bReadout) return;
    if(Desk.Active())
    {
        if(Desk.Screen==EDispatch::Pause) Request(ERequisition::Replay);
        else if(Desk.Screen==EDispatch::Confirm && Desk.Action==ERequisition::Replay && FPlatformTime::Seconds()-Desk.Changed>.18)
            ExecuteRequest(ERequisition::Replay,0);
        return;
    }
    if(UGameplayStatics::IsGamePaused(this) || FinishTime>=3)
    {
        if(FinishTime<3 && !PauseChoice.Press('R',FPlatformTime::Seconds())) return;
        UGameplayStatics::SetGamePaused(this,false);
        ExecuteRequest(ERequisition::Replay,0);
        return;
    }
    if(!Playing() || Throwing>0 || Change>0 || Volley>0) return;
    if(Loading>0)
    {
        if(!Cell.Tried)
        {
            const bool Exact=Cell.Seat(1-Loading/Gun().Gun.Reload);
            if(Exact){ Cue(19,.73f); Alert(Cell.Level<100?TEXT("快速装填   /   装入后充能"):TEXT("快速装填   /   充能已满"),.8f); }
            else Cue(4,.43f);
        }
        return;
    }
    if(Gun().CanLoad())
    {
        bEmptyReload=Gun().Loaded==0;
        Cell.BeginReload();
        Loading=Gun().Gun.Reload;
        bTap=false;
    }
    else if(Gun().Reserve==0) Alert(TEXT("备弹用尽  /  换枪或寻找补给"));
}

float ADockRunner::Scatter() const
{
    const FGunRoll& G=Gun().Gun;
    const float Run=FMath::Clamp(float(GetVelocity().Size2D()/500),0.f,1.f);
    if(G.Pellets==1 && ADS>=.999f && Run<.025f && Bloom<=0 && !GetCharacterMovement()->IsFalling()) return 0;
    const float Spread=FMath::Lerp(G.HipSpread,G.AimSpread,ADS);
    return Spread*(bIsCrouched?.74f:1.f)*(1+Run*.6f)+(1-.72f*ADS)*Bloom+
        (GetCharacterMovement()->IsFalling()?2.2f:0.f);
}

void ADockRunner::Fire()
{
    const FGunRoll& G=Gun().Gun;
    if(!Gun().Spend())
    {
        if(Gun().CanLoad()){ PressReload(); return; }
        Cue(4,.69f); FireDelay=.32f;
        return;
    }
    if(LastShot>G.Interval*1.66f) BurstIndex=0;
    ++BurstIndex;
    Cue(DockSFX::Shot(Current,BurstIndex,Gun().Loaded==0),Current==4?.83f:.91f);
    const auto& Tuning=Feel[Current];
    const float HalfAngle=FMath::DegreesToRadians(Scatter());
    const FVector Origin=View(), D=Dir();
    const FVector Barrel=Ignite(G,false);
    if(Current<3 || Current>=5) ShootMetal(Origin,Barrel,D,HalfAngle,false);
    else
    {
        const FVector Shot=HalfAngle>0?RNG.VRandCone(D,HalfAngle):D;
        const FShotQuery Q=Query(Origin,Shot);
        FDockSalvo Pulse{G,{Gun().Loaded+1,bIsCrouched!=0,Kit.HP<50,false}};
        if(Current==4)
        {
            Jet(Barrel,Origin+Shot*FMath::Min(Q.Distance,double(G.Range*100)));
            if(Q.Distance<=G.Range*100) ResolveShot(Pulse,Q);
            if(!Pulse.Linked) SpreadElement(-1,G);
        }
        else
        {
            if(Q.Distance>32) Arc(Barrel,Origin+Shot*FMath::Min(6000.,Q.Distance),1.18f);
            ResolveShot(Pulse,Q);
        }
    }
    Weapon->SetScalarParameterValueOnMaterials(TEXT("Pulse"),1.f);
    LastShot=0;
    Recoil.Strike(Current,BurstIndex,G.Recoil,Tuning,ADS,bIsCrouched,false,RNG.FRandRange(-1.f,1.f));
    Bloom=FMath::Min(2.4f,Bloom+Tuning.Spread*G.Recoil);
    FireDelay+=G.Interval;
}

void ADockRunner::StepGun(float dt)
{
    if(Volley>0 && (VolleyIn-=dt)<=0)
    {
        if(Throwing>0) Volley=0;
        else
        {
            Discharge();
            --Volley; VolleyIn+=.096f;
        }
    }
    if(Loading>0)
    {
        const float Last=Loading;
        Loading=FMath::Max(Loading-dt*Cell.FeedRate(),0.f);
        const auto Foley=DockForge::Reload(Current,bEmptyReload);
        const float Release=Gun().Gun.Reload*(1-DockRelease(Current));
        const float Seat=Gun().Gun.Reload*(1-DockSeat(Current));
        const float Rack=Seat-.096f*Gun().Gun.Reload;
        if(Last>Release && Loading<=Release) Cue(Foley.Release,.77f);
        if(Last>Seat && Loading<=Seat)
        {
            const int Before=Gun().Loaded;
            Gun().Load();
            const int Bonus=Cell.FinishReload(Gun().Loaded>Before);
            if(Cell.Seated)
            {
                GrantCharge(Bonus);
                Alert(Bonus?FString::Printf(TEXT("精准换弹   /   充能 +%d"),Bonus):FString(TEXT("精准换弹   /   充能已满")),1.2f);
            }
            Cue(Foley.Seat,.86f);
        }
        if(Last>Rack && Loading<=Rack) Cue(Foley.Lock,Foley.Volume);
    }
    FireDelay=FMath::Max(-dt,FireDelay-dt);
    const auto& Tuning=Feel[Current];
    Bloom=FMath::Max(0.f,Bloom-dt*Tuning.Settle);
    if(Current<5) Attachment->SetScalarParameterValueOnMaterials(TEXT("Pulse"),Cell.Level>=100?1.f+.47f*FMath::Sin(8*Age):Cell.Level*.005f);
    Sight->SetScalarParameterValueOnMaterials(TEXT("Pulse"),Cell.Level>=100?.71f:.1f);
    const bool Auto=Gun().Gun.Automatic() && bTrigger;
    if(!bTap && !Auto) FireDelay=FMath::Max(0.f,FireDelay);
    if(Loading<=0 && Change<=0 && Throwing<=0 && (bTap||Auto) && FireDelay<=0)
    {
        bTap=false;
        Fire();
    }
    if(bTap && (FireDelay>.14f || Loading>.14f || Change>.14f || Throwing>.14f)) bTap=false;
    if(Offline<=0 && Gun().Loaded==0 && Gun().CanLoad() && FireDelay<=0 && Loading<=0 && Change<=0 && Throwing<=0) PressReload();
}