#include "Dispatch.h"
#include "FirstShift.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"

void ADockRunner::MenuCue(int Id)
{
    if(Cues.IsValidIndex(Id-1) && Volume()>0)
        UGameplayStatics::PlaySound2D(this,Cues[Id-1],Volume()*.41f);
}

void ADockRunner::StartDesk()
{
    bDeskReady=true;
    const auto* Game=GetWorld()->GetAuthGameMode();
    const FString Route=Game?UGameplayStatics::ParseOption(Game->OptionsString,TEXT("D07")):FString();
    if(Route==TEXT("New")){ ReleaseDesk(); return; }
    if(Route==TEXT("Auto") || Route==TEXT("Manual"))
    {
        const int Index=Route==TEXT("Manual")?1:0;
        if(Desk.Valid[Index])
        {
            ContinueRun(Index);
            ReleaseDesk();
            return;
        }
        DeskNotice=TEXT("读取失败   /   原记录已保留");
    }
    Desk.Show(EDispatch::Title);
    ShowDesk();
}

void ADockRunner::PlotRoute()
{
    if(Desk.Screen==EDispatch::Chart){DeskReturn();return;}
    if(Desk.Screen!=EDispatch::Pause && !Playing()) return;
    using Point=FDockDesk::FPoint;
    auto& Sheet=Desk.Plan;
    Sheet={};
    const FVector Here=GetActorLocation();
    Sheet.Player=Point::At(Here.X,Here.Y);
    Sheet.Yaw=FMath::DegreesToRadians(float(GetControlRotation().Yaw));
    Sheet.Cells=Returned;Sheet.Nodes=Boss.Cleared;
    for(int i=0;i<Drones.Num();++i)
    {
        const auto& E=Drones[i];
        if(E.Armor.HP<=0 || E.Inbound<0 || (E.Anchored && !Boss.Exposed(i))) continue;
        Sheet.Enemy[Sheet.Active++]=Point::At(E.Pos.X,E.Pos.Y);
    }
    for(const auto& W:Waste) if(W.Battery && W.Pull<=0)
        Sheet.Battery[Sheet.Loose++]=Point::At(W.Landing.X,W.Landing.Y);
    for(int i=0;i<4;++i)
    {
        const auto& F=Fixtures[Terminal-3+i];
        Sheet.Station[i]=Point::At(F.Position.X,F.Position.Y);
        Sheet.Charged[i]=F.Cooldown<=0;
    }
    for(int i=0;i<3;++i)
    {
        const auto& F=Fixtures[Terminal+1+i];
        Sheet.Device[i]=Point::At(F.Position.X,F.Position.Y);
        Sheet.Used[i]=F.Used;
    }
    DeskNotice.Empty();
    Desk.Previous=Desk.Screen;
    Desk.Show(EDispatch::Chart);
    ShowDesk();
    MenuCue(DockSFX::PackOpen);
}

void ADockRunner::ShowDesk()
{
    ClearKeys(false);
    Desk.Time=FPlatformTime::Seconds();
    Desk.CanSave=Offline<=0 && Kit.HP>0;
    Desk.Kills=Kills; Desk.Region=DockWave(Checkpoint)-1; Desk.Seconds=int(Age);
    if(IsValid(Radio)) Radio->SetPaused(true);
    UGameplayStatics::SetGamePaused(this,true);
    if(auto* PC=Cast<APlayerController>(Controller))
    {
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        PC->bShowMouseCursor=true;
    }
    if(IsValid(Ambience)) Ambience->SetVolumeMultiplier(.1f*Volume());
}

void ADockRunner::ReleaseDesk()
{
    if(IsValid(Narration)) Narration->Stop();
    Narration=nullptr;
    // One sealed pouch at the gantry approach. A saved pouch is restored by the loot ledger.
    if(!Desk.InField && Age==0 && Kills==0 && Drops.IsEmpty()) GiveLoot(FVector(-3590,257,32),EDockLoot::Ammo);
    Desk.InField=true;
    Desk.Show(EDispatch::Field);
    DeskNotice.Empty();
    ClearKeys(false);
    if(auto* PC=Cast<APlayerController>(Controller))
    {
        PC->bShowMouseCursor=false;
        PC->SetInputMode(FInputModeGameOnly());
    }
    UGameplayStatics::SetGamePaused(this,false);
    if(IsValid(Radio)) Radio->SetPaused(false);
    if(IsValid(Ambience)) Ambience->SetVolumeMultiplier(.26f*Volume());
    StepSound(0);
}

