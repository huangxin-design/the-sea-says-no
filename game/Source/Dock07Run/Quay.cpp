#include "Quay.h"
#include "FirstShift.h"
#include "Gear.h"
#include "Components/StaticMeshComponent.h"

namespace
{
const FVector CatchBin(-5175,-583,-149);
const FVector DropPoint(-2110,0,22);
}

// The labels are stencilled onto the authored panels. Put the focus point just in front of each UCX hull.
void ADockRunner::RigQuay()
{
    const FVector Stations[]={FVector(-10006,-586,97),FVector(-5832,-1356,124),FVector(-2834,-640,124)};
    for(int i=0;i<3;++i)
    {
        FFixture& F=Fixtures.AddDefaulted_GetRef();
        F.Index=i; F.Kind=EDockFixture::Control; F.Position=Stations[i];
        Pilot[i]=Lit(TEXT("Cube"),i==1?FLinearColor(.1f,3,2):FLinearColor(4,1.5f,.018f));
        Pilot[i]->SetWorldLocation(F.Position+FVector(0,0,i?4:31));
        Pilot[i]->SetWorldScale3D(FVector(.036,i?.42:.93,i?.077:.041));
    }
    Grab=Part(TEXT("Q_Claw"));
    Grab->SetCastShadow(true);
    GrabWire=Part(TEXT("Reel"));
    Part(TEXT("E_Net"))->SetWorldLocation(CatchBin);
    FilterGate=Part(TEXT("E_Hatch"));
    FilterFish=Part(TEXT("E_Mackerel"));
    FilterFish->SetVisibility(false);
    Spill=Part(TEXT("E_Runoff"));
    Spill->SetWorldLocation(FVector(-5322,-686,-98));
    Spill->SetWorldScale3D(FVector(.49,.49,.29));
    StepQuay(0);
}

void ADockRunner::UsePanel(FFixture& F)
{
    if(F.Used) return;
    F.Used=true;
    AimFixture=-1;
    Pilot[F.Index]->SetVectorParameterValueOnMaterials(TEXT("Tint"),FVector(.018,.41,.21));
    Cue(DockSFX::Bolt,.81f,F.Position);
    if(F.Index==2)
    {
        GripTime=.001f;
        Cue(DockSFX::Chains,.94f,DropPoint+FVector(0,0,410));
        Alert(TEXT("抓斗下落   /   离开黄线"),1.f);
        return;
    }
    const bool Intake=F.Index==1;
    if(Intake)
    {
        FlushTime=.001f;
        Kit.Shield=65; PriorShield=65; Recharge=0;
        Cue(DockSFX::Valve,.96f,F.Position);
        Cue(DockSFX::Wash,.72f,CatchBin);
        Alert(TEXT("潮池净化   /   放生海鱼  +1   /   护盾已满"),3.f);
    }
    else
    {
        for(auto& WeaponSlot:Pack.Belt) WeaponSlot.Restock(2);
        GrantCharge(35);
        Cue(DockSFX::Bridge,.9f,F.Position);
        Alert(TEXT("碎屏机停机   /   电流反冲   /   已补弹"),2.6f);
    }
    // Cut the power feed even when the rear guard is facing the player.
    for(int i=DockPierCount;i<DockPatrolCount;++i)
    {
        auto& Unit=Drones[i];
        if(!DockFront(i) || Unit.Lane!=F.Index || Unit.Armor.HP<=0 || Unit.Inbound<0) continue;
        if(Intake && Unit.Model!=EBot::Medic && Unit.Model!=EBot::Guard) continue;
        const FVector Tip=WeakSpot(Unit);
        Arc(F.Position,Tip,1.57f);
        Stun(Unit,Intake?3.9f:3.1f);
        Impact(i,Unit.Armor.Guard+28.f,Intake?57.f:99.f,EElement::Arc,false,Tip,EContact::Overload);
    }
}

