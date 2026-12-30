#include "FirstShift.h"
#include "Gear.h"
#include "Engine/Texture2D.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

UStaticMeshComponent* ADockRunner::Part(FName Name)
{
    auto* P=NewObject<UStaticMeshComponent>(this);
    AddInstanceComponent(P);
    P->SetupAttachment(GetRootComponent());
    P->SetAbsolute(true,true,true);
    P->SetStaticMesh(Meshes.FindRef(Name));
    P->SetGenerateOverlapEvents(false);
    P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    P->SetCanEverAffectNavigation(false);
    P->SetCastShadow(false);
    P->RegisterComponent();
    return P;
}

UStaticMeshComponent* ADockRunner::Lit(FName Name,FLinearColor Tint)
{
    auto* P=Part(Name);
    if(auto* Paint=P->CreateDynamicMaterialInstance(0,SignalMaterial))
        Paint->SetVectorParameterValue(TEXT("Tint"),Tint);
    return P;
}

void ADockRunner::Event(EFireFX Kind,const FVector& Point,const FVector& Vector,FLinearColor Color,float Duration,float Radius)
{
    const bool Stamp=Kind>=EFireFX::Flame;
    // Cases have baked materials. Keep them separate so recycling a tracer can never
    // detach the dynamic material that its pooled component owns.
    const bool Shell=Kind==EFireFX::Case;
    auto Matches=[=](const FLightTrace& F){return F.Ink==Stamp && (F.Style==EFireFX::Case)==Shell;};
    FLightTrace* Fx=Effects.FindByPredicate([&](const auto& F){ return F.Left<=0 && Matches(F); });
    if(!Fx)
    {
        // Recycle long-lived bullet holes before sacrificing a fresh tracer.
        if(Effects.Num()>=304)
        {
            Fx=Effects.FindByPredicate([&](const auto& F){return Matches(F) && (F.Style==EFireFX::Mark || F.Left<.048f);});
            if(!Fx) return;
        }
        else
        {
            Fx=&Effects.AddDefaulted_GetRef();
            Fx->Ink=Stamp;
            Fx->Mesh=Part(Stamp?TEXT("Plane"):TEXT("Sphere"));
            if(!Shell) Fx->Paint=Fx->Mesh->CreateDynamicMaterialInstance(0,Stamp?InkMaterial:SignalMaterial);
        }
    }
    Fx->Style=Kind;
    Fx->Duration=Fx->Left=Duration;
    Fx->Velocity=FVector::ZeroVector;
    Fx->Size=FVector(Radius*.01);
    FVector P=Point;
    FRotator R=FRotator::ZeroRotator;
    FName FXMesh=TEXT("Sphere");
    float Power=3.6f;
    if(Stamp)
    {
        FXMesh=TEXT("Plane");
        Fx->Velocity=Vector;
        Fx->Twist=Kind==EFireFX::Flame?Noise.FRandRange(-.5f,.5f):Noise.FRandRange(-PI,PI);
        const FVector Normal=(View()-P).GetSafeNormal();
        R=(FRotationMatrix::MakeFromZX(Normal,GetControlRotation().RotateVector(FVector::RightVector)).ToQuat()
           *FQuat(FVector::UpVector,Fx->Twist)).Rotator();
        if(Fx->Paint)
        {
            Fx->Paint->SetTextureParameterValue(TEXT("Stamp"),Stamps[int(Kind)-int(EFireFX::Flame)]);
            Fx->Paint->SetScalarParameterValue(TEXT("Opacity"),1.f);
        }
        Power=Kind==EFireFX::Smoke?1.05f:Kind==EFireFX::Hex?2.35f:3.66f;
        if(Kind==EFireFX::Billow) Power=1.f;
        if(Kind==EFireFX::Scorch)
        {
            R=FRotator(0,Noise.FRandRange(-180.f,180.f),0);
            Power=1.f;
        }
    }
    if(Kind==EFireFX::Plume)
    {
        const FVector Delta=Vector-Point;
        FXMesh=TEXT("Flow");
        R=(FRotationMatrix::MakeFromZ(Delta).ToQuat()*FQuat(FVector::UpVector,Fx->Twist)).Rotator();
        Fx->Velocity=FVector::ZeroVector;
        Fx->Size=FVector(Radius,Radius,Delta.Size()*.01);
        Power=2.48f;
    }
    if(Kind==EFireFX::Case)
    {
        FXMesh=Current==1?TEXT("V_Hull"):Current==5?TEXT("V_Cup"):TEXT("V_Brass");
        Fx->ShellModel=FXMesh;
        Fx->Twist=Noise.FRandRange(.84f,1.21f);
        Fx->Bounces=0;
        Fx->ShellSound=Current==1?DockSFX::Hull:Noise.RandRange(DockSFX::BrassA,DockSFX::BrassB);
        Fx->Velocity=Vector;
        Fx->Size=FVector(Radius);
        R=GetControlRotation()+FRotator(74,12,21);
    }
    if(Kind==EFireFX::Trail)
    {
        const FVector Axis=Vector-Point;
        FXMesh=TEXT("Cylinder");
        R=FRotationMatrix::MakeFromZ(Axis.IsNearlyZero()?FVector::UpVector:Axis).Rotator();
        P+=Axis*.5;
        Fx->Size.Z=Axis.Size()*.01;
        Power=2.5f;
    }
    if(Kind==EFireFX::Chip)
    {
        FXMesh=TEXT("Cube");
        Fx->Size.Z*=3.1;
        Fx->Velocity=Vector;
        R=FRotationMatrix::MakeFromZ(Vector.GetSafeNormal()).Rotator();
        Power=2.f;
    }
    if(Kind==EFireFX::Mark)
    {
        FXMesh=TEXT("Cylinder"); Power=1;
        Fx->Size.Z=.006;
        R=FRotationMatrix::MakeFromZ(Vector.GetSafeNormal()).Rotator();
    }
    Fx->Mesh->SetStaticMesh(Meshes.FindRef(FXMesh));
    if(!Shell) Fx->Mesh->SetMaterial(0,Fx->Paint);
    if(Fx->Paint) Fx->Paint->SetVectorParameterValue(TEXT("Tint"),Color*Power);
    Fx->Mesh->SetWorldLocationAndRotation(P,R);
    const float Initial=Shell?.19f:Kind==EFireFX::Burst||Kind==EFireFX::Spokes?.29f:1.f;
    Fx->Mesh->SetWorldScale3D(Fx->Size*Initial);
    Fx->Mesh->SetVisibility(true);
}

