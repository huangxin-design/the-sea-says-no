#include "FirstShift.h"
#include "Gear.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AFirstShift::AFirstShift()
{
    DefaultPawnClass=ADockRunner::StaticClass();
    HUDClass=AShiftHUD::StaticClass();
}

ADockRunner::ADockRunner()
{
    PrimaryActorTick.bCanEverTick=true;
    for(int i=0;i<DockSlots;++i) Feel[i]=DockFeel(i);
    bUseControllerRotationYaw=true;
    GetCapsuleComponent()->InitCapsuleSize(34.f,96.f);
    BaseEyeHeight=69;
    auto* M=GetCharacterMovement();
    M->bOrientRotationToMovement=false;
    M->GetNavAgentPropertiesRef().bCanCrouch=true;
    M->SetCrouchedHalfHeight(57.f);
    M->MaxWalkSpeed=485; M->MaxWalkSpeedCrouched=230; M->MaxStepHeight=43;
    M->BrakingDecelerationWalking=2530; M->MaxAcceleration=3100;
    M->JumpZVelocity=427; M->AirControl=.36f;
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0,0,69));
    Camera->bUsePawnControlRotation=true;
    Camera->SetConstraintAspectRatio(false);
    Camera->SetFieldOfView(93.f);
    Camera->SetEnableFirstPersonScale(true);
    Camera->SetEnableFirstPersonFieldOfView(true);
    Camera->SetFirstPersonScale(.19f);
    Camera->SetFirstPersonFieldOfView(70.f);
    auto Hold=[this](const TCHAR* Id,USceneComponent* Root)
    {
        UStaticMeshComponent* PartMesh=CreateDefaultSubobject<UStaticMeshComponent>(Id);
        PartMesh->SetupAttachment(Root);
        PartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PartMesh->SetGenerateOverlapEvents(false);
        PartMesh->SetCastShadow(false);
        PartMesh->SetOnlyOwnerSee(true);
        PartMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
        return PartMesh;
    };
    Weapon=Hold(TEXT("Receiver"),Camera);
    Magazine=Hold(TEXT("Magazine"),Weapon);
    Support=Hold(TEXT("Support"),Weapon);
    FiringHand=Hold(TEXT("RightGlove"),Weapon);
    Attachment=Hold(TEXT("PortUnit"),Weapon);
    Sight=Hold(TEXT("IronSight"),Weapon);
    PistolSlide=Hold(TEXT("Slide"),Sight);
    MuzzleFlash=Hold(TEXT("Powder"),Weapon);
    MuzzleFlash->SetVisibility(false);
    FireLight=CreateDefaultSubobject<UPointLightComponent>(TEXT("Ignition"));
    FireLight->SetupAttachment(Camera);
    FireLight->SetRelativeLocation(FVector(42,12,-5));
    FireLight->SetCastShadows(false);
    FireLight->SetIntensity(0.f);
    FireLight->SetAttenuationRadius(390.f);

    for(const TCHAR* Key : {TEXT("Scout"),TEXT("Scout_L"),TEXT("Scout_R"),TEXT("Heavy"),TEXT("Heavy_L"),TEXT("Heavy_R"),
        TEXT("Grenade"),TEXT("Med"),TEXT("Ammo"),TEXT("Pulse")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Fireline/SM_F_"))+Key;
        Meshes.Add(FName(Key),ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object);
    }
    for(const TCHAR* Key : {TEXT("WasteScout"),TEXT("WasteGuard"),TEXT("WasteSpider"),TEXT("WasteSpire"),TEXT("WasteRay"),
        TEXT("WasteMill"),TEXT("WasteHeavy"),TEXT("WasteMedic"),TEXT("WasteBrood"),TEXT("Chip"),
        TEXT("Ignition"),TEXT("Splinter"),TEXT("Soot"),TEXT("Grit"),TEXT("Sparks"),
        TEXT("Exhaust"),TEXT("Fault"),TEXT("Rime"),TEXT("AcidJet"),TEXT("Slick"),
        TEXT("SawWake"),TEXT("Cable"),TEXT("Lance"),TEXT("Surf"),TEXT("Shear"),
        TEXT("Teeth"),TEXT("Chill"),TEXT("Lock"),TEXT("Caustic")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Aftermath/SM_X_"))+Key;
        Meshes.Add(FName(*(FString(TEXT("X_"))+Key)),ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object);
    }
    for(const TCHAR* Key : {TEXT("Blaze"),TEXT("Leader"),TEXT("Torch"),TEXT("Spit"),
        TEXT("Shards"),TEXT("Fork"),TEXT("Crown"),TEXT("Pits"),TEXT("Brass"),TEXT("Hull"),TEXT("Cup"),TEXT("Grip"),
        TEXT("P8Base"),TEXT("P8Top")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Foundry/SM_V_"))+Key;
        Meshes.Add(FName(*(FString(TEXT("V_"))+Key)),ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object);
    }
    for(const TCHAR* Key : {TEXT("Wire"),TEXT("Lead"),TEXT("Fairlead"),TEXT("TowEye"),TEXT("Shuttle"),TEXT("Jaw"),
        TEXT("Plug"),TEXT("Clip"),TEXT("Injector"),TEXT("Pod"),TEXT("Drip"),
        TEXT("Clinker"),TEXT("Hub"),TEXT("Iris"),TEXT("Vent"),TEXT("Post"),
        TEXT("Fin"),TEXT("Stake"),TEXT("Shears"),TEXT("Foam"),TEXT("Burn"),
        TEXT("Gouge"),TEXT("Spall"),TEXT("Case"),TEXT("Bitts"),TEXT("Fender"),
        TEXT("Cabinet"),TEXT("Brake"),TEXT("Spool"),TEXT("Primer"),TEXT("Cryo")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Rigging/SM_H_"))+Key;
        Meshes.Add(FName(*(FString(TEXT("H_"))+Key)),ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object);
    }
    for(const TCHAR* Key : {TEXT("Casing"),TEXT("Flow"),
        TEXT("Ray"),TEXT("Ray_L"),TEXT("Ray_R"),TEXT("Spire"),TEXT("Spire_L"),TEXT("Spire_R"),TEXT("Mill"),TEXT("Mill_L"),TEXT("Mill_R")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Storm/SM_F_"))+Key;
        Meshes.Add(FName(Key),ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object);
    }
    for(const TCHAR* Key : {TEXT("Carbine_Frame"),TEXT("Scatter_Frame"),TEXT("Marksman_Frame"),TEXT("Tesla_Frame"),TEXT("Kiln_Frame"),
        TEXT("Carbine_Hand"),TEXT("Scatter_Hand"),TEXT("Marksman_Hand"),TEXT("Tesla_Hand"),TEXT("Kiln_Hand"),
        TEXT("Carbine_Mag"),TEXT("Scatter_Mag"),TEXT("Marksman_Mag"),TEXT("Tesla_Mag"),TEXT("Kiln_Mag"),
        TEXT("Hoist"),TEXT("Magnet"),TEXT("Reel"),TEXT("Cowl"),TEXT("Ripper"),TEXT("Chevron"),
        TEXT("Lift"),TEXT("Carapace"),TEXT("Dish"),TEXT("Furnace"),TEXT("Cuff"),TEXT("Mine"),
        TEXT("Case"),TEXT("Spider"),TEXT("Femur"),TEXT("Tibia"),TEXT("Ward"),TEXT("Drum"),TEXT("Peel")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Surge/SM_S_"))+Key;
        Meshes.Add(FName(Key),ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object);
    }
    for(const TCHAR* Key : {TEXT("Guard"),TEXT("Spire"),TEXT("Spider"),TEXT("Scout"),
                            TEXT("Mill"),TEXT("Ray"),TEXT("Brood"),TEXT("Pump"),
                            TEXT("Leviathan"),TEXT("Carapace"),TEXT("Crusher"),TEXT("K7"),
                            TEXT("Choke"),TEXT("Survey"),TEXT("Inductor"),TEXT("Radiator")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Surge/SM_T_"))+Key;
        Meshes.Add(FName(*(FString(TEXT("T_"))+Key)),ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object);
    }
    for(const TCHAR* Key : {TEXT("AimK7"),TEXT("Aim12"),TEXT("AimM42"),TEXT("AimT9"),TEXT("AimF6"),TEXT("AimP8"),TEXT("AimR4"),
        TEXT("Pistol_Frame"),TEXT("Pistol_Mag"),TEXT("Pistol_Hand"),TEXT("Rocket_Frame"),TEXT("Rocket_Mag"),TEXT("Rocket_Hand"),TEXT("Rocket")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Breakers/SM_B_"))+Key;
        Meshes.Add(FName(Key),ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object);
    }
    Meshes.Add(TEXT("Q_Claw"),ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Dock07/Quay/SM_Q_Claw")).Object);
    SpiderPaint=ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Dock07/Breakers/M_B_Fuse")).Object;
    FieldTexture=ConstructorHelpers::FObjectFinder<UTexture2D>(TEXT("/Game/Dock07/Surge/T_FX_Field")).Object;
    Meshes.Add(TEXT("T_Medic"),ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Dock07/Rescue/SM_T_Medic")).Object);
    Meshes.Add(TEXT("SawDisc"),ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Dock07/Rescue/SM_R_SawDisc")).Object);
    Meshes.Add(TEXT("Slag"),ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Dock07/Rescue/SM_R_Slag")).Object);
    Meshes.Add(TEXT("Slug"),ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Dock07/Rescue/SM_R_Slug")).Object);
    Meshes.Add(TEXT("Buck"),ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Dock07/Rescue/SM_R_Buck")).Object);
    Meshes.Add(TEXT("Dart"),ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Dock07/Rescue/SM_R_Dart")).Object);
    ToolMetal=ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Dock07/Surge/M_S_Tool")).Object;
    CellMetal=ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Dock07/Surge/M_S_Prism")).Object;
    ForgeMetal=ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Dock07/Foundry/M_V_Forge")).Object;
    InkMaterial=ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Dock07/Storm/M_StormInk")).Object;
    for(const TCHAR* Key : {TEXT("Flame"),TEXT("Fracture"),TEXT("Smoke"),TEXT("Hex"),TEXT("Acid"),TEXT("Star"),TEXT("Sear"),TEXT("Plume")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Storm/T_FX_"))+Key;
        Stamps.Add(ConstructorHelpers::FObjectFinder<UTexture2D>(*Path).Object);
    }
    for(const TCHAR* Key : {TEXT("Burst"),TEXT("Billow"),TEXT("Splash"),TEXT("Scorch"),TEXT("Spokes")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Surge/T_FX_"))+Key;
        Stamps.Add(ConstructorHelpers::FObjectFinder<UTexture2D>(*Path).Object);
    }
    for(const TCHAR* Key : {TEXT("Sphere"),TEXT("Cylinder"),TEXT("Cube"),TEXT("Plane")})
        Meshes.Add(FName(Key),ConstructorHelpers::FObjectFinder<UStaticMesh>(*(FString(TEXT("/Engine/BasicShapes/"))+Key)).Object);
    SignalMaterial=ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Dock07/Print/M_Packet")).Object;
    for(int i=1;i<=24;++i)
        Cues.Add(ConstructorHelpers::FObjectFinder<USoundBase>(*FString::Printf(TEXT("/Game/Dock07/Fireline/S_F%02d"),i)).Object);
    for(int i=25;i<=38;++i)
        Cues.Add(ConstructorHelpers::FObjectFinder<USoundBase>(*FString::Printf(TEXT("/Game/Dock07/Storm/S_F%02d"),i)).Object);
    for(int i=39;i<=58;++i)
        Cues.Add(ConstructorHelpers::FObjectFinder<USoundBase>(*FString::Printf(TEXT("/Game/Dock07/Surge/S_F%02d"),i)).Object);
    for(int i=DockSFX::Tide;i<=DockSFX::Freeze;++i)
        Cues.Add(ConstructorHelpers::FObjectFinder<USoundBase>(*FString::Printf(TEXT("/Game/Dock07/Acoustic/S_A%02d"),i)).Object);
    for(int i=DockSFX::Cast;i<=DockSFX::PrimerTick;++i)
        Cues.Add(ConstructorHelpers::FObjectFinder<USoundBase>(*FString::Printf(TEXT("/Game/Dock07/Mooring/S_H%d"),i)).Object);
    for(int i=DockSFX::CycleA;i<=DockSFX::SeatedP8;++i)
        Cues.Add(ConstructorHelpers::FObjectFinder<USoundBase>(*FString::Printf(TEXT("/Game/Dock07/Hammer/S_M%d"),i)).Object);
    for(int i=DockSFX::DentA;i<=DockSFX::LastCue;++i)
        Cues.Add(ConstructorHelpers::FObjectFinder<USoundBase>(*FString::Printf(TEXT("/Game/Dock07/Contact/S_C%d"),i)).Object);
    for(const TCHAR* Key : {TEXT("DryCell"),TEXT("Mackerel"),TEXT("Outfall"),TEXT("Runoff"),TEXT("Net"),TEXT("Hatch"),TEXT("Stencil"),
        TEXT("Skin0"),TEXT("Skin1"),TEXT("Skin2"),TEXT("Skin3"),TEXT("Skin4"),TEXT("Skin5")})
    {
        const FString Path=FString(TEXT("/Game/Dock07/Shore/SM_E_"))+Key;
        Meshes.Add(FName(*(FString(TEXT("E_"))+Key)),ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object);
    }
    for(const TCHAR* Key : {TEXT("Boundary"),TEXT("Deposit"),TEXT("Return"),TEXT("Listen")})
        ShoreCalls.Add(ConstructorHelpers::FObjectFinder<USoundBase>(*(FString(TEXT("/Game/Dock07/Shore/S_E_"))+Key)).Object);
    for(const TCHAR* Key : {TEXT("Glass"),TEXT("Sample"),TEXT("Fish"),TEXT("Cable"),TEXT("Gate"),TEXT("Pipe"),TEXT("Shell"),TEXT("City")})
        ShoreCalls.Add(ConstructorHelpers::FObjectFinder<USoundBase>(*(FString(TEXT("/Game/Dock07/Dispatch/S_P_"))+Key)).Object);
    for(const TCHAR* Key:{TEXT("Dump"),TEXT("Host"),TEXT("Agent")})
        BriefCalls.Add(ConstructorHelpers::FObjectFinder<USoundBase>(*(FString(TEXT("/Game/Dock07/Dispatch/S_D_"))+Key)).Object);
    Surf=ConstructorHelpers::FObjectFinder<USoundBase>(TEXT("/Game/Dock07/Print/S_Sea")).Object;
}

void ADockRunner::Tune()
{
    const FString Path=FPaths::ProjectContentDir()/TEXT("Tuning/GunFeel.ini");
    if(!FPaths::FileExists(Path)){ Alert(TEXT("未找到手感设置"));return; }
    FConfigFile Config;
    Config.Read(Path);
    const TCHAR* Names[]={TEXT("Carbine"),TEXT("Scatter"),TEXT("Marksman"),TEXT("Tesla"),TEXT("Kiln"),TEXT("Pistol"),TEXT("Rocket")};
    for(int i=0;i<DockSlots;++i)
    {
        auto& F=Feel[i];
        F=DockFeel(i);
        auto Read=[&](const TCHAR* Key,float& Value,float Low,float High)
        {
            float V=0;
            if(Config.GetFloat(Names[i],Key,V) && FMath::IsFinite(V)) Value=FMath::Clamp(V,Low,High);
        };
        Read(TEXT("ADSSeconds"),F.ADS,.08f,.5f);
        Read(TEXT("AimFOV"),F.FOV,32,85);
        Read(TEXT("RearCM"),F.Rear,0,6);
        Read(TEXT("RiseDegrees"),F.Rise,0,8);
        Read(TEXT("KickScale"),F.KickScale,0,2);
        Read(TEXT("SideScale"),F.Side,0,.75f);
        Read(TEXT("ReturnHz"),F.ReturnHz,4,30);
        Read(TEXT("Recovery"),F.Recovery,0,1);
        Read(TEXT("Bloom"),F.Spread,0,1);
        Read(TEXT("Settle"),F.Settle,.5f,9);
    }
    Alert(TEXT("枪械手感参数已重载"));
}

void ADockRunner::BeginPlay()
{
    Super::BeginPlay();
    ReadLedger();
    RNG.Initialize(int32(FPlatformTime::Cycles()));
    LootRNG.Initialize(RNG.GetInitialSeed());
    Noise.Initialize(RNG.GetInitialSeed()+753u);
    SoundNoise.Initialize(RNG.GetInitialSeed()+4621u);
    Attenuation=NewObject<USoundAttenuation>(this);
    auto& Attn=Attenuation->Attenuation;
    Attn.bAttenuate=true; Attn.bSpatialize=true;
    Attn.AttenuationShape=EAttenuationShape::Sphere;
    Attn.AttenuationShapeExtents=FVector(803,0,0); Attn.FalloffDistance=4380;
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor=false;
    }
    if(Surf) Ambience=UGameplayStatics::SpawnSound2D(this,Surf,.1f*Volume());
    auto Layer=[this](int Id,FVector At,float Level)
    {
        return UGameplayStatics::SpawnSoundAtLocation(this,Cues[Id-1],At,FRotator::ZeroRotator,Level*Volume(),1,0,Attenuation);
    };
    const FVector Here=GetActorLocation();
    const auto Shore=DockMix::NearestWater(Here.X,Here.Y);
    Water=Layer(DockSFX::Tide,FVector(Shore.X,Shore.Y,-63),.20f+.65f*Shore.Edge);
    Workshop=Layer(DockSFX::Shed,Here.X<0?FVector(-9705,-740,325):FVector(520,-590,219),.85f);
    OutfallLoop=Layer(DockSFX::Shed,FVector(8360,792,103),.38f);
    if(IsValid(OutfallLoop)) OutfallLoop->SetPitchMultiplier(.72f);
    Tune();
    ToastTime=0;
    Pack.Belt[0].Equip(DockRoll(LootRNG.GetUnsignedInt(),EGunKind::Carbine,EElement::Arc,0));
    Pack.Belt[1].Equip(DockRoll(LootRNG.GetUnsignedInt(),EGunKind::Pistol,EElement::Kinetic,1));
    Equip(0);
    Change=0;
    bReady=FindDock();
    for(auto& Pair:Meshes) bReady&=Pair.Value!=nullptr;
    bReady&=InkMaterial!=nullptr && SignalMaterial!=nullptr && FieldTexture && ToolMetal && CellMetal && ForgeMetal && SpiderPaint;
    for(auto& Sound:Cues) bReady&=Sound!=nullptr;
    for(auto& Sound:ShoreCalls) bReady&=Sound!=nullptr;
    for(auto& Sound:BriefCalls) bReady&=Sound!=nullptr;
    for(auto& Image:Stamps) bReady&=Image!=nullptr;
    if(!bReady){ UE_LOG(LogTemp,Error,TEXT("Dock07 missing a Fireline mesh, port relay or patrol anchor")); }
    else if(Controller) StartDesk();
}

void ADockRunner::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("Traverse"),this,&ADockRunner::Forward);
    Input->BindAxis(TEXT("Cross"),this,&ADockRunner::Strafe);
    Input->BindAxisKey(EKeys::MouseX,this,&ADockRunner::MouseX);
    Input->BindAxisKey(EKeys::MouseY,this,&ADockRunner::MouseY);
    Input->BindKey(EKeys::SpaceBar,IE_Pressed,this,&ADockRunner::KickOff).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::N,IE_Pressed,this,&ADockRunner::PlotRoute).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::Enter,IE_Pressed,this,&ADockRunner::DeskAccept).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::Left,IE_Pressed,this,&ADockRunner::DeskLeft).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::Right,IE_Pressed,this,&ADockRunner::DeskRight).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::SpaceBar,IE_Released,this,&ACharacter::StopJumping);
    Input->BindKey(EKeys::LeftShift,IE_Pressed,this,&ADockRunner::Sprint);
    Input->BindKey(EKeys::LeftShift,IE_Released,this,&ADockRunner::WalkOnly);
    Input->BindKey(EKeys::LeftControl,IE_Pressed,this,&ADockRunner::Duck);
    Input->BindKey(EKeys::LeftControl,IE_Released,this,&ADockRunner::Stand).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::RightMouseButton,IE_Pressed,this,&ADockRunner::StartAim).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::RightMouseButton,IE_Released,this,&ADockRunner::StopAim);
    Input->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&ADockRunner::StartFire).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::LeftMouseButton,IE_Released,this,&ADockRunner::StopFire);
    Input->BindKey(EKeys::One,IE_Pressed,this,&ADockRunner::Slot1).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::Two,IE_Pressed,this,&ADockRunner::Slot2).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::MouseScrollUp,IE_Pressed,this,&ADockRunner::CyclePrev).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::MouseScrollDown,IE_Pressed,this,&ADockRunner::CycleNext).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::G,IE_Pressed,this,&ADockRunner::Grenade);
    Input->BindKey(EKeys::F,IE_Pressed,this,&ADockRunner::Heal);
    Input->BindKey(EKeys::E,IE_Pressed,this,&ADockRunner::Interact).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::X,IE_Pressed,this,&ADockRunner::StartSalvage).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::X,IE_Released,this,&ADockRunner::StopSalvage);
    Input->BindKey(EKeys::Tab,IE_Pressed,this,&ADockRunner::Inspect);
    Input->BindKey(EKeys::Tab,IE_Released,this,&ADockRunner::ReleaseTab).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::B,IE_Pressed,this,&ADockRunner::TogglePack).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::I,IE_Pressed,this,&ADockRunner::TogglePack).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::Up,IE_Pressed,this,&ADockRunner::BagUp).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::Down,IE_Pressed,this,&ADockRunner::BagDown).bExecuteWhenPaused=true;
    auto& Up=Input->BindKey(EKeys::W,IE_Pressed,this,&ADockRunner::BagUp);
    Up.bExecuteWhenPaused=true; Up.bConsumeInput=false;
    auto& Down=Input->BindKey(EKeys::S,IE_Pressed,this,&ADockRunner::BagDown);
    Down.bExecuteWhenPaused=true; Down.bConsumeInput=false;
    Input->BindKey(EKeys::Escape,IE_Pressed,this,&ADockRunner::Pause).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::P,IE_Pressed,this,&ADockRunner::Pause).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::V,IE_Pressed,this,&ADockRunner::PressDrive).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::C,IE_Pressed,this,&ADockRunner::CycleCircuit).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::R,IE_Pressed,this,&ADockRunner::PressReload).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::Q,IE_Pressed,this,&ADockRunner::ModeOrQuit).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::M,IE_Pressed,this,&ADockRunner::ToggleAudio).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::H,IE_Pressed,this,&ADockRunner::ToggleGuide);
    Input->BindKey(EKeys::F8,IE_Pressed,this,&ADockRunner::Tune).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::Equals,IE_Pressed,this,&ADockRunner::Faster).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::Hyphen,IE_Pressed,this,&ADockRunner::Slower).bExecuteWhenPaused=true;
}

