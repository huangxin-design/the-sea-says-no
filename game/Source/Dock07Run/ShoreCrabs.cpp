#include "FirstShift.h"
#include "Gear.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"

static const FVector CrabReturnPoint(6650,378,27);

void ADockRunner::ReleaseBrood()
{
    int Count=0;
    const FVector Self=GetActorLocation();
    const FVector Spawn=Carrier->GetActorTransform().TransformPosition(FVector(-269,0,301));
    for(int i=0;i<(Boss.Phase()>=2?FTide::MaxBrood:2);++i)
    {
        auto& C=Crabs[i];
        if(C.Clock.Live() || C.Hit.Flight.Active()) continue;
        const bool Carry=i==1;
        const float Reach=Carry?342.f:i==2?470.f:-309.f;
        const double X=FMath::Clamp(Self.X+Reach,5270.,7005.);
        const double Y=Carry?-322.:i==2?-115.:328.;
        bool Land=false;
        for(double Offset:{0.,-127.,148.,-242.,283.,6712.-X})
        {
            FHitResult Floor,Block;
            const FVector P(X+Offset,Y,112);
            if(!TraceWorld(P,P-FVector(0,0,181),Floor) || Floor.ImpactNormal.Z<.83 || FMath::Abs(Floor.ImpactPoint.Z)>18) continue;
            const FVector Site=Floor.ImpactPoint+FVector(0,0,27);
            if(TraceWorld(Site,Site+FVector(0,0,20),Block,nullptr,24)) continue;
            const FVector Foot=DockSpider::Floor(Site);
            if(!Carry && TraceWorld(Foot,Foot+FVector::UpVector,Block,nullptr,FSpiderRoute::Radius)) continue;
            // Reserve a clear lane to the relay before the repair crab leaves its carrier.
            if(Carry && TraceWorld(Site,CrabReturnPoint,Block,nullptr,19)) continue;
            C.Beach=Site; Land=true; break;
        }
        if(!Land) continue;
        C.Start=C.Pos=Spawn+FVector(135*(i-1),0,35*i);
        C.Facing=FRotator(0,(C.Start-C.Beach).Rotation().Yaw,0);
        C.Clock.Start(i);
        C.Residue={};
        C.Hit.Motion={};
        C.Hit.ArcIn=C.Hit.SmokeIn=0;
        C.Hit.Ember=false;
        C.Route={};
        C.Flash=C.Run=C.ZapDelay=0;
        if(Carry) ReleaseLine(C.Line,true,true);
        const FVector Tint=Carry?FVector(.04,1,.47):C.Clock.Frost?FVector(.03,.68,1.6):FVector(1,.07,.016);
        if(!C.Body)
        {
            C.Body=Part(TEXT("T_Brood"));
            C.Body->SetCastShadow(true);
            C.Body->CreateDynamicMaterialInstance(0);
            C.Pack=Part(TEXT("Mine"));
            C.Pack->CreateDynamicMaterialInstance(0);
            C.Pack->SetVectorParameterValueOnMaterials(TEXT("Accent"),Tint);
            C.Pack->SetWorldScale3D(FVector(Carry?.61:C.Clock.Frost?.51:.456));
            C.Area=Part(C.Clock.Frost?TEXT("X_Chill"):Carry?TEXT("X_Caustic"):TEXT("X_Teeth"));
            C.Area->SetWorldScale3D(FVector(C.Clock.Radius()*.02f));
            C.Area->SetVisibility(false);
            for(int j=0;j<12;++j) C.Legs[j]=Part(j%2?TEXT("Tibia"):TEXT("Femur"));
        }
        C.Body->SetVisibility(true);
        C.Pack->SetVisibility(true);
        for(auto* Leg:C.Legs) Leg->SetVisibility(true);
        Stroke(C.Clock.Frost?TEXT("X_Chill"):Carry?TEXT("X_Caustic"):TEXT("X_Teeth"),
            C.Beach-FVector(0,0,23),FVector::UpVector,FVector(1.8),FCrabClock::Landing);
        ++Count;
    }
    if(Count)
    {
        Cue(DockSFX::Scuttle,.84f,Carrier->GetActorLocation());
        Announce(EPortCall::Brood);
        Alert(Boss.Phase()==1?TEXT("红蟹自爆   /   绿蟹牵引抢修"):TEXT("红蟹自爆   /   蓝蟹冰冻   /   绿蟹牵引"),2.8f);
    }
}

