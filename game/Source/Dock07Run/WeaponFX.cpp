#include "WeaponFX.h"
#include "FirstShift.h"
#include "Gear.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

FVector ADockRunner::Ignite(const FGunRoll& G,bool Driven)
{
    const FVector Eye=View(), D=Dir();
    const auto& Pose=DockPose(Current);
    const float TanHalfFOV=FMath::Tan(FMath::DegreesToRadians(.5f*Camera->FieldOfView));
    const float Projection=TanHalfFOV/FMath::Tan(FMath::DegreesToRadians(.5f*Camera->FirstPersonFieldOfView));
    // The muzzle follows the recoiling receiver. Only the tracer and ejecta need world coordinates.
    auto Project=[&](FVector Local)
    {
        const FVector Arm=Weapon->GetComponentTransform().TransformPosition(Local)-Eye;
        const FVector Along=D*FVector::DotProduct(Arm,D);
        return Eye+(Along+(Arm-Along)*Projection)*Camera->FirstPersonScale;
    };
    const FVector Barrel=Project(Pose.Muzzle);
    const auto Cut=DockForge::Flash(G.Kind,G.Element,ADS,Driven);
    FlashLeft=FlashLife=Cut.Life;
    FlashSize=FVector(Cut.Radius,Cut.Radius,Cut.Length)/Camera->FirstPersonScale;
    static const FName Shape[]={TEXT("V_Blaze"),TEXT("V_Leader"),TEXT("V_Spit"),TEXT("V_Torch")};
    MuzzleFlash->SetStaticMesh(Meshes.FindRef(Shape[int(G.Element)]));
    const FVector Forward=Weapon->GetComponentQuat().UnrotateVector(D);
    const FQuat Aim=FRotationMatrix::MakeFromZ(Forward).ToQuat()*FQuat(FVector::UpVector,Noise.FRandRange(-PI,PI));
    MuzzleFlash->SetRelativeTransform(FTransform(Aim,Pose.Muzzle,FlashSize));
    MuzzleFlash->SetVisibility(true);
    FireLight->SetWorldLocation(Barrel+D*8);
    FireLight->SetLightColor(G.Element==EElement::Kinetic?FLinearColor(1,.43f,.092f):DockGear::Color(G.Element));
    FireLight->SetIntensity((Driven?3380.f:Current==1?2770.f:Current==4?2070.f:1540.f)*(1-.38f*ADS));

    const auto Port=DockForge::Extractor(G.Kind);
    if(Port.Ejects())
    {
        const FVector Start=Project(FVector(Port.Forward,Port.Side,Port.Height));
        const float Impulse=DockForge::CaseImpulse(ADS,TanHalfFOV);
        const FVector V=GetVelocity()+GetControlRotation().RotateVector(
            FVector(174,Impulse*Port.Throw*Noise.FRandRange(.85f,1.15f),Impulse*Port.Lift*Noise.FRandRange(.88f,1.12f)));
        Event(EFireFX::Case,Start,V,FLinearColor::White,1.86f,1);
    }
    return Barrel;
}

void ADockRunner::ShotTrail(const FMetalVolley& V,int Pellet,float Start,float End,bool Stopped)
{
    const auto& G=V.Shot.Roll;
    if(!DockForge::TracePellet(Pellet,G.Element)) return;
    const FVector D=V.Ray[Pellet];
    const FVector Offset=V.Muzzle-V.Eye;
    const FVector Side=Offset-D*FVector::DotProduct(Offset,D);
    const double Depth=FVector::DotProduct(Offset,D);
    const bool Buck=G.Kind==EGunKind::Scatter;
    const auto Style=DockForge::TraceStyle(G.Element,V.AimAtFire);
    const float Power=Style.Width*(V.Flight.Driven?1.32f:1.f)*(Buck?.74f:1.f);
    auto At=[&](double Range)
    {
        if(Range<=Depth) return V.Muzzle;
        if(Stopped && Range>=End) return V.Eye+D*End;
        return V.Eye+D*Range+Side*FMath::Max(0.,1.-Range/300.);
    };
    DockForge::Trace(Start,End,Stopped,[&](float Prev,float Mark)
    {
        if(Mark<=Depth+3) return;
        const FVector Tip=At(Mark);
        if(G.Element==EElement::Kinetic)
        {
            const bool Dart=G.Kind==EGunKind::Marksman;
            const float Tail=Buck?21.f:Dart?86.f:49.f;
            Event(EFireFX::Trail,At(FMath::Max(Prev,Mark-Tail)),Tip,FLinearColor(1,.56f,.148f),
                  Dart?.047f:.036f,(Dart?1.21f:.81f)*Power*FMath::Min(1.f,Mark/210));
            return;
        }
        const bool ArcRound=G.Element==EElement::Arc;
        const float Tail=G.Element==EElement::Heat?174.f:108.f;
        const FVector Base=At(ArcRound?Prev:FMath::Max(Prev,Mark-Tail));
        const FVector Axis=Tip-Base;
        const double Length=Axis.Size();
        if(Length<3) return;
        const float Twist=Noise.FRandRange(-PI,PI);
        if(ArcRound)
        {
            const double Width=Power*FMath::Min(FMath::Min(4.,Length*.0065),Mark*.0021);
            Stroke(TEXT("V_Leader"),Base,Axis,FVector(Width,Width,Length*.01),Style.Life,0,
                   FVector::ZeroVector,1.71f,Twist,true);
        }
        else
        {
            const bool Burn=G.Element==EElement::Heat;
            const float Width=Power*FMath::Min(Burn?.83f:1.08f,Mark*.00165f);
            Stroke(Burn?TEXT("V_Torch"):TEXT("V_Spit"),Base,Axis,FVector(Width,Width,Length*.01),Style.Life,
                   0,FVector(0,0,Burn?69:-68),Burn?4.1f:-2.3f,Twist,true);
        }
    });
}

