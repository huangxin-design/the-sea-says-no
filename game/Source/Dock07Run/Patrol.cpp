#include "FirstShift.h"
#include "Gear.h"
#include "Hardpoints.h"
#include "Squad.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"

bool ADockRunner::FindDock()
{
    TArray<FVector> Anchors;
    TArray<FFixture> Stations;
    UBoxComponent* Locks[3]={};
    for(TActorIterator<AActor> It(GetWorld());It;++It)
    {
        AActor* A=*It;
        if(A->ActorHasTag(TEXT("F4.Cache"))||A->ActorHasTag(TEXT("F4.Cap")))
        {
            FFixture F;
            F.Owner=A;
            F.Kind=A->ActorHasTag(TEXT("F4.Cache"))?EDockFixture::Locker:EDockFixture::Capacitor;
            FVector Extent;
            A->GetActorBounds(false,F.Position,Extent);
            Fixtures.Add(F);
        }
        TInlineComponentArray<UBoxComponent*> Boxes(A);
        for(UBoxComponent* B:Boxes)
        {
            if(B->ComponentHasTag(TEXT("D07.Refill")))
            {
                FFixture F;
                F.Owner=A;
                F.Position=B->GetComponentLocation();
                Stations.Add(F);
                B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            }
            if(!B->ComponentHasTag(TEXT("D07.Lock"))) continue;
            B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if(B->ComponentHasTag(TEXT("Tab")))
            {
                Anchors.Add(A->GetActorLocation());
                A->SetActorHiddenInGame(true);
                A->SetActorEnableCollision(false);
            }
            for(int i=0;i<3;++i)
                if(B->ComponentHasTag(FName(*FString::Printf(TEXT("Rack_%d"),i+1)))) Locks[i]=B;
        }
    }
    if(Anchors.Num()!=5 || Stations.Num()!=4 || Fixtures.Num()!=8 || !Locks[0] || !Locks[1] || !Locks[2]) return false;
    auto AlongPier=[](const FFixture& A,const FFixture& B){return A.Position.X<B.Position.X;};
    Stations.Sort(AlongPier); Fixtures.Sort(AlongPier);
    int n=0;
    int tank=0;
    for(auto& F:Fixtures)
    {
        if(F.Kind==EDockFixture::Locker){ F.Index=n++; continue; }
        static const EElement Types[]={EElement::Arc,EElement::Heat,EElement::Acid,EElement::Arc,EElement::Heat};
        if(tank>=5) return false;
        const int Index=tank++;
        F.Owner->SetActorHiddenInGame(true);
        if(!DockKeepCan(Index))
        {
            F.Used=true;
            F.Owner->SetActorEnableCollision(false);
            continue;
        }
        F.Element=Types[Index];
        F.Drum=Part(TEXT("Drum"));
        F.Drum->SetWorldLocationAndRotation(F.Position,FRotator(0,7*tank,0));
        F.Drum->SetCastShadow(true);
        if(auto* Surface=F.Drum->CreateDynamicMaterialInstance(0))
            Surface->SetVectorParameterValue(TEXT("Coat"),DockGear::Color(F.Element));
    }
    if(n!=3 || tank!=5) return false;
    Fixtures.Append(Stations); Terminal=Fixtures.Num()-1;
    Anchors.Sort([](const FVector& A,const FVector& B){ return A.X<B.X; });
    SpawnPatrol(Anchors);
    RigDock();
    RigQuay();
    DressPier();
    Carrier=Locks[0]->GetOwner();
    CarrierHome=Carrier->GetActorTransform();
    RigCarrier();
    for(int i=0;i<3;++i)
    {
        FDroneState& E=Drones.AddDefaulted_GetRef();
        E.Anchored=true; E.Lane=3; E.Phase=i*1.65f;
        E.Lock=Locks[i]; E.Mount=E.Lock->GetAttachParent();
        if(!E.Mount) return false;
        E.Assembly=E.Mount->GetRelativeTransform();
        E.Pos=E.Home=E.Lock->GetComponentLocation();
        if(auto* Body=Cast<UStaticMeshComponent>(E.Mount))
        {
            Body->CreateDynamicMaterialInstance(0);
            Body->SetScalarParameterValueOnMaterials(TEXT("Live"),0.f);
        }
        const float Guard=i==0?690.f:i==2?770.f:380.f;
        E.Armor.Set(i==0?EDefense::Shield:EDefense::Armor,FBreakwater::Segment-Guard,Guard);
        E.Charge=Lit(TEXT("Sphere"),FLinearColor(5.3f,.27f,.031f));
        E.FireIn=.41f+.13f*i;
    }
    return true;
}

