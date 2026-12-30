#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "Order.h"
#include "Interaction.h"
#include "Ballistics.h"
#include "Breakwater.h"
#include "Tide.h"
#include "Aftermath.h"
#include "Hardpoints.h"
#include "Impulse.h"
#include "Sheets.h"
#include "FireHUD.h"
#include "Breakable.h"
#include "EnemyShot.h"
#include "FieldRepair.h"
#include "SpiderRoute.h"
#include "SpiderFuse.h"
#include "HitResponse.h"
#include "DockMix.h"
#include "Rigging.h"
#include "Dispatch.h"
#include "FirstShift.generated.h"

class UCameraComponent;
class UPointLightComponent;
class USoundBase;
class UAudioComponent;
class USoundAttenuation;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTexture2D;
class UBoxComponent;

UCLASS()
class AFirstShift : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFirstShift();
};

enum class EPortCall : uint8 { Welcome, Salvage, Squad, Hoist, Arrival, Brood, Fury, Release, Rebuilt, Lift, Boundary, Deposit, Parcel, Listen,
    Glass, Sample, Fish, Cable, Gate, Pipe, Shell, City };
enum class EDockFixture : uint8 { Supply, Locker, Capacitor, Control };
enum class EFireFX : uint8 { Trail, Chip, Flash, Mark, Case, Flame, Fracture, Smoke, Hex, Acid, Star, Sear, Plume, Burst, Billow, Splash, Scorch, Spokes };
enum class EContact : uint8 { Shell, Weak, Rotor, Shield, Armor, Break, Overload, Chain, Burn, Acid, Block };

struct FDeckLock
{
    FVector Point=FVector::ZeroVector;
    UStaticMeshComponent* Ring=nullptr;
    UStaticMeshComponent* Payload=nullptr;
    bool Deployed=false;
    int PulseStep=-1;
    float Left=0, Fuse=0;
    bool Counter=false;
};

struct FFixture
{
    AActor* Owner=nullptr;
    FVector Position=FVector::ZeroVector;
    EDockFixture Kind=EDockFixture::Supply;
    float Cooldown=0;
    int Index=0;
    bool Used=false;
    EElement Element=EElement::Kinetic;
    UStaticMeshComponent* Drum=nullptr;
    float Chain=0;
};

struct FCanRupture
{
    FVector Center=FVector::ZeroVector, Floor=FVector::ZeroVector;
    EElement Element=EElement::Heat;
    float Time=0;
    UPointLightComponent* Light=nullptr;
    UStaticMeshComponent* Shards[6]={};
    FVector Velocity[6]={};
};

struct FLooseGear
{
    EDockLoot Kind=EDockLoot::Ammo;
    FDockWeapon Weapon;
    FVector Origin=FVector::ZeroVector, Destination=FVector::ZeroVector;
    UStaticMeshComponent* Mesh=nullptr;
    UStaticMeshComponent* Beam=nullptr;
    float Life=0;
    bool Collected=false, Counted=false;
};

struct FDockVoice
{
    TWeakObjectPtr<UAudioComponent> Component;
    int Index;
    float Base, Level;
};

struct FLineRig
{
    UStaticMeshComponent* Segments[DockLine::Maximum]={};
    UStaticMeshComponent* Outlet=nullptr;
    UStaticMeshComponent* Head=nullptr;
    UStaticMeshComponent* Eye=nullptr;
    UStaticMeshComponent* Grips[2]={};
    TWeakObjectPtr<UAudioComponent> Motor;
    FVector Root{}, End{};
    int Shown=0;
    float Rewind=0, DrumAngle=0;
    bool Out=false, Captured=false;
};

struct FHitRig
{
    DockHit::FMotion Motion;
    DockHit::FThrow Flight;
    FRotator Aim=FRotator::ZeroRotator;
    FVector Scorch=FVector::ZeroVector,Fault=FVector::ZeroVector;
    UStaticMeshComponent* Fire=nullptr;
    float SmokeIn=0,ArcIn=0;
    bool Ember=false;
    FRotator Offset(float Mass) const
    {
        const auto P=Motion.Pose(Mass);
        const float Curl=Flight.Tuck();
        return FRotator(P.Pitch-27*Curl,P.Yaw,P.Roll+Motion.Side*21*Curl);
    }
};

