#include "FirstShift.h"
#include "Gear.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"

void ADockRunner::Describe(FFireHUD& D) const
{
    const auto& G=Gun().Gun;
    D.Ready=bReady;
    D.Paused=!bReadout && UGameplayStatics::IsGamePaused(this);
    D.Won=FinishTime>=3; D.Down=Offline>0; D.Loadout=bReadout;
    if(D.Paused) D.MenuKey=PauseChoice.Prompt(FPlatformTime::Seconds());
    if(Desk.Options.Value[DockLedger::Captions]) D.Caption=Caption;
    D.Age=FMath::Max(Age-FinishTime,0.f); D.Muted=Volume()<=0;
    D.Health=Kit.HP; D.Shield=Kit.Shield; D.AimAlpha=ADS;
    D.Grenades=Kit.Grenades; D.Medkits=Kit.Medkits; D.EMP=bEMP;
    D.DamagePulse=Hurt/.54f; D.DamageAngle=DamageBearing;
    D.ShieldHit=Loss.Life<=0; D.PlateBreak=PlateBreak/.88f;
    D.PriorShield=PriorShield; D.PriorLife=PriorLife;
    D.ArmorLost=Loss.Armor; D.LifeLost=Loss.Life;
    if(Kit.HP<=25 && Kit.Shield<=0)
        D.LowPulse=.39f+.49f*FMath::Clamp((HeartIn-.45f)/.45f,0.f,1.f);
    if(Confirm>0)
    {
        switch(LastContact)
        {
        case EContact::Break: D.Contact=TEXT("破防"); D.ContactTone=2; break;
        case EContact::Overload: D.Contact=TEXT("过载"); D.ContactTone=1; break;
        case EContact::Block: D.Contact=TEXT("格挡"); D.ContactTone=1; break;
        case EContact::Shield: D.Contact=TEXT("护盾"); D.ContactTone=1; break;
        case EContact::Rotor: D.Contact=TEXT("旋翼"); break;
        case EContact::Shell: D.Contact=TEXT("命中"); break;
        case EContact::Armor: D.Contact=TEXT("护甲"); D.ContactTone=2; break;
        case EContact::Weak: D.Contact=TEXT("弱点"); D.ContactTone=2; break;
        default: break;
        }
    }
    D.HitAlpha=FMath::Clamp(Confirm/.17f,0.f,1.f);
    D.Eliminated=bKillMark; D.Critical=bCritical;
    D.ADS=ADS>.84f;
    D.Reloading=Loading>0;
    D.Reload01=D.Reloading?1-Loading/G.Reload:0;
    D.Mag=Gun().Loaded; D.MagSize=G.MagSize; D.Reserve=Gun().Reserve;
    D.Element=int(G.Element); D.GunGrade=G.Grade; D.GunSlot=Current+1; D.Hand=EquippedSlot;
    D.GunName=DockGear::WeaponName(Current);
    if(G.Kind==EGunKind::Rocket)
    {
        // The bars are horizontal-target holds at 40 and 60 m, in virtual HUD pixels.
        D.Rocket40=FDockRocket::Drop(4000)/4000*960/FMath::Tan(.5f*FMath::DegreesToRadians(Camera->FieldOfView));
        D.Rocket60=FDockRocket::Drop(6000)/6000*960/FMath::Tan(.5f*FMath::DegreesToRadians(Camera->FieldOfView));
    }
    D.Charge=Cell.Level; D.Socket=G.Socket;
    D.Tried=Cell.Tried; D.Seated=Cell.Seated;
    D.CircuitPage=bCircuitPage;
    D.Eliminations=Kills; D.Locks=Boss.Cleared; D.Deaths=Deaths; D.Salvaged=Looted;
    D.Returned=Returned; D.LastCharge=LastCharge; D.LastAmmo=LastAmmo;
    D.RecycledGuns=RecycledGuns; D.FreedFish=FreedFish+(FlushTime>0?1:0);
    if(D.Won) D.Honors=FMath::CountBits(uint32(Desk.Options.Medals));
    D.FreedCrabs=FinishTime>=1.f && Boss.Cleared==3?1:0;
    D.Receipt=Receipt>0; D.NearCell=NearCell;
    D.Wave=DockWave(Checkpoint);
    D.WeakAim=Focus.Crit;
    if(!bReady){D.Toast=TEXT("关卡资源缺失  /  检查文件完整性");return;}
    D.Spread=FMath::Max(5.f,960.f*FMath::Tan(FMath::DegreesToRadians(Scatter()))/FMath::Tan(.5f*FMath::DegreesToRadians(Camera->FieldOfView)));
    if(ToastTime>0) D.Toast=Toast;
    D.Lesson=Guide.Active; D.LessonTime=Guide.Left;
    if(D.Down)
    {
        D.Toast=TEXT("正在重组   /   已保留装备");
        D.Prompt=FString::Printf(TEXT("%.1f 秒"),Offline);
    }
    if(D.Won) D.Objective=TEXT("排污泵停机  /  寄居蟹脱困");
    else if(Kills<DockPatrolCount)
    {
        const TCHAR* Areas[]={TEXT("碎屏场"),TEXT("过滤潮池"),TEXT("吊装区"),TEXT("七号闸门"),TEXT("干船坞"),TEXT("吊车栈桥")};
        int Here=0, Count=0;
        for(int i=0;i<DockPatrolCount;++i)
        {
            if(DockSector(i)!=D.Wave-1) continue;
            ++Count;
            if(Drones[i].Armor.HP<=0) ++Here;
        }
        D.Objective=FString::Printf(TEXT("%s   警戒机 %d/%d"),Areas[D.Wave-1],Here,Count);
    }
    else if(!Boss.Awake) D.Objective=TEXT("前往海堤");
    else if(Boss.Cleared<3) D.Objective=FString::Printf(TEXT("击退潮汐暴君    %d / 3"),Boss.Cleared);
    else D.Objective=TEXT("切断排污总闸");
    if(D.Loadout)
    {
        D.HoldTab=bHoldTab; D.PackHint=PackNotice;
        D.Selection=Selection;
        for(int i=0;i<DockCarry;++i)
        {
            const auto& W=Pack.Belt[i];
            D.Pack[i]={W.Gun,W.Loaded,W.Reserve,W.Owned};
        }
    }
    if(D.Down || D.Won || D.Paused || D.Loadout) return;
    for(const auto& Pool:Pools) if(Pool.Left>0 && FVector::Dist2D(GetActorLocation(),Pool.Point)<147 &&
        FMath::Abs(GetActorLocation().Z-Pool.Point.Z)<155) D.Acid=true;
    if(Boss.Fighting())
    {
        const auto& Active=Drones[Boss.Target()];
        const float Health=Active.Armor.HP+Active.Armor.Guard;
        D.Stage=Boss.Phase();
        D.Vital=FMath::CeilToInt(Boss.Total(Health));
        D.BossHP=Boss.Fraction(Health);
        D.BossEcho=Boss.Echo;
        D.Shout=FMath::Clamp(ShoutTime*.96f,0.f,1.f);
        D.Relay=Boss.Cleared==0?TEXT("一号侧炮"):Boss.Cleared==1?TEXT("三号侧炮"):TEXT("中央主炮");
        D.Banner=Boss.Cleared==0?TEXT("破堤重钳"):Boss.Cleared==1?TEXT("蓄能浮雷"):TEXT("狂暴  /  熔断横扫");
        D.Relay+=Active.Armor.Guard>0?(Active.Armor.Plating==EDefense::Shield?TEXT("   闪电破盾"):TEXT("   腐蚀破甲")):TEXT("   火焰打核心");
        if(Tide.Sweep())
        {
            const FVector Here=GetActorLocation();
            D.SweepETA=Tide.ETA(Here.X,Here.Y);
            if(D.SweepETA>=0)
                D.Hazard=Tide.Move==ESeaMove::Breaker?(D.SweepETA>.48f?TEXT("钳击浪   /   准备跳跃"):TEXT("空格   /   现在跳")):
                    TEXT("熔断横扫   /   按住 CTRL 蹲下");
        }
        if(Tide.Move==ESeaMove::Condenser)
            D.Hazard=FString::Printf(TEXT("击碎浮雷或离开蓝标区   %.1f s"),FMath::Max(0.f,FTide::Fuse-Tide.Time));
        D.Chill=Chill; D.Tethered=Crabs[1].Clock.Linked();
        const auto& Red=Crabs[0].Clock;
        const auto& Green=Crabs[1].Clock;
        const auto& Blue=Crabs[2].Clock;
        const bool RedHot=Red.Live() && Red.Fuse>0;
        const bool Frost=Blue.Live() && Blue.Fuse>0;
        if(RedHot && D.Chill>0) D.NestWarning=TEXT("松开瞄准横移   /   打红电池");
        else if(Frost && (bAim || ADS>.15f)) D.NestWarning=RedHot?TEXT("松开瞄准横移   /   离开双色区"):TEXT("松开瞄准横移   /   打蓝电池");
        else if(RedHot && Frost) D.NestWarning=TEXT("自爆与冰冻   /   离开双色区");
        else if(RedHot) D.NestWarning=TEXT("红蟹自爆   /   离开红齿区");
        else if(Frost) D.NestWarning=TEXT("冰冻脉冲   /   离开蓝标区");
        else if(Green.Live()) D.NestWarning=Green.Wire>0?TEXT("切断牵引   /   打绿电池"):TEXT("抢修蟹   /   击碎绿色电池");
        else if(Blue.Live()) D.NestWarning=TEXT("冰冻蟹   /   注意侧翼");
        else if(Red.Live()) D.NestWarning=TEXT("自爆蟹   /   注意侧翼");
        for(const auto& Zone:Zones)
        {
            if(Zone.Left<=0) continue;
            const FVector Self=GetActorLocation();
            const bool Near=FVector::Dist2D(Self,Zone.Point)<Boss.Radius() &&
                FMath::Abs(Self.Z-Zone.Point.Z)<210 && Clear(Zone.Point,Self);
            if(!D.Fuse || (Near && !D.InZone) || (Near==D.InZone && Zone.Left<D.Fuse))
            {
                D.InZone=Near; D.Counter=Zone.Counter; D.Fuse=Zone.Left; D.FuseMax=Zone.Fuse;
            }
        }
    }
    for(const auto& E:Drones)
    {
        if(E.Armor.HP<=0 || E.Inbound<0) continue;
        if(E.Model==EBot::Guard) D.Roles|=1;
        if(E.Model==EBot::Spire) D.Roles|=2;
        if(E.Model==EBot::Spider) D.Roles|=4;
        if(E.Detonator.Active() && FVector::Dist2D(E.Pos,GetActorLocation())<610)
        {
            const bool Inside=SpiderDamage(E)>0;
            if(!D.SpiderTime || (Inside && !D.InBlast) || (Inside==D.InBlast && E.Detonator.Time<D.SpiderTime))
            {
                D.SpiderTime=E.Detonator.Time;
                D.InBlast=Inside;
            }
        }
        if(E.Model==EBot::Medic) D.Roles|=8;
        if(E.Stagger>0 || !E.Alert) continue;
        if(E.Wind>0)
        {
            D.Shear|=E.Payload==EDockPayload::Shear;
            D.Harpoon|=E.Payload==EDockPayload::Harpoon;
            D.Returning|=E.Payload==EDockPayload::Return;
            D.Slag|=E.Payload==EDockPayload::Slag;
        }
        if(E.Model==EBot::Mill)
        {
            D.Pull|=E.Wind>0 && E.Payload!=EDockPayload::Harpoon;
            D.Snared|=E.AttackTime>0;
        }
        if(!E.Anchored && E.Wind>0)
        {
            D.Disc|=DockStyle(E.Model)==EPortAttack::Disc;
            D.Fireball|=DockStyle(E.Model)==EPortAttack::Fireball;
        }
        if(E.Model==EBot::Ray && E.Wind>0) D.Rain=true;
        if((E.Model==EBot::Spire || E.Anchored) && E.Wind>0)
        {
            D.Sighted=true;
            D.Locked|=E.Wind<=(E.Anchored?.38f:DockFreeze(E.Model));
        }
        if(E.Model==EBot::Spider && (E.Wind>0 || E.Leap>0)) D.Pounce=true;
    }
    int Patient=-1;
    for(const auto& Drone:Drones) if(Drone.Repair.Patient>=0) Patient=Drone.Repair.Patient;
    D.Repairing=Patient>=0;
    for(const auto& S:EnemyShots)
    {
        if(!S.Active()) continue;
        const FVector ToPlayer=GetActorLocation()-S.Origin-S.Direction*S.Distance;
        const double Along=FVector::DotProduct(ToPlayer,S.Direction);
        if(Along>1540 || (ToPlayer-S.Direction*Along).SizeSquared()>260.*260.) continue;
        const bool Return=S.Payload==EDockPayload::Return;
        if(Along<=0 && !(Return && !S.Returning && Along> -360)) continue;
        D.Returning|=Return;
        D.Slag|=S.Payload==EDockPayload::Slag;
        if(S.Disc) D.Disc=true;
        else D.Fireball=true;
    }
    if(Drones.IsValidIndex(Focus.Enemy))
    {
        const auto& E=Drones[Focus.Enemy];
        const EDefense Layer=E.Armor.Layer();
        static const TCHAR* Names[]={TEXT("侦察拦截机"),TEXT("重装拆解机"),TEXT("断翼鳐"),TEXT("针塔狙击手"),TEXT("绞线兽"),TEXT("举盾重装"),TEXT("裂线蛛"),TEXT("治疗机")};
        D.TargetName=E.Anchored?(Focus.Crit?TEXT("中继弱点"):TEXT("潮汐暴君")):Names[int(E.Model)];
        if(!E.Anchored && Focus.Enemy>=DockLeadCount) D.TargetName=FString(TEXT("侧翼·"))+D.TargetName;
        if(E.Residue.Stacks) D.Status=FString::Printf(TEXT("灼烧 x%d  "),E.Residue.Stacks);
        if(E.Residue.Acid>0) D.Status+=TEXT("酸蚀  ");
        if(E.Residue.Charges) D.Status+=FString::Printf(TEXT("电荷 %d/3  "),E.Residue.Charges);
        if(E.Detonator.Active()) D.Status=TEXT("自爆   /   射击背部电芯");
        else if(E.Hit.Flight.Active()) D.Status+=TEXT("击飞");
        else if(E.Stagger>0) D.Status+=E.Hit.Motion.Shock>0?TEXT("电击瘫痪"):TEXT("瘫痪");
        else if(Focus.Enemy==Patient) D.Status+=TEXT("正在接受治疗");
        else if(E.Model==EBot::Medic)
            D.Status+=E.Repair.Patient>=0?TEXT("治疗中   /   命中打断"):E.Repair.Cooldown>0?TEXT("治疗冷却"):TEXT("瞄准下方黄灯");
        D.LayerName=Layer==EDefense::Shield?TEXT("护盾"):Layer==EDefense::Armor?TEXT("装甲"):TEXT("核心");
        D.WeakElement=int(Layer==EDefense::Shield?EElement::Arc:Layer==EDefense::Armor?EElement::Acid:EElement::Heat);
        D.Vulnerable=Layer==EDefense::Shield?TEXT("弱闪电"):Layer==EDefense::Armor?TEXT("弱腐蚀"):TEXT("弱火焰");
        if(Focus.Deflected)
        {
            D.LayerName=TEXT("拦截盾"); D.Vulnerable=TEXT("闪电破盾");
            D.Status=Kit.Grenades>0?(bEMP?TEXT("G  电磁破盾   /   绕到侧后方"):TEXT("Q  切电磁雷   /   绕到侧后方")):TEXT("正面格挡   /   绕到侧后方");
        }
        if(E.Anchored && !Boss.Exposed(Focus.Enemy)) { D.LayerName=TEXT("休眠"); D.Vulnerable=TEXT("未开战"); }
        D.HP01=E.Armor.HP/E.Armor.MaxHP;
        if(E.Armor.MaxGuard>0) D.Guard01=E.Armor.Guard/E.Armor.MaxGuard;
    }
    if(Focus.Crab>=0 && Crabs[Focus.Crab].Clock.Live())
    {
        const auto& C=Crabs[Focus.Crab].Clock;
        D.TargetName=C.Repair?TEXT("抢修蟹"):C.Frost?TEXT("冰冻蟹"):TEXT("自爆蟹");
        D.LayerName=Focus.Crit?TEXT("电池"):TEXT("甲壳");
        D.Vulnerable=TEXT("弱火焰"); D.WeakElement=int(EElement::Heat);
        D.HP01=C.Health/C.Full();
        const auto& Crab=Crabs[Focus.Crab];
        if(Crab.Residue.Stacks) D.Status=FString::Printf(TEXT("灼烧 x%d  "),Crab.Residue.Stacks);
        if(Crab.Hit.Flight.Active()) D.Status+=TEXT("击飞");
        else if(Crab.Hit.Motion.Length>.25f && Crab.Hit.Motion.Shock>0) D.Status+=TEXT("电击瘫痪");
    }
    if(Focus.Wall>=0)
    {
        D.TargetName=TEXT("可破坏挡板");
        D.HP01=Panels[Focus.Wall].HP/FDockPanel::Strength;
        D.LayerName=TEXT("薄钢板");
        D.WeakElement=0;
        D.Vulnerable=TEXT("射击破拆");
        D.Status=Focus.Wall==0?TEXT("打穿挡板   /   侧击狙击手"):
            Focus.Wall==1?TEXT("打穿挡板   /   打开侧道"):TEXT("临时掩体   /   能挡住火球");
    }
    D.Far=G.Kind==EGunKind::Kiln && Focus.Distance>G.Range*100 &&
        (Focus.Enemy>=0 || Focus.Crab>=0 || Focus.Mine || Focus.Wall>=0 || Focus.Crane || Focus.Device>=0);
    if(Focus.Mine) D.Status=TEXT("浮雷   /   一击反送中继");
    if(AtLift()) D.Status=TEXT("空格   /   泄压板弹射至高台");
    else if(LiftFlight<=0 && GetActorLocation().Z<127 && FVector::Dist2D(GetActorLocation(),FVector(2350,-220,0))<480 && D.Status.IsEmpty())
        D.Status=TEXT("蓝色泄压板   /   可弹射上高台");
    if(Focus.Crane) D.Status=TEXT("射击磁吊   /   大范围破盾");
    else if(Fixtures.IsValidIndex(Focus.Device) && Fixtures[Focus.Device].Kind==EDockFixture::Capacitor)
    {
        const auto& F=Fixtures[Focus.Device];
        D.Status=F.Element==EElement::Arc?TEXT("电容桶   /   放电瘫痪    6.17 m"):
            F.Element==EElement::Heat?TEXT("燃料桶   /   持续灼烧    6.17 m"):TEXT("废酸桶   /   酸蚀破甲    6.17 m");
    }
    if(D.Mag==0 && D.Reserve==0 && !D.Reloading)
    {
        const int Next=DockFallback(Pack,EquippedSlot);
        if(Next<0)
        {
            if(Cell.Level==100) D.EmptyHint=TEXT("弹尽   /   V 副射击不耗弹");
            else if(Kit.Grenades>0) D.EmptyHint=TEXT("弹尽   /   G 手雷   X 拆枪补弹");
            else D.EmptyHint=Checkpoint>=4?TEXT("弹尽   /   靠近电池或长按 X 拆枪"):TEXT("弹药耗尽   /   前往补给站");
        }
        else if(Pack.Belt[Next].Loaded==0)
            D.EmptyHint=FString::Printf(TEXT("弹尽    %d   %s    换弹"),Next+1,DockGear::WeaponName(int(Pack.Belt[Next].Gun.Kind)));
        else D.EmptyHint=FString::Printf(TEXT("弹尽    %d   %s    %d 发"),Next+1,DockGear::WeaponName(int(Pack.Belt[Next].Gun.Kind)),Pack.Belt[Next].Loaded);
    }
    else if(SpareTime>0) D.EmptyHint=FString::Printf(TEXT("%d 号位   /   备弹 +%d"),SpareSlot+1,SpareAmmo);
    else if(D.Reserve+D.Mag<=D.MagSize && !D.Reloading && FinishTime<=0)
        D.EmptyHint=Cell.Level==100?TEXT("备弹低   /   V 副射击不耗弹"):
            Boss.Fighting()?TEXT("备弹低   /   打幼蟹电池补弹"):TEXT("备弹低   /   靠近废电池补弹");
    if(!DockHandsFree(bAim,bTrigger || bTap,ADS)) return;
    if(Drops.IsValidIndex(AimDrop))
    {
        const FLooseGear& L=Drops[AimDrop];
        if(L.Kind==EDockLoot::Weapon)
        {
            const auto& Offer=L.Weapon.Gun;
            D.ShowDrop(Offer,CanDismantle(),
                L.Counted?L.Weapon.Loaded:-1,L.Weapon.Reserve);
            D.Use01=ReclaimTime/.55f;
        }
        else if(!DockCanTake(L.Kind,Pack,Kit))
            D.Prompt=L.Kind==EDockLoot::Ammo?TEXT("备弹已满"):L.Kind==EDockLoot::Aid?TEXT("医疗包已满"):TEXT("手雷已满");
        else D.Prompt=L.Kind==EDockLoot::Ammo?TEXT("E   补充弹药"):L.Kind==EDockLoot::Aid?TEXT("E   拾取医疗包"):TEXT("E   拾取手雷");
    }
    else if(Fixtures.IsValidIndex(AimFixture))
    {
        const auto& F=Fixtures[AimFixture];
        if(F.Kind==EDockFixture::Control)
        {
            const TCHAR* Use[]={TEXT("E   切断碎屏机   /   反冲瘫痪并补弹"),
                                TEXT("E   净化潮池   /   救鱼、回盾、断治疗"),
                                TEXT("E   落下抓斗   /   重压黄线内敌人")};
            D.Prompt=Use[F.Index];
        }
        else if(AimFixture==Terminal && Kills==DockPatrolCount && Boss.Cleared==3)
            D.Prompt=FString::Printf(TEXT("E   停止排污并放生   /   放生闸 %d / 3"),FMath::Min(3,Returned));
        else if(F.Kind==EDockFixture::Locker) D.Prompt=TEXT("E   搜索武器箱");
        else if(F.Cooldown>0) D.Prompt=FString::Printf(TEXT("补给站重置  %.0fs"),FMath::CeilToFloat(F.Cooldown));
        else if(Boss.Fighting() && AimFixture==Terminal) D.Prompt=TEXT("E   接地放电并补给");
        else D.Prompt=DockNeedsSupply(Pack,Kit)?TEXT("E   使用补给站"):TEXT("补给已满");
    }
    if(D.Prompt.IsEmpty() && !D.Reloading && Kit.HP<48 && Kit.Medkits>0) D.Prompt=TEXT("F   使用医疗包");
}
