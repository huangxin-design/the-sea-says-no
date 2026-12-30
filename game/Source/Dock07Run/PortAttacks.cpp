#include "FirstShift.h"
#include "Squad.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

static FQuat DockSawRotation(const FVector& Direction,double Spin)
{
    // A canted axle shows the tooth profile to a player facing the incoming disc.
    const FVector Top=(FVector::UpVector-Direction*Direction.Z).GetSafeNormal();
    const FVector Axis=(Direction*.76+Top*.65).GetSafeNormal();
    return FRotationMatrix::MakeFromZ(Axis).ToQuat()*FQuat(FVector::UpVector,Spin);
}

static FQuat DockSlagRotation(const FVector& Direction,double Spin)
{
    return FRotationMatrix::MakeFromZ(Direction).ToQuat()*FQuat(FVector::UpVector,Spin);
}

bool ADockRunner::TouchesPlayer(FVector A,FVector B,float Margin) const
{
    float Radius,Half;
    GetCapsuleComponent()->GetScaledCapsuleSize(Radius,Half);
    const FVector Axis(0,0,Half-Radius);
    FVector Beam,Body;
    FMath::SegmentDistToSegmentSafe(A,B,GetActorLocation()-Axis,GetActorLocation()+Axis,Beam,Body);
    return FVector::DistSquared(Beam,Body)<=FMath::Square(Radius+Margin);
}

void ADockRunner::EndAttack(FDroneState& E)
{
    Hush(E);
    if(E.Charge) E.Charge->SetVisibility(false);
    if(E.Model==EBot::Ray && E.Wind>0) ClearPools();
    if(E.Model==EBot::Mill) ReleaseLine(E.Line,false,Offline>0);
    if(E.Model!=EBot::Mill || E.Armor.HP<=0)
        for(auto* Trim:E.Trim) if(Trim) Trim->SetVisibility(false);
    E.AttackTime=0;
}

bool ADockRunner::ReserveWarning(const FDroneState& E)
{
    if(E.Anchored) return true;
    if(WarnGap>0) return false;
    const int Sector=E.Lane+(E.Home.X>=0?3:0);
    int Busy=0;
    bool Conflict=E.Model==EBot::Ray && (Pools[0].Left>0 || Pools[1].Left>0);
    for(const auto& Other:Drones)
    {
        if(Other.Armor.HP<=0 || Other.Inbound<0 || Other.Anchored) continue;
        if(Other.Wind<=0 && Other.Leap<=0 && !Other.Detonator.Active() && Other.AttackTime<=0) continue;
        ++Busy;
        if(Other.Model==E.Model && (E.Model==EBot::Ray || E.Model==EBot::Mill ||
           E.Model==EBot::Spire || E.Model==EBot::Spider)) Conflict=true;
    }
    if(!DockSquad::CanWarn(Sector,Busy,Conflict,WarnGap)) return false;
    WarnGap=DockSquad::WarningGap(Sector);
    return true;
}

