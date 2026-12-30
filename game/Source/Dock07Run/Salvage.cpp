#include "FirstShift.h"
#include "Gear.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

void ADockRunner::RecoverRounds(int Magazines)
{
    int Slot=EquippedSlot;
    int Added=Pack.Recover(Slot,Magazines);
    if(!Added){ Slot=1-Slot; Added=Pack.Recover(Slot,Magazines); }
    if(!Added) return;
    SpareSlot=Slot;
    SpareAmmo=Added;
    SpareTime=1.65f;
    Cue(DockSFX::ClipOut,.49f);
}

void ADockRunner::ColorDrop(FLooseGear& Item)
{
    static const FLinearColor Paint[]={{.91f,.91f,.83f},{.014f,.247f,.98f},{.427f,.026f,.92f},{1.f,.193f,.009f}};
    const int Grade=Item.Weapon.Gun.Grade;
    Item.Mesh->SetVectorParameterValueOnMaterials(TEXT("Coat"),FVector(Paint[Grade]));
    Item.Beam->SetVectorParameterValueOnMaterials(TEXT("Tint"),FVector(Paint[Grade]*3.22f));
    Item.Beam->SetWorldScale3D(FVector(.029f+.003f*Grade,.029f+.003f*Grade,1.42f));
}

FVector ADockRunner::LootFloor(const FVector& Origin) const
{
    FVector Floor=Origin;
    // Gear from an approaching patrol lands inside the sea wall.
    if(Floor.X>=0 && Floor.Y>487) { Floor.Y=144; Floor.Z=FMath::Max(Floor.Z,366.); }
    if(Floor.X>=0)
    {
        FHitResult Hit;
        if(TraceWorld(Floor+FVector(0,0,15),Floor-FVector(0,0,900),Hit)) Floor=Hit.ImpactPoint;
        else Floor.Z=0;
    }
    return GearLanding(Floor);
}

void ADockRunner::GiveLoot(const FVector& Origin,EDockLoot Kind,int Slot,int Grade,int Element)
{
    const FVector Floor=LootFloor(Origin);
    FLooseGear& Item=Drops.AddDefaulted_GetRef();
    Item.Origin=Origin;
    Item.Kind=Kind;
    Item.Destination=Floor+FVector(0,0,Kind==EDockLoot::Weapon?34:21);
    FName Name=TEXT("Ammo");
    FLinearColor Tint(.73f,.83f,.85f);
    if(Kind==EDockLoot::Weapon)
    {
        if(Element<0) Element=LootRNG.RandRange(0,3);
        Item.Weapon.Equip(DockRoll(LootRNG.GetUnsignedInt(),EGunKind(Slot),EElement(Element),Grade));
        Name=TEXT("Case"); Tint=DockGear::Rarity(Grade);
    }
    if(Kind==EDockLoot::Grenade){Name=TEXT("Grenade"); Tint=FLinearColor(.92f,.53f,.12f);}
    if(Kind==EDockLoot::Aid){Name=TEXT("Med"); Tint=FLinearColor(.21f,1,.59f);}
    Item.Mesh=Part(Name);
    Item.Mesh->SetWorldLocation(Origin);
    Item.Mesh->SetCastShadow(true);
    Item.Beam=Lit(TEXT("Cylinder"),Tint*2.6f);
    Item.Beam->SetWorldScale3D(FVector(.021,.021,Kind==EDockLoot::Weapon?1.42:.86));
    Item.Beam->SetVisibility(false);
    if(Kind==EDockLoot::Weapon) ColorDrop(Item);
}