// The salvaged joint is 47 cm from pin to pin. Mount its fixed end on the housing, separate from rotor spin.
UStaticMeshComponent* ADockRunner::Brace(UStaticMeshComponent* Hull,const FVector& A,const FVector& B,float Width)
{
    auto* Rod=Part(TEXT("Femur"));
    Rod->SetAbsolute(false,false,false);
    Rod->AttachToComponent(Hull,FAttachmentTransformRules::KeepRelativeTransform);
    Rod->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZ(B-A).Rotator(),A,FVector(Width,Width,(B-A).Size()/47)));
    Rod->SetCastShadow(true);
    return Rod;
}

void ADockRunner::RigCarrier()
{
    TInlineComponentArray<USceneComponent*> Parts(Carrier);
    for(auto* P:Parts)
    {
        const FName Name=P->GetFName();
        if(Name==TEXT("CARRIER_Body") || Name==TEXT("CARRIER_Conch") ||
           Name==TEXT("CARRIER_Claw_L") || Name==TEXT("CARRIER_Claw_R")) P->SetVisibility(false);
        if(Name==TEXT("CARRIER_Eye_L")) Eyes[0]=P;
        if(Name==TEXT("CARRIER_Eye_R")) Eyes[1]=P;
    }
    auto Build=[this](FName Key,FVector Accent)
    {
        auto* P=Part(Key);
        P->SetCastShadow(true);
        P->CreateDynamicMaterialInstance(0);
        P->SetVectorParameterValueOnMaterials(TEXT("Accent"),Accent);
        return P;
    };
    const FVector Amber(1,.34,.022);
    Carcass=Build(TEXT("T_Leviathan"),Amber);
    Crown=Build(TEXT("T_Carapace"),Amber);
    Cuff=Build(TEXT("Cuff"),Amber);
    for(int k=0;k<2;++k)
    {
        if(Eyes[k])
        {
            Eyes[k]->SetRelativeLocation(FVector(-282,k?76:-76,303));
            EyeRest[k]=Eyes[k]->GetRelativeRotation();
        }
        Claws[k]=Build(TEXT("T_Crusher"),Amber);
        Wings[k]=Build(TEXT("Carapace"),Amber);
        Aerials[k]=Build(TEXT("Dish"),FVector(.009,.61,1));
        Stays[k]=Brace(Carcass,FVector(61,k?122:-122,379),FVector(55,k?399:-399,551),3.89f);
        Furnaces[k]=Build(TEXT("Furnace"),FVector(1,.061,.003));
    }
}

