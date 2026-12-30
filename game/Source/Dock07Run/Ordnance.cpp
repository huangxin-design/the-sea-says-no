#include "FirstShift.h"
#include "Gear.h"
#include "Hardpoints.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"

void ADockRunner::Stun(FDroneState& E,float Length)
{
    Hush(E);
    DisarmSpider(E);
    E.Stagger=FMath::Max(E.Stagger,Length);
    if(E.Model==EBot::Medic) E.Repair.Cancel(2.6f);
    EndAttack(E);
    E.Wind=0;
    if(E.Frame){ E.Deploy=0; E.Screen->SetVisibility(false); E.Frame->SetVisibility(false); }
    E.Charge->SetVisibility(false);
}

void ADockRunner::HitGuard(FDroneState& E,EDefense Layer)
{
    const bool Shield=Layer==EDefense::Shield;
    Stun(E,Shield?1.03f:.67f);
    if(E.Anchored) ResetDeck();
    Cue(Shield?18:30,.87f,E.Pos);
    const FLinearColor Tone=Shield?FLinearColor(.071f,.57f,1):FLinearColor(1,.49f,.088f);
    const FVector P=WeakSpot(E)-E.Facing.Vector()*16;
    Event(Shield?EFireFX::Hex:EFireFX::Fracture,P,FVector(0,0,5),Tone,.26f,E.Anchored?269:162);
    if(Shield)
        Stroke(TEXT("X_Fault"),P,-E.Facing.Vector(),FVector(2.03,2.03,1.41),.196f,0,-E.Facing.Vector()*142,2.6f);
    else for(int i=0;i<6;++i)
        Event(EFireFX::Fracture,P,RNG.VRand()*378+FVector(0,0,94),i%2?Tone:FLinearColor(.16f,.13f,.11f),.39f,38+i*6);
}

void ADockRunner::FloatHit(int Index,float Damage,EElement Element,bool Crit,EContact Contact,const FVector& P)
{
    const bool Timed=Contact==EContact::Burn || Contact==EContact::Acid;
    FHitNumber* Previous=Numbers.FindByPredicate([&](const FHitNumber& N)
    {
        return N.Left>.6f && N.Target==Index && N.Element==int(Element) && N.Crit==Crit &&
            Timed==(N.Contact==EContact::Burn || N.Contact==EContact::Acid);
    });
    if(Previous)
    {
        Previous->Value+=Damage;
        if(Contact==EContact::Break || Contact==EContact::Overload || (Crit && Previous->Contact!=EContact::Break))
            Previous->Contact=Contact;
    }
    else Numbers.Add(FHitNumber{P,Damage,.68f,int(Element),Crit,Contact,Index});
}