void ADockRunner::StepLoot(float dt)
{
    AimDrop=AimFixture=-1;
    double Best=-1;
    auto Rate=[&](const FVector& Point,AActor* Ignore,bool Usable,bool Switch=false)
    {
        const FVector V=Point-View();
        const double Dist=V.Size();
        if(Dist>328 || Dist<2) return false;
        const double Dot=FVector::DotProduct(V,Dir())/Dist;
        const double Score=DockFocusScore(Dist,Dot,Usable,Switch);
        if(Score<=Best || !Clear(View(),Point,Ignore)) return false;
        Best=Score;
        return true;
    };
    for(int i=0;i<Fixtures.Num();++i)
    {
        auto& F=Fixtures[i];
        F.Cooldown=FMath::Max(0.f,F.Cooldown-dt);
        if(F.Used || F.Kind==EDockFixture::Capacitor) continue;
        if(F.Kind==EDockFixture::Control)
        {
            if(Rate(F.Position,nullptr,true,true)) AimFixture=i;
            continue;
        }
        const bool End=i==Terminal && Kills==DockPatrolCount && Boss.Cleared==3;
        const bool Surge=i==Terminal && Boss.Fighting();
        const bool Usable=End || F.Kind==EDockFixture::Locker || (F.Cooldown<=0 && (Surge || DockNeedsSupply(Pack,Kit)));
        if(Rate(F.Position,F.Owner,Usable,End || Surge)) AimFixture=i;
    }
    for(int i=0;i<Drops.Num();++i)
    {
        auto& Item=Drops[i];
        if(Item.Collected) continue;
        Item.Life+=dt;
        const float T=FMath::Min(1.f,Item.Life*1.83f);
        FVector P=FMath::Lerp(Item.Origin,Item.Destination,T);
        P.Z+=39*FMath::Sin(PI*T)+3.6f*FMath::Sin(Age*2.5f+i);
        Item.Mesh->SetWorldLocationAndRotation(P,FRotator(0,Age*34+i*53,6*FMath::Sin(Age*1.6f)));
        const float Lift=Item.Kind==EDockLoot::Weapon?71:43;
        Item.Beam->SetWorldLocation(P+FVector(0,0,Lift));
        Item.Beam->SetVisibility(T>.9f);
        if(T>.28f && (!Item.Counted || Item.Life>=.32f) && Rate(P,nullptr,DockCanTake(Item.Kind,Pack,Kit)))
        {
            AimDrop=i; AimFixture=-1;
        }
    }
    if(Salvaging<0) return;
    if(AimDrop!=Salvaging || !CanDismantle())
    {
        StopSalvage();
        return;
    }
    ReclaimTime+=dt;
    if(ReclaimTime<.55f) return;
    FLooseGear& Item=Drops[Salvaging];
    const int Ammo=Gun().Reserve, Count=Kit.Grenades;
    if(Kit.Salvage(Gun(),Item.Weapon.Gun.Grade,Cell.Level))
    {
        const FVector Start=Item.Mesh->GetComponentLocation();
        const FVector End=View()+Dir()*42-FVector(0,0,14);
        Event(EFireFX::Trail,Start,End,FLinearColor(.115f,.68f,.76f),.13f,1.3f);
        Stroke(TEXT("X_Fault"),Start,End-Start,FVector(.52,.52,.31),.15f,0,(End-Start)*3.2f,5);
        Alert(RecycleReceipt(Ammo,Count));
        Take(Item);
    }
    else Alert(TEXT("补给已满  /  装备保留在原地"));
    StopSalvage();
}

bool ADockRunner::CanDismantle() const
{
    return DockHandsFree(bAim,bTrigger || bTap,ADS) && Change<=0 && Throwing<=0 && Loading<=0 &&
        Drops.IsValidIndex(AimDrop) && Drops[AimDrop].Kind==EDockLoot::Weapon &&
        Kit.CanSalvage(Gun(),Drops[AimDrop].Weapon.Gun.Grade,Cell.Level);
}

void ADockRunner::StartSalvage()
{
    if(bReadout) return;
    if(Playing() && CanDismantle()){ ReclaimTime=0; Salvaging=AimDrop; }
}

FString ADockRunner::RecycleReceipt(int Ammo,int Grenades)
{
    ++RecycledGuns;
    const int Before=Cell.Level;
    GrantCharge(32);
    FString Report=TEXT("拆解回收  /");
    if(Cell.Level>Before) Report+=FString::Printf(TEXT("  充能 +%d"),Cell.Level-Before);
    if(Gun().Reserve>Ammo) Report+=FString::Printf(TEXT("  备弹 +%d"),Gun().Reserve-Ammo);
    if(Grenades<Kit.Grenades) Report+=TEXT("  手雷 +1");
    return Report;
}

void ADockRunner::StopSalvage()
{
    Salvaging=-1;
    ReclaimTime=0;
}

void ADockRunner::Take(FLooseGear& Item)
{
    Item.Mesh->DestroyComponent();
    Item.Beam->DestroyComponent();
    Item.Collected=true;
    if(Salvaging==AimDrop && AimDrop>=0) Cue(DockSFX::Salvage,.78f);
    else
    {
        if(!Item.Counted) ++Looted;
        Cue(20);
    }
    AimDrop=-1;
}

void ADockRunner::Acquire(FLooseGear& Item)
{
    bool Consume=true;
    if(Item.Kind==EDockLoot::Weapon)
    {
        Pack.Exchange(EquippedSlot,Item.Weapon);
        Equip(EquippedSlot);
        SpareTime=0;
        Consume=false;
        ColorDrop(Item);
        Alert(FString::Printf(TEXT("%d 号位已换枪   /   旧枪留在原地"),EquippedSlot+1));
    }
    else if(Item.Kind==EDockLoot::Ammo)
    {
        bool Supplied=false;
        for(auto& W:Pack.Belt) Supplied|=W.Restock(2);
        if(!Supplied){Cue(DockSFX::Deny,.56f); Alert(TEXT("备弹已满"));return;}
        Alert(TEXT("弹药补充"));
    }
    else if(Item.Kind==EDockLoot::Aid)
    {
        if(Kit.Medkits>=4){Cue(DockSFX::Deny,.56f); Alert(TEXT("医疗包已满"));return;}
        ++Kit.Medkits;
        Alert(TEXT("医疗包  +1"));
    }
    else
    {
        if(Kit.Grenades>=5){Cue(DockSFX::Deny,.56f); Alert(TEXT("手雷已满"));return;}
        ++Kit.Grenades;
        Alert(TEXT("手雷  +1"));
    }
    if(Consume){ Take(Item); return; }
    if(!Item.Counted){ ++Looted; Item.Counted=true; }
    Item.Life=0; Item.Origin=Item.Destination;
    Cue(20);
    AimDrop=-1;
}