void ADockRunner::SpawnPatrol(const TArray<FVector>& FromMap)
{
    const FVector Points[]={FromMap[0],FVector(1810,225,292),FVector(2376,-36,77),
        FVector(3410,32,229),FVector(3810,81,41),FromMap[2],FVector(4360,10,314),FVector(4078,299,289),
        FVector(5100,-75,41),FromMap[3],FVector(5725,24,234),FVector(6310,38,284),FVector(6550,-263,322),
        FVector(-10470,16,215),FVector(-9555,201,267),FVector(-8980,131,41),
        FVector(-6450,464,256),FVector(-5080,392,338),FVector(-5720,-328,304),
        FVector(-1958,-164,77),FVector(-2510,-28,41),FVector(-2190,321,279)};
    static_assert(UE_ARRAY_COUNT(Points)==DockLeadCount);
    using B=EBot;
    const TCHAR* Pieces[][3]={
        {TEXT("T_Scout"),TEXT("Scout_L"),TEXT("Scout_R")},{TEXT("Heavy"),TEXT("Heavy_L"),TEXT("Heavy_R")},
        {TEXT("T_Ray"),TEXT("Ray_L"),TEXT("Ray_R")},{TEXT("T_Spire"),TEXT("Spire_L"),TEXT("Spire_R")},
        {TEXT("T_Mill"),TEXT("Mill_L"),TEXT("Mill_R")}};
    for(int i=0;i<DockPatrolCount;++i)
    {
        FDroneState& E=Drones.AddDefaulted_GetRef();
        if(i<DockLeadCount) E.Home=Points[i];
        else
        {
            const auto& Wing=DockWings[i-DockLeadCount];
            E.Home=FVector(Wing.X,Wing.Y,Wing.Z);
            if(Wing.Kind==B::Spider) E.Partner=DockAnchor(i);
        }
        E.Pos=E.Home; E.Lane=DockLane(i);
        E.Model=DockRoster[i];
        E.Heavy=E.Model==B::Heavy || E.Model==B::Mill || E.Model==B::Guard;
        for(const auto& Team:DockTeams)
            if(Team.Includes(i)) E.Partner=E.Model==B::Spire?Team.Guard:Team.Sniper;
        const bool Front=DockFront(i);
        if(i==15 || i==16 || i==17 || i==20) E.Partner=i==15?14:i==16?17:i==17?16:21;
        if(!Front && E.Model==B::Mill && E.Lane==2) E.Home=E.Pos=FVector(6060,-215,77);
        E.Inbound=i==DockPierCount?0.f:-1.f;
        E.Phase=1.96f*i; E.FireIn=i==DockPierCount?1.22f:i==0?.65f:.28f+(i%4)*.17f;
        E.Armor=DockPatrolArmor(i);
        if(E.Model==B::Spider)
        {
            E.Hull=Part(TEXT("T_Spider"));
            E.Mask=Part(TEXT("Cowl"));
            E.Hull->SetMaterial(0,SpiderPaint);
            E.BlastRing=Part(TEXT("X_Teeth"));
            E.BlastRing->SetWorldScale3D(FVector(FSpiderFuse::Radius*.02));
            E.BlastRing->SetVisibility(false);
            E.BackCell=Part(TEXT("Mine"));
            E.BackCell->CreateDynamicMaterialInstance(0);
            E.BackCell->SetVectorParameterValueOnMaterials(TEXT("Accent"),FVector(1,.516,.022));
            E.BackCell->SetScalarParameterValueOnMaterials(TEXT("Pulse"),1.74f);
            E.BackCell->SetWorldScale3D(FVector(.566,.46,.288));
            E.BackCell->SetVisibility(false);
            E.Mask->SetVisibility(false);
            for(auto& Jaw:E.Jaws)
            {
                Jaw=Part(TEXT("Ripper"));
                Jaw->SetVisibility(false);
                Jaw->SetCastShadow(true);
            }
            for(int k=0;k<16;++k)
            {
                auto* Joint=Part(k%2?TEXT("Tibia"):TEXT("Femur"));
                Joint->SetVisibility(false);
                Joint->SetCastShadow(true);
                E.Legs.Add(Joint);
            }
        }
        else
        {
            const auto& Set=Pieces[int(E.Model==B::Guard?B::Heavy:E.Model==B::Medic?B::Scout:E.Model)];
            E.Hull=Part(E.Model==B::Guard?TEXT("T_Guard"):E.Model==B::Medic?TEXT("T_Medic"):Set[0]);
            E.Rotors[0]=Part(Set[1]); E.Rotors[1]=Part(Set[2]);
            if(E.Model!=B::Mill && E.Model!=B::Heavy)
            {
                const auto& Shape=DockShape(E.Model);
                for(const FVector& Hub:{Shape.RotorL,Shape.RotorR})
                    Brace(E.Hull,FVector::ZeroVector,Hub,E.Model==B::Guard?1.f:.76f);
            }
        }
        if(E.Model==B::Guard)
        {
            E.Frame=Part(TEXT("Ward")); E.Screen=Part(TEXT("Plane"));
            E.Frame->SetVisibility(false); E.Screen->SetVisibility(false);
            if(auto* M=E.Frame->CreateDynamicMaterialInstance(0))
                M->SetVectorParameterValue(TEXT("Coat"),FLinearColor(.045f,.68f,1.f));
            if(auto* M=E.Screen->CreateDynamicMaterialInstance(0,InkMaterial))
            {
                M->SetTextureParameterValue(TEXT("Stamp"),FieldTexture);
                M->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.12f,1.31f,2.34f));
            }
        }
        E.Hull->SetCastShadow(true);
        E.Hull->SetVisibility(E.Inbound==0,true);
        for(auto* Rotor:E.Rotors) if(Rotor) Rotor->SetVisibility(E.Inbound==0);
        E.Hull->SetWorldLocation(E.Home);
        E.Hull->CreateDynamicMaterialInstance(0);
        if(E.Model!=B::Heavy)
        {
            const FVector Lens=E.Model==B::Spire?FVector(1,.013,.004):E.Model==B::Ray?FVector(.21,.98,.015):
                E.Model==B::Guard?FVector(.016,.63,1):E.Model==B::Medic?FVector(.03,1,.37):FVector(1,.19,.014);
            E.Hull->SetVectorParameterValueOnMaterials(TEXT("Accent"),Lens);
        }
        E.Charge=Lit(TEXT("Sphere"),FLinearColor(4.6f,.255f,.023f));
        E.Charge->SetVisibility(false);
    }
}