bool ADockRunner::Impact(int Index,float Shell,float Core,EElement Element,bool Critical,const FVector& Point,
                         EContact Contact,const FGunRoll* Source,bool Fresh)
{
    auto& E=Drones[Index];
    if(E.Armor.HP<=0 || FinishTime>0) return false;
    if(E.Anchored && !Boss.Exposed(Index))
    {
        if(Deny<=0 && Source)
        {
            Deny=.62f;
            Cue(31,.64f,Point);
            Event(EFireFX::Hex,Point,FVector::ZeroVector,FLinearColor(.25f,.43f,.56f),.23f,123);
            Alert(Kills==DockPatrolCount?TEXT("前往海堤"):TEXT("先清除码头警戒机"),1.1f);
        }
        return false;
    }
    if(E.Detonator.Active() && Critical && Fresh)
    {
        Stun(E,1.42f);
        Alert(TEXT("电芯击破   /   自爆中止"),1.3f);
    }
    if(E.Model==EBot::Medic && Fresh)
    {
        if(E.Repair.Patient>=0)
        {
            Alert(TEXT("已打断治疗"),1.12f);
            Cue(DockSFX::Interrupt,.86f,Point);
        }
        E.Repair.Cancel(2.6f);
    }
    const EDefense Was=E.Armor.Layer();
    const bool Block=Contact==EContact::Block;
    const ECross Pair=!Block && Fresh && Source?E.Residue.Mix(Element):ECross::None;
    if(Pair!=ECross::None)
    {
        if(Pair==ECross::Steam)
        {
            Shell+=96; Core+=46;
            Event(EFireFX::Billow,Point,FVector(0,0,226),FLinearColor(.68f,.83f,.66f),.57f,173);
            Alert(TEXT("酸与火   /   蒸裂破甲"),1.03f);
            Cue(45,.66f,Point);
        }
        else if(Pair==ECross::Flash)
        {
            Shell+=43; Core+=85;
            BurstArt(EDockBlast::Fire,Point,.89f);
            Alert(TEXT("火与电   /   闪燃"),1.03f);
            Cue(14,.52f,Point);
        }
        else
        {
            Shell+=74; Core+=29;
            Stun(E,E.Anchored?.58f:1.22f);
            Event(EFireFX::Hex,Point,FVector(0,0,67),FLinearColor(.081f,.86f,.65f),.33f,216);
            Alert(TEXT("电与酸   /   短路瘫痪"),1.03f);
            Cue(27,.61f,Point);
        }
    }
    const float Damage=Block?FDockPlate::Block(E.Armor,Shell,Element):E.Armor.Impact(Shell*E.Residue.Etch(),Core);
    if(Damage<=0) return false;
    E.Alert=true;
    const bool Indirect=Contact==EContact::Chain;
    if(E.Anchored && Source && Fresh && !Indirect) Retort.Mark();
    const bool Rotor=Contact==EContact::Rotor;
    const bool Broken=Was!=EDefense::Core && E.Armor.Guard<=0;
    if(Contact==EContact::Shell && Was!=EDefense::Core) Contact=Was==EDefense::Shield?EContact::Shield:EContact::Armor;
    if(Broken){ HitGuard(E,Was); Contact=EContact::Break; }
    if(Fresh)
    {
        E.Flinch=Critical?1.f:Rotor?.31f:.56f;
        E.Tilt=FVector::DotProduct(Point-E.Pos,E.Facing.RotateVector(FVector::RightVector))>0?-1.f:1.f;
        if(E.Model==EBot::Mill && (E.AttackTime>0 || E.Wind>0) && (Rotor || Critical))
        {
            Stun(E,1.27f);
            if(E.Line.Rewind<=0) Cue(DockSFX::Snap,.79f,E.Pos);
            Alert(TEXT("磁索断开"),1.07f);
        }
        else if(Rotor && Element==EElement::Kinetic) Stun(E,.38f);
        if(!Block && Element==EElement::Heat && !E.Residue.Stacks) Cue(28,Source?.39f:.6f,Point);
        if(!Block && Element==EElement::Acid && !E.Residue.Acid) Cue(DockSFX::Etch,.78f,Point);
        const bool Overload=!Block && E.Residue.Apply(Element,Source);
        if(Overload)
        {
            // Arc still rewards precision. A stream into the hull cannot hold a charging cannon indefinitely.
            E.Residue.SurgeDelay=E.Anchored?4.4f:E.Heavy?3.3f:2.6f;
            if(!E.Anchored || Critical || E.Wind<=0) Stun(E,E.Anchored?.38f:.62f);
            Contact=EContact::Overload;
            Stroke(TEXT("X_Fault"),E.Pos,FVector::UpVector,FVector(2.98,2.98,2.33),.214f,0,FVector(0,0,157),-2.3f);
            Cue(27,.43f,Point);
        }
        StrikeRig(E.Hit,E.Facing.UnrotateVector(Point-E.Pos),Point,Source,Element,E.Tilt,
                  Critical?1.22f:Rotor?.68f:1.f,Block,Indirect,Overload || Pair==ECross::Short);
        React(E,Contact,Point,Element);
        if(Rotor) Cue(31,.69f,Point);
    }
    if(!Indirect)
    {
        if(Confirm<.13f) Cue(Critical?11:10,Source?(Critical?.54f:.33f):.75f);
        if(Fresh || Critical || Broken) LastContact=Contact;
        bCritical=Critical || (Confirm>.135f && bCritical);
        bKillMark=Confirm>.135f && bKillMark;
        Confirm=.17f;
    }
    FloatHit(Index,Damage,Element,Critical,Contact,Point);
    if(E.Armor.HP<=0) DestroyDrone(Index);
    return true;
}