struct FDroneState
{
    FHitRig Hit;
    FDockDefense Armor;
    FResidue Residue;
    EBot Model=EBot::Scout;
    UStaticMeshComponent* Hull=nullptr;
    UStaticMeshComponent* Rotors[2]={};
    UStaticMeshComponent* Charge=nullptr;
    UBoxComponent* Lock=nullptr;
    USceneComponent* Mount=nullptr;
    FTransform Assembly=FTransform::Identity;
    FVector Home=FVector::ZeroVector, Pos=FVector::ZeroVector, Viewpoint=FVector::ZeroVector;
    FRotator Facing=FRotator::ZeroRotator;
    bool Heavy=false, Alert=false, Anchored=false;
    float Phase=0, FireIn=0, Wind=0, WindMax=1, Stagger=0, Flinch=0;
    float Roll=0, Tilt=0, TrailTime=0, ContactIn=0;
    float DeadTime=0, Inbound=0;
    float Rally=0, MoveIn=0, Cruise=0;
    int Beat=0;
    bool Pressing=false;
    FVector NextPoint=FVector::ZeroVector;
    int Lane=0, Partner=-1;
    float AttackTime=0, AttackPulse=0, Recovery=0;
    uint8 Salvos=0;
    EDockPayload Payload=EDockPayload::Plain;
    UStaticMeshComponent* BackCell=nullptr;
    FVector AttackStart=FVector::ZeroVector;
    UStaticMeshComponent* Frame=nullptr;
    UStaticMeshComponent* Screen=nullptr;
    float Deploy=0, Leap=0, Drive=0;
    FLineRig Line;
    UStaticMeshComponent* Trim[2]={};
    FFieldRepair Repair;
    FSpiderRoute Route;
    FSpiderFuse Detonator;
    UStaticMeshComponent* BlastRing=nullptr;
    TWeakObjectPtr<UAudioComponent> Warning;
    TArray<UStaticMeshComponent*> Legs;
    UStaticMeshComponent* Jaws[2]={};
    UStaticMeshComponent* Mask=nullptr;
    FVector Takeoff=FVector::ZeroVector;
};

struct FShoreCrab
{
    FCrabClock Clock;
    FResidue Residue;
    FHitRig Hit;
    FSpiderRoute Route;
    FVector Start=FVector::ZeroVector, Beach=FVector::ZeroVector, Pos=FVector::ZeroVector;
    FRotator Facing=FRotator::ZeroRotator;
    float Run=0, Flash=0, ZapDelay=0;
    FLineRig Line;
    UStaticMeshComponent* Body=nullptr;
    UStaticMeshComponent* Pack=nullptr;
    UStaticMeshComponent* Jacket=nullptr;
    TWeakObjectPtr<UAudioComponent> FuseSound;
    UStaticMeshComponent* Area=nullptr;
    UStaticMeshComponent* Legs[12]={};
    FVector Battery() const {return Pos+FVector(0,0,31);}
};

struct FShotQuery
{
    int Enemy=-1, Device=-1, Crab=-1, Wall=-1;
    bool Mine=false;
    bool Crit=false, Blocking=false, Rotor=false, Deflected=false, Crane=false;
    double Distance=0;
    FVector Pos=FVector::ZeroVector, Normal=FVector::ZeroVector;
};

struct FMetalVolley
{
    FDockSalvo Shot;
    FMetalFlight Flight;
    FVector Eye=FVector::ZeroVector, Muzzle=FVector::ZeroVector;
    float AimAtFire=0;
    FVector Ray[FMetalFlight::MaxPellets]={};
    UStaticMeshComponent* Metal[FMetalFlight::MaxPellets]={};
};

struct FDockRound
{
    UStaticMeshComponent* Shape=nullptr;
    UStaticMeshComponent* Trail=nullptr;
    FVector P=FVector::ZeroVector, V=FVector::ZeroVector;
    float Seconds=0;
    bool EMP=false;
};

struct FBlastPiece
{
    UStaticMeshComponent* Mesh=nullptr;
    FVector Start=FVector::ZeroVector, Velocity=FVector::ZeroVector, Scale=FVector::OneVector;
    FQuat Frame=FQuat::Identity;
    float Age=0, Life=0, Spin=0;
    bool Chip=false;
};

