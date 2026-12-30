#pragma once
#include "CoreMinimal.h"
#include "Arsenal.h"
#include "Threat.h"
#include "SpiderFuse.h"
#include "Tide.h"
#include "FieldGuide.h"

// Pixel positions relative to the 1800 x 1000 inventory panel.
struct FDockCell
{
    float Left, Top, Width, Height;

    static FDockCell Slot(int Row)
    {
        return {49,195+318.f*Row,416,294};
    }
    static int Hit(float X,float Y)
    {
        for(int i=0;i<DockCarry;++i)
        {
            const auto R=Slot(i);
            if(X>=R.Left && X<R.Left+R.Width && Y>=R.Top && Y<R.Top+R.Height) return i;
        }
        return -1;
    }
};

struct FPackEntry
{
    FGunRoll Gun{};
    int Loaded=0, Reserve=0;
    bool Owned=false;
};

struct FLootTag
{
    float X, Top, Anchor;
    int Slot, Grade, Element, Meters;
};

struct FFireHUD
{
    float Age=0, Health=100, Shield=65, MaxShield=65, AimAlpha=0, Spread=12, Reload01=0, DamagePulse=0;
    float PriorShield=0, PriorLife=0, LowPulse=0, LifeLost=0, ArmorLost=0;
    bool Disc=false, Fireball=false, Repairing=false, Rain=false, Pull=false, Snared=false, Acid=false;
    bool Shear=false, Harpoon=false, Slag=false, Returning=false;
    FFieldGuide::Lesson Lesson=FFieldGuide::None;
    float LessonTime=0;
    FString Hazard, Caption, NestWarning;
    float SweepETA=-1, Chill=0;
    bool Tethered=false;
    bool Outro=false;
    float HitAlpha=0, DamageAngle=0, Use01=0;
    int Mag=22, MagSize=22, Reserve=100, Grenades=2, Medkits=1, GunSlot=1, GunGrade=0, Element=0;
    int Honors=0, Eliminations=0, Total=DockPatrolCount, Salvaged=0, Locks=0, Deaths=0, Wave=1;
    bool ADS=false, Reloading=false, Critical=false, Eliminated=false, WeakAim=false, EMP=false;
    bool Paused=false, Won=false, Down=false, Muted=false, Loadout=false, Ready=true;
    char MenuKey=0;
    FString Objective, GunName, Prompt, Toast, EmptyHint;
    FString TargetName, LayerName, Vulnerable;
    float HP01=1, Guard01=0;
    int WeakElement=3;
    FString GroundInfo, GroundAmmo;
    int OfferGrade=-1;
    FGunRoll Offer{};
    FPackEntry Pack[DockCarry];
    int Selection=0, Hand=0;
    bool HoldTab=false, ShieldHit=false;
    float PlateBreak=0;
    int Charge=45, Socket=0;
    int Returned=0, LastCharge=0, LastAmmo=0, RecycledGuns=0, FreedFish=0, FreedCrabs=0;
    bool Receipt=false, NearCell=false;
    bool CircuitPage=false, Tried=false, Seated=false;
    FString PackHint, Contact, Status;
    int ContactTone=0;
    int Stage=0, Vital=0;
    float BossHP=0, BossEcho=0, Shout=0, Fuse=0, FuseMax=1;
    float Rocket40=48, Rocket60=95;
    float SpiderTime=0;
    bool InBlast=false;
    bool Counter=false, InZone=false, Sighted=false, Locked=false, Pounce=false, Far=false;
    FLootTag Tags[3]={};
    int TagCount=0, Roles=0;

    void ShowDrop(const FGunRoll& G,bool Dismantle=true,int ReturnedClip=-1,int Stock=0)
    {
        Offer=G;
        OfferGrade=G.Grade;
        const int Key=Hand+1;
        GroundAmmo=ReturnedClip>=0?FString::Printf(TEXT("匣 %d   备 %d"),ReturnedClip,Stock):FString();
        if(ReturnedClip>=0) Prompt=FString::Printf(TEXT("E   换回 %d 号位"),Key);
        else Prompt=FString::Printf(TEXT("E   替换 %d 号位"),Key);
        if(Dismantle) Prompt+=TEXT("   /   按住 X 拆解");
        GroundInfo=TEXT("换下的枪落地");
    }

    void AddTag(const FGunRoll& G,float X,float Y,int Meters,float W,float H)
    {
        if(TagCount==3 || X<154 || X>W-154 || Y>H-206) return;
        if(FMath::Abs(X-W*.5f)<264 && Y>H*.5f-190 && Y<H*.5f+271) return;
        float Top=Y-95;
        // Keep the leader on the case while lifting its label above health and ammo notices.
        const float Edge=FMath::Max(46.f,W*.5f-1110.f);
        if(X-137<Edge+467 && X+137>Edge && (Receipt || NearCell || PlateBreak>0 || DamagePulse>0 || LowPulse>0))
            Top=FMath::Min(Top,H-346);
        if(X+137>W-Edge-387 && X-137<W-Edge)
            Top=FMath::Min(Top,H-(EmptyHint.IsEmpty()?346:396));
        for(int i=0;i<TagCount;++i)
        {
            const auto& Other=Tags[i];
            if(FMath::Abs(X-Other.X)<286 && Top<Other.Anchor+6 && Y>Other.Top-6) return;
        }
        if(Top<273) return;
        Tags[TagCount++]={X,Top,Y,int(G.Kind),G.Grade,int(G.Element),Meters};
    }
    FString Relay, Banner;
};