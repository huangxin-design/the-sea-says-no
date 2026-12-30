#include "FirstShift.h"
#include "Gear.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

void ADockRunner::ShootMetal(FVector Eye,FVector Muzzle,FVector Axis,float Cone,bool Driven)
{
    auto* V=MetalShots.FindByPredicate([](const FMetalVolley& A){return !A.Flight.Active;});
    if(!V) V=&MetalShots.AddDefaulted_GetRef();
    V->Shot={Gun().Gun,{Gun().Loaded+1,bIsCrouched!=0,Kit.HP<50,false}};
    V->Eye=Eye;
    V->Muzzle=Muzzle;
    V->AimAtFire=ADS;
    const auto& G=V->Shot.Roll;
    check(G.Pellets<=FMetalFlight::MaxPellets);
    V->Flight.Start(G.Kind,G.Pellets,Driven);
    const FName Model=G.Kind==EGunKind::Scatter?TEXT("Buck"):G.Kind==EGunKind::Marksman?TEXT("Dart"):
                      G.Kind==EGunKind::Rocket?TEXT("Rocket"):TEXT("Slug");
    for(int i=0;i<G.Pellets;++i)
    {
        V->Ray[i]=Cone>0?RNG.VRandCone(Axis,Cone):Axis;
        auto*& Body=V->Metal[i];
        if(!Body) Body=Part(Model);
        else Body->SetStaticMesh(Meshes.FindRef(Model));
        Body->SetVisibility(false);
    }
}

void ADockRunner::ClearMetal()
{
    for(auto& V:MetalShots)
    {
        V.Flight.Active=0;
        for(auto* P:V.Metal) if(P) P->SetVisibility(false);
    }
}

void ADockRunner::StepMetal(float dt)
{
    for(auto& V:MetalShots)
    {
        auto& F=V.Flight;
        if(!F.Active) continue;
        const auto& G=V.Shot.Roll;
        const double Start=F.Distance;
        const double End=F.Advance(dt);
        for(int i=0;i<G.Pellets && F.Active;++i)
        {
            const uint32 Bit=1u<<i;
            if(!(F.Active&Bit)) continue;
            const FVector D=V.Ray[i];
            auto* P=V.Metal[i];
            if(G.Kind==EGunKind::Rocket)
            {
                const FVector A=V.Eye+D*Start-FVector(0,0,FDockRocket::Drop(float(Start)));
                const FVector B=V.Eye+D*End-FVector(0,0,FDockRocket::Drop(float(End)));
                const FVector Axis=(B-A).GetSafeNormal();
                auto Q=Query(A,Axis,0,5.f);
                const bool Contact=Q.Blocking && Q.Distance<=(B-A).Size();
                if(F.Detonate(Contact))
                {
                    // Take the round out of the pool before damage can clear all shots on death.
                    P->SetVisibility(false);
                    if(Contact) Q.Distance+=Start;
                    else { Q=FShotQuery{}; Q.Pos=B; Q.Normal=-Axis; Q.Distance=End; }
                    RocketBurst(V.Shot,Q,F.Driven);
                    continue;
                }
                const FVector Offset=V.Muzzle-V.Eye;
                const FVector Pos=B+(Offset-D*FVector::DotProduct(D,Offset))*FMath::Max(0.,1.-End/300.);
                const FQuat Spin=FRotationMatrix::MakeFromZ(Axis).ToQuat()*FQuat(FVector::UpVector,End*.003);
                P->SetWorldTransform(FTransform(Spin,Pos,FVector(FMath::Clamp(End/174.,.31,1.))));
                P->SetVisibility(End>50);
                if(int(End/98)>int(Start/98))
                    Stroke(TEXT("X_Exhaust"),Pos-Axis*14,-Axis,FVector(.59,.59,F.Driven?1.65:1.23),.092f,0,-Axis*106,-4.2f);
                if(int(End/213)>int(Start/213))
                    Event(EFireFX::Smoke,Pos-Axis*39,FVector(0,0,27),FLinearColor(.29f,.25f,.23f),.32f,32);
                continue;
            }
            double DrawTo=End;
            // Sweep the whole interval, including any further targets crossed by a driven dart.
            for(;;)
            {
                auto Q=Query(V.Eye+D*Start,D,F.Passed);
                if(!Q.Blocking || Q.Distance>End-Start) break;
                Q.Distance+=Start;
                ResolveShot(V.Shot,Q,F.Driven);
                if(!F.Active || Q.Enemy<0 || !F.Pierce(Q.Enemy,Q.Deflected || Drones[Q.Enemy].Anchored))
                {
                    DrawTo=Q.Distance;
                    F.Active&=~Bit;
                    break;
                }
            }
            if(End>=F.Limit) F.Active&=~Bit;
            ShotTrail(V,i,float(Start),float(DrawTo),!(F.Active&Bit));
            if(!(F.Active&Bit)){P->SetVisibility(false); continue;}
            // Correct first-person parallax only in the first three metres. Collision follows the sight.
            const FVector Offset=V.Muzzle-V.Eye;
            const double Blend=FMath::Max(0.,1.-End/300.);
            const FVector Position=V.Eye+D*End+(Offset-D*FVector::DotProduct(D,Offset))*Blend;
            const FQuat Spin=FRotationMatrix::MakeFromZ(D).ToQuat()*FQuat(FVector::UpVector,End*.019);
            const float Size=FMath::Clamp(float(End/400.),.24f,1.f)*(F.Driven?1.42f:1.f);
            P->SetWorldTransform(FTransform(Spin,Position,FVector(Size)));
            P->SetVisibility(End>34);
        }
    }
}