FVector ADockRunner::View() const { return Camera->GetComponentLocation(); }
FVector ADockRunner::Dir() const { return GetControlRotation().Vector(); }
bool ADockRunner::Playing() const { return bReady && !Desk.Active() && FinishTime<=0 && Offline<=0 && !UGameplayStatics::IsGamePaused(this); }
void ADockRunner::Forward(float Axis){ if(Playing() && Compression<=0 && LiftFlight<=0) AddMovementInput(GetActorForwardVector(),Axis); }
void ADockRunner::Strafe(float Axis){ if(Playing() && Compression<=0 && LiftFlight<=0) AddMovementInput(GetActorRightVector(),Axis); }
void ADockRunner::MouseX(float Axis)
{
    if(!Playing()) return;
    GripYaw=FMath::Clamp(GripYaw-Axis*.065f,-1.65f,1.65f);
    AddControllerYawInput(Axis*.101f*Sensitivity*(1-.46f*ADS));
}
void ADockRunner::MouseY(float Axis)
{
    if(!Playing()) return;
    GripPitch=FMath::Clamp(GripPitch+Axis*.052f,-1.26f,1.26f);
    AddControllerPitchInput(Axis*.101f*Sensitivity*(1-.46f*ADS)*(Desk.Options.Value[DockLedger::Invert]?-1.f:1.f));
}
void ADockRunner::StartAim()
{
    if(Desk.Active()){ if(Desk.Screen!=EDispatch::Title && Desk.Screen!=EDispatch::File) DeskReturn(); return; }
    if(bReadout){ ClickPack(true); return; }
    if(Playing()){ bAim=true; bSprint=false; Cue(7,.44f); }
}
void ADockRunner::StopAim(){ bAim=false; }
void ADockRunner::ToggleGuide()
{
    if(!Playing()) return;
    Guide.Toggle();
    Alert(Guide.Enabled?TEXT("操作提示已开启"):TEXT("提示已收起   /   H 重新开启"),1.5f);
}
void ADockRunner::StartFire()
{
    if(Desk.Active()){ DeskClick(); return; }
    if(bReadout){ ClickPack(false); return; }
    if(Playing()){ bTrigger=bTap=true; bContact=true; bSprint=false; }
}
void ADockRunner::StopFire(){ bTrigger=false; }
void ADockRunner::Sprint(){ if(Playing()&&!bAim&&!bTrigger){ UnCrouch(); bSprint=true; } }
void ADockRunner::WalkOnly(){ bSprint=false; }
void ADockRunner::Duck(){ if(Playing()){ bSprint=false; Crouch(); } }
void ADockRunner::Stand(){ UnCrouch(); }
void ADockRunner::Inspect()
{
    if(!Playing()) return;
    bTrigger=bTap=bSprint=bAim=false;
    bHoldTab=true; bCircuitPage=false;
    Selection=EquippedSlot; PackNotice.Empty();
    StopSalvage(); StopJumping();
    bReadout=UGameplayStatics::SetGamePaused(this,true);
    if(IsValid(Radio)) Radio->SetPaused(bReadout);
    if(bReadout) Cue(DockSFX::PackOpen,.69f);
}
void ADockRunner::TogglePack()
{
    if(bReadout){ CloseInspect(); return; }
    Inspect();
    bHoldTab=false;
    if(!bReadout) return;
    if(auto* PC=Cast<APlayerController>(Controller))
    {
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        PC->bShowMouseCursor=true;
    }
}
void ADockRunner::ClickPack(bool Wear)
{
    auto* PC=Cast<APlayerController>(Controller);
    float X=0,Y=0;
    if(bHoldTab || !PC || !PC->GetMousePosition(X,Y)) return;
    int Width=0,Height=0;
    PC->GetViewportSize(Width,Height);
    const float Scale=FMath::Min(Width/1920.f,Height/1080.f);
    if(Scale<=0) return;
    const int Row=FDockCell::Hit((X-Width*.5f)/Scale+900,(Y-Height*.5f)/Scale+500);
    if(Row<0 || Row>=DockCarry) return;
    Selection=Row; PackNotice.Empty();
    if(Wear) Interact();
}
void ADockRunner::ReleaseTab(){ if(bHoldTab) CloseInspect(); }
void ADockRunner::CloseInspect()
{
    if(!bReadout) return;
    if(!bHoldTab)
    {
        if(auto* PC=Cast<APlayerController>(Controller))
        {
            PC->bShowMouseCursor=false;
            PC->SetInputMode(FInputModeGameOnly());
        }
    }
    bReadout=bHoldTab=false;
    UGameplayStatics::SetGamePaused(this,false);
    if(IsValid(Radio)) Radio->SetPaused(false);
    Cue(DockSFX::PackClose,.62f);
}
void ADockRunner::ClearKeys(bool Rise){ StopSalvage(); bAim=bTrigger=bTap=bReadout=bSprint=false; StopJumping(); if(Rise) Stand(); }
void ADockRunner::Pause()
{
    if(bReadout){ CloseInspect(); return; }
    if(Desk.Active()){ DeskReturn(); return; }
    if(FinishTime>=3){ ExecuteRequest(ERequisition::Home,0);return; }
    if(FinishTime>0) return;
    DeskNotice.Empty();
    Desk.Show(EDispatch::Pause);
    ShowDesk();
    MenuCue(DockSFX::PackOpen);
}
void ADockRunner::ModeOrQuit()
{
    if(bReadout) return;
    if(Desk.Active())
    {
        if(Desk.Screen==EDispatch::Pause) Request(ERequisition::Quit);
        else if(Desk.Screen==EDispatch::Confirm && Desk.Action==ERequisition::Quit && FPlatformTime::Seconds()-Desk.Changed>.18)
            ExecuteRequest(ERequisition::Quit,0);
        return;
    }
    if(UGameplayStatics::IsGamePaused(this)||FinishTime>=3)
    {
        if(FinishTime<3 && !PauseChoice.Press('Q',FPlatformTime::Seconds())) return;
        UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(GetController()),EQuitPreference::Quit,false);
    }
    else if(Playing())
    {
        bEMP=!bEMP;
        Alert(bEMP?TEXT("电磁脉冲  /  瘫痪护盾"):TEXT("破片  /  范围杀伤"));
        Cue(DockSFX::ThrowSwitch,.68f);
    }
}
void ADockRunner::ToggleAudio()
{
    bMuted=!bMuted;
    if(bMuted)
    {
        for(const auto& C:PlayingCues) if(C.Component.IsValid()) C.Component->Stop();
        PlayingCues.Reset();
        WarningHold=0;
    }
    if(IsValid(Narration)) Narration->SetVolumeMultiplier(.85f*VoiceLevel());
    if(bReady) StepSound(0);
    if(Desk.Active())
    {
        DeskNotice=bMuted?TEXT("静音"):TEXT("音效开启");
        MenuCue();
        return;
    }
    Cue(7);
    Alert(bMuted?TEXT("静音"):TEXT("音效开启"));
}
void ADockRunner::Faster(){ Adjust(DockLedger::Mouse,1); Alert(FString::Printf(TEXT("灵敏度 %d%%"),FMath::RoundToInt(Sensitivity*100))); }
void ADockRunner::Slower(){ Adjust(DockLedger::Mouse,-1); Alert(FString::Printf(TEXT("灵敏度 %d%%"),FMath::RoundToInt(Sensitivity*100))); }
void ADockRunner::Alert(const FString& Message,float Seconds){ Toast=Message; ToastTime=Seconds; }
void ADockRunner::Announce(EPortCall Call)
{
    const int Id=int(Call);
    if((Heard & (1<<Id)) || !bReady) return;
    const bool Major=Call==EPortCall::Arrival || Call==EPortCall::Release || Call==EPortCall::Fury ||
        Call==EPortCall::Rebuilt || Call==EPortCall::Parcel || Call==EPortCall::Listen;
    if(RadioLeft>0 && !Major)
    {
        if(Call==EPortCall::Squad || Call==EPortCall::Brood || !PendingCall.IsSet()) PendingCall=Call;
        return;
    }
    if(IsValid(Radio)) Radio->FadeOut(.07f,0);
    PendingCall.Reset();
    Heard|=1<<Id;
    static const TCHAR* Lines[]={
        TEXT("欢迎来到宝藏之城。这里的每一件垃圾，都曾是您的梦想。"),
        TEXT("感谢您自备武器，参与垃圾分类。"),
        TEXT("本市治安良好。请配合安保人员的瞄准。"),
        TEXT("高空坠物，现已纳入免费服务。"),
        TEXT("新鲜海产，刚刚上岸。今天的特价菜，是您。"),
        TEXT("小螃蟹正在回收零件。请保管好您自己的。"),
        TEXT("快速加热。祝您外焦里嫩。"),
        TEXT("海水已恢复清澈。清理费用，已转给下一代。"),
        TEXT("欢迎再次光临。您上次的遗物，还在原地。"),
        TEXT("贵宾通道已开通。我们为您省去了楼梯。"),
        TEXT("海岸零垃圾。海里的？海里的，不归我们管。"),
        TEXT("今晚的鱼，少了一节七号。"),
        TEXT("寄件人，大海。收件人，我们。"),
        TEXT("您听。好久没听见海浪了。"),
        TEXT("旧电视已停播。里面的铅，还在往海里漏。"),
        TEXT("本港水质检测合格。取样地点，饮水机。"),
        TEXT("净水阀已开启。今天，鱼可以自己选条路了。"),
        TEXT("这卷废电缆，曾经缠住三只海龟。"),
        TEXT("七号码头，只拦船。旧电视，免检通行。"),
        TEXT("排污管已延长两公里。现在，岸上闻不到了。"),
        TEXT("小螃蟹换了六次壳。每次，都是我们的旧家电。"),
        TEXT("请勿向海里丢弃旧家电。这项业务，本市专营。")
    };
    static constexpr float Length[]={5.6f,4.568f,4.148f,4.478f,4.753f,5.138f,3.333f,4.64f,4.348f,4.245f,
        4.834f,2.714f,4.007f,3.611f,
        4.86f,4.481f,5.215f,3.798792f,4.649f,5.242f,5.382f,5.491f};
    static_assert(UE_ARRAY_COUNT(Lines)==UE_ARRAY_COUNT(Length) && UE_ARRAY_COUNT(Lines)==int(EPortCall::City)+1 && UE_ARRAY_COUNT(Lines)<31);
    Caption=Lines[Id]; RadioLeft=Length[Id]+.18f;
    NextNotice=Age+RadioLeft+4.8f;
    const int First=int(EPortCall::Boundary);
    USoundBase* Sound=Id<First?Cues[48+Id].Get():ShoreCalls[Id-First].Get();
    if(Sound)
        Radio=UGameplayStatics::SpawnSound2D(this,Sound,VoiceLevel()*DockMix::Voice(bMuted,DockMix::Envelope(WarningHold)));
}