void ADockRunner::AimAttack(FDroneState& E,float dt,bool Visible)
{
    const auto Skill=E.Anchored?EPortAttack::Beam:DockStyle(E.Model);
    if(Skill==EPortAttack::Support || Offline>0) return;
    const bool Saw=Skill==EPortAttack::Disc;
    const bool Flying=Saw || Skill==EPortAttack::Fireball;
    const auto Pattern=DockAttack(E.Model,E.Anchored?Boss.Phase():0);
    const FVector Origin=Emitter(E);
    E.FireIn-=dt;
    if(E.Wind<=0)
    {
        if(E.FireIn>0 || !Visible || Protection>0 || !ReserveWarning(E)) return;
        E.Payload=DockPayload(E.Model,E.Anchored?Boss.Phase():0,E.Salvos,E.Home.X>=0,
                              FVector::Dist2D(E.Pos,GetActorLocation()),FMath::Abs(E.Pos.Z-GetActorLocation().Z));
        E.Wind=E.WindMax=Pattern.Wind;
        E.AttackPulse=0;
        if(Skill==EPortAttack::Rain)
        {
            const FVector Across=FVector::CrossProduct(FVector::UpVector,(GetActorLocation()-Origin).GetSafeNormal2D());
            const double Side=GetActorLocation().Y>0?1.:-1.;
            ClearPools();
            for(int i=0;i<2;++i)
            {
                FHitResult Floor;
                const FVector P=GetActorLocation()+Across*(i*Side*265);
                if(!TraceWorld(P+FVector(0,0,36),P-FVector(0,0,380),Floor) || Floor.ImpactNormal.Z<.72) continue;
                auto& Pool=Pools[i];
                Pool.Point=Floor.ImpactPoint+FVector(0,0,5);
                Pool.Left=Pool.Fuse=E.Wind;
                if(!Pool.Ring) Pool.Ring=Part(TEXT("X_Caustic"));
                else Pool.Ring->SetStaticMesh(Meshes.FindRef(TEXT("X_Caustic")));
                Pool.Ring->SetWorldRotation(FRotator::ZeroRotator);
                Pool.Ring->SetWorldLocation(Pool.Point);
                Pool.Ring->SetWorldScale3D(FVector(2.72));
                Pool.Ring->SetVisibility(true);
            }
        }
        const int Tell=E.Payload==EDockPayload::Shear?DockSFX::Guillotine:E.Payload==EDockPayload::Harpoon?DockSFX::Stake:
            E.Anchored?36:Saw?DockSFX::Cutter:Skill==EPortAttack::Fireball?DockSFX::CRT:
            Skill==EPortAttack::Rain?DockSFX::Acid:Skill==EPortAttack::Winch?DockSFX::Reel:DockSFX::Lock;
        E.Warning=Cue(Tell,.91f,Origin);
    }
    const float Freeze=E.Payload==EDockPayload::Harpoon?.45f:E.Anchored?.38f:DockFreeze(E.Model);
    if(E.Wind>Freeze)
    {
        E.AttackStart=Origin;
        if(Visible)
        {
            E.Viewpoint=GetActorLocation()+FVector(0,0,Skill==EPortAttack::Beam?33:5);
            // The shearing wire locks above the deck. A crouch before lock is also a dodge.
            if(E.Payload==EDockPayload::Shear || E.Payload==EDockPayload::Return)
                E.Viewpoint.Z=GetActorLocation().Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+
                    (E.Payload==EDockPayload::Shear?FEnemyShot::ShearHeight:129.);
            if(Flying)
            {
                const double Lead=FEnemyShot::Lead(Saw,FVector::Dist(E.Viewpoint,Origin),E.Wind,E.Payload);
                const FVector V=GetVelocity();
                E.Viewpoint+=V.GetSafeNormal2D()*FMath::Min(485.,V.Size2D())*Lead;
            }
        }
    }
    E.Wind=FMath::Max(0.f,E.Wind-dt);
    E.Charge->SetVisibility(E.Wind>0);
    if(E.Wind<=0)
    {
        Hush(E);
        if(Skill!=EPortAttack::Winch)
            for(auto* Trim:E.Trim) if(Trim) Trim->SetVisibility(false);
        ++E.Salvos;
        E.MoveIn=0;
        ReleaseAttack(E);
        E.FireIn=Pattern.Gap+RNG.FRandRange(.0f,.24f);
        return;
    }
    const bool Locked=E.Wind<=Freeze;
    const float Power=1-E.Wind/E.WindMax;
    if(Skill==EPortAttack::Winch)
    {
        E.Charge->SetVisibility(false);
        if(Locked && E.Wind+dt>Freeze) Cue(DockSFX::Cast,.87f,Origin);
        if(E.Payload!=EDockPayload::Harpoon) ArmWinch(E,Locked,Freeze);
        else if((E.AttackPulse-=dt)<=0)
        {
            E.AttackPulse=.072f;
            const FVector Axis=(E.Viewpoint-E.AttackStart).GetSafeNormal();
            const FVector End=E.AttackStart+Axis*3780;
            FHitResult Cover;
            const FVector Stop=TraceWorld(E.AttackStart,End,Cover)?Cover.ImpactPoint:End;
            Stroke(TEXT("H_Stake"),Origin+Axis*17,Axis,FVector(.46,.46,1.64),.096f,0,Axis*93,2.f);
            Event(EFireFX::Trail,E.AttackStart,Stop,Locked?FLinearColor(1,.49f,.04f):FLinearColor(.06f,.63f,1),.093f,Locked?1.9f:.83f);
        }
        return;
    }
    if(Flying)
    {
        UStaticMesh* Projectile=Meshes.FindRef(Saw?TEXT("SawDisc"):TEXT("Slag"));
        if(E.Charge->GetStaticMesh()!=Projectile)
        {
            E.Charge->SetStaticMesh(Projectile);
            E.Charge->SetMaterial(0,Projectile->GetMaterial(0));
        }
        const FVector Aim=(E.Viewpoint-Origin).GetSafeNormal();
        E.Charge->SetWorldLocationAndRotation(Origin,Saw?DockSawRotation(Aim,-E.Wind*10.7):DockSlagRotation(Aim,-E.Wind*7.2));
        E.Charge->SetWorldScale3D(FVector(Saw?.18f+.66f*Power:.053f+.287f*Power));
        Fit(E.Trim[0],Saw?TEXT("H_Hub"):TEXT("H_Clinker"),Origin,E.Charge->GetComponentQuat(),
            Saw?(.18+.66*Power)/.84:(.053+.287*Power)/.34);
    }
    else
    {
        E.Charge->SetWorldLocation(Origin);
        E.Charge->SetWorldScale3D(FVector(.046f+.17f*Power));
    }
    if(Skill==EPortAttack::Rain)
    {
        for(auto& Pool:Pools)
        {
            if(Pool.Fuse<=0) continue;
            const double u=DockLine::Unit(Power);
            const FVector Path=Pool.Point-E.AttackStart;
            const FVector P=E.AttackStart+Path*u+FVector(0,0,4*273*u*(1.-u));
            const FVector D=Path+FVector(0,0,4*273*(1.-2.*u));
            const FQuat Q=DockSlagRotation(D.GetSafeNormal(),u*8.);
            Fit(Pool.Payload,TEXT("H_Pod"),P,Q,.94);
            if(E.AttackPulse<=dt)
                Stroke(TEXT("H_Drip"),P,D,FVector(.92),.18f,0,D*.16,4.16f);
        }
    }
    if(Skill==EPortAttack::Beam)
    {
        const FVector Aim=(E.Viewpoint-Origin).GetSafeNormal();
        Fit(E.Trim[0],TEXT("H_Iris"),Origin-Aim*4,DockSlagRotation(Aim,7.*Power),
            (E.Anchored?2.36:1.)*(.65+.43*Power));
        if(Locked && E.Wind+dt>Freeze) Cue(DockSFX::Iris,.69f,Origin);
    }
    if((E.AttackPulse-=dt)>0) return;
    E.AttackPulse=.061f;
    if(Skill==EPortAttack::Beam)
    {
        if(E.Payload==EDockPayload::Shear){ ShearShot(E,Locked,0.f); return; }
        const FVector End=E.AttackStart+(E.Viewpoint-E.AttackStart).GetSafeNormal()*(E.Anchored?11400:4600);
        FHitResult Cover;
        const FVector Stop=TraceWorld(E.AttackStart,End,Cover)?Cover.ImpactPoint:End;
        const auto Tone=Locked?FLinearColor(1,.022f,.009f):FLinearColor(.081f,.44f,1);
        Event(EFireFX::Trail,E.AttackStart,Stop,Tone,.104f,Locked?1.61f:.85f);
        if(Locked)
            Stroke(TEXT("X_Lance"),Origin,Stop-Origin,FVector(.62,.62,.9+Power*.52),.092f);
    }
    else if(Saw)
    {
        const FVector Rim=E.Charge->GetComponentQuat().GetAxisX()*(9+33*Power);
        Event(EFireFX::Chip,Origin+Rim,Rim*4,FLinearColor(1,.47f,.035f),.15f,Locked?5:3);
        if(E.Payload==EDockPayload::Return)
            Stroke(TEXT("X_SawWake"),Origin,E.Charge->GetComponentQuat().GetAxisZ(),FVector(.4+.84*Power),.106f,0,FVector::ZeroVector,-19.f);
    }
    else if(Skill==EPortAttack::Fireball)
    {
        Event(EFireFX::Flame,Origin,FVector(0,0,52),FLinearColor(1,.129f,.01f),.146f,25+39*Power);
        if(Locked) Event(EFireFX::Star,Origin,FVector::ZeroVector,FLinearColor(1,.61f,.065f),.11f,84);
        if(E.Payload==EDockPayload::Slag)
        {
            const FVector Ember=E.Charge->GetComponentQuat().GetAxisX()*(43-18*Power);
            for(int Side:{-1,1}) Stroke(TEXT("H_Clinker"),Origin+Ember*Side,Ember*Side,FVector(.48),.093f,0,-Ember*Side*4,11.f);
        }
    }
}

