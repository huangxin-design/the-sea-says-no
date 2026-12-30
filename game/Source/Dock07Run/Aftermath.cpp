#include "Aftermath.h"
#include "WeaponFX.h"
#include "FirstShift.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

static void PosePiece(FBlastPiece& F,bool GunFX)
{
    if(F.Age<0 || F.Age>=F.Life){ F.Mesh->SetVisibility(false); return; }
    const float T=F.Age/F.Life;
    const float Wide=F.Chip?FMath::Min(1.f,(1-T)*5):GunFX && T<.22f?1.f:DockAfter::Width(T);
    const float Long=F.Chip?Wide:FMath::Min(1.f,(1-T)*3.8f);
    const FQuat Turn=F.Frame*FQuat(FVector::UpVector,F.Spin*F.Age);
    FVector P=F.Start+F.Velocity*F.Age;
    if(F.Chip) P.Z-=516*F.Age*F.Age;
    F.Mesh->SetWorldTransform(FTransform(Turn,P,F.Scale*FVector(Wide,Wide,Long)));
    F.Mesh->SetVisibility(true);
}

void ADockRunner::Stroke(FName Key,const FVector& P,const FVector& Axis,FVector Scale,float Life,
                         float Delay,FVector Velocity,float Spin,float Roll,bool GunFX)
{
    auto& Pool=GunFX?GunPieces:BlastPieces;
    auto* F=Pool.FindByPredicate([](const FBlastPiece& W){ return W.Age>=W.Life; });
    if(!F)
    {
        if(Pool.Num()>=(GunFX?DockForge::MaxArt:DockAfter::Limit)) return;
        F=&Pool.AddDefaulted_GetRef();
        F->Mesh=Part(Key);
    }
    else F->Mesh->SetStaticMesh(Meshes.FindRef(Key));
    F->Age=-Delay;
    F->Life=Life;
    F->Frame=FRotationMatrix::MakeFromZ(Axis.IsNearlyZero()?FVector::UpVector:Axis).ToQuat()*
        FQuat(FVector::UpVector,Roll);
    F->Start=P;
    F->Velocity=Velocity;
    F->Scale=Scale;
    F->Spin=Spin;
    F->Chip=Key==TEXT("X_Chip");
    PosePiece(*F,GunFX);
}

void ADockRunner::BurstArt(EDockBlast Style,const FVector& P,float Power,const FVector& Axis)
{
    // Keep opaque cores out of the lens. Gameplay radii and ground markers never shrink.
    const float Size=Power*FMath::Clamp(float(FVector::Distance(View(),P)/245.),.36f,1.f);
    const FVector N=Axis.IsNearlyZero()?FVector::UpVector:Axis.GetSafeNormal();
    const FQuat Align=FRotationMatrix::MakeFromZ(N).ToQuat();
    const float Offset=Noise.FRandRange(0,2*PI);
    int Step=0;
    for(const auto& Layer:DockBlasts[int(Style)])
    {
        const FName Key(Layer.Key);
        const FVector D=Key==TEXT("X_Soot")?(N+FVector(0,0,1.8)).GetSafeNormal():N;
        Stroke(Key,P+N*3,D,FVector(Layer.Width,Layer.Width,Layer.Height)*Size,Layer.Life,Layer.Delay,
               D*Layer.Speed*Size,Layer.Spin,Offset+2.4f*Step++);
    }
    if(Style==EDockBlast::Fire || Style==EDockBlast::Shred)
    {
        FHitResult Ground;
        const FVector Top=P+N*6;
        if(TraceWorld(Top,Top-FVector(0,0,175),Ground) && Ground.ImpactNormal.Z>.68)
            Stroke(TEXT("X_Grit"),Ground.ImpactPoint+FVector(0,0,3),Ground.ImpactNormal,FVector(3.81,3.81,1.17)*Size,
                   .41f,.054f,FVector(0,0,28),.37f,Offset);
    }
    const int Count=Style==EDockBlast::Shred?9:Style==EDockBlast::Arc?3:6;
    for(int j=0;j<Count;++j)
    {
        const float A=Offset+2*PI*j/Count;
        const FVector Radial=Align.RotateVector(FVector(FMath::Cos(A),FMath::Sin(A),0));
        const FVector Out=Radial*Noise.FRandRange(167,384)+N*Noise.FRandRange(127,384)+FVector(0,0,127);
        if(Style==EDockBlast::Ice || Style==EDockBlast::Acid)
        {
            const FLinearColor Tint=Style==EDockBlast::Ice?FLinearColor(.05f,.57f,1):FLinearColor(.36f,.91f,.034f);
            Event(EFireFX::Chip,P+N*5,Out*Size,Tint,.37f,2.63f*Size);
        }
        else Stroke(TEXT("X_Chip"),P+N*4,Out,FVector(Noise.FRandRange(.54,1.13)*Size),
                    Noise.FRandRange(.32f,.58f),.009f*j,Out*Size,Noise.FRandRange(-19,19),A);
    }
}

