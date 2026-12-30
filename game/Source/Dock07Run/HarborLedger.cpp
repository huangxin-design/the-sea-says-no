#include "HarborLedger.h"
#include "FirstShift.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <type_traits>

namespace
{
FString LedgerPath(int Index,int Schema=3)
{
    static const TCHAR* Names[]={TEXT("Automatic.sav"),TEXT("Manual.sav"),TEXT("Profile.sav")};
    const FString Root=FPaths::ProjectSavedDir()/TEXT("SaveGames/Dock07");
    return Index==2 || Schema==1?Root/Names[Index]:Root/(Schema==2?TEXT("R3"):TEXT("R6"))/Names[Index];
}

using FRecordHeader=DockLedger::FHeader;

template<class T>
bool DecodeLedger(const FString& Path,int Index,T& Result,uint32 Schema=3)
{
    static_assert(std::is_trivially_copyable_v<T>);
    if(IFileManager::Get().FileSize(*Path)!=int64(sizeof(T)+sizeof(FRecordHeader))) return false;
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()!=int(sizeof(T)+sizeof(FRecordHeader))) return false;
    FRecordHeader Header;
    FMemory::Memcpy(&Header,Bytes.GetData(),sizeof(Header));
    const uint8* Data=Bytes.GetData()+sizeof(Header);
    if(!Header.Accept(Index,FCrc::MemCrc32(Data,sizeof(T)),Index==2?1u:Schema)) return false;
    T Copy;
    FMemory::Memcpy(&Copy,Data,sizeof(Copy));
    if constexpr(!std::is_same_v<T,DockLedger::FProfile>)
    {
        if(!Copy.Valid(Schema==1)) return false;
    }
    else if(!Copy.Valid()) return false;
    Result=Copy;
    return true;
}

template<class T>
bool StoreLedger(int Index,const T& Data)
{
    if(!Data.Valid()) return false;
    const FString Path=LedgerPath(Index),Temp=Path+TEXT(".tmp"),Backup=Path+TEXT(".bak");
    auto& Files=IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(Path),true);
    FRecordHeader Header{0x44303730u+uint32(Index),Index==2?1u:3u,FCrc::MemCrc32(&Data,sizeof(T))};
    TArray<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(&Header),sizeof(Header));
    Bytes.Append(reinterpret_cast<const uint8*>(&Data),sizeof(Data));
    T Copy;
    if(!FFileHelper::SaveArrayToFile(Bytes,*Temp) || !DecodeLedger(Temp,Index,Copy)) return false;
    // Rotate only a known-good record. A truncated primary must not displace its recovery copy.
    const bool Previous=DecodeLedger(Path,Index,Copy);
    if(Previous && Files.Copy(*Backup,*Path,true)!=COPY_OK) return false;
    if(!Files.Move(*Path,*Temp,true) || !DecodeLedger(Path,Index,Copy)) return false;
    if(!Previous && !DecodeLedger(Backup,Index,Copy)) Files.Copy(*Backup,*Path,true);
    return true;
}

DockLedger::FPoint CompactPoint(const FVector& P){ return {float(P.X),float(P.Y),float(P.Z)}; }
FVector WorldPoint(const DockLedger::FPoint& P){return FVector(P.X,P.Y,P.Z);}
}