// Two projected cutters and the hot wire between them share the same clipped span.
void ADockRunner::ShearShot(const FDroneState& E,bool Locked,float Damage)
{
    const FVector A=E.AttackStart, Center=E.Viewpoint;
    const bool FireNow=Damage>0;
    const auto Tint=Locked?FLinearColor(1,.29f,.014f):FLinearColor(.056f,.68f,1);
    FHitResult Wall;
    if(FireNow) Cue(43,.88f,A);
    if(TraceWorld(A,Center,Wall))
    {
        Event(EFireFX::Trail,A,Wall.ImpactPoint,Tint,.11f,1.45f);
        if(FireNow) Stroke(TEXT("X_Sparks"),Wall.ImpactPoint,Wall.ImpactNormal,FVector(1.63),.23f);
        return;
    }
    const FVector Side=FVector::CrossProduct(FVector::UpVector,(Center-A).GetSafeNormal2D());
    FVector Edge[2];
    for(int i=0;i<2;++i)
    {
        const FVector Aim=Center+Side*((i?1.:-1.)*FEnemyShot::ShearHalfWidth);
        Edge[i]=TraceWorld(Center,Aim,Wall)?Wall.ImpactPoint:Aim;
        const FVector Tip=TraceWorld(A,Edge[i],Wall)?Wall.ImpactPoint:Edge[i];
        Event(EFireFX::Trail,A,Tip,Tint,.095f,FireNow?2.3f:.83f);
        const FVector Head=FMath::Lerp(Edge[i],Center,.085);
        Stroke(TEXT("H_Shears"),Head,FVector::UpVector,FVector(.36,.36,1.),.108f,0,FVector::ZeroVector,i?24.f:-24.f,E.Wind*(i?-24.f:24.f));
    }
    Event(EFireFX::Trail,Edge[0],Edge[1],Tint,.105f,FireNow?7.f:Locked?2.1f:1.f);
    if(!FireNow) return;
    if(TouchesPlayer(Edge[0],Edge[1],FEnemyShot::ShearRadius) &&
       Clear(A,FMath::ClosestPointOnSegment(GetActorLocation(),Edge[0],Edge[1])))
        DamagePlayer(Damage,A);
}