FName ADockRunner::ScrapModel(int Model)
{
    static const FName Scrap[]={TEXT("X_WasteScout"),TEXT("X_WasteHeavy"),TEXT("X_WasteRay"),TEXT("X_WasteSpire"),
        TEXT("X_WasteMill"),TEXT("X_WasteGuard"),TEXT("X_WasteSpider"),TEXT("X_WasteMedic")};
    return Scrap[Model];
}

void ADockRunner::DropScrap(FName Key,const FVector& Origin,const FVector& At,bool Brood)
{
    // Search outwards from the reward. A missed ledge should never leave a floating prop.
    const float Scale=Brood?.63f:1.f;
    FVector Site,Normal;
    bool Found=false;
    for(int j=0;j<16 && !Found;++j)
    {
        const double A=2.39996*(Waste.Num()+ShellSlot+j);
        const FVector P=At+FVector(FMath::Cos(A),FMath::Sin(A),0)*(j<8?98.:151.);
        FHitResult Floor,Wall;
        if(!TraceWorld(P+FVector(0,0,47),P-FVector(0,0,158),Floor) || Floor.ImpactNormal.Z<.81f) continue;
        Site=Floor.ImpactPoint;
        if(Site.Z<-45 || (Site.X>=0 && (Site.Y>525 || Site.Y<-1260 || Site.X<20 || Site.X>8340))) continue;
        if(Site.X<0 && (!Quay::Inside(Site.X,Site.Y,Site.Z) || Quay::Pit(Site.X,Site.Y))) continue;
        Normal=Floor.ImpactNormal;
        const FVector Test=Site+Normal*(24*Scale);
        if(TraceWorld(Test,Test+Normal*4,Wall,nullptr,21*Scale)) continue;
        if(!Clear(At+FVector(0,0,14),Test)) continue;
        bool Busy=false;
        for(const auto& D:Drops) if(!D.Collected && FVector::Dist2D(Site,D.Destination)<80){ Busy=true; break; }
        if(Busy) continue;
        for(const auto& F:Fixtures) if(!F.Used && FVector::Dist2D(Site,F.Position)<99){ Busy=true; break; }
        if(Busy) continue;
        for(const auto& W:Waste) if(FVector::Dist2D(Site,W.Landing)<68){ Busy=true; break; }
        if(Busy) continue;
        for(const auto& W:Shells) if(W.Mesh && FVector::Dist2D(Site,W.Landing)<53){ Busy=true; break; }
        if(Busy) continue;
        Found=true;
        for(int k=0;k<4;++k)
        {
            const FVector Edge=Test+FVector(k==0?1:k==1?-1:0,k==2?1:k==3?-1:0,0)*(26*Scale);
            if(!TraceWorld(Edge,Edge-FVector(0,0,48),Wall) || FMath::Abs(Wall.ImpactPoint.Z-Site.Z)>17)
            {
                Found=false;
                break;
            }
        }
    }
    if(!Found || (!Brood && Waste.Num()>=DockPatrolCount)) return;
    auto& W=Brood?Shells[ShellSlot]:Waste.AddDefaulted_GetRef();
    if(Brood) ShellSlot=(ShellSlot+1)%DockAfter::BroodLimit;
    if(!W.Mesh) W.Mesh=Part(Key);
    if(!Brood)
    {
        W.Battery=Part(TEXT("E_DryCell"));
        W.Battery->SetVisibility(false);
    }
    W.Mesh->SetVisibility(false);
    W.Mesh->SetWorldScale3D(FVector(Scale));
    W.Age=Brood?0.f:-.18f;
    W.Origin=Origin;
    W.Contact=Key==TEXT("X_WasteScout") || Key==TEXT("X_WasteMedic")?DockSFX::Glass:
        Brood?DockSFX::PodDrop:Key==TEXT("X_WasteMill") || Key==TEXT("X_WasteSpider")?
        DockSFX::CoilDrop:DockSFX::Plate;
    W.Rest=FRotationMatrix::MakeFromZ(Normal).ToQuat()*FQuat(FVector::UpVector,Noise.FRandRange(-PI,PI));
    W.Landing=Site+Normal*.72;
}

void ADockRunner::StepAftermath(float dt)
{
    for(auto* Pool:{&BlastPieces,&GunPieces}) for(auto& F:*Pool)
    {
        if(F.Age>=F.Life) continue;
        F.Age+=dt;
        PosePiece(F,Pool==&GunPieces);
    }
    auto Land=[this,dt](FWastePile& W)
    {
        constexpr float Fall=.61f;
        if(!W.Mesh || W.Age>=Fall) return;
        W.Age+=dt;
        if(W.Age<0) return;
        if(W.Contact && W.Age>=Fall*.78f)
        {
            Cue(W.Contact,.61f,W.Landing);
            W.Contact=0;
        }
        const float T=FMath::Min(1.f,W.Age/Fall);
        const float U=FMath::Min(1.f,T/.78f);
        FVector P=FMath::Lerp(W.Origin,W.Landing,U*U);
        P.Z+=DockAfter::Drop(T);
        W.Mesh->SetWorldLocationAndRotation(P,W.Rest*FQuat(FVector::RightVector,3.92*(1-U)));
        W.Mesh->SetVisibility(true);
    };
    for(auto& W:Waste) Land(W);
    for(auto& W:Shells) Land(W);
}