void ADockRunner::StepEffects(float dt)
{
    StepAftermath(dt);
    StepLines(dt);
    for(auto& M:ResidueMarks)
    {
        if(M.Left<=0) continue;
        M.Left-=dt;
        if(M.Left<=0) M.Mesh->SetVisibility(false);
        else if(M.Left<.28f) M.Mesh->SetWorldScale3D(FVector(M.Size*M.Left/.28));
    }
    StepRuptures(dt);
    if(FlashLeft>0)
    {
        FlashLeft-=dt;
        if(FlashLeft<=0) MuzzleFlash->SetVisibility(false);
        else
        {
            const float T=FlashLeft/FlashLife;
            MuzzleFlash->SetRelativeScale3D(FlashSize*FVector(.39+.61*T,.39+.61*T,.14+.86*T));
        }
    }
    if(FireLight->Intensity>0) FireLight->SetIntensity(FMath::Max(0.f,FireLight->Intensity-dt*53000));
    for(auto& N:Numbers){ N.Left-=dt; N.P.Z+=dt*61; }
    Numbers.RemoveAll([](const auto& N){return N.Left<=0;});
    for(auto& F:Effects)
    {
        if(F.Left<=0) continue;
        F.Left-=dt;
        if(F.Left<=0){F.Mesh->SetVisibility(false);continue;}
        const float T=F.Left/F.Duration;
        FVector Size=F.Size;
        switch(F.Style)
        {
            case EFireFX::Chip:
                F.Mesh->AddWorldOffset(F.Velocity*dt);
                F.Velocity.Z-=1190*dt;
                if(!F.Velocity.IsNearlyZero()) F.Mesh->SetWorldRotation(FRotationMatrix::MakeFromZ(F.Velocity).Rotator());
                Size*=T; break;
            case EFireFX::Plume:
                F.Mesh->AddLocalRotation(FRotator(0,dt*339,0));
                Size.X*=1.38f-T*.64f;
                Size.Y*=1.38f-T*.64f;
                if(F.Paint) F.Paint->SetScalarParameterValue(TEXT("Opacity"),T*.74f);
                break;
            case EFireFX::Case:
            {
                // Resolve the ballistic arc up to each wall or floor contact, then let brass settle.
                const FVector Start=F.Mesh->GetComponentLocation();
                const FVector End=Start+F.Velocity*dt-FVector(0,0,490.5*dt*dt);
                FHitResult Touch;
                if(TraceWorld(Start,End,Touch))
                {
                    if(Touch.bStartPenetrating){ F.Left=0; F.Mesh->SetVisibility(false); break; }
                    const FVector N=Touch.ImpactNormal;
                    F.Velocity.Z-=981*dt*Touch.Time;
                    const double Speed=FMath::Abs(FVector::DotProduct(F.Velocity,N));
                    if(!F.Bounces && Speed>45) Cue(F.ShellSound,.42f,Touch.ImpactPoint);
                    if(N.Z>.72 && (F.Bounces>=1 || Speed<81))
                    {
                        SurfaceTrace(F.ShellModel,Touch.ImpactPoint,N,F.Velocity,1.);
                        F.Left=0; F.Mesh->SetVisibility(false); break;
                    }
                    F.Mesh->SetWorldLocation(Touch.ImpactPoint+N*1.21);
                    F.Velocity=F.Velocity.MirrorByVector(N)*.34;
                    if(++F.Bounces>=3){ F.Left=0; F.Mesh->SetVisibility(false); break; }
                }
                else
                {
                    F.Mesh->SetWorldLocation(End);
                    F.Velocity.Z-=981*dt;
                }
                Size*=.19+.81*DockEase(F.Duration-F.Left,0,.157f);
                F.Mesh->AddLocalRotation(FRotator(dt*1350,dt*841,dt*325)*F.Twist);
                break;
            }
            case EFireFX::Scorch:
                if(F.Paint) F.Paint->SetScalarParameterValue(TEXT("Opacity"),FMath::Min(.88f,T*2.1f));
                break;
            case EFireFX::Burst: case EFireFX::Spokes: case EFireFX::Billow: case EFireFX::Splash:
            case EFireFX::Flame: case EFireFX::Smoke: case EFireFX::Hex: case EFireFX::Acid:
            case EFireFX::Star: case EFireFX::Fracture: case EFireFX::Sear:
            {
                F.Mesh->AddWorldOffset(F.Velocity*dt);
                if(F.Style==EFireFX::Fracture){ F.Velocity.Z-=886*dt; F.Twist+=dt*4.9f; }
                if(F.Style==EFireFX::Splash){ F.Velocity.Z-=1340*dt; F.Twist+=dt*3; }
                const FVector Normal=(View()-F.Mesh->GetComponentLocation()).GetSafeNormal();
                if(!Normal.IsNearlyZero())
                    F.Mesh->SetWorldRotation(FRotationMatrix::MakeFromZX(Normal,GetControlRotation().RotateVector(FVector::RightVector)).ToQuat()
                        *FQuat(FVector::UpVector,F.Twist));
                if(F.Paint) F.Paint->SetScalarParameterValue(TEXT("Opacity"),FMath::Min(1.f,T*1.72f));
                if(F.Style==EFireFX::Star) Size*=.51f+.49f*T;
                else if(F.Style==EFireFX::Flame) Size*=.72f+.46f*FMath::Sin(T*PI);
                else if(F.Style==EFireFX::Burst || F.Style==EFireFX::Spokes) Size*=1.08f-.79f*T*T*T;
                else if(F.Style==EFireFX::Billow) Size*=1.3f-.79f*T;
                else Size*=1.24f-.46f*T;
                break;
            }
            case EFireFX::Flash: Size*=T; break;
            case EFireFX::Trail: Size.X*=T; Size.Y*=T; break;
            case EFireFX::Mark: if(T>.125f) continue; Size*=T*8; break;
        }
        F.Mesh->SetWorldScale3D(Size);
    }
}