void ADockRunner::ReleaseAttack(FDroneState& E)
{
    const auto Skill=E.Anchored?EPortAttack::Beam:DockStyle(E.Model);
    if(Skill==EPortAttack::Support) return;
    const float Damage=DockAttack(E.Model,E.Anchored?Boss.Phase():0).Damage;
    if(E.Payload==EDockPayload::Shear){ ShearShot(E,true,Damage); return; }
    if(E.Payload==EDockPayload::Harpoon)
    {
        // Long cables carry a charge, but cannot drag a player across the water or off a ramp.
        const FVector A=E.AttackStart, End=A+(E.Viewpoint-A).GetSafeNormal()*3780;
        FHitResult Cover;
        const FVector Tip=TraceWorld(A,End,Cover)?Cover.ImpactPoint:End;
        Arc(A,Tip,1.16f);
        Stroke(TEXT("X_Lance"),A,Tip-A,FVector(.94,.94,(Tip-A).Size()*.01),.124f);
        Stroke(TEXT("X_Fault"),Tip,A-Tip,FVector(.91),.28f);
        Cue(DockSFX::Snap,.86f,A);
        if(TouchesPlayer(A,Tip,12) && Clear(A,GetActorLocation())) DamagePlayer(Damage,A);
        return;
    }
    if(Skill==EPortAttack::Rain)
    {
        AcidTick=0;
        for(auto& Pool:Pools)
        {
            if(!Pool.Ring || !Pool.Ring->IsVisible()) continue;
            if(Pool.Payload) Pool.Payload->SetVisibility(false);
            Pool.Left=2.42f;
            Pool.Fuse=0;
            Pool.Ring->SetStaticMesh(Meshes.FindRef(TEXT("X_Slick")));
            Stroke(TEXT("X_AcidJet"),Pool.Point,FVector::UpVector,FVector(2.57,2.57,2.9),.48f,0,FVector(0,0,37),.86f);
            const FLinearColor Lime(.46f,1.f,.045f);
            for(int j=0;j<7;++j)
            {
                const FVector Tip=Pool.Point+Noise.VRand()*73+FVector(0,0,61);
                Event(EFireFX::Trail,Tip+FVector(0,0,360+j*24),Tip,Lime,.17f,2.3f);
                Event(EFireFX::Acid,Tip,Noise.VRand()*215+FVector(0,0,40),Lime,.44f,60);
            }
            Event(EFireFX::Splash,Pool.Point,FVector(0,0,96),Lime,.54f,258);
            Cue(DockSFX::Spill,.74f,Pool.Point);
            if(&Pool==&Pools[0]) Cue(DockSFX::Sizzle,.56f,Pool.Point);
        }
        return;
    }
    if(Skill==EPortAttack::Fireball || Skill==EPortAttack::Disc)
    {
        const bool Saw=Skill==EPortAttack::Disc;
        const FVector Start=Emitter(E);
        const FVector Direction=(E.Viewpoint-Start).GetSafeNormal();
        if(Direction.IsNearlyZero()) return;
        FEnemyShot* Shot=EnemyShots.FindByPredicate([Saw](const FEnemyShot& S){return S.Disc==Saw && !S.Active();});
        if(!Shot)
        {
            Shot=&EnemyShots.AddDefaulted_GetRef();
            Shot->Disc=Saw;
            Shot->Mesh=Part(Saw?TEXT("SawDisc"):TEXT("Slag"));
            Shot->Mesh->SetWorldScale3D(FVector(.02f*FEnemyShot::Radius(Saw)));
        }
        Shot->Origin=Start;
        Shot->Direction=Direction;
        Shot->PreviousPlayer=GetActorLocation();
        Shot->Launch(E.Payload,FVector::Dist(Start,E.Viewpoint));
        Shot->Damage=Damage;
        Shot->Mesh->SetWorldLocationAndRotation(Start,Saw?DockSawRotation(Direction,0):DockSlagRotation(Direction,0));
        Shot->Mesh->SetVisibility(true);
        Fit(Shot->Trim,Saw?TEXT("H_Hub"):TEXT("H_Clinker"),Start,Shot->Mesh->GetComponentQuat());
        Event(EFireFX::Star,Start,FVector::ZeroVector,FLinearColor(1,.38f,.07f),.107f,Saw?89:59);
        Cue(Saw?DockSFX::ThrowDisc:DockSFX::ThrowFire,.82f,Start);
        return;
    }
    const bool Reel=Skill==EPortAttack::Winch;
    const auto C=Reel?FLinearColor(1,.49f,.04f):FLinearColor(1,.023f,.009f);
    const FVector A=E.AttackStart;
    const FVector End=A+(E.Viewpoint-A).GetSafeNormal()*(E.Anchored?11400:Reel?1880:4600);
    FHitResult Barrier;
    const FVector Stop=TraceWorld(A,End,Barrier)?Barrier.ImpactPoint:End;
    const bool Hit=TouchesPlayer(A,Stop,Reel?17:5);
    // When the player dodges, the hook reaches the locked mark and recoils.
    // The damage test above still covers the full reach of the attack.
    FVector Tip=Stop;
    bool Contact=Barrier.bBlockingHit;
    if(Reel)
    {
        if(Hit) Tip=GetActorLocation();
        else
        {
            const FVector Outlet=Emitter(E)-FVector(0,0,23);
            const FVector Goal=CatchPoint(Outlet,E.Viewpoint-FVector(0,0,5),false);
            FHitResult Cover;
            Contact=TraceWorld(Outlet,Goal,Cover);
            Tip=Contact?Cover.ImpactPoint:Goal;
            if(Contact) Barrier=Cover;
        }
    }
    const FVector Axis=Tip-A;
    if(Reel)
    {
        auto& R=E.Line;
        const FVector Outlet=Emitter(E)-FVector(0,0,23);
        const FVector Grip=Hit?CatchPoint(Outlet,Tip,false):Tip;
        R.Out=true;
        R.Captured=Hit;
        DrawLine(R,false,Outlet,Grip,Hit?0.:.58,.21);
        if(Hit)
        {
            Cue(DockSFX::Bite,.89f,Grip);
            R.Motor=Cue(DockSFX::Winch,.69f,Outlet);
        }
        else
        {
            if(Contact) Cue(DockSFX::Plate,.62f,Tip);
            ReleaseLine(R,false);
        }
    }
    else
    {
        const double Width=E.Anchored?2.17:1.12;
        Stroke(TEXT("X_Lance"),A,Axis,FVector(Width,Width,Axis.Size()*.01),.138f);
        Event(EFireFX::Trail,A,Tip,FLinearColor(1,.77f,.39f),.078f,1.23f);
    }
    if(Contact && !Hit)
        Stroke(TEXT("X_Sparks"),Tip,Barrier.ImpactNormal,FVector(1.18,1.18,1.45),.26f,0,Barrier.ImpactNormal*112,3.7f);
    if(!Reel)
    {
        Event(EFireFX::Star,Tip,FVector::ZeroVector,C,.21f,120);
        Cue(43,.89f,A);
    }
    if(!Hit) return;
    DamagePlayer(Damage,A);
    if(Reel)
    {
        if(Offline<=0 && Protection<=0) E.AttackTime=.0001f;
        else ReleaseLine(E.Line,false,Offline>0);
    }
}