void ADockRunner::StepRadio(float Delta)
{
    if(Age<=.5f && Age+Delta>.5f) Announce(EPortCall::Welcome);
    if(RadioLeft<=0 && Age>=NextNotice && FinishTime<=0 && Offline<=0 && WarningHold<=0 && Age>6 && !Boss.Awake)
    {
        const double X=GetActorLocation().X;
        const auto Unheard=[this](EPortCall Call){return !(Heard & (1<<int(Call)));};
        if(FlushTime>0 && X<1250 && Unheard(EPortCall::Fish)) Announce(EPortCall::Fish);
        else if(Returned && Unheard(EPortCall::Deposit)) Announce(EPortCall::Deposit);
        else if(X<-7300 && Unheard(EPortCall::Glass)) Announce(EPortCall::Glass);
        else if(X>=-9200 && X<-4300 && FlushTime<=0 && Unheard(EPortCall::Sample)) Announce(EPortCall::Sample);
        else if(X>=-4850 && X<-600 && Unheard(EPortCall::Cable)) Announce(EPortCall::Cable);
        else if(X>=-1300 && X<1680 && Unheard(EPortCall::Gate)) Announce(EPortCall::Gate);
        else if(X>=1320 && X<5700 && Unheard(EPortCall::Boundary)) Announce(EPortCall::Boundary);
        else if(X>=2950 && Unheard(EPortCall::Pipe)) Announce(EPortCall::Pipe);
        else if(X>=4240 && Unheard(EPortCall::Shell)) Announce(EPortCall::Shell);
        else if(RecycledGuns && Unheard(EPortCall::Salvage)) Announce(EPortCall::Salvage);
        else if(X>=0 && Unheard(EPortCall::City)) Announce(EPortCall::City);
    }
    if(RadioLeft<=0) return;
    RadioLeft-=Delta;
    if(RadioLeft<=0)
    {
        Caption.Empty();
        if(PendingCall.IsSet()) Announce(PendingCall.GetValue());
        PendingCall.Reset();
    }
}

