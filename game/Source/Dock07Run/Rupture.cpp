#include "FirstShift.h"
#include "Gear.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

void ADockRunner::Rupture(const FVector& P,EElement Element)
{
    auto& R=Ruptures.AddDefaulted_GetRef();
    R.Element=Element; R.Center=P;
    FHitResult Hit;
    R.Floor=TraceWorld(P,P-FVector(0,0,151),Hit)?Hit.ImpactPoint+FVector(0,0,1.5):P-FVector(0,0,59);
    const FLinearColor C=DockGear::Color(Element);
    R.Light=NewObject<UPointLightComponent>(this);
    AddInstanceComponent(R.Light);
    R.Light->SetMobility(EComponentMobility::Movable);
    R.Light->SetCastShadows(false);
    R.Light->SetAttenuationRadius(531.f);
    R.Light->SetLightColor(C);
    R.Light->SetIntensity(28300.f);
    R.Light->SetWorldLocation(P+FVector(0,0,62));
    R.Light->RegisterComponent();

    // Six torn sections of the real barrel jacket, independent from the damage query.
    for(int j=0;j<6;++j)
    {
        const FRotator Angle(0,j*60+Noise.FRandRange(-12,12),0);
        const FVector N=Angle.Vector();
        R.Shards[j]=Part(TEXT("Peel"));
        R.Shards[j]->SetWorldLocationAndRotation(P+N*29,Angle+FRotator(0,90,0));
        R.Shards[j]->SetVectorParameterValueOnMaterials(TEXT("Coat"),FVector(C));
        R.Velocity[j]=N*Noise.FRandRange(255,595)+FVector(0,0,Noise.FRandRange(226,583));
    }
    Event(EFireFX::Scorch,R.Floor,FVector::ZeroVector,FLinearColor(.037f,.021f,.017f),4.45f,374);
    BurstArt(Element==EElement::Arc?EDockBlast::Arc:Element==EElement::Acid?EDockBlast::Acid:EDockBlast::Fire,
        R.Floor+FVector(0,0,7),2.34f);
    Event(EFireFX::Star,P,FVector(0,0,40),FLinearColor(1,.83f,.57f),.092f,179);
    Cue(Element==EElement::Arc?27:Element==EElement::Heat?28:29,.94f,P);
    for(int i=0;i<19;++i)
    {
        FVector V=Noise.VRand()*Noise.FRandRange(333,968);
        V.Z=FMath::Abs(V.Z)*.67f+127;
        Event(EFireFX::Chip,P,V,i%3?C:FLinearColor(.88f,.71f,.4f),Noise.FRandRange(.21f,.59f),Noise.FRandRange(2,6));
    }
}

void ADockRunner::StepRuptures(float dt)
{
    for(int k=Ruptures.Num()-1;k>=0;--k)
    {
        auto& R=Ruptures[k];
        const double Old=R.Time;
        R.Time+=dt;
        const FVector P=R.Center;
        const FLinearColor C=DockGear::Color(R.Element);
        if(R.Light)
        {
            if(R.Time>=.29f){ R.Light->DestroyComponent(); R.Light=nullptr; }
            else R.Light->SetIntensity(28300.f*FMath::Square(1.f-R.Time/.29f));
        }
        // Staggered discharges keep a chain reaction legible.
        for(int j=0;j<6;++j)
        {
            const float When=.047f+j*.029f;
            if(Old>=When || R.Time<When) continue;
            const FVector N=FRotator(0,j*137.5,0).Vector();
            if(R.Element==EElement::Arc)
            {
                const FVector End=P+N*Noise.FRandRange(213,463)+FVector(0,0,j%2?Noise.FRandRange(66,283):-38);
                Arc(P,End,2.35f);
                Event(EFireFX::Hex,End,FVector(0,0,31),C,.32f,109);
            }
            else if(R.Element==EElement::Heat)
            {
                Event(EFireFX::Flame,P+N*84,N*135+FVector(0,0,Noise.FRandRange(166,405)),
                    j%2?FLinearColor(1.f,.38f,.024f):C,Noise.FRandRange(.41f,.68f),235);
                Event(EFireFX::Billow,P+N*41,N*107+FVector(0,0,161),FLinearColor(.78f,.122f,.013f),.36f,212);
            }
            else
            {
                const FVector V=N*Noise.FRandRange(255,442)+FVector(0,0,Noise.FRandRange(333,546));
                Event(EFireFX::Splash,P+N*42,V,C,.69f,163);
                Event(EFireFX::Acid,P,N*182+FVector(0,0,104),C*.64f,.6f,146);
            }
        }
        if(Old<.235f && R.Time>=.235f)
        {
            const bool Fire=R.Element==EElement::Heat;
            const FLinearColor Ash=Fire?FLinearColor(.091f,.051f,.037f):C*.18f;
            for(int i=0;i<(Fire?5:3);++i)
            {
                const FVector Dir2D=FRotator(0,144*i,0).Vector();
                Event(EFireFX::Billow,P+Dir2D*87,Dir2D*84+FVector(0,0,Noise.FRandRange(83,189)),
                    Ash,Noise.FRandRange(.66f,1.32f),Fire?241:178);
            }
        }
        if(R.Time>=1.53f)
        {
            for(auto* Shard:R.Shards) Shard->DestroyComponent();
            Ruptures.RemoveAtSwap(k);
            continue;
        }
        for(int j=0;j<6;++j)
        {
            auto* M=R.Shards[j];
            FVector& V=R.Velocity[j];
            V.Z-=1104*dt;
            FVector Q=M->GetComponentLocation()+V*dt;
            if(Q.Z<R.Floor.Z+9)
            {
                Q.Z=R.Floor.Z+9;
                V*=.51; V.Z*=-.62;
            }
            M->SetWorldLocation(Q);
            M->AddLocalRotation(FRotator(389*dt,146*dt,(j%2?613:-475)*dt));
            if(R.Time>1.18f) M->SetWorldScale3D(FVector((1.53f-R.Time)/.35f));
        }
    }
}