void ADockRunner::StepAttack(FDroneState& E,float dt)
{
    if(E.Model!=EBot::Mill){ EndAttack(E); return; }
    E.AttackTime+=dt;
    const FVector Self=GetActorLocation();
    const FVector A=Emitter(E);
    const double D=FVector::Dist2D(Self,A);
    if(E.AttackTime>1.62f || D<53 || D>1850 || Protection>0 || !Clear(A,Self,nullptr))
    {
        EndAttack(E);
        return;
    }
    const FVector Delta=(A-Self).GetSafeNormal2D()*FMath::Min(D-48,dt*480.);
    FHitResult Floor;
    if(!TraceWorld(Self+Delta,Self+Delta-FVector(0,0,149),Floor))
    {
        EndAttack(E); return;
    }
    FHitResult Block;
    AddActorWorldOffset(Delta,true,&Block);
    if(Block.bBlockingHit){ EndAttack(E); return; }
    const FVector Outlet=A-FVector(0,0,23);
    const FVector Grip=CatchPoint(Outlet,GetActorLocation(),false);
    DrawLine(E.Line,false,Outlet,Grip,0.,.29*(1.-DockLine::Ease(E.AttackTime/.13)));
    if(auto* Motor=E.Line.Motor.Get()) Motor->SetWorldLocation(Outlet);
}

