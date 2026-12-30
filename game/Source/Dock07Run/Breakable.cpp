#include "Breakable.h"
#include "FirstShift.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace DockBreach
{
    const FVector Half(15,105,107);
    const FVector FrameScale(.74,.61,.962);
    const FVector ShutterScale(.992,1.90,1);
    const FVector TileScale(.8,1.84,1.5);
    constexpr int Peeled(float HP)
    {
        return HP<=0 ? FDockPanel::Count : HP>=FDockPanel::Strength ? 0 :
            1+int((FDockPanel::Strength-HP)*4/FDockPanel::Strength);
    }
    static_assert(Peeled(46)==2 && Peeled(24)==3 && Peeled(2)==4 && Peeled(32)==3);
    static_assert(Peeled(68)==0 && Peeled(49)==2 && Peeled(30)==3 && Peeled(11)==4 && Peeled(0)==6);
}

void ADockRunner::RigPanels()
{
    // Catwalk, workshop bypass and a low barricade facing the first CRT.
    const FVector Centers[]={FVector(2775,-700,307),FVector(4816,-244,107),FVector(605,160,74.9)};
    static_assert(UE_ARRAY_COUNT(Centers)==UE_ARRAY_COUNT(Panels));
    for(int i=0;i<int(UE_ARRAY_COUNT(Panels));++i)
    {
        auto& W=Panels[i];
        const FRotator Face(0,i?0:90,0);
        const FVector Center=Centers[i];
        W.Scale=FVector(1,1,i==2?.70:1.);
        // Combat traces ignore this character and every component it owns.
        W.Stop=GetWorld()->SpawnActor<AActor>();
        auto* Block=NewObject<UBoxComponent>(W.Stop);
        W.Stop->SetRootComponent(Block);
        W.Stop->AddInstanceComponent(Block);
        Block->InitBoxExtent(DockBreach::Half*W.Scale);
        Block->SetWorldLocationAndRotation(Center,Face);
        Block->SetGenerateOverlapEvents(false);
        Block->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Block->SetCollisionResponseToAllChannels(ECR_Ignore);
        Block->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Block->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Block->SetCanEverAffectNavigation(false);
        Block->RegisterComponent();

        W.Frame=Part(TEXT("Ward"));
        W.Frame->SetWorldLocationAndRotation(Center+Face.Vector()*3.5,Face);
        W.Frame->SetWorldScale3D(DockBreach::FrameScale*W.Scale);
        W.Frame->SetVectorParameterValueOnMaterials(TEXT("Coat"),FVector(1,.31,.018));
        W.Frame->SetCastShadow(true);
        W.Shutter=Part(TEXT("Lift"));
        W.Shutter->SetWorldLocationAndRotation(Center+Face.Vector()*7.5,FRotator(90,Face.Yaw,0));
        // After the quarter turn the shutter's local X is vertical.
        W.Shutter->SetWorldScale3D(DockBreach::ShutterScale*FVector(W.Scale.Z,1,1));
        W.Shutter->SetVectorParameterValueOnMaterials(TEXT("Accent"),FVector(1,.18,.014));
        W.Shutter->SetCastShadow(true);
        for(int j=0;j<FDockPanel::Count;++j)
        {
            auto* Plate=Part(TEXT("Peel"));
            const FVector Local(-9.5,j%2?41.5:-41.5,3.5+(j/2-1)*61);
            Plate->SetWorldLocationAndRotation(Center+Face.RotateVector(Local*W.Scale),Face);
            Plate->SetWorldScale3D(DockBreach::TileScale*W.Scale);
            const FVector Paint=j==1 || j==4?FVector(.97,.42,.038):FVector(.62,.09,.027);
            Plate->SetVectorParameterValueOnMaterials(TEXT("Coat"),Paint);
            W.Tiles[j].Skin=Plate;
            if(i==2)
            {
                auto* Ink=Part(FName(*FString::Printf(TEXT("E_Skin%d"),j)));
                W.Tiles[j].Stencil=Ink;
                Ink->SetAbsolute(false,false,false);
                Ink->AttachToComponent(Plate,FAttachmentTransformRules::SnapToTargetIncludingScale);
            }
        }
    }
}