void ADockRunner::SpreadElement(int Index,const FGunRoll& G)
{
    if(G.Kind==EGunKind::Kiln)
    {
        for(int i=0;i<Drones.Num();++i)
        {
            auto& E=Drones[i];
            if(i==Index || E.Inbound<0 || E.Armor.HP<=0 || (E.Anchored && !Boss.Exposed(i))) continue;
            const FVector P=WeakSpot(E), V=P-View();
            const float Meters=V.Size()*.01f;
            if(Meters>G.Range || FVector::DotProduct(V.GetSafeNormal(),Dir())<.981 || !Clear(View(),P)) continue;
            const FShotState Shot={Gun().Loaded+1,bIsCrouched!=0,Kit.HP<50,E.Wind>0};
            Impact(i,.52f*DockDamage(G,E.Armor.Layer(),false,Meters,Shot),
                .52f*DockDamage(G,EDefense::Core,false,Meters,Shot),G.Element,false,P,EContact::Chain,&G);
        }
        return;
    }
    if(G.Element!=EElement::Arc || Index<0) return;
    FDockTargets Visited;
    Visited[Index]=true;
    FVector A=WeakSpot(Drones[Index]);
    const int Hops=G.Kind==EGunKind::Tesla?2:1;
    for(int Hop=1;Hop<=Hops;++Hop)
    {
        int Best=-1;
        double Reach=Hops==2?1160.:910.;
        for(int i=0;i<Drones.Num();++i)
        {
            auto& E=Drones[i];
            if(Visited[i] || E.Armor.HP<=0 || E.Inbound!=0 || (E.Anchored && !Boss.Exposed(i))) continue;
            const FVector P=WeakSpot(E);
            const double L=FVector::Dist(A,P);
            if(L<Reach && Clear(A,P)) { Best=i; Reach=L; }
        }
        if(Best<0) break;
        Visited[Best]=true;
        const auto& E=Drones[Best];
        const FVector B=WeakSpot(E);
        Arc(A,B,1.25f);
        if(Hop==1) Cue(27,.38f,B);
        const float Power=DockArcJump(G,Hop);
        Impact(Best,Power*DockMultiplier(G.Element,E.Armor.Layer()),Power,G.Element,false,B,EContact::Chain);
        A=B;
    }
}