struct FWastePile
{
    UStaticMeshComponent* Mesh=nullptr;
    FVector Origin=FVector::ZeroVector, Landing=FVector::ZeroVector;
    FQuat Rest=FQuat::Identity;
    float Age=0;
    int Contact=0, Model=0;
    UStaticMeshComponent* Battery=nullptr;
    float Pull=0;
};

struct FSurfaceDetail
{
    UStaticMeshComponent* Mesh=nullptr;
    float Left=0;
    double Size=0;
};

struct FLightTrace
{
    UStaticMeshComponent* Mesh=nullptr;
    UMaterialInstanceDynamic* Paint=nullptr;
    FVector Velocity=FVector::ZeroVector, Size=FVector::ZeroVector;
    float Left=0, Duration=0, Twist=0;
    bool Ink=false;
    int Bounces=0,ShellSound=0;
    FName ShellModel;
    EFireFX Style=EFireFX::Flash;
};

struct FHitNumber
{
    FVector P=FVector::ZeroVector;
    float Value=0, Left=0;
    int Element=0;
    bool Crit=false;
    EContact Contact=EContact::Shell;
    int Target=-1;
};

UCLASS()
class ADockRunner : public ACharacter
{
    GENERATED_BODY()
    friend class AShiftHUD;
public:
    ADockRunner();
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Tick(float Delta) override;
private:
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Weapon;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Magazine;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Attachment;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Sight;
    UPROPERTY() TObjectPtr<UMaterialInterface> SpiderPaint;
    UPROPERTY() TObjectPtr<UTexture2D> FieldTexture;
    UPROPERTY() TObjectPtr<UMaterialInterface> ToolMetal;
    UPROPERTY() TObjectPtr<UMaterialInterface> CellMetal;
    UPROPERTY() TObjectPtr<UMaterialInterface> ForgeMetal;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Support;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FiringHand;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PistolSlide;
    UPROPERTY() TObjectPtr<UPointLightComponent> FireLight;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> MuzzleFlash;
    float FlashLeft=0, FlashLife=0;
    FVector FlashSize=FVector::OneVector;
    UPROPERTY() TObjectPtr<UMaterialInterface> SignalMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> InkMaterial;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Stamps;
    UPROPERTY() TMap<FName,TObjectPtr<UStaticMesh>> Meshes;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> Cues;
    UPROPERTY() TObjectPtr<USoundBase> Surf;
    UPROPERTY() TObjectPtr<USoundAttenuation> Attenuation;
    UPROPERTY() TObjectPtr<UAudioComponent> Ambience;
    UPROPERTY() TObjectPtr<UAudioComponent> Water;
    UPROPERTY() TObjectPtr<UAudioComponent> Workshop;
    UPROPERTY() TObjectPtr<UAudioComponent> OutfallLoop;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> ShoreCalls;
    TArray<FDockVoice> PlayingCues;
    double RetryAt[DockSFX::LastCue+1]={};
    float WarningHold=0;
    int HarborBeat=0;
    float AmbienceMix=1, NextClank=5.2f, Stride=0;
    int FootVariant=0;
    void StepSound(float dt);
    void Hush(FDroneState& E);
    UPROPERTY() TObjectPtr<UAudioComponent> Radio;
    TOptional<EPortCall> PendingCall;
    FString Caption;
    int Heard=0;
    float RadioLeft=0, NextNotice=0;
    void Announce(EPortCall Call);
    void StepRadio(float Delta);

