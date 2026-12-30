#include "FirstShift.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

void ADockRunner::Hush(FDroneState& E)
{
    if(auto* Alarm=E.Warning.Get()) Alarm->FadeOut(.034f,0);
    E.Warning.Reset();
}

UAudioComponent* ADockRunner::Cue(int Index,float Gain,FVector At)
{
    if(Volume()<=0 || !bDeskReady || !Cues.IsValidIndex(Index-1) || !Cues[Index-1]) return nullptr;
    const double Now=FPlatformTime::Seconds();
    const float Gap=DockMix::Gap(Index);
    if(Gap>0 && Now<RetryAt[Index]) return nullptr;
    RetryAt[Index]=Now+Gap;
    const bool Local=At.IsNearlyZero();
    const bool Protected=DockMix::Priority(Index);
    const float Pitch=DockMix::FixedPitch(Index)?1.f:SoundNoise.FRandRange(.963f,1.039f);
    // One visibility test per distant one-shot. Never muffle the player's own actions.
    const FVector From=View();
    const bool Occluded=!Local && FVector::DistSquared(From,At)>250.*250. &&
        !Clear(From,At+(From-At).GetSafeNormal()*19.);
    if(Occluded) Gain*=Protected?.91f:.62f;
    const float Hold=DockMix::Protect(Index);
    const float Level=Gain*DockMix::Gain(Index,RadioLeft>0,DockMix::Envelope(WarningHold));
    UAudioComponent* A=Local
        ? UGameplayStatics::SpawnSound2D(this,Cues[Index-1],Volume()*Level,Pitch)
        : UGameplayStatics::SpawnSoundAtLocation(this,Cues[Index-1],At,FRotator::ZeroRotator,Volume()*Level,Pitch,0,Attenuation);
    if(A)
    {
        if(Local && (bReadout || (Index>=DockSFX::PackOpen && Index<=DockSFX::PackClose))) A->SetUISound(true);
        if(Occluded)
        {
            A->SetLowPassFilterEnabled(true);
            A->SetLowPassFilterFrequency(Protected?6500.f:2350.f);
        }
        if(Hold>0) WarningHold=FMath::Max(WarningHold,Hold+.22f);
        PlayingCues.Add(FDockVoice{A,Index,Gain,Level});
    }
    return A;
}

void ADockRunner::StepSound(float dt)
{
    const FVector P=GetActorLocation();
    WarningHold=FMath::Max(0.f,WarningHold-dt);
    const float FocusMix=DockMix::Envelope(WarningHold);
    if(IsValid(Radio)) Radio->SetVolumeMultiplier(VoiceLevel()*DockMix::Voice(bMuted,FocusMix));
    PlayingCues.RemoveAllSwap([](const FDockVoice& V){ return !V.Component.IsValid(); });
    for(auto& V:PlayingCues)
    {
        const float Target=V.Base*DockMix::Gain(V.Index,RadioLeft>0,FocusMix);
        if(dt>0 && FMath::Abs(Target-V.Level)<.002f) continue;
        V.Level=FMath::FInterpTo(V.Level,Target,dt,Target<V.Level?44.f:10.f);
        V.Component->SetVolumeMultiplier(Volume()*V.Level);
    }
    const float Quiet=Hurt>.05f || LastShot<.38f || RadioLeft>0 || Offline>0 || FocusMix>.01f ? .46f:1.f;
    AmbienceMix=FMath::FInterpTo(AmbienceMix,Quiet,dt,Quiet<AmbienceMix?18.f:2.65f);
    const float Bed=Volume()*AmbienceMix;
    const float Surfacing=FMath::Clamp((FinishTime-.32f)*1.65f,0.f,1.f);
    if(IsValid(OutfallLoop)) OutfallLoop->SetVolumeMultiplier(.38f*Bed*FMath::Max(0.f,1.f-2.5f*FinishTime));
    if(IsValid(Ambience)) Ambience->SetVolumeMultiplier((.26f+.19f*Surfacing)*Bed);
    if(IsValid(Water))
    {
        // Follow the nearest point of the waterfront, never the camera yaw.
        const auto Shore=DockMix::NearestWater(P.X,P.Y);
        Water->SetWorldLocation(FVector(Shore.X,Shore.Y,-63));
        Water->SetVolumeMultiplier(FMath::Lerp(.20f+.65f*Shore.Edge,1.f,Surfacing)*Bed);
    }
    if(IsValid(Workshop))
    {
        Workshop->SetWorldLocation(P.X<0?FVector(-9705,-740,325):FVector(520,-590,219));
        const float Shed=P.X<0 && Fixtures[Terminal+1].Used?0.f:FMath::Clamp(float((2710.-P.X)/1160.),0.f,1.f);
        Workshop->SetVolumeMultiplier((.03f+.82f*Shed)*Bed);
    }
    if(FinishTime>0 || Offline>0) return;
    if((NextClank-=dt)<=0 && Quiet==1.f)
    {
        NextClank=SoundNoise.FRandRange(6.8f,12.4f);
        const int Beat=HarborBeat++%4;
        if(P.X<0 && Beat==0) Cue(P.X< -4600?DockSFX::Tarp:DockSFX::Chains,.63f,FVector(P.X+460,-640,518));
        else if(P.X<0 && Beat==2) Cue(P.X< -8320?DockSFX::CoilDrop:P.X< -3930?DockSFX::Valve:DockSFX::Winch,.4f,FVector(P.X+237,-1241,221));
        else if(P.X<2120 && Beat==0) Cue(DockSFX::Tarp,.63f,FVector(720,-417,527));
        else if(Beat==0) Cue(DockSFX::Chains,.42f,FVector(3790,280,500));
        else if(Beat==1) Cue(DockSFX::Gulls,.33f,FVector(P.X+657,1720,1210));
        else if(Beat==2) Cue(DockSFX::Valve,.46f,FVector(P.X<3000?1600:4900,-443,178));
        else Cue(DockSFX::Pilings,.55f,FVector(P.X-329,608,-52));
    }
    const float Speed=GetVelocity().Size2D();
    if(!GetCharacterMovement()->IsMovingOnGround() || Speed<63 || !Playing())
    {
        Stride=0;
        return;
    }
    const float Length=bIsCrouched?109.f:bSprint?171.f:147.f;
    Stride+=Speed*dt;
    if(Stride<Length) return;
    Stride-=Length;
    const bool Deck=DockMix::Grating(P.X,P.Y) || Quay::Grating(P.X,P.Y);
    FootVariant^=1;
    Cue((Deck?DockSFX::Grate:DockSFX::Gravel)+FootVariant,bIsCrouched?.19f:bAim?.28f:bSprint?.62f:.46f);
}