void ADockRunner::ReadLedger()
{
    const FString Path=LedgerPath(2);
    if(!DecodeLedger(Path,2,Desk.Options)) DecodeLedger(Path+TEXT(".bak"),2,Desk.Options);
    Sensitivity=.1f*Desk.Options.Value[DockLedger::Mouse];
    for(int i=0;i<2;++i)
    {
        int Schema=3;
        FString File=LedgerPath(i);
        while(Schema>1 && !FPaths::FileExists(File) && !FPaths::FileExists(File+TEXT(".bak")))
            File=LedgerPath(i,--Schema);
        const FString Backup=File+TEXT(".bak");
        auto Read=[&](auto& Record)
        {
            Desk.Valid[i]=DecodeLedger(File,i,Record,Schema);
            Desk.Recovered[i]=!Desk.Valid[i] && DecodeLedger(Backup,i,Record,Schema);
        };
        Desk.Legacy[i]=Schema==1;
        Desk.Imported[i]=Schema<3;
        if(Schema==3) Read(Desk.Runs[i]);
        else
        {
            DockLedger::FPriorRun Prior;
            Read(Prior);
            if(Desk.Valid[i] || Desk.Recovered[i]) Desk.Runs[i]=DockLedger::Upgrade(Prior);
        }
        Desk.Valid[i]|=Desk.Recovered[i];
        Desk.Damaged[i]=!Desk.Valid[i] && (FPaths::FileExists(File) || FPaths::FileExists(Backup));
    }
}

bool ADockRunner::WriteProfile()
{
    const bool Ok=StoreLedger(2,Desk.Options);
    if(!Ok)
    {
        if(Desk.Active()) DeskNotice=TEXT("设置无法写入磁盘");
        else Alert(TEXT("无法保存个人记录"));
    }
    return Ok;
}

bool ADockRunner::SaveRun(int Index)
{
    if(!bReady || Offline>0 || Kit.HP<=0 || FinishTime>0 || Drones.Num()!=DockPatrolCount+3 ||
       Fixtures.Num()!=DockLedger::Machines || Waste.Num()>DockPatrolCount) return false;
    DockLedger::FRun R;
    const auto When=FDateTime::Now();
    R.Day=When.GetMonth()*100+When.GetDay(); R.Clock=When.GetHour()*100+When.GetMinute();
    R.Weapon=EquippedSlot; R.Lives=Deaths; R.Cases=Looted; R.Recycled=RecycledGuns;
    R.Cells=Returned; R.Heard=Heard; R.Random=LootRNG.GetCurrentSeed(); R.Claw=GripTime;
    R.Hoist=Hoist.Fired?Hoist.Time:-1.f;
    R.Awakening=Boss.Awake; R.Nodes=Boss.Cleared; R.KitMode=bEMP; R.Kits=Kit.Medkits; R.Grenades=Kit.Grenades;
    R.Charge=Cell.Level; R.HP=Kit.HP; R.Shield=Kit.Shield; R.Seconds=Age;
    for(int i=0;i<DockCarry;++i) R.Pack[i].Take(Pack.Belt[i]);
    for(int i=0;i<Drones.Num();++i) R.Drones[i]={Drones[i].Armor.HP,Drones[i].Armor.Guard};
    for(int i=0;i<3;++i) R.Cover[i]=Panels[i].HP;
    for(int i=0;i<Fixtures.Num();++i)
    {
        if(Fixtures[i].Used) R.Mask|=1<<i;
        R.Cooldown[i]=Fixtures[i].Cooldown;
    }
    for(const auto& Item:Drops) if(!Item.Collected)
    {
        if(R.GearCount>=DockLedger::DropLimit) return false;
        auto& G=R.Gear[R.GearCount++];
        G.At=CompactPoint(Item.Destination); G.Type=int(Item.Kind); G.Counted=Item.Counted;
        G.Weapon.Take(Item.Weapon);
    }
    for(const auto& W:Waste)
    {
        auto& Scrap=R.Piles[R.PileCount++];
        Scrap.At=CompactPoint(W.Landing); Scrap.Model=W.Model;
        Scrap.Cell=W.Battery && W.Pull<=0;
    }
    if(!StoreLedger(Index,R)) return false;
    Desk.Runs[Index]=R;
    Desk.Valid[Index]=true; Desk.Imported[Index]=Desk.Legacy[Index]=Desk.Recovered[Index]=Desk.Damaged[Index]=false;
    return true;
}