void ADockRunner::DestroyDrone(int Index,bool Detonated)
{
    auto& E=Drones[Index];
    E.Charge->SetVisibility(false);
    if(E.DeadTime>0) return;
    Hush(E);
    E.Detonator.Time=0;
    if(E.BlastRing) E.BlastRing->SetVisibility(false);
    EndAttack(E);
    if(E.Line.Outlet) E.Line.Outlet->SetVisibility(false);
    if(E.BackCell) E.BackCell->SetVisibility(false);
    E.DeadTime=.001f;
    if(E.Hit.Fire) E.Hit.Fire->SetVisibility(false);
    const bool Burn=E.Residue.Heat>0;
    const bool Shock=E.Residue.Voltage>0 || E.Residue.SurgeDelay>0;
    const bool Rust=E.Residue.Acid>0;
    Event(EFireFX::Smoke,E.Pos,FVector(21,0,173),FLinearColor(.081f,.058f,.055f),.94f,E.Heavy||E.Anchored?233:158);
    if(Burn) for(int k=0;k<4;++k)
        Event(EFireFX::Flame,E.Pos+RNG.VRand()*35,FVector(0,0,158+k*30),FLinearColor(1,.21f,.018f),.49f,139);
    else if(Shock) for(int k=0;k<3;++k) Arc(E.Pos,E.Pos+RNG.VRand()*184,1.36f);
    else if(Rust) Event(EFireFX::Acid,E.Pos,FVector(0,0,182),DockGear::Color(EElement::Acid),.51f,180);
    if(!Detonated){ Confirm=.23f; bKillMark=true; }
    if(!Detonated)
    {
        const auto Style=Shock?EDockBlast::Arc:Rust?EDockBlast::Acid:Burn?EDockBlast::Fire:EDockBlast::Steel;
        BurstArt(Style,E.Pos,E.Anchored?1.85f:E.Heavy?1.39f:.91f);
    }
    if(!Detonated) Cue(E.Heavy || E.Anchored?12:DockSFX::Die,.76f,E.Pos);
    if(E.Anchored)
    {
        if(Boss.Sever(Index))
        {
            ResetDeck(true);
            ShoutTime=Boss.Fighting()?2.1f:0.f;
            Cue(Boss.Fighting()?Boss.Rage()?DockSFX::Rage:34:38,.93f);
            if(Boss.Fighting()) RecoverRounds(2);
            if(Boss.Rage()) Announce(EPortCall::Fury);
            if(!Boss.Fighting()) Alert(TEXT("寄生中继已瘫痪  /  靠近总闸按 E 停止排污"),3.6f);
        }
        return;
    }
    ++Kills;
    FDockTargets Survivors;
    for(int i=0;i<DockPatrolCount;++i) if(Drones[i].Armor.HP>0) Survivors[i]=true;
    Checkpoint=DockCheckpoint(Survivors);
    E.Repair.Cancel(1.f);
    for(auto& Ally:Drones) if(Ally.Repair.Patient==Index) Ally.Repair.Cancel(1.f);
    if(E.Heavy || E.Model==EBot::Spire) Cue(32,.73f,E.Pos);
    if(E.Frame){ E.Screen->SetVisibility(false); E.Frame->SetVisibility(false); }
    for(auto* Leg:E.Legs) Leg->SetVisibility(false);
    if(E.Mask)
    {
        E.Mask->SetVisibility(false);
        for(auto* Jaw:E.Jaws) Jaw->SetVisibility(false);
    }
    for(auto* Rotor:E.Rotors) if(Rotor) Rotor->SetVisibility(false);
    // Escorts return scrap and a recoverable cell without multiplying crates or advancing the loot roll.
    if(Index>=DockLeadCount)
    {
        const int Piles=Waste.Num();
        DropScrap(ScrapModel(int(E.Model)),E.Pos,LootFloor(E.Pos));
        if(Waste.Num()>Piles) Waste.Last().Model=int(E.Model);
        return;
    }
    const int Roll=LootRNG.RandRange(0,99);
    if(Index==13) GiveLoot(E.Pos,EDockLoot::Weapon,5,1,int(EElement::Heat));
    else if(Index==14) GiveLoot(E.Pos,EDockLoot::Weapon,1,1,int(EElement::Kinetic));
    else if(Index==15) GiveLoot(E.Pos,EDockLoot::Ammo);
    else if(Index==17) GiveLoot(E.Pos,EDockLoot::Weapon,2,2,int(EElement::Arc));
    else if(Index==21) GiveLoot(E.Pos,EDockLoot::Weapon,6,2,int(EElement::Heat));
    else if(Index==0) GiveLoot(E.Pos,EDockLoot::Weapon,1,1,int(EElement::Acid));
    else if(Index==2) GiveLoot(E.Pos,EDockLoot::Weapon,2,1,int(EElement::Heat));
    else if(Index==1) GiveLoot(E.Pos,EDockLoot::Weapon,3,2,int(EElement::Arc));
    else if(Index==3) GiveLoot(E.Pos,EDockLoot::Weapon,4,2,int(EElement::Heat));
    else if(Index==4) GiveLoot(E.Pos,EDockLoot::Weapon,6,2,int(EElement::Heat));
    else if(E.Model==EBot::Medic) GiveLoot(E.Pos,EDockLoot::Aid);
    else if(E.Heavy || Roll<49)
    {
        int Grade=Roll<11 || Index==DockPierCount-1?3:E.Heavy||Roll<20?2:1;
        GiveLoot(E.Pos,EDockLoot::Weapon,LootRNG.RandRange(0,DockSlots-1),Grade);
    }
    else GiveLoot(E.Pos,Roll<68?EDockLoot::Ammo:Roll<84?EDockLoot::Aid:EDockLoot::Grenade);
    const int Before=Waste.Num();
    DropScrap(ScrapModel(int(E.Model)),E.Pos,Drops.Last().Destination);
    if(Waste.Num()>Before) Waste.Last().Model=int(E.Model);
}