void ADockRunner::PlanFlight(int Id,FDroneState& E)
{
    const bool Rush=E.Model==EBot::Scout && Loading>0;
    const auto Move=DockSquad::Plan(Id,E.Beat++,E.Salvos,Rush,E.Home,View());
    E.MoveIn=Move.Hold;
    E.Cruise=Move.Speed;
    E.Pressing=Rush;
    FVector Target=Move.Goal;
    if(E.Model==EBot::Medic && E.Repair.Patient>=0)
    {
        const auto& Patient=Drones[E.Repair.Patient];
        Target=Patient.Pos+(Patient.Pos-View()).GetSafeNormal2D()*255+FVector(0,145*DockSquad::Flank(Id),103);
        Target=E.Home+(Target-E.Home).GetClampedToMaxSize(407);
    }
    // Leave enough room for neighbouring rotors. Ignore dormant, crawling and wrecked hulls.
    for(const auto& Other:Drones)
    {
        if(&Other==&E || Other.Anchored || Other.Inbound<0 || Other.Armor.HP<=0 || Other.Model==EBot::Spider) continue;
        const FVector Delta=Target-Other.Pos;
        const double Range=Delta.Size();
        if(Range<216.) Target+=Delta.GetSafeNormal()*(216.-Range);
    }
    Target.Z=FMath::Clamp(Target.Z,Quay::Height(Target.X,Target.Y)+145.,498.);
    Target.Y=DockFront(Id)?FMath::Clamp(Target.Y,-1110.,1240.):FMath::Clamp(Target.Y,-425.,424.);
    FHitResult Wall;
    auto Blocked=[&](const FVector& A,const FVector& B)
    {
        return TraceWorld(A,B,Wall,nullptr,E.Heavy?72.f:49.f);
    };
    if(!Quay::Inside(Target.X,Target.Y,Target.Z) || Quay::Pit(Target.X,Target.Y) ||
       Blocked(E.Pos,Target) || Blocked(E.Home,Target) || (!Clear(Target,View()) && Clear(E.Home,View())))
    {
        Target=E.Home;
        E.MoveIn=.38f;
    }
    E.NextPoint=Target;
}