// Run this only on a fresh level. Checkpoints never re-play kills, loot rolls, explosions or one-shot controls.
void ADockRunner::ContinueRun(int Index)
{
    const auto& R=Desk.Runs[Index];
    const bool Legacy=Desk.Legacy[Index];
    const int Second=Legacy?R.SecondGun():1;
    Pack.Belt[0]=R.Pack[Legacy?R.Weapon:0].Restore();
    Pack.Belt[1]=R.Pack[Second].Restore();
    Equip(Legacy?0:R.Weapon); Change=0;
    Deaths=R.Lives; Looted=R.Cases; RecycledGuns=R.Recycled; Returned=R.Cells; Heard=R.Heard;
    Boss.Awake=R.Awakening!=0; Boss.Cleared=R.Nodes;
    Boss.Handoff=Boss.Fighting()?1.3f:0.f;
    bEMP=R.KitMode!=0; Kit.Medkits=R.Kits; Kit.Grenades=R.Grenades; Cell.Level=R.Charge;
    Kit.HP=PriorLife=R.HP; Kit.Shield=PriorShield=R.Shield; Age=R.Seconds;
    Kills=R.Kills(); Checkpoint=R.Stop();
    Archive={Checkpoint,Boss.Cleared};
    for(int i=0;i<Drones.Num();++i)
    {
        auto& Unit=Drones[i];
        Unit.Armor.HP=FMath::Min(Unit.Armor.MaxHP,R.Drones[i].HP);
        Unit.Armor.Guard=FMath::Min(Unit.Armor.MaxGuard,R.Drones[i].Guard);
        if(Unit.Armor.HP>0) continue;
        Unit.DeadTime=2.f;
        Unit.Charge->SetVisibility(false);
        if(Unit.Anchored) Unit.Mount->SetVisibility(false,true);
        else
        {
            Unit.Hull->SetVisibility(false,true);
            for(auto* Rotor:Unit.Rotors) if(Rotor) Rotor->SetVisibility(false);
        }
    }
    if(Boss.Fighting())
    {
        const auto& Node=Drones[Boss.Target()].Armor;
        Boss.Echo=Boss.Fraction(Node.HP+Node.Guard);
    }
    for(int i=0;i<3;++i)
    {
        auto& Panel=Panels[i];
        if(R.Cover[i]>=Panel.HP || !Panel.Stop) continue;
        HitPanel(i,Panel.HP-R.Cover[i],Panel.Stop->GetActorLocation(),true);
        for(auto& T:Panel.Tiles) if(T.Age>0) T.Age=2.f;
    }
    StepPanels(0);
    for(int i=0;i<Fixtures.Num();++i)
    {
        auto& F=Fixtures[i];
        F.Cooldown=R.Cooldown[i];
        if(F.Used || !(R.Mask&(1<<i))) continue;
        F.Used=true;
        if(F.Kind==EDockFixture::Capacitor)
        {
            F.Owner->SetActorEnableCollision(false);
            if(F.Drum) F.Drum->DestroyComponent();
        }
        if(F.Kind==EDockFixture::Locker)
            if(auto* Case=F.Owner->FindComponentByClass<UStaticMeshComponent>())
            {
                Case->CreateDynamicMaterialInstance(0);
                Case->SetScalarParameterValueOnMaterials(TEXT("Spent"),1.f);
            }
        if(F.Kind==EDockFixture::Control)
        {
            Pilot[F.Index]->SetVectorParameterValueOnMaterials(TEXT("Tint"),FVector(.018,.41,.21));
            if(F.Index==1) FlushTime=2.2f;
            if(F.Index==2) GripTime=R.Claw;
        }
    }
    if(R.Hoist>=0)
    {
        Hoist.Fired=true; Hoist.Time=R.Hoist;
        if(Hoist.Time>=FSalvageCrane::Land)
            Magnet->SetVectorParameterValueOnMaterials(TEXT("Accent"),FVector(.002,.015,.018));
    }
    StepQuay(0);
    for(int i=0;i<R.GearCount;++i)
    {
        const auto& G=R.Gear[i];
        const auto P=WorldPoint(G.At);
        GiveLoot(P,EDockLoot(G.Type),G.Weapon.Kind,G.Weapon.Grade,G.Weapon.Element);
        auto& Item=Drops.Last();
        if(P.X>=0) Item.Destination=P;
        Item.Origin=Item.Destination;
        Item.Counted=G.Counted!=0; Item.Life=1.f;
        if(Item.Kind==EDockLoot::Weapon){ Item.Weapon=G.Weapon.Restore(); ColorDrop(Item); }
    }
    for(int i=0;i<R.PileCount;++i)
    {
        const auto& P=R.Piles[i];
        auto& Scrap=Waste.AddDefaulted_GetRef();
        Scrap.Origin=Scrap.Landing=WorldPoint(P.At); Scrap.Model=P.Model; Scrap.Age=1.f;
        Scrap.Mesh=Part(ScrapModel(P.Model));
        FHitResult Deck;
        const bool Floor=TraceWorld(Scrap.Landing+FVector(0,0,12),Scrap.Landing-FVector(0,0,9),Deck);
        const FVector Up=Floor && Deck.ImpactNormal.Z>.81?FVector(Deck.ImpactNormal):FVector::UpVector;
        Scrap.Rest=FRotationMatrix::MakeFromZ(Up).ToQuat()*FQuat(FVector::UpVector,FMath::DegreesToRadians(i*137.));
        Scrap.Mesh->SetWorldLocationAndRotation(Scrap.Landing,Scrap.Rest);
        if(P.Cell)
        {
            Scrap.Battery=Part(TEXT("E_DryCell"));
            Scrap.Battery->SetVisibility(false);
        }
    }
    Respawn();
    if(Legacy)
    {
        for(int i=0;i<DockSlots+R.Spares;++i)
        {
            const auto& W=R.Pack[i];
            if(i==R.Weapon || i==Second || W.Kind<0) continue;
            GiveLoot(GetActorLocation(),EDockLoot::Weapon,W.Kind,W.Grade,W.Element);
            auto& Item=Drops.Last();
            Item.Weapon=W.Restore();
            Item.Counted=true;
            ColorDrop(Item);
        }
    }
    LootRNG.Initialize(R.Random);
    Protection=3.f;
    if(Legacy && Drops.Num()>R.GearCount)
    {
        Alert(TEXT("旧档转入   /   其余武器留在检查点"),4.f);
        return;
    }
    Alert(Index==0?TEXT("自动存档已读取   /   已返回检查点"):TEXT("手动存档已读取   /   已返回检查点"));
}

void ADockRunner::NoteProgress(float Delta)
{
    BadgeLeft=FMath::Max(0.f,BadgeLeft-Delta);
    const bool All=Fixtures[Terminal+1].Used && Fixtures[Terminal+2].Used && Fixtures[Terminal+3].Used;
    const int Won=Desk.Options.Earn(Returned,RecycledGuns,All,Kills,Boss.Cleared,FinishTime>=2.7f,
        FreedFish+(FlushTime>0?1:0),Deaths);
    if(Won)
    {
        WriteProfile();
        for(int i=0;i<DockLedger::Badges;++i) if(Won&(1<<i)) Badge=i;
        BadgeLeft=2.7f;
    }
    if(Kit.HP>0 && Offline<=0 && FinishTime<=0 && Archive.Due(Checkpoint,Boss.Cleared,Age))
    {
        const bool Saved=SaveRun(0);
        if(!Saved && Archive.RetryAfter==0) Alert(TEXT("自动存档写入失败   /   请尝试手动保存"),3.f);
        if(Saved && Archive.RetryAfter>0) Alert(TEXT("自动存档已恢复"),1.7f);
        Archive.Record(Saved,Checkpoint,Boss.Cleared,Age);
    }
}