void ADockRunner::Grenade()
{
    if(!Playing() || bReadout || Throwing>0 || Change>0 || Volley>0) return;
    if(Kit.Grenades<=0){ Alert(TEXT("手雷耗尽")); return; }
    --Kit.Grenades;
    bSprint=false; bTap=false; bContact=true;
    Loading=0; Throwing=.37f;
    auto& R=Rounds.AddDefaulted_GetRef();
    R.EMP=bEMP;
    R.P=View()-FVector(0,0,6);
    R.V=Dir()*1570+GetVelocity()*.34+FVector(0,0,335);
    R.Seconds=1.74f;
    R.Shape=Part(TEXT("Grenade"));
    R.Shape->SetWorldLocation(R.P);
    R.Shape->SetCastShadow(true);
    R.Trail=Lit(TEXT("Cylinder"),bEMP?FLinearColor(.08f,2,5):FLinearColor(4,1,.12f));
    Cue(13);
}

FVector ADockRunner::Emitter(const FDroneState& E) const
{
    FVector Local=DockShape(E.Model).Cannon;
    if(E.Anchored)
        Local=Boss.Rage()?FVector(-38.6,0,191.3):FVector(-26,31.6,178.5);
    return E.Pos+E.Facing.RotateVector(Local*(E.Anchored?1.13:1.));
}

void ADockRunner::Detonate(int Index)
{
    auto& F=Fixtures[Index];
    if(F.Used || F.Kind!=EDockFixture::Capacitor) return;
    F.Used=true;
    F.Owner->SetActorEnableCollision(false);
    F.Owner->SetActorHiddenInGame(true);
    F.Drum->DestroyComponent();
    Blast(F.Position,false,F.Element);
}

