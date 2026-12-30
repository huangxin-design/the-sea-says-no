#include "Breakwater.h"
#include "FirstShift.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"

void ADockRunner::ResetDeck(bool ClearNest)
{
    for(auto& Lock:Zones)
    {
        Lock.Left=0;
        if(Lock.Ring) Lock.Ring->SetVisibility(false);
        if(Lock.Payload) Lock.Payload->SetVisibility(false);
    }
    Retort={};
    EndTide(1.18f);
    if(ClearNest)
    {
        Chill=0;
        for(auto& C:Crabs) HideCrab(C);
        Tide=FTide{};
    }
}

void ADockRunner::EndTide(float Delay)
{
    Tide.Stop(Delay);
    if(Condenser) Condenser->SetVisibility(false);
    if(DangerRing) DangerRing->SetVisibility(false);
    if(MineLegs) MineLegs->SetVisibility(false);
    for(auto* End:WaveEnds) if(End) End->SetVisibility(false);
    for(auto* Tile:WaveTiles) if(Tile) Tile->SetVisibility(false);
}

void ADockRunner::StepTide(float dt,FDroneState& Relay)
{
    const FVector Self=GetActorLocation();
    const bool Bombs=FTide::Marked(Zones);
    const bool Protected=Protection>0 || Relay.Stagger>0;
    const bool MuzzleBlocked=!Clear(Emitter(Relay),View());
    const bool Blind=MuzzleBlocked || !Clear(WeakSpot(Relay),View());
    const bool SafeToCounter=!Bombs && !Tide.Busy() && !Protected && Chill<=0 && Relay.Wind<=0 &&
        Crabs[0].Clock.Fuse<=0 && Crabs[2].Clock.Fuse<=0 && !Crabs[1].Clock.Linked();
    if(Retort.Ready(dt,Blind,SafeToCounter))
    {
        LockDeck(true);
        return;
    }
    const auto Start=Tide.Schedule(Boss.Phase(),dt,Bombs || Protected || MuzzleBlocked,Relay.Wind>0);
    if(Start==ESeaMove::Nest)
    {
        ReleaseBrood();
        Relay.FireIn=FMath::Max(.67f,Relay.FireIn);
    }
    if(Start==ESeaMove::Barrage) LockDeck();
    if(Start==ESeaMove::Condenser)
    {
        FHitResult Floor;
        if(!TraceWorld(Self,Self-FVector(0,0,500),Floor) || Floor.ImpactNormal.Z<.62f)
        {
            EndTide(.8f);
            return;
        }
        Detonation=Floor.ImpactPoint+FVector(0,0,6);
        if(!Condenser)
        {
            Condenser=Part(TEXT("Mine"));
            Condenser->CreateDynamicMaterialInstance(0);
            Condenser->SetVectorParameterValueOnMaterials(TEXT("Accent"),FVector(.016,.86,1.));
            DangerRing=Part(TEXT("X_Chill"));
        }
        Condenser->SetVisibility(true);
        DangerRing->SetVisibility(true);
        DangerRing->SetWorldLocation(Detonation);
        DangerRing->SetWorldScale3D(FVector(6.2));
        Cue(DockSFX::Mine,.91f,Detonation);
    }
    else if(Start==ESeaMove::Breaker || Start==ESeaMove::Cutter)
    {
        LastSweepY=Self.Y;
        const bool Cut=Start==ESeaMove::Cutter;
        const FName Shape=Cut?TEXT("X_Shear"):TEXT("X_Surf");
        for(auto*& Tile:WaveTiles)
        {
            if(!Tile) Tile=Part(Shape);
            else Tile->SetStaticMesh(Meshes.FindRef(Shape));
            Tile->SetVisibility(false);
            Tile->SetWorldScale3D(FVector(4.31,Cut?1.09:1.34,Cut?1.49:1.01));
        }
        Cue(Start==ESeaMove::Breaker?DockSFX::Claws:DockSFX::Sweep,.89f,Relay.Pos);
    }
    if(!Tide.Busy()) return;
    const float Last=Tide.Time;
    Tide.Time+=dt;
    const float T=Tide.Time;
    const bool Draw=(Tide.DrawIn-=dt)<=0;
    if(Draw) Tide.DrawIn=.048f;
    if(Tide.Sweep())
    {
        const bool Cut=Tide.Move==ESeaMove::Cutter;
        const FLinearColor C=Cut?FLinearColor(1.f,.082f,.009f):FLinearColor(.11f,.71f,1.f);
        const float Y=Tide.Y(T), Z=Cut?146.f:23.f;
        const FVector A(4780,Y,Z),B(8220,Y,Z);
        if(T>=FTide::Lead)
        {
            for(int j=0;j<8;++j)
            {
                WaveTiles[j]->SetWorldLocation(FVector(4995+430*j,Y+12,Cut?Z:1.f));
                WaveTiles[j]->SetVisibility(true);
            }
            // The imported foam mesh is longest along local Y. Lay it across the front.
            const FName Detail=Cut?TEXT("H_Shears"):TEXT("H_Foam");
            const int Count=Cut?UE_ARRAY_COUNT(WaveEnds):UE_ARRAY_COUNT(WaveTiles);
            for(int j=0;j<Count;++j)
            {
                auto*& Trim=WaveEnds[j];
                if(!Trim) Trim=Part(Detail);
                else if(Trim->GetStaticMesh()!=Meshes.FindRef(Detail)) Trim->SetStaticMesh(Meshes.FindRef(Detail));
                const double Beat=FMath::Sin(T*13.+j*2.4);
                const double X=Cut?4887.5+215.*j:4995.+430.*j+69.*Beat;
                const double Lift=Cut?Z+8.:6.+4.*Beat;
                // Tilt the axle towards the approach. The lowest tooth stays above a crouching capsule.
                const FQuat Turn=Cut?FQuat(FVector::ForwardVector,FMath::DegreesToRadians(17.))*FQuat(FVector::UpVector,j+T*(j%2?-21.:21.)):
                    FQuat(FVector::UpVector,-.5*PI);
                const FVector S=Cut?FVector(1.87,1.87,1.48):FVector(1.37,3.67,1.18);
                Trim->SetWorldTransform(FTransform(Turn,FVector(X,Y,Lift),S));
                Trim->SetVisibility(true);
            }
        }
        if(Draw)
        {
            const bool Warning=T<FTide::Lead;
            if(Warning) Event(EFireFX::Trail,A,B,C,.094f,2.1f);
            if(!Warning)
            {
                for(int j=0;j<6;++j)
                {
                    const FVector Q=FMath::Lerp(A,B,(j+Noise.FRand())/6.f);
                    Event(Cut?EFireFX::Flame:EFireFX::Splash,Q,FVector(0,-85,69),C,.23f,Cut?47:94);
                }
            }
            else for(int j=0;j<7;++j)
            {
                FVector P(5170+j*450,Y,Z);
                Event(EFireFX::Trail,P,P-FVector(0,76,0),C,.086f,3.f);
            }
        }
        if(Last<FTide::Lead && T>=FTide::Lead)
        {
            const FVector Tip=Claws[0]->GetComponentTransform().TransformPosition(FVector(-322,0,-135));
            Stroke(Cut?TEXT("X_Sparks"):TEXT("X_Fault"),Tip,FVector(0,-1,-.3),FVector(3.3,3.3,2.7),.34f,0,FVector(0,-181,0),2.26f);
            Cue(Cut?46:DockSFX::Wave,.82f);
            Cue(Cut?DockSFX::Guillotine:DockSFX::Wash,.81f,FVector(Self.X,Y,Z));
        }
        if(Tide.Crossed(Last,T,LastSweepY,Self.Y))
        {
            Tide.Hit=true;
            const double At=FMath::Clamp(Self.X,4780.,8220.);
            const FVector Center(At,Self.Y,Z);
            if(TouchesPlayer(Center-FVector(1,0,0),Center+FVector(1,0,0),Cut?9:14) &&
                (!Cut || Clear(FVector(At,402,Z),Center)))
                DamagePlayer(Cut?48:37,Relay.Pos);
        }
        LastSweepY=Self.Y;
    }
    else
    {
        const float F=FMath::Clamp(T/FTide::Fuse,0.f,1.f);
        // Keep the shootable mine in front of a stationary player. The blast stays on the marked tile.
        const FVector Hover=Detonation+(Emitter(Relay)-Detonation).GetSafeNormal2D()*300+FVector(0,0,186);
        MineAt=FMath::Lerp(Emitter(Relay),Hover,FMath::Min(1.f,T/.92f));
        MineAt.Z+=T<.92f?216.f*FMath::Sin(PI*T/.92f):14.f*FMath::Sin(9*T);
        Condenser->SetWorldLocationAndRotation(MineAt,FRotator(0,146*T,31*FMath::Sin(T*4)));
        Condenser->SetScalarParameterValueOnMaterials(TEXT("Pulse"),F);
        const double Unfold=.57+.48*DockLine::Ease((T-.48)/.58);
        Fit(MineLegs,TEXT("H_Fin"),MineAt,FQuat(FVector::UpVector,-T*2.6),Unfold);
        if(Last<.82f && T>=.82f) Cue(DockSFX::Flaps,.63f,MineAt);
        DangerRing->SetWorldRotation(FRotator(0,-16*T,0));
        if(Draw)
        {
            Event(EFireFX::Trail,MineAt,Detonation,FLinearColor(.018f,.74f,1),.12f,1.8f+F*3);
            if(F>.87f) Arc(MineAt,Detonation+Noise.VRand()*49,1.1f);
        }
        if(T>=FTide::Fuse)
        {
            Cue(37,.93f,Detonation);
            BurstArt(EDockBlast::Arc,Detonation,2.42f);
            Event(EFireFX::Hex,Detonation,FVector(0,0,180),FLinearColor(.05f,.62f,1),.42f,533);
            if(FVector::Dist2D(Self,Detonation)<310 && FMath::Abs(Self.Z-Detonation.Z)<225 && Clear(Detonation,Self))
                DamagePlayer(54,Detonation);
        }
    }
    if(T>=Tide.Duration())
    {
        EndTide(Boss.Rage()?.86f:1.42f);
        Relay.FireIn=.41f;
    }
}