void ADockRunner::Interact()
{
    if(bReadout)
    {
        if(Selection!=EquippedSlot) Equip(Selection);
        PackNotice=FString::Printf(TEXT("%d 号位   /   已装备 %s"),EquippedSlot+1,DockGear::WeaponName(Current));
        return;
    }
    if(!Playing() || !DockHandsFree(bAim,bTrigger || bTap,ADS)) return;
    StopSalvage();
    const int ShownDrop=AimDrop, ShownFixture=AimFixture;
    StepLoot(0);
    if(AimDrop!=ShownDrop || AimFixture!=ShownFixture) return;
    if(AimDrop>=0)
    {
        Acquire(Drops[AimDrop]);
        return;
    }
    if(AimFixture<0) return;
    auto& F=Fixtures[AimFixture];
    if(F.Kind==EDockFixture::Control){ UsePanel(F); return; }
    if(Terminal==AimFixture && Kills==DockPatrolCount && Boss.Cleared==3){ Drain();return; }
    if(F.Kind==EDockFixture::Supply)
    {
        if(F.Cooldown>0){Cue(DockSFX::Deny,.56f); Alert(TEXT("补给站重置中"));return;}
        const bool Surge=AimFixture==Terminal && Boss.Fighting();
        if(!DockSupply(Pack,Kit) && !Surge){ Cue(DockSFX::Deny,.56f); Alert(TEXT("补给已满")); return; }
        F.Cooldown=18;
        Cue(21);
        if(Surge)
        {
            auto& Relay=Drones[Boss.Target()];
            ResetDeck(true);
            Stun(Relay,2.65f);
            Arc(F.Position,WeakSpot(Relay),2.6f);
            Event(EFireFX::Hex,WeakSpot(Relay),FVector(0,0,89),FLinearColor(.08f,.64f,1),.68f,332);
            Cue(23,1.f,F.Position);
            Alert(TEXT("接地放电   /   清除幼蟹   中继瘫痪"),2.3f);
        }
        else Alert(TEXT("补给完毕  /  弹药  手雷  医疗"));
    }
    else if(F.Kind==EDockFixture::Locker && !F.Used)
    {
        F.Used=true;
        if(auto* Container=F.Owner->FindComponentByClass<UStaticMeshComponent>())
        {
            Container->CreateDynamicMaterialInstance(0);
            Container->SetScalarParameterValueOnMaterials(TEXT("Spent"),1.f);
        }
        const int Slot=F.Index==0?3:F.Index==1?4:LootRNG.RandRange(0,DockSlots-1);
        const int Element=F.Index==0?int(EElement::Arc):F.Index==1?int(EElement::Heat):-1;
        GiveLoot(F.Position+FVector(0,0,75),EDockLoot::Weapon,Slot,F.Index>=2?3:2,Element);
        for(auto& W:Pack.Belt) W.Restock(1);
        Cue(DockSFX::Locker,.78f,F.Position);
        Alert(TEXT("武器箱解锁  /  E 取用装备"));
    }
    AimFixture=-1;
}

void ADockRunner::Heal()
{
    if(!Playing() || bReadout) return;
    if(!Kit.Heal()){ Cue(DockSFX::Deny,.56f); Alert(Kit.HP>=100?TEXT("生命已满"):TEXT("缺少医疗包"));return; }
    Cue(22);
    Alert(TEXT("伤口处理完成"));
}

void ADockRunner::Drain()
{
    // E can be pressed between the last killing shot and the next checkpoint tick.
    Archive.RetryAfter=0;
    NoteProgress(0.f);
    ClearEnemyShots(); ClearMetal();
    ClearKeys();
    GetCharacterMovement()->StopMovementImmediately();
    for(auto& Shot:Rounds)
    {
        Shot.Shape->DestroyComponent();
        if(Shot.Trail) Shot.Trail->DestroyComponent();
    }
    Rounds.Reset();
    for(auto& Item:Drops) if(!Item.Collected)
    {
        Item.Mesh->SetVisibility(false);
        Item.Beam->SetVisibility(false);
    }
    Weapon->SetVisibility(false,true);
    Camera->bUsePawnControlRotation=false;
    FinishTime=.001f;
    StepCarrier(0.f);
    Announce(Returned>=3?EPortCall::Listen:Returned?EPortCall::Parcel:EPortCall::Release);
    Cue(24,.63f);
}