void ADockRunner::ElementHit(const FVector& P,const FVector& Normal,EElement Element,float Scale,bool Deflected)
{
    const FVector N=Normal.IsNearlyZero()?FVector::UpVector:Normal.GetSafeNormal();
    const float Size=Scale*FMath::Clamp(float(FVector::Distance(View(),P)/394.),.12f,1.f)*(Deflected?.61f:1.f);
    const FVector Skin=P+N*(2.4*Size);
    const float Twist=Noise.FRandRange(-PI,PI);
    const FLinearColor Tint=DockGear::Color(Element);
    switch(Element)
    {
    case EElement::Arc:
        // A second fork walks over the surface after the main flash dies down.
        Stroke(TEXT("V_Fork"),Skin,N,FVector(.96,.96,.81)*Size,.116f,0,N*19*Size,-1.4f,Twist,true);
        if(!Deflected)
            Stroke(TEXT("V_Fork"),Skin,N,FVector(1.27,1.27,.64)*Size,.094f,.055f,N*31*Size,1.68f,Twist+1.96f,true);
        break;
    case EElement::Heat:
    {
        const FVector Rise=(N*(Deflected?1.64:.39)+FVector::UpVector).GetSafeNormal();
        Stroke(TEXT("V_Crown"),Skin,Rise,FVector(.91,.91,.68)*Size,Deflected?.112f:.253f,0,
               (N*48+FVector(0,0,71))*Size,1.96f,Twist,true);
        if(!Deflected)
        {
            Event(EFireFX::Sear,Skin,FVector(0,0,72)*Size,FLinearColor(1,.32f,.014f),.16f,51*Size);
            Event(EFireFX::Smoke,Skin,(N*41+FVector(0,0,173))*Size,FLinearColor(.12f,.091f,.07f),.38f,44*Size);
        }
        break;
    }
    case EElement::Acid:
        Stroke(TEXT("V_Pits"),Skin,N,FVector(.89,.89,.84)*Size,.21f,0,N*43*Size,-1.23f,Twist,true);
        if(!Deflected)
        {
            Event(EFireFX::Acid,Skin,FVector(0,0,-56)*Size,Tint,.32f,49*Size);
            for(int j=0;j<2;++j)
                Event(EFireFX::Splash,Skin,(N*103+Noise.VRand()*137+FVector(0,0,128))*Size,Tint,.238f,15*Size);
        }
        break;
    default:
        Stroke(TEXT("V_Shards"),Skin,N,FVector(.81,.81,.94)*Size,.132f,0,N*78*Size,.73f,Twist,true);
        for(int j=0;j<(Deflected?2:4);++j)
        {
            const FVector Shard=(N*210+Noise.VRand()*341+FVector(0,0,98))*Size;
            Event(EFireFX::Chip,Skin,Shard,j%2?Tint:FLinearColor(1,.33f,.053f),.23f,1.6f*Size);
        }
        if(!Deflected) Event(EFireFX::Smoke,Skin,(N*58+FVector(0,0,86))*Size,FLinearColor(.24f,.21f,.18f),.234f,29*Size);
        break;
    }
}