void ADockRunner::ResolveShot(FDockSalvo& Shot,const FShotQuery& Q,bool Driven)
{
    const auto& G=Shot.Roll;
    const FLinearColor Color=DockGear::Color(G.Element);
    const float Power=Driven?FRecycler::Power(G):G.Damage;
    bool Hit=false,Weak=false,Killed=false;
    if(Q.Mine)
    {
        HitMine();
        Weak=Hit=true;
    }
    else if(Q.Crab>=0)
    {
        constexpr int FirstCrab=DockPatrolCount+3;
        static_assert(FirstCrab+FTide::MaxBrood<=DockTargetCount);
        const int Id=FirstCrab+Q.Crab;
        if(Shot.Lift(Id,Q.Distance)) TossCrab(Crabs[Q.Crab],-Q.Normal,1.f);
        HitCrab(Q.Crab,Driven?Power:DockDamage(G,EDefense::Core,false,Q.Distance*.01f,Shot.State),
                Q.Crit,G.Element,&G,!Shot.Struck[Id]);
        Shot.Struck[Id]=true;
        Hit=true; Killed=!Crabs[Q.Crab].Clock.Live(); Weak=Q.Crit;
    }
    else if(Q.Enemy>=0)
    {
        auto& Target=Drones[Q.Enemy];
        Shot.State.Interrupt=Target.Wind>0;
        const auto Kind=Q.Deflected?EContact::Block:Q.Rotor?EContact::Rotor:Q.Crit?EContact::Weak:EContact::Shell;
        auto Damage=[&](EDefense Layer)
        {
            if(Driven) return Power*(Q.Crit?G.Crit:1.f)*DockMultiplier(G.Element,Layer);
            return (Q.Rotor?.64f:1.f)*DockDamage(G,Layer,Q.Crit,Q.Distance*.01f,Shot.State);
        };
        Hit=Impact(Q.Enemy,Damage(Target.Armor.Layer()),Damage(EDefense::Core),
                   G.Element,Q.Crit,Q.Pos,Kind,&G,!Shot.Struck[Q.Enemy]);
        Shot.Sound=true;
        if(Hit)
        {
            Shot.Struck[Q.Enemy]=true;
            if(Q.Deflected){ Shot.Linked=true; return; }
            if(Shot.Lift(Q.Enemy,Q.Distance)) Toss(Target,-Q.Normal,1.14f-float(Q.Distance)*.00054f);
            Killed=Target.Armor.HP<=0;
            Weak=Q.Crit;
            if(!Driven && !Shot.Linked){SpreadElement(Q.Enemy,G); Shot.Linked=true;}
        }
    }
    else if(Q.Wall>=0)
    {
        if(!Shot.Sound) ElementHit(Q.Pos,Q.Normal,G.Element,.64f);
        Shot.Sound=true;
        HitPanel(Q.Wall,Power,Q.Pos);
    }
    else if(Q.Crane && Hoist.Shoot())
    {
        Cue(6,.91f,Q.Pos);
        Event(EFireFX::Star,Q.Pos,FVector::ZeroVector,FLinearColor(1.f,.75f,.11f),.19f,118);
    }
    else if(Q.Device>=0 && Fixtures[Q.Device].Kind==EDockFixture::Capacitor) Detonate(Q.Device);
    else if(Q.Blocking)
    {
        const bool Wall=FMath::Abs(Q.Normal.Z)<.55;
        if(!Shot.Sound)
            SurfaceTrace(G.Element==EElement::Heat?TEXT("H_Burn"):TEXT("H_Spall"),Q.Pos,Q.Normal,
                         GetControlRotation().RotateVector(FVector::RightVector),G.Element==EElement::Heat?.52:.91);
        else Event(EFireFX::Mark,Q.Pos+Q.Normal*.8,Q.Normal,FLinearColor(.025f,.014f,.009f),5.2f,3.1f);
        if(!Shot.Sound) ElementHit(Q.Pos,Q.Normal,G.Element,Wall?.63f:.52f);
        else if(G.Element==EElement::Kinetic)
            Event(EFireFX::Chip,Q.Pos,Q.Normal*135+Noise.VRand()*215,FLinearColor(.55f,.4f,.28f),.19f,.9f);
        if(!Shot.Sound){Cue(Wall?9:8,.63f,Q.Pos);Shot.Sound=true;}
    }
    if(Hit && G.Kind==EGunKind::Marksman && G.Element==EElement::Kinetic)
        Event(EFireFX::Spokes,Q.Pos+Q.Normal*6,Q.Normal*39,FLinearColor(1,.69f,.34f),.139f,87);
    if(Hit && G.Kind==EGunKind::Scatter && G.Element==EElement::Kinetic)
        Event(EFireFX::Chip,Q.Pos,Q.Normal*153+Noise.VRand()*218,FLinearColor(1,.49f,.13f),.17f,1.46f);
    if(!Hit) return;
    if(Driven && G.Kind==EGunKind::Pistol && G.Element==EElement::Kinetic)
        Event(EFireFX::Spokes,Q.Pos+Q.Normal*6,Q.Normal*47,Color,.16f,87);
    GrantCharge(Shot.Settle(Pack.ShotOwner(G),Kit,Weak && !(Driven && Q.Mine),Killed,Driven,AidDelay));
}