void ADockRunner::ClearEnemyShots()
{
    for(auto& S:EnemyShots)
    {
        S.Distance=FEnemyShot::Range;
        S.Mesh->SetVisibility(false);
        if(S.Trim) S.Trim->SetVisibility(false);
    }
}

void ADockRunner::StepEnemyShots(float dt)
{
    float Radius,Half;
    GetCapsuleComponent()->GetScaledCapsuleSize(Radius,Half);
    const double Shaft=Half-Radius;
    const FVector Self=GetActorLocation();
    for(auto& S:EnemyShots)
    {
        if(!S.Active()) continue;
        const float Size=FEnemyShot::Radius(S.Disc);
        const FVector A=S.Origin+S.Direction*S.Distance;
        const double Frame=S.Advance(dt);
        if(Frame==0)
        {
            // The disc parks beyond the original mark. No tracking or contact during the tell.
            S.PreviousPlayer=Self;
            const FQuat Spin=DockSawRotation(S.Direction,31*S.Turn);
            S.Mesh->SetWorldRotation(Spin);
            S.Trim->SetWorldRotation(Spin);
            if((S.TrailIn-=dt)<=0)
            {
                S.TrailIn=.071f;
                Event(EFireFX::Trail,A,A+S.Direction*FMath::Min(740.,S.Limit),FLinearColor(1,.38f,.025f),.105f,1.22f);
                Stroke(TEXT("X_SawWake"),A,Spin.GetAxisZ(),FVector(1.41),.1f,0,FVector::ZeroVector,-24);
            }
            continue;
        }
        const FVector B=S.Origin+S.Direction*S.Distance;
        const FVector PlayerEnd=FMath::Lerp(S.PreviousPlayer,Self,Frame);

        // Both sweeps share the same interval. A solid blocker wins ties.
        FHitResult Wall;
        const bool Blocked=TraceWorld(A,B,Wall,nullptr,Size);
        const double T=FEnemyShot::Contact(A-S.PreviousPlayer,B-PlayerEnd,Shaft,Radius+Size);
        bool Hit=T<=1 && (!Blocked || T<Wall.Time);
        if(Hit)
        {
            const FVector Center=FMath::Lerp(A,B,T);
            FVector Body=FMath::Lerp(S.PreviousPlayer,PlayerEnd,T);
            Body.Z+=FMath::Clamp(Center.Z-Body.Z,-Shaft,Shaft);
            Hit=Clear(Center,Body);
        }
        if(!Hit && !Blocked && S.TurnBack())
        {
            S.Origin=B;
            S.Direction=-S.Direction;
            S.PreviousPlayer=Self;
            S.Mesh->SetWorldLocation(B);
            S.Trim->SetWorldLocation(B);
            Cue(DockSFX::Rebound,.85f,B);
            continue;
        }
        if(Hit || Blocked || !S.Active())
        {
            S.Distance=FEnemyShot::Range;
            S.Mesh->SetVisibility(false);
            if(S.Trim) S.Trim->SetVisibility(false);
            if(S.Payload==EDockPayload::Slag)
            {
                // Airburst at the committed depth. Resolve cover before denting the panel.
                const double At=Hit?T:Blocked?double(Wall.Time):1.;
                const FVector Burst=FMath::Lerp(A,B,At);
                const FVector Victim=FMath::Lerp(S.PreviousPlayer,PlayerEnd,At);
                float Harm=Hit?S.Damage:0.f;
                if(!Hit && (!Blocked || !Wall.bStartPenetrating) && Clear(Burst,Victim))
                    Harm=FEnemyShot::Splash(S.Damage,FVector::Distance(Burst,Victim));
                const FVector Axis=Blocked && !Hit?Wall.ImpactNormal:-S.Direction;
                BurstArt(EDockBlast::Fire,Burst,1.52f,Axis);
                Cue(DockSFX::FireHit,.81f,Burst);
                for(int i=0;i<4;++i)
                {
                    const FVector Ember=FRotator(17,i*90+31,0).Vector();
                    Stroke(TEXT("H_Clinker"),Burst,Ember,FVector(.46),.31f,0,Ember*505,8);
                }
                if(Blocked && !Hit)
                {
                    const int Panel=BreachIndex(Wall.GetActor());
                    if(Panel>=0) HitPanel(Panel,S.Damage,Wall.ImpactPoint);
                }
                if(Harm>0) DamagePlayer(Harm,S.Origin);
                if(Offline>0) return;
                continue;
            }
            if(!Hit && !Blocked) continue;

            const FVector Tip=Hit?FMath::Lerp(A,B,T):Wall.bStartPenetrating?A:Wall.ImpactPoint;
            const FLinearColor Heat(1,.193f,.012f);
            if(Hit) DamagePlayer(S.Damage,S.Origin);
            else
            {
                const int Id=BreachIndex(Wall.GetActor());
                if(Id>=0) HitPanel(Id,S.Damage,Tip);
                const FVector Slide=FVector::VectorPlaneProject(S.Direction,Wall.ImpactNormal);
                const FVector Spray=(Slide+Wall.ImpactNormal*.44).GetSafeNormal();
                if(Id<0 && !Wall.bStartPenetrating)
                    SurfaceTrace(S.Disc?TEXT("H_Gouge"):TEXT("H_Burn"),Tip,Wall.ImpactNormal,Slide,S.Disc?1.27:1.74);
                if(S.Disc)
                {
                    Stroke(TEXT("X_Sparks"),Tip,Spray,FVector(1.34,1.34,2.31),.279f,0,Spray*344,1.18f);
                    Stroke(TEXT("X_SawWake"),Tip+Wall.ImpactNormal*3,Wall.ImpactNormal,FVector(1.27),.122f,0,Slide*170,13);
                }
                else
                {
                    BurstArt(EDockBlast::Fire,Tip,.93f,Wall.ImpactNormal);
                    Stroke(TEXT("X_Exhaust"),Tip,Spray,FVector(1.2,1.2,1.83),.243f,0,Spray*229,1.9f);
                    Event(EFireFX::Billow,Tip+Wall.ImpactNormal*8,FVector(0,0,111),FLinearColor(.255f,.104f,.043f),.47f,88);
                }
                for(int i=0;i<6;++i)
                    Event(EFireFX::Chip,Tip,Wall.ImpactNormal*237+Noise.VRand()*184,FLinearColor(1,.54f,.11f),.2f,3);
                Cue(S.Disc?DockSFX::SawHit:DockSFX::FireHit,Id>=0?.45f:.69f,Tip);
                if(Id<0) Cue(S.Disc?DockSFX::CutPlate:DockSFX::Cinder,.52f,Tip);
            }
            if(Hit)
            {
                Cue(S.Disc?DockSFX::CutPlate:DockSFX::Cinder,.66f,Tip);
                Event(S.Disc?EFireFX::Spokes:EFireFX::Burst,Tip,FVector::ZeroVector,Heat,.134f,34);
                if(Offline>0) return;
            }
            continue;
        }

        if(!S.PassedEar && FVector::DotProduct(A-S.PreviousPlayer,S.Direction)<0 &&
           FVector::DotProduct(B-PlayerEnd,S.Direction)>=0)
        {
            S.PassedEar=true;
            const FVector Near=FMath::ClosestPointOnSegment(Self,A,B);
            if(FVector::DistSquared(Near,Self)<FMath::Square(236.) && Clear(Near,Self))
                Cue(S.Disc?DockSFX::SawNear:DockSFX::FireNear,.74f,Near);
        }
        S.PreviousPlayer=Self;
        S.Mesh->SetWorldLocationAndRotation(B,S.Disc?DockSawRotation(S.Direction,S.Distance*.011):
            DockSlagRotation(S.Direction,S.Distance*.0075));
        S.Trim->SetWorldLocationAndRotation(B,S.Mesh->GetComponentQuat());
        if((S.TrailIn-=dt)>0) continue;
        S.TrailIn=S.Disc?.057f:.039f;
        if(S.Disc)
        {
            const FVector Rim=S.Mesh->GetComponentQuat().GetAxisX()*Size;
            Stroke(TEXT("X_SawWake"),B-S.Direction*14,S.Mesh->GetComponentQuat().GetAxisZ(),
                   FVector(Size*.025),.114f,0,S.Direction*163,24,S.Distance*.014f);
            Event(EFireFX::Chip,B+Rim,-S.Direction*115,FLinearColor(1,.47f,.055f),.112f,3.7f);
        }
        else
        {
            const bool Loaded=S.Payload==EDockPayload::Slag;
            Stroke(TEXT("X_Exhaust"),B-S.Direction*7,-S.Direction,Loaded?FVector(2.05,2.05,2.93):FVector(1.71,1.71,1.43),.12f,0,-S.Direction*86,-6.3f);
            if(Loaded) Event(EFireFX::Flame,B,-S.Direction*115,FLinearColor(1,.168f,.01f),.19f,67);
            Event(EFireFX::Chip,B,Noise.VRand()*162,FLinearColor(1,.55f,.067f),.13f,2.9f);
        }
    }
}