    FRandomStream RNG, LootRNG, Noise, SoundNoise;
    FDockPack Pack;
    FGunFeel Feel[DockSlots];
    FBreakwater Boss;
    FTide Tide;
    FDeckRetort Retort;
    FShoreCrab Crabs[FTide::MaxBrood];
    UStaticMeshComponent* Condenser=nullptr;
    UStaticMeshComponent* DangerRing=nullptr;
    UStaticMeshComponent* MineLegs=nullptr;
    UStaticMeshComponent* WaveEnds[16]={};
    FVector MineAt=FVector::ZeroVector, Detonation=FVector::ZeroVector;
    float LastSweepY=0, Chill=0;
    UStaticMeshComponent* Wings[2]={};
    UStaticMeshComponent* Aerials[2]={};
    UStaticMeshComponent* Stays[2]={};
    UStaticMeshComponent* Furnaces[2]={};
    UStaticMeshComponent* Cuff=nullptr;
    UStaticMeshComponent* Carcass=nullptr;
    UStaticMeshComponent* Crown=nullptr;
    float ShellOpen=0, RedHeat=0, ClawDrive=0;
    FSalvageCrane Hoist;
    UStaticMeshComponent* Magnet=nullptr;
    UStaticMeshComponent* Cable=nullptr;
    FDeckLock Zones[3], Pools[2];
    float AcidTick=0, EntryGap=0, WarnGap=0;
    FImpactReadback Loss;
    float PriorShield=65, PriorLife=100, HeartIn=0, ChipTime=0;
    FDockKit Kit;
    FRecycler Cell;
    float VolleyIn=0;
    int Volley=0;
    bool bCircuitPage=false;
    TArray<FDroneState> Drones;
    FDockPanel Panels[3];
    TArray<FEnemyShot> EnemyShots;
    TArray<FMetalVolley> MetalShots;
    TArray<FLooseGear> Drops;
    TArray<FFixture> Fixtures;
    TArray<FDockRound> Rounds;
    TArray<FLightTrace> Effects;
    TArray<FBlastPiece> BlastPieces, GunPieces;
    TArray<FWastePile> Waste;
    FWastePile Shells[DockAfter::BroodLimit];
    int ShellSlot=0;
    int Returned=0, LastCharge=0, LastAmmo=0, RecycledGuns=0, FreedFish=0;
    float Receipt=0, SpareTime=0;
    int SpareAmmo=0, SpareSlot=0;
    void RecoverRounds(int Magazines);
    bool NearCell=false;
    UStaticMeshComponent* Effluent=nullptr;
    UStaticMeshComponent* Shoal[3]={};
    UStaticMeshComponent* Gates[3]={};
    UStaticMeshComponent* WaveTiles[8]={};
    TArray<FCanRupture> Ruptures;
    TArray<FHitNumber> Numbers;
    AActor* Carrier=nullptr;
    FTransform CarrierHome=FTransform::Identity;
    USceneComponent* Claws[2]={};
    USceneComponent* Eyes[2]={};
    FRotator EyeRest[2]={};