void ADockRunner::HitMine()
{
    if(Tide.Move!=ESeaMove::Condenser || !Boss.Fighting()) return;
    EndTide(1.64f);
    const int Id=Boss.Target();
    const FVector P=WeakSpot(Drones[Id]);
    Arc(MineAt,P,3.14f);
    BurstArt(EDockBlast::Arc,MineAt,1.39f,P-MineAt);
    Cue(DockSFX::Bridge,.86f,P);
    Alert(TEXT("反向放电   /   中继 -128"),1.35f);
    Impact(Id,128,128,EElement::Arc,false,P,EContact::Chain);
}

void ADockRunner::LockDeck(bool Counter)
{
    // Snapshot the danger line once. It must never follow the player once the siren sounds.
    FVector Step=GetVelocity().GetSafeNormal2D();
    if(Step.IsNearlyZero()) Step=(GetActorLocation().X<6820)?FVector::ForwardVector:-FVector::ForwardVector;
    for(int i=0;i<(Counter?1:Boss.Locks());++i)
    {
        auto& Lock=Zones[i];
        const FVector P=GetActorLocation()+Step*(i*242);
        FHitResult Deck;
        if(!TraceWorld(P+FVector(0,0,45),P-FVector(0,0,480),Deck) || Deck.ImpactNormal.Z<.63f) continue;
        Lock.Point=Deck.ImpactPoint+FVector(0,0,6);
        Lock.Counter=Counter;
        Lock.Deployed=false;
        Lock.PulseStep=-1;
        Lock.Left=Lock.Fuse=Counter?FDeckRetort::Fuse:Boss.Fuse()+i*.39f;
        if(!Lock.Ring) Lock.Ring=Part(TEXT("X_Lock"));
        Lock.Ring->SetWorldLocation(Lock.Point);
        Lock.Ring->SetWorldScale3D(FVector(Boss.Radius()*.02));
        Lock.Ring->SetVisibility(true);
    }
    if(!Counter || Zones[0].Left>0) Cue(36,.84f);
}