static void StopFuseSound(FShoreCrab& C)
{
    if(auto* Alarm=C.FuseSound.Get()) Alarm->FadeOut(.034f,0);
    C.FuseSound.Reset();
}

void ADockRunner::HideCrab(FShoreCrab& C)
{
    StopFuseSound(C);
    if(C.Jacket) C.Jacket->SetVisibility(false);
    if(C.Clock.Repair) ReleaseLine(C.Line,true,Offline>0);
    C.Clock.Health=C.Clock.Wire=C.Clock.Fuse=0;
    C.Hit.Flight={};
    if(C.Hit.Fire) C.Hit.Fire->SetVisibility(false);
    if(!C.Body) return;
    C.Body->SetVisibility(false);
    C.Pack->SetVisibility(false);
    C.Area->SetVisibility(false);
    for(auto* Leg:C.Legs) Leg->SetVisibility(false);
}

void ADockRunner::PoseCrab(FShoreCrab& C)
{
    const bool Air=C.Clock.Age<FCrabClock::Landing || C.Hit.Flight.Active();
    const double Beat=C.Clock.Fuse/C.Clock.Duration();
    const FVector Body=C.Pos+FVector(0,0,1.2*FMath::Sin(C.Run*2)+3*Beat);
    const FRotator Rot=C.Facing+FRotator(0,0,6*FMath::Sin(C.Run))+C.Hit.Offset(.83f);
    C.Body->SetWorldLocationAndRotation(Body,Rot);
    C.Body->SetScalarParameterValueOnMaterials(TEXT("Hit"),C.Flash);
    C.Pack->SetWorldLocationAndRotation(C.Battery(),Rot+FRotator(0,0,C.Clock.Frost?0:90));
    C.Pack->SetScalarParameterValueOnMaterials(TEXT("Pulse"),.75f+FMath::Sin(C.Clock.Age*(Beat>0?42:10))*.69f);
    if(!C.Clock.Repair)
    {
        const FVector Collar=C.Battery()+FVector(0,0,7*Beat);
        Fit(C.Jacket,C.Clock.Frost?TEXT("H_Cryo"):TEXT("H_Primer"),Collar,Rot.Quaternion());
    }
    C.Area->SetVisibility(Beat>0);
    if(Beat>0) C.Area->SetWorldLocationAndRotation(C.Pos-FVector(0,0,23),FRotator(0,-15*Beat,0));
    for(int l=0;l<6;++l)
    {
        const int Row=l%3;
        const float Side=l>=3?1.f:-1.f;
        const float Gait=C.Run+(l%2)*PI;
        const FVector Hip=Body+Rot.RotateVector(FVector(-8+14*Row,Side*18,0));
        const FVector Knee=Body+Rot.RotateVector(FVector(-15+25*Row,Side*35,13+4*FMath::Sin(Gait)));
        const FVector Foot=C.Pos+C.Facing.RotateVector(FVector(-20+31*Row+10*FMath::Cos(Gait),
            (Air?36:51)*Side,Air?-13:-26+10*FMath::Max(0.f,FMath::Sin(Gait))));
        for(int j=0;j<2;++j)
        {
            const FVector A=j?Knee:Hip, B=j?Foot:Knee;
            auto* Leg=C.Legs[l*2+j];
            Leg->SetWorldLocationAndRotation(A,FRotationMatrix::MakeFromZ(B-A).Rotator());
            Leg->SetWorldScale3D(FVector(.56,.56,(B-A).Size()/(j?59:47)));
        }
    }
}

