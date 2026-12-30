#include "FirstShift.h"
#include "Components/StaticMeshComponent.h"

void ADockRunner::RocketBurst(FDockSalvo& Shot,const FShotQuery& Q,bool Driven)
{
    const auto& G=Shot.Roll;
    const FVector Origin=Q.Pos;
    const float Radius=FDockRocket::Radius(Driven);
    Cue(DockSFX::RocketBoom,.83f,Origin);
    BurstArt(EDockBlast::Fire,Origin,Driven?2.51f:1.91f,Q.Normal);
    Stroke(TEXT("X_Sparks"),Origin,Q.Normal,FVector(2.3,2.3,Driven?3.36:2.38),.32f,0,Q.Normal*178,1.6f);
    Event(EFireFX::Billow,Origin,Q.Normal*98+FVector(0,0,164),FLinearColor(.34f,.24f,.19f),.61f,Radius*.39f);

    // A shield broken by this round still protects the squad behind it until the next hit.
    TArray<FTransform,TInlineAllocator<2>> Shields;
    for(const auto& E:Drones)
        if(E.Frame && E.Deploy>0 && E.Armor.Guard>0 && E.Stagger<=0 && E.Armor.HP>0)
            Shields.Add(E.Frame->GetComponentTransform());
    auto Reach=[&](const FVector& P,bool Direct)
    {
        const float Scale=FDockRocket::Scale(float(FVector::Dist(Origin,P)),Direct,Driven);
        if(Direct || !Scale) return Scale;
        if(!Clear(Origin,P)) return 0.f;
        for(const auto& T:Shields)
        {
            const FVector Edge(13,163,108);
            FVector Point,Normal; float Time=0;
            if(FMath::LineExtentBoxIntersection(FBox(-Edge,Edge),T.InverseTransformPosition(Origin),
                T.InverseTransformPosition(P),FVector::ZeroVector,Point,Normal,Time)) return 0.f;
        }
        return Scale;
    };

    bool Hit=false,Weak=false,Killed=false;
    const int Relay=Boss.Fighting()?Boss.Target():-1;
    FShotState State=Shot.State;
    auto Damage=[&](EDefense Layer,bool Crit)
    {
        if(Driven) return FRecycler::Power(G)*(Crit?G.Crit:1.f)*DockMultiplier(G.Element,Layer);
        return DockDamage(G,Layer,Crit,float(Q.Distance*.01),State);
    };
    if(Tide.Move==ESeaMove::Condenser && Reach(MineAt,Q.Mine)>0)
    {
        HitMine();
        Hit=true; Weak=Q.Mine;
    }
    for(int i=0;i<FTide::MaxBrood;++i)
    {
        const auto& C=Crabs[i];
        if(!C.Clock.Live()) continue;
        const float Scale=Reach(C.Pos,Q.Crab==i);
        if(Scale<=0) continue;
        const bool Battery=Q.Crab==i && Q.Crit;
        if(Scale>=.34f) TossCrab(Crabs[i],C.Pos-Origin,1.2f*Scale);
        HitCrab(i,Scale*Damage(EDefense::Core,false),Battery,G.Element,&G);
        Hit=true; Weak|=Battery; Killed|=!C.Clock.Live();
    }
    for(int i=0;i<Drones.Num();++i)
    {
        const auto& E=Drones[i];
        if(E.Inbound<0 || E.Armor.HP<=0 || (E.Anchored && (i!=Relay || !Boss.Exposed(i)))) continue;
        const bool Direct=i==Q.Enemy;
        const FVector Touch=Direct?Origin:BlastTarget(E,Origin);
        const float Scale=Reach(Touch,Direct);
        if(Scale<=0) continue;
        const bool Crit=Direct && Q.Crit;
        const auto Contact=Direct && Q.Deflected?EContact::Block:Crit?EContact::Weak:Direct && Q.Rotor?EContact::Rotor:EContact::Shell;
        State.Interrupt=E.Wind>0;
        if(!Impact(i,Scale*Damage(E.Armor.Layer(),Crit),Scale*Damage(EDefense::Core,Crit),
                   G.Element,Crit,Touch,Contact,&G)) continue;
        if(Direct && Q.Deflected) continue;
        if(Scale>=.34f) Toss(Drones[i],E.Pos-Origin,1.2f*Scale);
        Hit=true; Weak|=Crit; Killed|=E.Armor.HP<=0;
    }
    if(Q.Crane && Hoist.Shoot())
    {
        Cue(6,.91f,Origin);
        Event(EFireFX::Star,Origin,FVector::ZeroVector,FLinearColor(1.f,.75f,.11f),.19f,118);
    }
    const float Self=FDockRocket::Self(float(FVector::Dist(Origin,View())));
    if(Self>0 && Clear(Origin,View())) DamagePlayer(Self,Origin);
    if(Hit) GrantCharge(Shot.Settle(Pack.ShotOwner(G),Kit,Weak,Killed,Driven,AidDelay));

    // Resolve every line of sight before breaking a panel or triggering another blast.
    for(int i=0;i<Fixtures.Num();++i)
    {
        auto& F=Fixtures[i];
        if(i==Q.Device || F.Used || F.Chain>0 || F.Kind!=EDockFixture::Capacitor) continue;
        if(FVector::Dist(Origin,F.Position)>=Radius*.81f || !Clear(Origin,F.Position,F.Owner)) continue;
        F.Chain=.23f;
        F.Drum->SetScalarParameterValueOnMaterials(TEXT("Hit"),1.f);
    }
    BlastPanels(Origin,Radius);
    if(Q.Device>=0) Detonate(Q.Device);
}