    FShotQuery Focus;
    int EquippedSlot=0, Current=0, AimDrop=-1, Salvaging=-1, AimFixture=-1, Terminal=-1;
    int Kills=0, Looted=0, Deaths=0, Checkpoint=4;
    int Selection=0;
    float AidDelay=0, PlateBreak=0, Deny=0, ShoutTime=0;
    float LastShot=1, Landing=0, AirTime=0, GripYaw=0, GripPitch=0;
    int BurstIndex=0;
    DockHammer::FState Recoil;
    void Tune();
    bool bHoldTab=false;
    FPauseChoice PauseChoice;
    EContact LastContact=EContact::Shell;
    FString PackNotice;
    float Age=0, Walk=0, ADS=0, Bloom=0, Kick=0, Sensitivity=1;
    float FireDelay=0, Loading=0, Change=0, Throwing=0, SprintAmount=0;
    float Hurt=0, DamageBearing=0, Protection=2, Recharge=0, Offline=0, Confirm=0;
    float ReclaimTime=0, ToastTime=0, FinishTime=0, CrouchEye=0;
    bool bEmptyReload=false;
    bool bAim=false, bTrigger=false, bTap=false, bSprint=false, bReadout=false, bEMP=false;
    bool bMuted=false, bReady=false, bContact=false, bCritical=false, bKillMark=false;
    FString Toast;
    FDockDesk Desk;
    bool bDeskReady=false;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> BriefCalls;
    UPROPERTY() TObjectPtr<UAudioComponent> Narration;
    FString DeskNotice;
    DockLedger::FAutomatic Archive;
    int Badge=-1;
    float BadgeLeft=0;
    void ReadLedger();
    bool WriteProfile();
    bool SaveRun(int Index);
    void ContinueRun(int Index);
    void NoteProgress(float Delta);
    static FName ScrapModel(int Model);
    void ShowDesk();
    void PlotRoute();
    void StartDesk();
    void TickDesk();
    void OpenPage(int Page);
    void ReleaseDesk();
    void DeskClick();
    void DeskAccept();
    void DeskReturn();
    void DeskLeft();
    void DeskRight();
    void DeskStep(int Direction);
    void TurnPage();
    void PageHold();
    void Request(ERequisition Action,int Index=0);
    void ExecuteRequest(ERequisition Action,int Index);
    void Adjust(int Index,int Direction);
    void MenuCue(int Id=DockSFX::ThrowSwitch);
    float Volume() const {return bMuted?0.f:Desk.Options.Value[DockLedger::Master]*.1f;}
    float VoiceLevel() const {return Volume()*Desk.Options.Value[DockLedger::Announcer]*.1f;}
    FDockWeapon& Gun() { return Pack.Belt[EquippedSlot]; }
    const FDockWeapon& Gun() const { return Pack.Belt[EquippedSlot]; }
    FVector View() const;
    FVector Dir() const;
    bool Playing() const;
    void Forward(float Axis);
    void Strafe(float Axis);
    void MouseX(float Axis);
    void MouseY(float Axis);
    void StartAim();
    void StopAim();
    void StartFire();
    void StopFire();
    void Sprint();
    void WalkOnly();
    void Duck();
    void Stand();
    FFieldGuide Guide;
    void ToggleGuide();
    void PressReload();
    void Interact();
    bool CanDismantle() const;
    FString RecycleReceipt(int Ammo,int Grenades);
    void StartSalvage();
    void StopSalvage();
    void Take(FLooseGear& Item);
    void Heal();
    void Grenade();
    void ModeOrQuit();
    void Slot1();
    void Slot2();
    void Choose(int Slot);
    void Browse(int Step);
    void BagUp();
    void BagDown();
    void TogglePack();
    void ReleaseTab();
    void CycleNext();
    void CyclePrev();
    void Inspect();
    void CloseInspect();
    void ClickPack(bool Wear);
    void Pause();
    void ToggleAudio();
    void Faster();
    void Slower();
    void ClearKeys(bool Rise=true);
    void Equip(int Slot);
    void StepGun(float dt);
    void StepCamera(float dt);
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ReceiverParts[5];
    int ReceiverSlot=-1;
    void StepReceiver(float Progress);
    void StepHands(float Progress);
    float Scatter() const;
    void Fire();
    FVector Ignite(const FGunRoll& G,bool Driven);
    void ShotTrail(const FMetalVolley& V,int Pellet,float Start,float End,bool Stopped);
    void ElementHit(const FVector& P,const FVector& Normal,EElement Element,float Scale,bool Deflected=false);
    void ShootMetal(FVector Eye,FVector Muzzle,FVector Axis,float Cone,bool Driven);
    void StepMetal(float dt);
    void RocketBurst(FDockSalvo& Shot,const FShotQuery& Q,bool Driven);
    void ClearMetal();
    void ResolveShot(FDockSalvo& Shot,const FShotQuery& Q,bool Driven=false);
    void PressDrive();
    void CycleCircuit();
    void Discharge();
    void GrantCharge(int Amount);
    bool TraceWorld(const FVector& A,const FVector& B,FHitResult& Hit,AActor* Ignored=nullptr,float Radius=0) const;
    bool Clear(const FVector& A,const FVector& B,AActor* Ignored=nullptr) const;
    static double PartHit(const UStaticMeshComponent* Part,const FVector& A,const FVector& D,float Radius);
    FShotQuery Query(const FVector& A,const FVector& Direction,const FDockTargets& Passed={},float Radius=0) const;
    bool Impact(int Index,float Shell,float Core,EElement Element,bool Critical,const FVector& Point,
                EContact Contact=EContact::Shell,const FGunRoll* Source=nullptr,bool Fresh=true);
    void StrikeRig(FHitRig& Rig,const FVector& Local,const FVector& Point,const FGunRoll* Gun,EElement Element,
                   float Side,float Power,bool Block,bool Chain,bool Overload);
    void StepBurn(FHitRig& Rig,const FResidue& State,const FVector& At,const FRotator& Facing,
                  bool Burned,float Size,float dt);
    void Toss(FDroneState& E,const FVector& Away,float Force);
    bool TossRig(FHitRig& Rig,const FVector& P,const FVector& Away,float Force,bool Spider,bool Crab,const FVector* ReturnLane=nullptr);
    bool Fly(FHitRig& Rig,FVector& P,bool Ground,float dt,bool Wreck=false);
    void SpreadElement(int Index,const FGunRoll& G);
    void FloatHit(int Index,float Damage,EElement Element,bool Crit,EContact Contact,const FVector& P);
    void HitGuard(FDroneState& E,EDefense Layer);
    void React(const FDroneState& E,EContact Contact,const FVector& P,EElement Element);
    void Arc(const FVector& A,const FVector& B,float Power);
    void Jet(const FVector& A,const FVector& B,bool Fan=false);
    void LockDeck(bool Counter=false);
    void ResetDeck(bool ClearNest=false);
    void RigCarrier();
    UStaticMeshComponent* Brace(UStaticMeshComponent* Hull,const FVector& A,const FVector& B,float Width);
    void StepTide(float dt,FDroneState& Relay);
    void EndTide(float Delay);
    void ReleaseBrood();
    void StepBrood(float dt,bool Hold);
    void HideCrab(FShoreCrab& C);
    void PoseCrab(FShoreCrab& C);
    void HitCrab(int Id,float Damage,bool Battery,EElement Element=EElement::Kinetic,
                 const FGunRoll* Source=nullptr,bool Fresh=true,bool Timed=false);
    void TossCrab(FShoreCrab& C,const FVector& Away,float Force);
    void HitMine();
    template<class F> void EachShell(F Visit) const;
    FVector BlastTarget(const FDroneState& E,const FVector& Origin) const;
    void QueryBrood(const FVector& A,const FVector& Direction,FShotQuery& Out,float Radius) const;
    void StepBoss(float dt);
    void Stun(FDroneState& E,float Length);
    void DestroyDrone(int Index,bool Detonated=false);
    void Blast(const FVector& P,bool EMP,EElement Can=EElement::Kinetic);
    void Rupture(const FVector& P,EElement Element);
    void StepRuptures(float dt);
    UStaticMeshComponent* Pilot[3]={};
    UStaticMeshComponent *Grab=nullptr,*GrabWire=nullptr,*FilterGate=nullptr,*FilterFish=nullptr,*Spill=nullptr;
    float GripTime=0, FlushTime=0;
    void RigQuay();
    void UsePanel(FFixture& F);
    void StepQuay(float dt);
    FVector GearLanding(FVector P) const;
    FVector LootFloor(const FVector& Origin) const;
    void RigDock();
    void RigPanels();
    int BreachIndex(const AActor* Actor) const;
    void HitPanel(int Id,float Damage,const FVector& P,bool Restoring=false);
    void BlastPanels(const FVector& P,float Radius);
    void StepPanels(float dt);
    void StepEnemyShots(float dt);
    void ClearEnemyShots();
    void StepRepair(FDroneState& Medic,float dt);
    void StepCrane(float dt);
    void RaiseShield(FDroneState& E,float dt);
    void Crawl(int Index,float dt);
    FVector RouteStep(FSpiderRoute& Route,const FVector& From,const FVector& Target,float Speed,float dt) const;
    bool SpiderCanLeap(const FVector& Start,FVector& LeapEnd) const;
    void SettleSpider(FDroneState& E);
    void PrimeSpider(FDroneState& E);
    void DisarmSpider(FDroneState& E);
    void BurstSpider(int Index);
    float SpiderDamage(const FDroneState& E) const;
    void ColorDrop(FLooseGear& Item);
    void Detonate(int Index);
    void StepShots(float dt);
    void DamagePlayer(float Damage,const FVector& From);
    void Respawn();
    bool FindDock();
    void SpawnPatrol(const TArray<FVector>& FromMap);
    void StepDrones(float dt);
    void PlanFlight(int Id,FDroneState& E);
    bool ReserveWarning(const FDroneState& E);
    void StepCarrier(float dt);
    void Drain();
    FVector WeakSpot(const FDroneState& Enemy) const;
    FVector Emitter(const FDroneState& Enemy) const;
    void ReleaseAttack(FDroneState& E);
    void ShearShot(const FDroneState& E,bool Locked,float Damage);
    void AimAttack(FDroneState& E,float dt,bool Visible);
    void StepAttack(FDroneState& E,float dt);
    void EndAttack(FDroneState& E);
    void Fit(UStaticMeshComponent*& Piece,FName Key,const FVector& At,const FQuat& Q,double Scale=1.);
    void DrawLine(FLineRig& Rig,bool Green,const FVector& A,const FVector& B,double Open,double Slack);
    void ReleaseLine(FLineRig& Rig,bool Green,bool Immediate=false);
    void StepLines(float dt);
    FVector CatchPoint(const FVector& Source,const FVector& Target,bool Green) const;
    void ArmWinch(FDroneState& E,bool Locked,double Freeze);
    void StepPools(float dt);
    void ClearPools();
    bool TouchesPlayer(FVector A,FVector B,float Margin) const;
    bool AtLift() const;
    void KickOff();
    void StepLift(float dt);
    UStaticMeshComponent* LiftPlate=nullptr;
    float Compression=0, LiftFlight=0;
    void GiveLoot(const FVector& Origin,EDockLoot Kind,int Slot=0,int Grade=0,int Element=-1);
    void StepLoot(float dt);
    void Acquire(FLooseGear& Item);
    void Alert(const FString& Message,float Seconds=2.f);
    UAudioComponent* Cue(int Index,float Gain=1.f,FVector At=FVector::ZeroVector);
    UStaticMeshComponent* Part(FName Mesh);
    UStaticMeshComponent* Lit(FName Mesh,FLinearColor Tint);
    void Event(EFireFX Kind,const FVector& Point,const FVector& Vector,FLinearColor Color,float Duration,float Radius);
    void Stroke(FName Key,const FVector& P,const FVector& Axis,FVector Scale,float Life,float Delay=0,
                FVector Velocity=FVector::ZeroVector,float Spin=0,float Roll=0,bool GunFX=false);
    void BurstArt(EDockBlast Style,const FVector& P,float Power,const FVector& Axis=FVector::UpVector);
    void DropScrap(FName Key,const FVector& Origin,const FVector& At,bool Brood=false);
    void StepAftermath(float dt);
    void RigShore();
    void StepShore(float dt);
    void StepCells(float dt);
    FSurfaceDetail ResidueMarks[28];
    int NextResidue=0;
    void SurfaceTrace(FName Key,const FVector& At,const FVector& Normal,const FVector& Along,double Size);
    void DressPier();
    void StepEffects(float dt);
    void Describe(FFireHUD& D) const;
};