void ADockRunner::ClearPools()
{
    for(auto& Pool:Pools)
    {
        Pool.Left=Pool.Fuse=0;
        if(Pool.Ring) Pool.Ring->SetVisibility(false);
        if(Pool.Payload) Pool.Payload->SetVisibility(false);
    }
}

void ADockRunner::StepPools(float dt)
{
    AcidTick-=dt;
    bool Wet=false;
    FVector SplashAt=FVector::ZeroVector;
    for(auto& Pool:Pools)
    {
        if(Pool.Left<=0 || Pool.Fuse>0) continue;
        Pool.Left-=dt;
        if(Pool.Left<=0){Pool.Ring->SetVisibility(false);continue;}
        Pool.Ring->SetWorldRotation(FRotator(0,Pool.Left*5,0));
        const FVector P=Pool.Point;
        if(AcidTick<=0)
        {
            Event(EFireFX::Splash,P+FVector(0,0,22),FVector(0,0,47),FLinearColor(.37f,.92f,.071f),.62f,178);
            for(int i=0;i<4;++i)
                Event(EFireFX::Acid,P+FVector(Noise.FRandRange(-86,86),Noise.FRandRange(-78,78),4),FVector(0,0,63),
                      FLinearColor(.52f,.89f,.049f),.63f,52);
        }
        if(AcidTick<=0 && FVector::Dist2D(GetActorLocation(),P)<136 && FMath::Abs(GetActorLocation().Z-P.Z)<134 &&
           Clear(P,GetActorLocation())) { Wet=true; SplashAt=P; }
    }
    if(Wet) DamagePlayer(DockAttack(EBot::Ray).Damage,SplashAt);
    if(AcidTick<=0) AcidTick=.55f;
}