void ADockRunner::StepBrood(float dt,bool Hold)
{
    // Resolve ice first so simultaneous fuses give the player the same escape window.
    for(int Index:{2,0,1})
    {
        auto& C=Crabs[Index];
        auto& Fuse=C.Clock;
        if(!Fuse.Live())
        {
            if(Fly(C.Hit,C.Pos,true,dt))
            {
                if(C.Hit.Flight.Active()) PoseCrab(C);
                else HideCrab(C);
            }
            continue;
        }
        C.Hit.Motion.Step(dt);
        C.ZapDelay=FMath::Max(0.f,C.ZapDelay-dt);
        const bool Burning=C.Residue.Heat>0;
        FDockDefense Shell;
        Shell.Set(EDefense::Core,Fuse.Health,0);
        const float Dot=C.Residue.Tick(Shell,dt);
        if(Dot>0) HitCrab(Index,Dot,false,Burning?EElement::Heat:EElement::Acid,nullptr,false,true);
        if(!Fuse.Live()) continue;
        StepBurn(C.Hit,C.Residue,C.Pos,C.Facing,Burning && Dot>0,.56f,dt);
        C.Flash=FMath::Max(0.f,C.Flash-5*dt);
        const bool Air=Fuse.Age<FCrabClock::Landing;
        if(Air || !Hold) Fuse.Age+=dt;
        if(Air)
        {
            const float Fly=FMath::Min(1.f,Fuse.Age/FCrabClock::Landing);
            C.Pos=FMath::Lerp(C.Start,C.Beach,Fly)+FVector(0,0,249*FMath::Sin(PI*Fly));
            if(Fly>=1)
            {
                Cue(DockSFX::PodDrop,.68f,C.Pos);
                Event(EFireFX::Billow,C.Pos,FVector(0,0,41),FLinearColor(.53f,.34f,.22f),.37f,99);
            }
            PoseCrab(C);
            continue;
        }
        if(Fly(C.Hit,C.Pos,true,dt) || (C.Hit.Motion.Length>.25f && C.Hit.Motion.Shock>0))
        {
            if(Fuse.Wire>0){ Fuse.Wire=0; ReleaseLine(C.Line,true); }
            PoseCrab(C);
            continue;
        }
        const FVector Self=GetActorLocation();
        const FVector Goal=Fuse.Repair?CrabReturnPoint:Self;
        const float Range=FVector::Dist2D(C.Pos,Goal);
        if(Fuse.Repair)
        {
            const float Length=FVector::Distance(C.Battery(),Self);
            const bool Attach=Fuse.Wire<=0;
            Fuse.Reel(!Hold && Protection<=0 && Clear(C.Battery(),Self),Length,dt);
            auto& R=C.Line;
            if(Fuse.Wire>0)
            {
                if(Attach)
                {
                    if(R.Rewind>0) ReleaseLine(R,true,true);
                    R.Out=true;
                    Cue(DockSFX::ClipOut,.68f,C.Pos);
                }
                const FVector A=C.Battery()+FVector(0,0,7);
                const double U=DockLine::PayOut(Fuse.Wire/FCrabClock::Grab);
                const FVector B=FMath::Lerp(A,CatchPoint(A,Self,true),U);
                if(Fuse.Linked() && !R.Captured)
                {
                    R.Captured=true;
                    Cue(DockSFX::LeadOn,.78f,B);
                }
                if((B-A).Size()>7.) DrawLine(R,true,A,B,Fuse.Linked()?0.:1.,.19+.81*(1.-U));
            }
            else if(R.Out) ReleaseLine(R,true);
        }
        const bool Prime=Range<(Fuse.Repair?77:Fuse.Frost?148:124) && (Fuse.Repair || Clear(C.Pos,Self));
        if(Prime && !Hold && Fuse.Fuse<=0)
        {
            const int Tell=Fuse.Repair?DockSFX::Medic:Fuse.Frost?DockSFX::CryoVent:DockSFX::PrimerTick;
            C.FuseSound=Cue(Tell,.83f,C.Pos);
        }
        if(Hold && Fuse.Fuse>0) StopFuseSound(C);
        if(Fuse.Frost && !Hold && Fuse.Fuse>0 && int(Fuse.Fuse/.18f)!=int((Fuse.Fuse+dt)/.18f))
        {
            for(int Side:{-1,1})
            {
                const FVector Across=C.Facing.RotateVector(FVector(0,Side,0));
                const FVector Valve=C.Battery()+Across*23.82+FVector(0,0,23.4);
                const FVector Jet=Across*.91+FVector(0,0,.67);
                Stroke(TEXT("X_Rime"),Valve,Jet,FVector(.18,.18,Side>0?.88:.64),.216f,0,Jet*82,3.18f);
                Event(EFireFX::Billow,Valve+Jet*18,Jet*111,FLinearColor(.43f,.79f,.97f),.219f,27);
            }
        }
        const bool WasEarly=Fuse.Fuse<FCrabClock::Prime;
        const bool FireNow=Fuse.Charge(Prime,Hold,dt,Chill>0);
        // A frozen player's red crab fuse gains another .32 s. Keep the countdown audible until it ends.
        if(!FireNow && WasEarly && Fuse.Delayed && Fuse.Fuse>=FCrabClock::Prime)
            C.FuseSound=Cue(DockSFX::PrimerTick,.83f,C.Pos);
        if(FireNow)
        {
            const FVector P=C.Battery();
            HideCrab(C);
            if(Fuse.Repair)
            {
                auto& Tower=Drones[Boss.Target()];
                Arc(P,WeakSpot(Tower),2.4f);
                const float Last=Tower.Armor.Guard;
                Tower.Armor.Guard=Fuse.Mend(Last,Tower.Armor.MaxGuard);
                const int Gain=FMath::RoundToInt(Tower.Armor.Guard-Last);
                if(Gain>0) Alert(FString::Printf(TEXT("抢修完成   /   中继防护 +%d"),Gain),1.61f);
                Cue(19,.89f);
            }
            else
            {
                const FLinearColor Tone=Fuse.Frost?FLinearColor(.07f,.71f,1.65f):FLinearColor(1,.07f,.025f);
                const FVector Floor=C.Pos-FVector(0,0,22);
                DropScrap(TEXT("X_WasteBrood"),C.Pos,C.Pos,true);
                BurstArt(Fuse.Frost?EDockBlast::Ice:EDockBlast::Fire,Floor,Fuse.Frost?1.36f:1.26f);
                if(Fuse.Frost)
                {
                    Event(EFireFX::Billow,Floor,FVector(0,0,86),FLinearColor(.4f,.84f,1.f),.5f,194);
                    Event(EFireFX::Fracture,P,FVector(0,0,27),Tone,.28f,172);
                    for(int j=0;j<8;++j)
                        Event(EFireFX::Chip,P,Noise.VRand()*334+FVector(0,0,167),Tone,.36f,2.2f);
                }
                Cue(Fuse.Frost?DockSFX::Freeze:DockSFX::FireHit,.83f,P);
                const float Hit=Fuse.Harm(Range,Boss.Rage());
                if(Hit>0 && Protection<=0 && FMath::Abs(Self.Z-C.Pos.Z)<146 && Clear(P,Self))
                {
                    if(Fuse.Frost) Chill=FCrabClock::FrostTime;
                    DamagePlayer(Hit,P);
                }
                if(Offline>0) return;
            }
            continue;
        }
        if(Fuse.Age>=FCrabClock::Endurance && Fuse.Fuse<=0){ HideCrab(C); continue; }
        if(!Hold && Fuse.Fuse<=0)
        {
            FVector P;
            if(Fuse.Repair) P=C.Pos+(Goal-C.Pos).GetSafeNormal2D()*(152.f*dt);
            else
            {
                // A clear landing need not have a clear route around the first sea-wall crate.
                const FVector Target(FMath::Clamp(Goal.X,4840.,7380.),FMath::Clamp(Goal.Y,-429.,429.),27);
                P=RouteStep(C.Route,DockSpider::Floor(C.Pos),Target,Boss.Rage()?326.f:262.f,dt);
                P.Z=C.Pos.Z;
            }
            FHitResult Floor,Block;
            if(TraceWorld(P+FVector(0,0,19),P-FVector(0,0,53),Floor) && Floor.ImpactNormal.Z>=.78)
            {
                P.Z=Floor.ImpactPoint.Z+27;
                const FVector Delta=P-C.Pos;
                if(!Delta.IsNearlyZero() && FMath::Abs(Delta.Z)<=14 && !TraceWorld(C.Pos,P,Block,nullptr,19))
                {
                    C.Pos=P; C.Run+=Delta.Size()*.09;
                    C.Facing=FMath::RInterpTo(C.Facing,FRotator(0,(-Delta).Rotation().Yaw,0),dt,12.f);
                }
            }
        }
        PoseCrab(C);
    }
}