void ADockRunner::StepQuay(float dt)
{
    // A pressure-driven breach over the canal rail. Start only after the lid has slid clear.
    constexpr float Open=.27f, Flight=1.72f;
    const FVector Start=CatchBin-FVector(0,0,32);
    const FVector Drift(337,0,0);
    if(FlushTime>0 && FlushTime<Open+Flight)
    {
        const float Prior=FlushTime;
        FlushTime+=dt;
        const float T=FlushTime-Open;
        if(T>0 && T<Flight)
        {
            const FVector P=Start+Drift*(T/Flight)+FVector(0,0,490*T*(Flight-T));
            FilterFish->SetWorldLocationAndRotation(P,(Drift/Flight+FVector(0,0,490*(Flight-2*T))).Rotation());
            if(Prior<=Open)
            {
                Cue(DockSFX::Wash,.55f,CatchBin);
                Event(EFireFX::Splash,CatchBin,FVector(0,0,290),FLinearColor(.2f,1,.87f),.52f,113);
            }
        }
        if(FlushTime>=Open+Flight)
            Event(EFireFX::Splash,Start+Drift+FVector(0,0,18),FVector(0,0,185),FLinearColor(.2f,1,.87f),.54f,145);
    }
    FilterGate->SetWorldLocation(CatchBin+FVector(0,124*FMath::Min(1.f,FlushTime*3),0));
    FilterFish->SetVisibility(FlushTime>Open && FlushTime<Open+Flight);
    Spill->SetVisibility(FlushTime<.27f);
    if(GripTime>0 && GripTime<2.44f)
    {
        const float Prior=GripTime;
        GripTime+=dt;
        if(Prior<.71f && GripTime>=.71f)
        {
            Cue(DockSFX::Guillotine,.98f,DropPoint);
            BurstArt(EDockBlast::Steel,DropPoint,2.2f);
            Stroke(TEXT("H_Gouge"),DropPoint,FVector::UpVector,FVector(2.7),2.3f);
            for(int k=0;k<7;++k)
            {
                const FVector V=FRotator(0,k*51,0).Vector();
                Event(EFireFX::Billow,DropPoint+V*108,V*229+FVector(0,0,128),FLinearColor(.31f,.215f,.14f),.75f,195);
            }
            int HitCount=0;
            for(int i=DockPierCount+6;i<DockPatrolCount;++i)
            {
                auto& Unit=Drones[i];
                if(DockSector(i)!=2 || Unit.Armor.HP<=0 || Unit.Inbound<0 || FVector::Dist2D(Unit.Pos,DropPoint)>527) continue;
                Stun(Unit,2.3f);
                Impact(i,Unit.Armor.Guard+10,321.f,EElement::Kinetic,false,Unit.Pos,EContact::Shell);
                ++HitCount;
            }
            if(FVector::Dist2D(GetActorLocation(),DropPoint)<431) DamagePlayer(32,DropPoint);
            GiveLoot(DropPoint+FVector(0,0,174),EDockLoot::Weapon,3,2,int(EElement::Arc));
            Alert(FString::Printf(TEXT("压制 %d 台   /   抓斗放出武器箱"),HitCount),2.3f);
        }
    }
    const float T=FMath::Clamp(GripTime/.71f,0.f,1.f);
    const float Up=FMath::SmoothStep(1.13f,2.37f,GripTime);
    const float Z=346.f-334.f*T*T*(1-Up);
    Grab->SetWorldLocationAndRotation(FVector(-2110,0,Z),FRotator(0,6*FMath::Sin(Age*.84f),0));
    GrabWire->SetWorldLocation(FVector(-2110,0,Z+385));
    GrabWire->SetWorldScale3D(FVector(1.6,1.6,(762-Z-385)*.01));
}

FVector ADockRunner::GearLanding(FVector P) const
{
    auto Room=[this](const FVector& Site)
    {
        for(const auto& Other:Drops)
            if(!Other.Collected && FVector::Dist2D(Site,Other.Destination)<100) return false;
        for(const auto& Pile:Waste) if(FVector::Dist2D(Site,Pile.Landing)<80) return false;
        return true;
    };
    const bool Yard=P.X<0;
    if(!Yard && Room(P)) return P;
    if(Quay::Pit(P.X,P.Y)) P.Y=P.Y< -441?-914.:145.;
    // The spinning case sweeps a 45.92 cm radius. Preserve the nearest supported
    // floor as a fallback when the entire patch is already occupied.
    FVector Nearest=P;
    bool Supported=!Yard;
    for(int k=0;k<29;++k)
    {
        const double R=72.*(1+(k-1)/7);
        const FVector Center=P+(k?FRotator(0,k*137.5,0).Vector()*R:FVector::ZeroVector);
        FVector Base(Center.X,Center.Y,Yard?Quay::Height(Center.X,Center.Y):P.Z);
        if((Base.X>=0 && Base.Y>487) || !Quay::Inside(Base.X,Base.Y,Base.Z) || Quay::Pit(Base.X,Base.Y)) continue;
        FHitResult Surface;
        if(!TraceWorld(Base+FVector(0,0,77),Base-FVector(0,0,14),Surface) || Surface.ImpactNormal.Z<.84f ||
            FMath::Abs(Surface.ImpactPoint.Z-Base.Z)>9) continue;
        Base=Surface.ImpactPoint;
        FHitResult Block;
        if(TraceWorld(Base+FVector(0,0,54),Base+FVector(0,0,153),Block,nullptr,48)) continue;
        if(!Supported){ Nearest=Base; Supported=true; }
        if(Room(Base) && (!k || Clear(Nearest+FVector(0,0,41),Base+FVector(0,0,41)))) return Base;
    }
    if(Supported) return Nearest;
    return P.X< -8250?FVector(-10078,4,0):P.X< -3920?FVector(-6146,282,0):FVector(-2265,-19,0);
}