void ADockRunner::Arc(const FVector& A,const FVector& B,float Power)
{
    const FVector Span=B-A;
    const float L=Span.Size();
    if(L<6) return;
    FVector Right,Up;
    Span.GetSafeNormal().FindBestAxisVectors(Right,Up);
    const int Steps=FMath::Clamp(8+int(L/107),9,19);
    const float Jitter=FMath::Min(81.f,L*.078f);
    const bool Near=FVector::DistSquared(View(),A)<10000;
    const FLinearColor Edge(.039f,.37f,1), White(.45f,.94f,1);
    FVector Last=A;
    for(int i=1;i<=Steps;++i)
    {
        const float T=float(i)/Steps;
        const FVector Offset=Right*Noise.FRandRange(-1,1)+Up*Noise.FRandRange(-1,1);
        const float Taper=Near?FMath::Min(1.f,.056f+T*T*2.6f):1.f;
        const FVector P=i==Steps?B:A+Span*T+Jitter*Taper*Offset*FMath::Sin(PI*T);
        const float Width=Power*FMath::Min(1.4f,.43f+T)*(Near?FMath::Min(1.f,T*2):1.f);
        Event(EFireFX::Trail,Last,P,i%3?White:Edge,.101f,Width*1.63f);
        if(i%3==2 && i<Steps && (!Near || T>.29f))
        {
            const FVector Branch=P+Offset*Jitter*1.15+Span*(.33/Steps);
            Event(EFireFX::Trail,P,Branch,Edge,.073f,Width*.88f);
            Event(EFireFX::Trail,Branch,Branch+Noise.VRand()*(Jitter*.65),White,.062f,Width*.7f);
        }
        Last=P;
    }
}