void ADockRunner::TossCrab(FShoreCrab& C,const FVector& Away,float Force)
{
    if(!C.Clock.Live() || C.Clock.Age<FCrabClock::Landing) return;
    if(!TossRig(C.Hit,C.Pos,Away,Force,false,true,C.Clock.Repair?&CrabReturnPoint:nullptr)) return;
    StopFuseSound(C);
    C.Clock.Charge(false,true,0);
    if(C.Clock.Repair)
    {
        C.Clock.Wire=0;
        if(C.Line.Out) ReleaseLine(C.Line,true);
    }
    C.Route={};
    C.Area->SetVisibility(false);
}

void ADockRunner::HitCrab(int Id,float Damage,bool Battery,EElement Element,const FGunRoll* Source,bool Fresh,bool Timed)
{
    auto& C=Crabs[Id];
    if(!C.Clock.Live()) return;
    const float Taken=C.Clock.Strike(Damage,Battery);
    if(Taken<=0) return;
    const FVector P=Battery?C.Battery():C.Pos;
    if(Fresh && !Timed)
    {
        C.Flash=.82f;
        if(Element==EElement::Acid && C.Residue.Acid<=0) Cue(DockSFX::Etch,.63f,P);
        const bool Short=C.Residue.Apply(Element,Source);
        StrikeRig(C.Hit,C.Facing.UnrotateVector(P-C.Pos),P,Source,Element,C.Hit.Motion.Alternate?-1.f:1.f,
                  Battery?1.2f:1.f,false,false,Short);
        if(Short) C.Residue.SurgeDelay=2.6f;
        if(Element==EElement::Arc && C.ZapDelay<=0)
        {
            C.Hit.Motion.Zap(.32f);
            C.ZapDelay=1.25f;
        }
        ElementHit(P,(View()-P).GetSafeNormal(),Element,Battery?.81f:.61f);
        Cue(Battery?11:10,Source?(Battery?.51f:.28f):.68f,P);
    }
    const auto Mode=Timed?(Element==EElement::Heat?EContact::Burn:EContact::Acid):Battery?EContact::Weak:EContact::Shell;
    FloatHit(Drones.Num()+Id,Taken,Element,Battery,Mode,P);
    if(!Timed || !C.Clock.Live())
    {
        bCritical=Battery; bKillMark=!C.Clock.Live(); Confirm=.18f;
        LastContact=Mode;
    }
    if(C.Clock.Live()) return;
    if(C.Hit.Fire) C.Hit.Fire->SetVisibility(false);
    if(!C.Hit.Flight.Active()) HideCrab(C);
    if(Battery && Boss.Fighting()) RecoverRounds(1);
    const bool Backfeed=C.Clock.Repair && Battery && Boss.Fighting();
    const FVector Site=C.Hit.Flight.Active()?C.Hit.Flight.To:C.Clock.Age<FCrabClock::Landing?C.Beach:C.Pos;
    DropScrap(TEXT("X_WasteBrood"),C.Pos,Site,true);
    BurstArt(Backfeed?EDockBlast::Arc:EDockBlast::Steel,P,.63f);
    Cue(12,.74f,P);
    if(Backfeed)
    {
        const int Target=Boss.Target();
        const FVector Socket=WeakSpot(Drones[Target]);
        Arc(P,Socket,2.74f);
        Alert(TEXT("抢修截断   /   电池反噬中继"),1.53f);
        Impact(Target,190,190,EElement::Arc,false,Socket,EContact::Chain);
    }
}