int ADockRunner::BreachIndex(const AActor* Actor) const
{
    if(Actor) for(int i=0;i<int(UE_ARRAY_COUNT(Panels));++i) if(Panels[i].Stop==Actor) return i;
    return -1;
}

void ADockRunner::HitPanel(int Id,float Damage,const FVector& P,bool Restoring)
{
    auto& W=Panels[Id];
    if(!W.Stop) return;
    const int Before=DockBreach::Peeled(W.HP);
    W.HP=FMath::Max(0.f,W.HP-Damage);
    const int Torn=DockBreach::Peeled(W.HP);
    const FVector Axis=W.Stop->GetActorForwardVector();
    const FVector Outward=FVector::DotProduct(P-W.Stop->GetActorLocation(),Axis)>0?Axis:-Axis;
    if(!Restoring) Event(EFireFX::Star,P,Outward*13,FLinearColor(1,.52f,.12f),.081f,36);
    if(Torn==Before) return;
    if(!Restoring) Cue(W.HP>0?DockSFX::Tear:DockSFX::Collapse,W.HP>0?.71f:.92f,P);
    for(int j=Before;j<Torn;++j)
    {
        FDockPanel::FTile* Closest=nullptr;
        double Best=0;
        for(auto& T:W.Tiles)
        {
            if(!T.Skin || T.Age>0) continue;
            const double D=FVector::DistSquared(P,T.Skin->GetComponentLocation());
            if(!Closest || D<Best){ Closest=&T; Best=D; }
        }
        if(!Closest) break;
        Closest->Age=.001f;
        Closest->Velocity=Outward*Noise.FRandRange(84,179)+Noise.VRand()*119+FVector(0,0,146);
    }
    if(W.HP>0) return;
    W.Stop->SetActorEnableCollision(false);
    W.Stop->Destroy(); W.Stop=nullptr;
    W.Frame->DestroyComponent(); W.Frame=nullptr;
    W.Shutter->DestroyComponent(); W.Shutter=nullptr;
    if(Restoring) return;
    Event(EFireFX::Billow,P,FVector(0,0,118),FLinearColor(.31f,.22f,.15f),.58f,186);
    for(int j=0;j<9;++j)
        Event(EFireFX::Fracture,P,Noise.VRand()*364+FVector(0,0,142),FLinearColor(.43f,.22f,.085f),.43f,33);
}

void ADockRunner::BlastPanels(const FVector& P,float Radius)
{
    for(int i=0;i<int(UE_ARRAY_COUNT(Panels));++i)
    {
        auto& W=Panels[i];
        if(!W.Stop) continue;
        const FTransform& T=W.Stop->GetActorTransform();
        const FVector Extent=DockBreach::Half*W.Scale;
        const FVector Q=T.TransformPosition(T.InverseTransformPosition(P).BoundToBox(-Extent,Extent));
        if(FVector::DistSquared(P,Q)<Radius*Radius && Clear(P,Q,W.Stop))
            HitPanel(i,FDockPanel::Strength,Q);
    }
}

void ADockRunner::StepPanels(float dt)
{
    for(auto& W:Panels) for(auto& Tile:W.Tiles)
    {
        if(!Tile.Skin || Tile.Age<=0) continue;
        Tile.Age+=dt;
        if(Tile.Age>=1.28f)
        {
            if(Tile.Stencil){ Tile.Stencil->DestroyComponent(); Tile.Stencil=nullptr; }
            Tile.Skin->DestroyComponent(); Tile.Skin=nullptr; continue;
        }
        Tile.Velocity.Z-=980*dt;
        const FVector From=Tile.Skin->GetComponentLocation();
        FVector To=From+Tile.Velocity*dt;
        FHitResult Hit;
        if(TraceWorld(From,To,Hit,W.Stop,9))
        {
            To=Hit.Location+Hit.Normal;
            Tile.Velocity=Tile.Velocity.MirrorByVector(Hit.Normal)*.32;
        }
        Tile.Skin->SetWorldLocation(To);
        Tile.Skin->AddLocalRotation(FRotator(407*dt,283*dt,196*dt));
        Tile.Skin->SetWorldScale3D(DockBreach::TileScale*W.Scale*FMath::Min(1.f,(1.28f-Tile.Age)*2.3f));
    }
}