void ADockRunner::Jet(const FVector& A,const FVector& B,bool Fan)
{
    const FVector Axis=B-A;
    const double Length=Axis.Size();
    if(Length<19) return;
    // Widen each successive tongue and throw its embers forward. The nine-way fan
    // shares a much smaller budget per ray than a single pressurised jet.
    const int Count=Fan?2:FMath::Clamp(1+int(Length/289),2,5);
    const double Sightline=Fan?0.:ADS;
    const double Width=FMath::Min(1.,Length/566.)*(Fan?.76:1.)*(1.-.52*Sightline);
    const double Sag=FMath::Min(.016*Length,16.)*Sightline;
    auto Point=[&](double T){return A+Axis*T-FVector(0,0,4*Sag*T*(1-T));};
    const float Offset=Noise.FRandRange(-PI,PI);
    for(int j=0;j<Count;++j)
    {
        const double T=double(j)/Count;
        const FVector Start=Point(T);
        const double Radius=(.23+T*1.82)*Width*(1.-ADS*.49*(1-T));
        const double Span=FMath::Min(1.-T,1.14/Count);
        const FVector Section=Point(T+Span)-Start;
        const FVector V=Axis*(.52*(1.-T))+FVector(0,0,66*T);
        Stroke(TEXT("V_Torch"),Start,Section,FVector(Radius,Radius,Section.Size()*.01),
               .141f-.031f*Sightline,.033f*T,V,(j%2?-4.f:4.f),Offset+j*2.39f,true);
        const FVector End=Start+Section*.81;
        if(!Fan)
        {
            const float Size=float(53*Radius);
            Event(EFireFX::Flame,End+Noise.VRand()*Size*.26,V+Noise.VRand()*55,
                  FLinearColor(1,.43f-float(T)*.34f,.031f),.184f,Size);
        }
        Event(EFireFX::Chip,End,V+Noise.VRand()*106,FLinearColor(1,.51f,.071f),.169f,1.27f);
    }
}

void ADockRunner::React(const FDroneState& E,EContact Contact,const FVector& P,EElement Element)
{
    const FLinearColor Color=DockGear::Color(Element);
    const FVector Outward=(View()-P).GetSafeNormal();
    const FVector Skin=P+Outward*5;
    const bool Critical=Contact==EContact::Weak || Contact==EContact::Overload;
    const float Weight=E.Anchored?1.55f:E.Heavy?1.09f:.93f;
    ElementHit(P,Outward,Element,Weight*(Critical?1.2f:1.f),Contact==EContact::Block);
    if(Contact==EContact::Rotor)
    {
        const FVector Tangent=FVector::CrossProduct(Outward,FVector::UpVector);
        for(int i=0;i<3;++i)
            Event(EFireFX::Trail,Skin,Skin+Tangent*Noise.FRandRange(37,100)+Noise.VRand()*28,Color,.088f,1.f);
        Event(EFireFX::Smoke,Skin,FVector(0,0,88),FLinearColor(.23f,.22f,.22f),.34f,37);
        return;
    }
    if(Contact==EContact::Block)
    {
        const FVector Right=E.Frame->GetRightVector();
        for(int Side:{-1,1})
            Event(EFireFX::Trail,Skin,Skin+Right*(Side*46),FLinearColor(.06f,.66f,1),.092f,1.38f);
        Event(EFireFX::Hex,Skin,Outward*38,FLinearColor(.16f,.69f,1),.115f,46);
        return;
    }
    if(Contact==EContact::Shield)
        Event(EFireFX::Hex,Skin,Outward*57,FLinearColor(.09f,.66f,1),.129f,69);
    else if(Contact==EContact::Armor)
        Event(EFireFX::Fracture,Skin,Outward*149,FLinearColor(.48f,.33f,.19f),.148f,41);
    else if(Critical)
    {
        Event(EFireFX::Star,Skin,Outward*48,Color,.074f,E.Anchored?72:43);
        for(int i=0;i<3;++i)
            Event(EFireFX::Chip,Skin,Noise.VRand()*415+FVector(0,0,166),Color,.24f,1.97f);
    }
    if(Element==EElement::Arc && Contact!=EContact::Chain)
    {
        const FVector Side=E.Facing.RotateVector(FVector(0,Noise.FRandRange(46,81),14));
        Arc(Skin,WeakSpot(E)+(E.Tilt>0?Side:-Side),.84f);
    }
}
