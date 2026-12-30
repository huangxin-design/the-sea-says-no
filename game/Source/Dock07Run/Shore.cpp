#include "FirstShift.h"
#include "Components/StaticMeshComponent.h"

// Only intact batteries from patrol wreckage are eligible. A shell or a gun never earns a second credit.
void ADockRunner::StepCells(float dt)
{
    NearCell=false;
    Receipt=FMath::Max(0.f,Receipt-dt);
    const FVector Here=GetActorLocation();
    int Collected=0;
    for(auto& W:Waste)
    {
        if(!W.Battery || W.Age<.61f) continue;
        const FVector Origin=W.Landing+FVector(0,0,39+3*FMath::Sin(3*Age+W.Landing.X));
        auto* Battery=W.Battery;
        if(W.Pull<=0)
        {
            Battery->SetWorldLocationAndRotation(Origin,FRotator(16,Age*82,8));
            Battery->SetVisibility(true);
            const double Dist=FVector::Dist2D(Here,Origin);
            if(Dist>425 || FMath::Abs(Here.Z-Origin.Z)>116 || !Clear(Here,Origin)) continue;
            if(Dist>275)
            {
                if((Returned<3 || Gun().Reserve<Gun().Gun.MagSize) && FVector::DotProduct(Dir(),(Origin-View()).GetSafeNormal())>.65) NearCell=true;
                continue;
            }
            ++Collected;
        }
        W.Pull=FMath::Min(1.f,W.Pull+dt/.34f);
        if(W.Pull>=1)
        {
            Battery->DestroyComponent();
            W.Battery=nullptr;
            continue;
        }
        const float T=W.Pull*W.Pull;
        const FVector Receiver=View()+Dir()*52-GetControlRotation().RotateVector(FVector(0,36,39));
        FVector P=FMath::Lerp(Origin,Receiver,T);
        P.Z+=24*FMath::Sin(PI*T);
        Battery->SetWorldLocationAndRotation(P,FRotator(16+T*230,Age*82,8));
        Battery->SetWorldScale3D(FVector(1-.93*T));
    }
    if(!Collected) return;
    Returned+=Collected;
    const int Before=Cell.Level;
    GrantCharge(8*Collected);
    LastCharge=Cell.Level-Before;
    const int RoundsBefore=Gun().Reserve;
    const auto& Other=Pack.Belt[1-EquippedSlot];
    const int BeforeOther=Other.Reserve;
    for(int i=0;i<Collected;++i) Pack.ReturnCell(EquippedSlot);
    if(Other.Reserve>BeforeOther)
    {
        SpareSlot=1-EquippedSlot;
        SpareAmmo=Other.Reserve-BeforeOther;
        SpareTime=1.65f;
    }
    LastAmmo=Gun().Reserve-RoundsBefore;
    Receipt=1.76f;
    Cue(DockSFX::ClipOut,.56f);
}

static FVector NetSeat(int Index)
{
    return FVector(7745+155*Index,888+14*Index,-146);
}

void ADockRunner::RigShore()
{
    Part(TEXT("E_Stencil"))->SetWorldLocation(FVector::ZeroVector);
    auto* Pipe=Part(TEXT("E_Outfall"));
    Pipe->SetWorldLocation(FVector(8360,639,-23));
    Pipe->SetCastShadow(true);
    Effluent=Part(TEXT("E_Runoff"));
    Effluent->SetWorldLocation(FVector(8288,939,94));
    for(int i=0;i<3;++i)
    {
        Part(TEXT("E_Net"))->SetWorldLocation(NetSeat(i));
        Gates[i]=Part(TEXT("E_Hatch"));
        Gates[i]->SetWorldLocation(NetSeat(i));
        Shoal[i]=Part(TEXT("E_Mackerel"));
        Shoal[i]->SetVisibility(false);
    }
}

void ADockRunner::StepShore(float dt)
{
    if(Effluent)
    {
        const float Volume=FMath::Max(0.f,1-FinishTime/.56f);
        if(Volume>0)
        {
            const float K=Volume*(.96f+.052f*FMath::Sin(15.6f*Age));
            Effluent->SetWorldScale3D(FVector(K,K,1));
            Effluent->SetWorldLocation(FVector(8288,939,94-254*(1-Volume)*(1-Volume)));
        }
        else
        {
            Effluent->DestroyComponent(); Effluent=nullptr;
            Cue(DockSFX::Wash,.74f,FVector(8288,939,-142));
        }
    }
    if(Offline>0 || FinishTime>0)
    {
        for(auto& W:Waste) if(W.Battery && W.Pull>0)
        {
            W.Battery->DestroyComponent(); W.Battery=nullptr;
        }
    }
    if(FinishTime<=0 || FinishTime>=3.1f) return;
    // A short parabolic breach. The shoal emerges below the intact water mesh at -147 cm.
    for(int i=0;i<FMath::Min(3,Returned);++i)
    {
        const float T=FinishTime-.62f-.345f*i;
        const float Open=FMath::Clamp(1.f+T/.38f,0.f,1.f);
        Gates[i]->SetWorldLocation(NetSeat(i)+FVector(0,-131*Open,0));
        if(T<=0) continue;
        const float U=T/1.48f;
        const FVector Start=NetSeat(i)-FVector(0,0,30);
        const FVector Drift(-288-90*i,-75,0);
        if(T>=.22f && FreedFish==i) ++FreedFish;
        auto* Fish=Shoal[i];
        if(U>=1)
        {
            Fish->SetVisibility(false);
            if(T-dt<1.48f)
            {
                const FVector Impact=Start+Drift+FVector(0,0,34);
                Event(EFireFX::Splash,Impact,FVector(0,0,302),FLinearColor(.45f,.82f,.85f),.42f,106);
                if(!i) Cue(DockSFX::Wash,.55f,Impact);
            }
            continue;
        }
        const FVector P=Start+Drift*U+FVector(0,0,490*T*(1.48f-T));
        FRotator R=(Drift/1.48+FVector(0,0,490*(1.48-2*T))).Rotation();
        R.Roll=18*FMath::Sin(U*PI*2);
        Fish->SetWorldLocationAndRotation(P,R);
        Fish->SetWorldScale3D(FVector(1.-.12*i));
        Fish->SetVisibility(true);
    }
}