void ADockRunner::QueryBrood(const FVector& A,const FVector& Direction,FShotQuery& Out,float Radius) const
{
    auto Look=[&](FVector P,FVector Extent,int Id,bool Cell)
    {
        if(!Cell || Id<0) Extent+=FVector(Radius);
        FVector Contact,Normal;
        float F=0;
        if(!FMath::LineExtentBoxIntersection(FBox(P-Extent,P+Extent),A,A+Direction*13500,
                                              FVector::ZeroVector,Contact,Normal,F) || F*13500>=Out.Distance) return;
        Out=FShotQuery{};
        Out.Crab=Id; Out.Crit=Cell; Out.Mine=Id<0;
        Out.Distance=F*13500; Out.Pos=Contact; Out.Normal=Normal; Out.Blocking=true;
    };
    if(Tide.Move==ESeaMove::Condenser) Look(MineAt,FVector(34,34,45),-1,true);
    for(int i=0;i<FTide::MaxBrood;++i)
    {
        const auto& C=Crabs[i];
        if(!C.Clock.Live()) continue;
        Look(C.Pos,FVector(33,39,25),i,false);
        for(auto* Leg:C.Legs)
        {
            const double D=PartHit(Leg,A,Direction,Radius);
            if(D>=Out.Distance) continue;
            Out=FShotQuery{};
            Out.Crab=i; Out.Blocking=true;
            Out.Distance=D; Out.Pos=A+Direction*D; Out.Normal=-Direction;
        }
        Look(C.Battery(),C.Clock.Repair?FVector(25,28,22):C.Clock.Frost?FVector(21,23,19):FVector(19,21,17),i,true);
        // The cylinders are armor, not extensions of the battery. Keep the central ray clear.
        if(C.Jacket && Out.Crab!=i)
        {
            for(int Side:{-1,1})
            {
                const FVector Can=C.Jacket->GetComponentTransform().TransformPosition(FVector(0,Side*24.,2.));
                const float W=C.Clock.Frost?6.4f:7.1f;
                Look(Can,FVector(W,W,17.),i,false);
            }
        }
    }
}