UCLASS()
class AShiftHUD : public AHUD
{
    GENERATED_BODY()
public:
    AShiftHUD();
    virtual void DrawHUD() override;
private:
    UPROPERTY() TObjectPtr<UTexture2D> Alphabet;
    UPROPERTY() TObjectPtr<UTexture2D> Catalog;
    UPROPERTY() TObjectPtr<UTexture2D> Plates;
    UPROPERTY() TObjectPtr<UTexture2D> Visor;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Covers;
    void Cover(int Index);
    void DeskUI(const FDockDesk& D,const FString& Notice);
    void DamageMask(int Id,float Alpha);
    void Plate(ESheet Id,float L,float T,float Width,float Height,FLinearColor Tint=FLinearColor::White);
    void Portrait(int Slot,float L,float T,float Width);
    float S=1, W=1920, H=1080, X=960, Y=540;
    void Text(const FString& Value,float L,float T,float Size,FLinearColor Color,float Align=0,float Limit=0);
    void Rect(float L,float T,float Width,float Height,FLinearColor Color);
    void Line(float X0,float Y0,float X1,float Y1,float Width,FLinearColor Color);
    void Ring(FVector2D P,float Radius,FLinearColor Color,float Progress=1,float Thickness=3,int Sides=30);
    FVector2D Screen(FVector P) const;
    void BattleUI(const FFireHUD& D);
    void WorldHints(ADockRunner& R,FFireHUD& Frame);
};