void ADockRunner::StepDrones(float dt)
{
    bContact|=GetVelocity().Size2D()>50||Age>9;
    EntryGap=FMath::Max(0.f,EntryGap-dt);
    WarnGap=FMath::Max(0.f,WarnGap-dt);
    int Left[6]={}, Live=0;
    for(int n=0;n<DockPatrolCount;++n)
    {
        if(Drones[n].Armor.HP<=0) continue;
        ++Left[DockSector(n)];
        if(Drones[n].Inbound>=0) ++Live;
    }
    for(int j=1;j<6;++j) Left[j]+=Left[j-1];
    for(int i=0;i<Drones.Num();++i)
    {
        auto& E=Drones[i];
        const auto& Shape=DockShape(E.Model);
        const bool Front=!E.Anchored && DockFront(i);
        const bool Escort=!E.Anchored && i>=DockLeadCount;
        const bool Mill=E.Model==EBot::Mill, Ray=E.Model==EBot::Ray, Spire=E.Model==EBot::Spire;
        if(E.Armor.HP<=0)
        {
            if(E.DeadTime<1.2f)
            {
                E.DeadTime+=dt;
                const float T=E.DeadTime;
                if(Fly(E.Hit,E.Pos,E.Model==EBot::Spider,dt,true))
                {
                    E.Hull->SetWorldLocationAndRotation(E.Pos,E.Facing+FRotator(-338*T,140*T,289*T*E.Tilt));
                    if(!E.Hit.Flight.Active())
                    {
                        if(E.Model==EBot::Spider)
                        {
                            E.Hull->SetVisibility(false,true);
                            E.DeadTime=1.2f;
                        }
                        else
                        {
                            E.Facing=E.Hull->GetComponentRotation();
                            E.DeadTime=.001f;
                        }
                    }
                    continue;
                }
                if(E.Anchored)
                {
                    const FVector P=E.Assembly.GetLocation()+FVector(-175*T,(i-DockPatrolCount-1)*69*T,245*T-502*T*T);
                    E.Mount->SetRelativeLocationAndRotation(P,E.Assembly.Rotator()+FRotator(-42*T,74*T,26*T));
                    if(T>=1.04f) E.Mount->SetVisibility(false,true);
                }
                else
                {
                    const float Fall=FMath::Min(T,.73f);
                    const float Z=FMath::Max(18.f,E.Pos.Z+137*Fall-774*Fall*Fall);
                    if(Mill)
                        E.Hull->SetWorldLocationAndRotation(E.Pos-FVector(0,0,54*Fall),E.Facing+FRotator(12*Fall,1,-16*Fall));
                    else E.Hull->SetWorldLocationAndRotation(FVector(E.Pos.X+39*Fall,E.Pos.Y,Z),E.Facing+FRotator(235*Fall,144*Fall,99*Fall));
                    if(T>=.76f) E.Hull->SetVisibility(false,true);
                }
            }
            continue;
        }
        if(E.Inbound<0)
        {
            const int Lead=DockPredecessor(i);
            const int Sector=DockSector(i);
            const int Previous=Sector?Left[Sector-1]:0;
            const bool Fallen=Lead>=0 && Drones[Lead].Armor.HP<=0;
            if(Escort)
            {
                const bool Ready=Drones[Lead].Inbound>=0;
                if(!bContact || (!Ready && !Fallen)) continue;
                E.Rally+=dt;
                if(!DockSquad::Join(i,Live,Previous,Ready,Fallen,E.Rally,EntryGap)) continue;
                EntryGap=.38f;
                const bool Ground=E.Model==EBot::Spider;
                if(Ground) E.Recovery=.44f;
                else E.Takeoff=DockSquad::Entry(i,E.Home,[this,&E](const FVector& A,const FVector& B)
                {
                    FHitResult Wall;
                    return !TraceWorld(A,B,Wall,nullptr,E.Heavy?72.f:49.f);
                });
                const FVector From=Ground?E.Home:E.Takeoff;
                Cue(Ground?DockSFX::Skitter:Ray?DockSFX::Flaps:DockSFX::Bolt,.57f,From);
                Event(EFireFX::Smoke,From,FVector(0,0,69),FLinearColor(.32f,.21f,.14f),.46f,126);
            }
            else if(Live>=DockSquad::ActiveLimit(Sector) || !DockArrives(i,View().X,Previous,Fallen)) continue;
            ++Live;
            if(i==16) Alert(TEXT("绕到过滤钟一侧   /   从侧面打狙击手"),3.2f);
            if(i==19) Alert(TEXT("左侧控制台   /   E 放下抓斗"),3.1f);
            if(i==3) Announce(EPortCall::Squad);
            if(i==3) Alert(TEXT("绿色维修线   /   射击治疗机可打断"),3.3f);
            if(i==DockTeams[1].Guard) Alert(TEXT("后排狙击   /   Q 切换脉冲雷"),2.6f);
            E.Inbound=(i==0 || Mill || E.Model==EBot::Spider)?0.f:1.f;
            if(Mill)
            {
                E.Pos=E.Home+FVector(82,0,0);
                Event(EFireFX::Smoke,E.Pos,FVector(0,0,72),FLinearColor(.25f,.16f,.102f),.65f,204);
            }
            E.Hull->SetVisibility(true,true);
            for(auto* Rotor:E.Rotors) if(Rotor) Rotor->SetVisibility(true);
            for(auto* Leg:E.Legs) Leg->SetVisibility(true);
            if(E.Mask)
            {
                E.Mask->SetVisibility(true);
                for(auto* Jaw:E.Jaws) Jaw->SetVisibility(true);
            }
        }
        E.Hit.Motion.Step(dt);
        E.Flinch=FMath::Max(0.f,E.Flinch-dt*5);
        E.Stagger=FMath::Max(0.f,E.Stagger-dt);
        const auto Was=E.Armor.Layer();
        const bool Fire=E.Residue.Heat>0;
        const float Dot=E.Residue.Tick(E.Armor,dt);
        if(Dot>0)
        {
            const auto Elem=Fire?EElement::Heat:EElement::Acid;
            const auto Mode=Fire?EContact::Burn:EContact::Acid;
            FloatHit(i,Dot,Elem,false,Mode,WeakSpot(E));
            if(Was!=EDefense::Core && E.Armor.Guard<=0) HitGuard(E,Was);
            if(E.Armor.HP<=0){ DestroyDrone(i); continue; }
        }
        const bool Spider=E.Model==EBot::Spider;
        const bool Airborne=Fly(E.Hit,E.Pos,Spider,dt);
        if(Spider)
        {
            Crawl(i,dt);
            if(Offline>0) return;
            if(E.Armor.HP>0) StepBurn(E.Hit,E.Residue,E.Pos,E.Facing,Fire && Dot>0,.79f,dt);
            continue;
        }
        const float Distance=FVector::Distance(View(),E.Pos);
        const bool Guard=E.Model==EBot::Guard;
        if(E.Anchored)
        {
            E.Mount->SetRelativeRotation(E.Assembly.Rotator()+E.Hit.Offset(.13f));
            E.Pos=E.Lock->GetComponentLocation();
            E.Facing=(E.Mount->GetComponentQuat()*FQuat(FVector::UpVector,-HALF_PI)).Rotator();
        }
        else
        {
            const float T=Age*(Ray?2.18f:Spire?.79f:E.Heavy?1.17f:1.62f)+E.Phase;
            const float Strafe=E.Model==EBot::Medic?61:E.Alert?(Ray?234:Spire?48:E.Heavy?97:168):(i==0?21:38);
            const float Slide=E.Stagger>0||E.Wind>0?.2f:1.f;
            FVector P=E.Home+FVector((E.Alert?86:12)*FMath::Sin(T*.71f),Strafe*FMath::Sin(.81f*T),18*FMath::Sin(T));
            if(Guard && E.Armor.Guard>0 && E.Partner>=0)
            {
                const auto& Rear=Drones[E.Partner];
                if(Rear.Armor.HP>0 && Rear.Inbound>=0)
                {
                    // Stay between the firing lane and the rear gun, never chase the camera through cover.
                    const FVector Sniper=Rear.Inbound>.1f?Rear.Home:Rear.Pos;
                    const FVector Line=Sniper-View();
                    if(Line.X>310)
                    {
                        const FVector ScreenAt=View()+Line*FMath::Clamp((E.Home.X-View().X)/Line.X,.31,.84);
                        P.X=FMath::Clamp(ScreenAt.X,E.Home.X-167.,E.Home.X+184.);
                        P.Y=Front?FMath::Clamp(ScreenAt.Y,131.,854.):FMath::Clamp(ScreenAt.Y,E.Lane==1?-80.:-254.,254.);
                        P.Z=FMath::Clamp(ScreenAt.Z,192.,361.);
                    }
                }
            }
            if(!Front) P.Y=FMath::Clamp(P.Y,-415.,416.);
            if(Ray) P.Z+=55*FMath::Cos(T);
            if(Spire) P.Z+=51+41*FMath::Sin(T*1.4f);
            if(E.Stagger>0) P.Z-=48;
            if(FVector::Dist2D(P,View())<157) P.Z=FMath::Max(P.Z,View().Z+131.);
            P.Z+=E.Flinch*10;
            if(Mill)
            {
                P=E.Home+FVector(73*FMath::Sin(T),35*FMath::Sin(.71f*T),0);
                if(E.Wind>0 || E.Stagger>0 || FVector::Dist2D(P,View())<157) P=E.Pos;
                if(E.Alert && E.Stagger<=0 && (E.TrailTime-=dt)<=0)
                {
                    E.TrailTime=.23f;
                    Event(EFireFX::Smoke,E.Pos+E.Facing.Vector()*71-FVector(0,0,62),FVector(12,3,49),FLinearColor(.21f,.15f,.105f),.49f,64);
                }
            }
            FHitResult Wall;
            const FVector BeforeMove=E.Pos;
            const bool Mobile=!Guard && !Mill && E.Inbound==0 && bContact && (E.Alert || Distance<3270);
            if(E.Inbound>0)
            {
                E.Inbound=FMath::Max(0.f,E.Inbound-dt/(Escort?.87f:E.Heavy?2.56f:1.92f));
                const float TIn=E.Inbound;
                const FVector Entry=Escort?E.Takeoff:Front?E.Home+FVector(35,0,423):FVector(E.Home.X,1630.,-118.);
                E.Pos=FMath::Lerp(Escort?E.Home:P,Entry,TIn*TIn*(3-2*TIn));
                if(!Escort && !Front) E.Pos.Z+=367*FMath::Sin(PI*TIn);
            }
            else if(Mobile)
            {
                // Keep the muzzle and the locked warning still. A hit reaction can displace the body.
                if(!Airborne && E.Stagger<=0 && E.Wind<=0)
                {
                    if((E.MoveIn-=dt)<=0 || (E.Model==EBot::Scout && E.Pressing!=(Loading>0))) PlanFlight(i,E);
                    P=FMath::VInterpConstantTo(E.Pos,E.NextPoint,dt,E.Cruise);
                    if(!TraceWorld(E.Pos,P,Wall,nullptr,E.Heavy?65.f:42.f)) E.Pos=P;
                    else E.MoveIn=0;
                }
            }
            else if(!Airborne && !TraceWorld(E.Pos,P,Wall,nullptr,E.Heavy?65.f:42.f))
                E.Pos=FMath::VInterpTo(E.Pos,P,dt,(Mill?2.2f:4.8f)*Slide);
            FRotator R=(E.Pos-View()).Rotation();
            R.Pitch=Mill?0.:FMath::Clamp(R.Pitch,-31.,31.);
            R.Roll=Mill?0.:FMath::Sin(T)*(Ray?13:3)+E.Stagger*2+(i==0 && !E.Alert?7:0)+E.Inbound*11;
            if(Mobile && dt>0 && !Airborne)
            {
                const double Lateral=FVector::DotProduct(E.Pos-BeforeMove,FRotationMatrix(R).GetUnitAxis(EAxis::Y))/dt;
                R.Roll+=FMath::Clamp(Lateral*.042,-18.,18.);
            }
            E.Hit.Aim=E.Inbound>.95f || Age<.06f?R:FMath::RInterpTo(E.Hit.Aim,R,dt,6.f);
            E.Facing=E.Hit.Aim+E.Hit.Offset(Mill?.23f:E.Heavy?.45f:1.f);
            E.Hull->SetWorldLocationAndRotation(E.Pos,E.Facing);
            E.Roll+=dt*(Mill?9.3f:Spire?4.2f:E.Heavy?13:22)*(E.Stagger>0?.08f:1.f);
            for(int k=0;k<2;++k)
            {
                const float Sputter=E.Hit.Motion.Shock>0?.46f*FMath::Sin(Age*69+k*PI):0.f;
                const float Phase=E.Roll*(k==0?-1.f:1.f)+Sputter;
                const FQuat Turn=E.Facing.Quaternion()*FQuat(Shape.Axis,Phase);
                E.Rotors[k]->SetWorldLocationAndRotation(E.Pos+E.Facing.RotateVector(k==0?Shape.RotorL:Shape.RotorR),Turn);
            }
            if(Mill)
            {
                // Match the existing weak-point window. The brake stays put as the drum reverses.
                const FVector Socket=WeakSpot(E);
                const FQuat Face=E.Facing.Quaternion();
                const float RollRate=E.AttackTime>0?-14.f:E.Wind>0?(E.Wind>DockFreeze(E.Model)?-2.4f:17.f):0.f;
                E.Line.DrumAngle=FMath::Fmod(E.Line.DrumAngle+RollRate*dt,2.f*PI);
                const FQuat Exit=Face*FQuat(FVector::RightVector,-.5*PI);
                Fit(E.Line.Outlet,TEXT("H_Fairlead"),Emitter(E)-FVector(0,0,23),Exit,.83);
                Fit(E.Trim[0],TEXT("H_Brake"),Socket,Face);
                Fit(E.Trim[1],TEXT("H_Spool"),Socket,Face*FQuat(FVector::RightVector,E.Line.DrumAngle));
            }
            E.Hull->SetScalarParameterValueOnMaterials(TEXT("Hit"),E.Flinch*.82f);
        }
        StepBurn(E.Hit,E.Residue,E.Pos,E.Facing,Fire && Dot>0,E.Anchored?1.64f:E.Heavy?1.17f:1.f,dt);
        if(Guard)
        {
            RaiseShield(E,dt);
            E.Alert|=bContact;
            continue;
        }
        if(E.Model==EBot::Medic)
        {
            StepRepair(E,dt);
            continue;
        }
        // Reload through the last deck mark, but only telegraph a shot when its warning is free.
        const bool Waiting=E.Anchored && FTide::Marked(Zones);
        if(Waiting) E.FireIn=FMath::Max(0.f,E.FireIn-dt);
        const bool Within=(Escort?E.Inbound==0:E.Inbound<.29f) && (!E.Anchored || (Boss.Exposed(i) && Boss.Handoff<=0 && !Tide.Busy() && !Waiting)) &&
            (E.Anchored || Distance<(Spire?E.Alert?4420.f:3380.f:E.Alert?3520.f:2250.f));
        const bool Visible=Within && Clear(WeakSpot(E),View());
        if(bContact && Visible)
        {
            E.Alert=true;
            if(E.Partner>=0) Drones[E.Partner].Alert=true;
        }
        if(!E.Alert || E.Stagger>0 || !Within)
        {
            E.Charge->SetVisibility(false);
            EndAttack(E); E.Wind=0;
            continue;
        }
        if(Mill)
        {
            E.ContactIn-=dt;
            if(Protection<=0 && E.ContactIn<=0 && FVector::Dist2D(E.Pos,GetActorLocation())<154 && FMath::Abs(E.Pos.Z-GetActorLocation().Z)<113 && Visible)
            {
                E.ContactIn=1.09f;
                const FVector Back=(GetActorLocation()-E.Pos).GetSafeNormal2D();
                DamagePlayer(28,E.Pos);
                if(Offline>0) return;
                LaunchCharacter(Back*447+FVector(0,0,109),true,false);
                Cue(31,.73f,E.Pos);
            }
        }
        if(E.AttackTime>0) StepAttack(E,dt);
        else AimAttack(E,dt,Visible);
        if(Offline>0) return;
    }
}