// The world is paused. Use the HUD's monotonic clock so focus, captions and narration remain in sync.
void ADockRunner::TickDesk()
{
    Desk.Time=FPlatformTime::Seconds();
    if(auto* PC=Cast<APlayerController>(Controller))
    {
        float MX=0,MY=0;
        int SX=0,SY=0;
        PC->GetViewportSize(SX,SY);
        const float S=FMath::Min(SX/1920.f,SY/1080.f);
        if(S>0 && PC->GetMousePosition(MX,MY)) Desk.Hover((MX-SX*.5f)/S+960,(MY-SY*.5f)/S+540);
    }
    if(Desk.Screen!=EDispatch::File) return;
    if(!Desk.PageHold) Desk.Lead=float(Desk.Time-Desk.PageStart);
    if(Desk.Options.Value[DockLedger::Turn] && Desk.PageOver()) TurnPage();
}

void ADockRunner::OpenPage(int Page)
{
    if(IsValid(Narration)) Narration->Stop();
    Desk.Show(EDispatch::File);
    Desk.Page=Page;
    Desk.Lead=0;
    Desk.PageStart=FPlatformTime::Seconds();
    Desk.PageHold=false;
    MenuCue(DockSFX::ClipOut);
    Narration=UGameplayStatics::SpawnSound2D(this,BriefCalls[Page],.85f*VoiceLevel());
}

void ADockRunner::TurnPage()
{
    if(Desk.Page<2) OpenPage(Desk.Page+1);
    else ReleaseDesk();
}

void ADockRunner::PageHold()
{
    if(Desk.Screen!=EDispatch::File) return;
    Desk.PageHold=!Desk.PageHold;
    if(IsValid(Narration)) Narration->SetPaused(Desk.PageHold);
    if(!Desk.PageHold) Desk.PageStart=FPlatformTime::Seconds()-Desk.Lead;
}

void ADockRunner::Request(ERequisition Action,int Index)
{
    if(Action==ERequisition::Reload && !Desk.Valid[Index]) return;
    if((Action==ERequisition::Begin && !Desk.Valid[0] && !Desk.Damaged[0]) || (Action==ERequisition::Reload && !Desk.InField)
        || (Action==ERequisition::Write && !Desk.Valid[1] && !Desk.Damaged[1]))
    {
        ExecuteRequest(Action,Index);
        return;
    }
    Desk.Ask(Action,Index);
}

void ADockRunner::ExecuteRequest(ERequisition Action,int Index)
{
    if(Action==ERequisition::Begin){ OpenPage(0); return; }
    if(Action==ERequisition::Quit)
    {
        UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(GetController()),EQuitPreference::Quit,false);
        return;
    }
    if(Action==ERequisition::Write)
    {
        Desk.Show(EDispatch::Pause);
        DeskNotice=SaveRun(1)?TEXT("手动保存完成   /   读取时从检查点出发"):TEXT("保存失败   /   请检查磁盘空间");
        return;
    }
    if(Action==ERequisition::Reload && !Desk.InField)
    {
        ContinueRun(Index);
        ReleaseDesk();
        return;
    }
    const TCHAR* Route=Action==ERequisition::Reload?(Index?TEXT("D07=Manual"):TEXT("D07=Auto")):
        Action==ERequisition::Replay?TEXT("D07=New"):TEXT("D07=Title");
    Desk.Show(EDispatch::Travel);
    ClearKeys(false);
    UGameplayStatics::SetGamePaused(this,false);
    UGameplayStatics::OpenLevel(this,TEXT("/Game/Dock07/Maps/L_Dock07"),true,Route);
}

void ADockRunner::Adjust(int Index,int Direction)
{
    if(Index==DockLedger::Size) Desk.Options.Reset();
    else Desk.Options.Adjust(Index,Direction);
    Sensitivity=Desk.Options.Value[DockLedger::Mouse]*.1f;
    if(Index==DockLedger::Master || Index==DockLedger::Size) bMuted=false;
    if(IsValid(Ambience)) Ambience->SetVolumeMultiplier((Desk.Active()?.1f:.26f)*Volume());
    DeskNotice.Empty();
    WriteProfile();
    if(Desk.Active()) MenuCue();
}

void ADockRunner::DeskStep(int Direction)
{
    if(Desk.Screen==EDispatch::Tune && Desk.Focus<DockLedger::Size) Adjust(Desk.Focus,Direction);
    else if(Desk.Screen==EDispatch::File)
    {
        if(Direction>0) TurnPage();
        else if(Desk.Page>0) OpenPage(Desk.Page-1);
    }
    else if(Desk.Active()) Desk.Move(Direction);
}
void ADockRunner::DeskLeft(){ DeskStep(-1); }
void ADockRunner::DeskRight(){ DeskStep(1); }