void ADockRunner::StepBoss(float dt)
{
    if(View().X>=5380 && Boss.Wake(Kills))
    {
        ShoutTime=2.2f;
        Fixtures[Terminal].Cooldown=0;
        Alert(TEXT("海堤补给站   /   E 接地放电"),3.25f);
        Cue(DockSFX::Rise,.89f,Carrier->GetActorLocation());
        Announce(EPortCall::Arrival);
    }
    Boss.Handoff=FMath::Max(0.f,Boss.Handoff-dt);
    if(!Boss.Fighting()) return;
    const int Id=Boss.Target();
    auto& Unit=Drones[Id];
    const float Portion=Boss.Fraction(Unit.Armor.HP+Unit.Armor.Guard);
    Boss.Echo=FMath::Max(Portion,Boss.Echo-.124f*dt);
    for(int i=DockPatrolCount;i<DockPatrolCount+3;++i)
    {
        auto& E=Drones[i];
        if(E.Armor.HP<=0) continue;
        auto* Body=Cast<UStaticMeshComponent>(E.Mount);
        if(Body)
        {
            Body->SetScalarParameterValueOnMaterials(TEXT("Live"),i==Id?1.f:0.f);
            Body->SetScalarParameterValueOnMaterials(TEXT("Fury"),i==Id && Boss.Rage()?1.f:0.f);
            Body->SetScalarParameterValueOnMaterials(TEXT("Hit"),E.Flinch*.69f);
        }
    }
    if(Boss.Handoff>0) return;
    if(Boss.Rage() && Unit.Stagger<=0 && (Unit.TrailTime-=dt)<=0)
    {
        Unit.TrailTime=.27f;
        for(auto* Stack:Furnaces)
            if(Stack->IsVisible()) Event(EFireFX::Flame,Stack->GetComponentTransform().TransformPosition(FVector(0,0,420)),
                FVector(-9,21,320),FLinearColor(1,.14f,.006f),.56f,239);
        const FVector Vent=Emitter(Unit);
        Event(EFireFX::Flame,Vent+FVector(0,0,21),FVector(0,0,109),FLinearColor(1,.14f,.018f),.42f,94);
        Arc(Vent,WeakSpot(Unit),1.34f);
    }
    StepTide(dt,Unit);
    if(Offline>0) return;
    StepBrood(dt,Tide.Sweep());
    if(Offline>0) return;
    for(auto& Lock:Zones)
    {
        if(Lock.Left<=0) continue;
        Lock.Left-=dt;
        const FVector P=Lock.Point;
        if(Lock.Left>0)
        {
            const double Fall=DockLine::Unit((Lock.Fuse-Lock.Left)/.42);
            const FVector Foot=P+FVector(0,0,-5.+225.*(1.-Fall*Fall));
            Fit(Lock.Payload,TEXT("H_Stake"),Foot,FQuat(FVector::UpVector,1.56*Fall),Boss.Radius()*.015);
            if(Fall>=1 && !Lock.Deployed)
            {
                Lock.Deployed=true;
                Cue(DockSFX::Stake,.77f,P);
                Stroke(TEXT("X_Grit"),P,FVector::UpVector,FVector(1.64,1.64,.64),.24f);
            }
            if(Lock.Left<.48f && int(Lock.Left/.105f)!=Lock.PulseStep)
            {
                Lock.PulseStep=int(Lock.Left/.105f);
                const int Index=Lock.PulseStep%3;
                const FVector Nail=FRotator(0,Index*120.,0).Vector();
                const FVector Tip=Foot+(Nail*37+FVector(0,0,33))*(Boss.Radius()*.015);
                Arc(Tip,P+FVector(0,0,13),.69f);
            }
            Lock.Ring->SetWorldRotation(FRotator(0,Lock.Left*19,0));
            const float Scale=Boss.Radius()*.02f*(1+.019f*FMath::Sin(Age*18));
            Lock.Ring->SetWorldScale3D(FVector(Scale));
            continue;
        }
        Lock.Ring->SetVisibility(false);
        if(Lock.Payload) Lock.Payload->SetVisibility(false);
        SurfaceTrace(TEXT("H_Burn"),P-FVector(0,0,6),FVector::UpVector,FVector::ForwardVector,2.2);
        if(Lock.Counter) BurstArt(EDockBlast::Arc,P,1.46f);
        else
        {
            const FVector Source=Clear(Emitter(Unit),P)?Emitter(Unit):P+FVector(0,0,1580);
            Stroke(TEXT("X_Lance"),Source,P-Source,FVector(2.55,2.55,(P-Source).Size()*.01),.14f);
            BurstArt(EDockBlast::Fire,P,1.66f);
        }
        Cue(37,.92f,P);
        const FVector Self=GetActorLocation();
        if(FVector::Dist2D(Self,P)<Boss.Radius() && FMath::Abs(Self.Z-P.Z)<210 && Clear(P,Self))
            DamagePlayer(Lock.Counter?34:Boss.Rage()?55:47,Lock.Counter?P:Unit.Pos);
        if(Offline>0) return;
    }
}
