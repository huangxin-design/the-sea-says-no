#include "FirstShift.h"
#include "Gear.h"
#include "Components/StaticMeshComponent.h"

void ADockRunner::CycleCircuit()
{
    if(!bReadout || Selection<0 || Selection>=DockCarry) return;
    auto& Choice=Pack.Belt[Selection];
    if(!Choice.Owned) return;
    Choice.Gun.Socket=(Choice.Gun.Socket+1)%3;
    bCircuitPage=true;
    PackNotice.Empty();
    Cue(6,.7f);
}

void ADockRunner::GrantCharge(int Amount)
{
    const bool Full=Cell.Level==100;
    Cell.Add(Amount);
    if(!Full && Cell.Level==100) Cue(19,.52f);
}

void ADockRunner::PressDrive()
{
    if(bReadout)
    {
        bCircuitPage=!bCircuitPage;
        PackNotice.Empty();
        return;
    }
    if(!Playing() || Volley>0 || Loading>0 || Throwing>0 || Change>0 || FireDelay>.16f) return;
    if(!Cell.Fire())
    {
        Alert(FString::Printf(TEXT("回收充能   %d / 100   命中或拆解武器"),Cell.Level),1.37f);
        Cue(4,.47f);
        return;
    }
    StopSalvage();
    bSprint=bTap=false;
    bContact=true;
    Kit.Shield=FRecycler::Shield(Gun().Gun,Kit.Shield);
    FireDelay=Current==6?1.10f:Current==2?.74f:Current==0 || Current==5?.39f:.55f;
    if(Current==0)
    {
        Volley=2; VolleyIn=.096f;
        auto& K=Gun();
        const int Before=K.Loaded;
        K.Load(K.Gun.MagSize/2);
        if(K.Loaded>Before)
        {
            Cue(DockSFX::ReloadStart+1,.48f);
            Alert(FString::Printf(TEXT("三段点射   /   备弹回填 +%d"),K.Loaded-Before),.91f);
        }
    }
    BurstIndex=0;
    Discharge();
}

void ADockRunner::Discharge()
{
    const FGunRoll& G=Gun().Gun;
    const FVector Eye=View(), D=Dir();
    const FVector Muzzle=Ignite(G,true);
    const auto Tint=DockGear::Color(G.Element);
    const float Power=FRecycler::Power(G);
    Cue(DockSFX::Weapon(Current,true),.9f);
    LastShot=0;
    Recoil.Strike(Current,++BurstIndex,G.Recoil,Feel[Current],ADS,bIsCrouched,true,0);
    Weapon->SetScalarParameterValueOnMaterials(TEXT("Pulse"),1.46f);
    auto Strike=[&](int Index,FVector P,bool Weak)
    {
        auto& E=Drones[Index];
        const float Gain=Power;
        const float Shell=Gain*DockMultiplier(G.Element,E.Armor.Layer());
        const float Core=Gain*DockMultiplier(G.Element,EDefense::Core);
        if(!Impact(Index,Shell,Core,G.Element,Weak,P,Weak?EContact::Weak:EContact::Shell,&G)) return;
        if(Current==1) Toss(E,E.Pos-Eye,1.32f);
        if(E.Armor.HP<=0) return;
        if(Current==1 || Current==3)
        {
            Stun(E,E.Anchored?.86f:Current==3?2.47f:1.64f);
            if(Current==3) E.Hit.Motion.Zap(E.Anchored?.68f:1.18f);
            if(E.Anchored && Current==3) ResetDeck();
        }
        if(Current==4) E.Residue.Stacks=3;
    };

    if(Current==0 || Current==2 || G.Kind==EGunKind::Pistol || G.Kind==EGunKind::Rocket)
    {
        ShootMetal(Eye,Muzzle,D,0,true);
        if(Current==2) Cue(47,.82f);
        return;
    }

    const float Range=Current==3?1200.f:Current==4?1600.f:1030.f;
    auto Reached=[&](FVector P)
    {
        const FVector V=P-Eye;
        if(V.SizeSquared()>Range*Range) return false;
        if(Current!=3 && FVector::DotProduct(V.GetSafeNormal(),D)<(Current==4?.887:.846)) return false;
        return Clear(Eye,P);
    };
    if(Current==3)
    {
        for(int j=0;j<7;++j)
        {
            const FVector Out=FRotator(0,j*360.f/7,0).Vector();
            Stroke(TEXT("X_Fault"),GetActorLocation()+Out*233-FVector(0,0,56),FVector::UpVector,FVector(2.91,2.91,1.38),
                   .22f,.021f*(j%3),Out*1085,j%2?3.f:-4.f);
        }
        Event(EFireFX::Hex,Muzzle+D*88,D*22,Tint,.23f,117);
        Cue(23,.77f);
    }
    uint32 HitPanels=0;
    if(Current!=3) for(int j=-4;j<=4;++j)
    {
        const FVector Axis=D.RotateAngleAxis(j*(Current==4?6.45:7.75),FVector::UpVector);
        FHitResult Hit;
        FVector End=Eye+Axis*Range;
        if(TraceWorld(Eye,End,Hit))
        {
            End=Hit.ImpactPoint;
            const int Id=BreachIndex(Hit.GetActor());
            if(Id>=0 && !(HitPanels&(1u<<Id)))
            {
                HitPanels|=1u<<Id;
                HitPanel(Id,Power,End);
            }
        }
        if(Current==4) Jet(Muzzle,End,true);
        else if(!(j%2))
        {
            if(G.Element==EElement::Heat) Jet(Muzzle,End,true);
            else if(G.Element==EElement::Arc) Arc(Muzzle,End,.71f);
            else if(G.Element==EElement::Acid)
                Stroke(TEXT("V_Spit"),Muzzle,End-Muzzle,FVector(.84,.84,(End-Muzzle).Size()*.01),
                       .17f,0,FVector(0,0,-47),.5f,j*1.2f,true);
            else Event(EFireFX::Fracture,End-Axis*7,-Axis*42,Tint,.136f,46);
        }
    }
    if(Current==1 && G.Element==EElement::Kinetic) Event(EFireFX::Burst,Muzzle+D*107,D*117,Tint,.16f,77);
    const int Active=Boss.Target();
    if(Tide.Move==ESeaMove::Condenser && Reached(MineAt)) HitMine();
    for(int k=0;k<FTide::MaxBrood;++k)
    {
        const auto& C=Crabs[k];
        if(!C.Clock.Live() || !Reached(C.Pos)) continue;
        if(Current==3) Arc(Muzzle,C.Pos,1.68f);
        if(Current==1) TossCrab(Crabs[k],C.Pos-Eye,1.32f);
        HitCrab(k,Power,Current==3,G.Element,&G);
    }
    for(int i=0;i<Drones.Num();++i)
    {
        auto& E=Drones[i];
        if(E.Inbound<0 || E.Armor.HP<=0 || (E.Anchored && (!Boss.Exposed(i) || Active!=i))) continue;
        FVector P=WeakSpot(E);
        if(E.Anchored && !Reached(P)) P=BlastTarget(E,Eye);
        if(!Reached(P)) continue;
        if(Current==3) Arc(Muzzle,P,2.24f);
        Strike(i,P,false);
    }
}