void ADockRunner::Blast(const FVector& P,bool EMP,EElement Can)
{
    const bool Tank=Can!=EElement::Kinetic;
    const float Radius=EMP?755.f:Tank?617.f:565.f;
    Cue(EMP?23:14,1.f,P);
    if(Tank) Rupture(P,Can);
    else
    {
        BurstArt(EMP?EDockBlast::Arc:EDockBlast::Shred,P,EMP?2.46f:1.91f);
        FHitResult Floor;
        if(!EMP && TraceWorld(P,P-FVector(0,0,126),Floor) && Floor.ImpactNormal.Z>.73)
            Event(EFireFX::Scorch,Floor.ImpactPoint+FVector(0,0,2),FVector::ZeroVector,FLinearColor(.04f,.025f,.016f),2.9f,254);
    }
    const int Segment=Boss.Fighting()?Boss.Target():-1;
    for(int j=0;j<FTide::MaxBrood;++j)
    {
        const auto& Crab=Crabs[j];
        if(Crab.Clock.Live() && FVector::Dist(P,Crab.Pos)<Radius && Clear(P,Crab.Pos))
            HitCrab(j,145,EMP,EMP?EElement::Arc:Can);
    }
    if(Tide.Move==ESeaMove::Condenser && FVector::Dist(P,MineAt)<Radius && Clear(P,MineAt)) HitMine();
    for(int i=0;i<Drones.Num();++i)
    {
        auto& E=Drones[i];
        if(E.Armor.HP<=0 || E.Inbound<0 || (E.Anchored && (i!=Segment || !Boss.Exposed(i)))) continue;
        const FVector Point=BlastTarget(E,P);
        const float Distance=FVector::Distance(Point,P);
        if(Distance>Radius || !Clear(P,Point)) continue;
        const float Raw=(.41f+.59f*(1-Distance/Radius))*(Tank?383:335);
        if(EMP)
        {
            Arc(P,Point,1.7f);
            Stun(E,E.Anchored?2.7f:3.45f);
            if(E.Anchored) ResetDeck();
            Impact(i,E.Armor.Layer()==EDefense::Shield?Raw*3.2f:Raw*.59f,Raw*.47f,EElement::Arc,false,Point);
        }
        else
        {
            if(Can==EElement::Arc) Stun(E,E.Anchored?1.3f:2.17f);
            const auto Layer=E.Armor.Layer();
            Impact(i,Raw*DockMultiplier(Can,Layer),Raw*DockMultiplier(Can,EDefense::Core),Can,false,Point);
        }
    }
    const float Distance=FVector::Distance(P,View());
    if(!EMP && Distance<Radius*.74f && Clear(P,View()))
        DamagePlayer(78.f*(1-Distance/(Radius*.74f)),P);
    for(int i=0;i<Fixtures.Num();++i)
    {
        auto& F=Fixtures[i];
        if(!F.Used && F.Chain<=0 && F.Kind==EDockFixture::Capacitor &&
           FVector::Distance(P,F.Position)<Radius*.81f && Clear(P,F.Position,F.Owner))
        {
            F.Chain=.23f;
            F.Drum->SetScalarParameterValueOnMaterials(TEXT("Hit"),1.f);
        }
    }
    if(!EMP) BlastPanels(P,Radius);
}

void ADockRunner::StepShots(float dt)
{
    for(int k=0;k<Fixtures.Num();++k)
    {
        auto& F=Fixtures[k];
        if(!F.Used && F.Chain>0 && (F.Chain-=dt)<=0) Detonate(k);
        if(Offline>0) return;
    }
    for(int i=Rounds.Num()-1;i>=0;--i)
    {
        auto& B=Rounds[i];
        B.Seconds-=dt;
        const FVector Old=B.P;
        B.V.Z-=1130*dt;
        const FVector End=B.P+B.V*dt;
        FHitResult Surface;
        const bool Blocked=TraceWorld(Old,End,Surface,nullptr,5.4f);
        B.P=Blocked?Surface.Location:End;
        bool Consume=B.Seconds<=0;
        if(Blocked)
        {
            B.P+=Surface.Normal*1.45;
            B.V=B.V.MirrorByVector(Surface.Normal)*.49f;
            if(B.V.Size()>127) Cue(9,.43f,B.P);
            if(B.V.Size()<78 && Surface.Normal.Z>.57) B.V=FVector::ZeroVector;
        }
        if(B.V.SizeSquared()>100) B.Shape->AddWorldRotation(FRotator(420*dt,181*dt,264*dt));
        for(auto& E:Drones)
            if(E.Inbound>=0 && E.Armor.HP>0 && FMath::PointDistToSegmentSquared(E.Pos,Old,B.P)<FMath::Square(E.Heavy?95:65)) Consume=true;
        if(Consume) Blast(B.P,B.EMP);
        if(Consume)
        {
            B.Shape->DestroyComponent();
            B.Trail->DestroyComponent();
            Rounds.RemoveAtSwap(i);
            if(Offline>0) return;
        }
        else
        {
            B.Shape->SetWorldLocation(B.P);
            B.Trail->SetVisibility(B.V.SizeSquared()>10000);
            const FVector Back=B.V.GetSafeNormal()*29;
            B.Trail->SetWorldLocationAndRotation(B.P-Back*.5,FRotationMatrix::MakeFromZ(Back.IsNearlyZero()?FVector::UpVector:Back).Rotator());
            B.Trail->SetWorldScale3D(FVector(.024,.024,Back.Size()*.01));
        }
    }
}