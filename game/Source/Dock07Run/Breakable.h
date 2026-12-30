#pragma once
#include "CoreMinimal.h"

class AActor;
class UStaticMeshComponent;

struct FDockPanel
{
    static constexpr float Strength=68.f;
    static constexpr int Count=6;
    FVector Scale=FVector::OneVector;
    AActor* Stop=nullptr;
    UStaticMeshComponent* Frame=nullptr;
    UStaticMeshComponent* Shutter=nullptr;

    struct FTile
    {
        UStaticMeshComponent* Skin=nullptr;
        UStaticMeshComponent* Stencil=nullptr;
        FVector Velocity=FVector::ZeroVector;
        float Age=0;
    };
    FTile Tiles[Count];
    float HP=Strength;
};