void ADockRunner::DeskReturn()
{
    DeskNotice.Empty();
    if(Desk.Screen==EDispatch::Confirm){Desk.Show(Desk.Previous,Desk.Prior);return;}
    if(Desk.Screen==EDispatch::Chart)
    {
        if(Desk.Previous==EDispatch::Pause) Desk.Show(EDispatch::Pause,7);
        else ReleaseDesk();
        return;
    }
    if(Desk.Screen==EDispatch::File){ReleaseDesk();return;}
    if(Desk.Screen==EDispatch::Pause){ReleaseDesk();return;}
    if(Desk.Screen==EDispatch::Title){ Request(ERequisition::Quit); return; }
    if(Desk.Screen==EDispatch::Travel) return;
    const int Offset=Desk.Screen==EDispatch::Load?1:Desk.Screen==EDispatch::Medals?2:3;
    Desk.Show(Desk.InField?EDispatch::Pause:EDispatch::Title,Offset+int(Desk.InField));
    MenuCue(DockSFX::PackClose);
}

void ADockRunner::DeskClick()
{
    auto* PC=Cast<APlayerController>(Controller);
    float MX=0,MY=0;
    if(!PC || !PC->GetMousePosition(MX,MY)) return;
    int SX=0,SY=0;
    PC->GetViewportSize(SX,SY);
    const float S=FMath::Min(SX/1920.f,SY/1080.f);
    if(S<=0) return;
    const float X=(MX-SX*.5f)/S+960;
    const int I=Desk.Hit(X,(MY-SY*.5f)/S+540);
    if(I<0) return;
    Desk.Focus=I;
    if(Desk.Screen==EDispatch::File && I!=0)
    {
        if(I==1) ReleaseDesk(); else PageHold();
        return;
    }
    if(Desk.Screen==EDispatch::Tune && I<DockLedger::Size)
    {
        Adjust(I,Desk.OptionStep(I,X));
        return;
    }
    DeskAccept();
}

void ADockRunner::DeskAccept()
{
    const int I=Desk.Focus;
    if(!Desk.Active())
    {
        if(FinishTime>=3) ExecuteRequest(ERequisition::Home,0);
        return;
    }
    DeskNotice.Empty();
    // Enter is the printed next-page shortcut, even when the pointer rests on Skip.
    if(Desk.Screen==EDispatch::File){ TurnPage(); return; }
    if(Desk.Screen==EDispatch::Tune)
    {
        if(I<=DockLedger::Size) Adjust(I,1);
        else DeskReturn();
        return;
    }
    if(Desk.Screen==EDispatch::Medals || Desk.Screen==EDispatch::Chart){ DeskReturn(); return; }
    if(Desk.Screen==EDispatch::Pause && I==7){ PlotRoute(); return; }
    if(Desk.Screen==EDispatch::Confirm)
    {
        if(I==0) DeskReturn();
        else ExecuteRequest(Desk.Action,Desk.Choice);
        return;
    }
    if(Desk.Screen==EDispatch::Load)
    {
        if(I==2){ DeskReturn();return; }
        if(!Desk.Valid[I])
        {
            DeskNotice=Desk.Damaged[I]?TEXT("此记录无法读取"):TEXT("这里还没有存档");
            MenuCue(DockSFX::Deny);
            return;
        }
        Request(ERequisition::Reload,I);
        return;
    }
    if(Desk.Screen==EDispatch::Travel) return;
    MenuCue(DockSFX::PackOpen);
    const bool Paused=Desk.Screen==EDispatch::Pause;
    if(I==0)
    {
        if(Paused) ReleaseDesk();
        else Request(ERequisition::Begin);
    }
    else if(Paused && I==1)
    {
        if(!Desk.CanSave){DeskNotice=TEXT("重建完成后可保存"); return;}
        Request(ERequisition::Write);
    }
    else if(I==1+int(Paused)) Desk.Show(EDispatch::Load,!Desk.Valid[0] && Desk.Valid[1]?1:0);
    else if(I==2+int(Paused)) Desk.Show(EDispatch::Medals);
    else if(I==3+int(Paused)) Desk.Show(EDispatch::Tune);
    else if(Paused && I==5) Request(ERequisition::Home);
    else Request(ERequisition::Quit);
}
