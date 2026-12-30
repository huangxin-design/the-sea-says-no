#pragma once
#include "CoreMinimal.h"
#include "Arsenal.h"

namespace DockGear
{
inline FName Model(int Slot,int Part=0)
{
    static const FName Names[]={TEXT("Carbine_Frame"),TEXT("Scatter_Frame"),TEXT("Marksman_Frame"),TEXT("Tesla_Frame"),TEXT("Kiln_Frame"),TEXT("Pistol_Frame"),TEXT("Rocket_Frame"),
        TEXT("Carbine_Mag"),TEXT("Scatter_Mag"),TEXT("Marksman_Mag"),TEXT("Tesla_Mag"),TEXT("Kiln_Mag"),TEXT("Pistol_Mag"),TEXT("Rocket_Mag"),
        TEXT("Carbine_Hand"),TEXT("Scatter_Hand"),TEXT("Marksman_Hand"),TEXT("Tesla_Hand"),TEXT("Kiln_Hand"),TEXT("Pistol_Hand"),TEXT("Rocket_Hand")};
    return Names[Slot+Part*DockSlots];
}
inline const TCHAR* WeaponName(int Slot)
{
    static const TCHAR* Names[]={TEXT("K7 断流"),TEXT("破堤者 12"),TEXT("远潮 M42"),TEXT("引雷栓 T9"),TEXT("熔炉 F6"),TEXT("铆钉 P8"),TEXT("破港 R4")};
    return Names[Slot];
}
inline const TCHAR* Type(int Slot)
{
    static const TCHAR* Types[]={TEXT("自动卡宾步枪"),TEXT("重型霰弹枪"),TEXT("精确射手步枪"),TEXT("链式闪电枪"),TEXT("火焰喷射器"),TEXT("半自动手枪"),TEXT("重型火箭炮")};
    return Types[Slot];
}
inline const TCHAR* Burst(int Slot)
{
    static const TCHAR* Keys[]={TEXT("三段点射"),TEXT("震荡锥"),TEXT("贯穿钉"),TEXT("断路场"),TEXT("焚风"),TEXT("回膛"),TEXT("震爆")};
    return Keys[Slot];
}
inline const TCHAR* BurstRule(int Slot)
{
    static const TCHAR* Tips[]={
        TEXT("跟随准星点射三发，从备弹回填最多半匣"),
        TEXT("近距扇形冲击，打断蓄力与扑击，震开盾面"),
        TEXT("贯穿一线上的 4 台机体，拦截盾与掩体能阻挡"),
        TEXT("向周身放电，瘫痪 12 米内的敌人并清理幼蟹"),
        TEXT("前方 16 米喷火，瞬间叠满灼烧，克制裸露核心"),
        TEXT("精准一击，打中弱点可从备弹回填最多 3 发"),
        TEXT("爆炸半径扩大到 6.2 米。贴脸开火会炸伤自己")};
    return Tips[Slot];
}
inline const TCHAR* Plug(int Index)
{
    static const TCHAR* Names[]={TEXT("快充"),TEXT("增压"),TEXT("回流")};
    return Names[Index];
}
inline const TCHAR* PlugRule(int Index)
{
    static const TCHAR* Rules[]={TEXT("命中额外充能约 33%"),TEXT("副射击伤害提高 30%"),TEXT("副射击恢复 20 点护盾")};
    return Rules[Index];
}
inline const TCHAR* ElementName(EElement Elem)
{
    static const TCHAR* Names[]={TEXT("动能"),TEXT("闪电"),TEXT("腐蚀"),TEXT("火焰")};
    return Names[int(Elem)];
}
inline const TCHAR* Effect(const FGunRoll& G)
{
    if(G.Kind==EGunKind::Tesla) return TEXT("弧光可跳两次，三次直击引发过载");
    if(G.Kind==EGunKind::Kiln) return TEXT("射程内喷焰，灼烧可叠三层并波及近敌");
    if(G.Kind==EGunKind::Rocket) return TEXT("12 米后下坠，爆炸半径 4.1 米，近炸有自伤");
    switch(G.Element)
    {
    case EElement::Arc: return TEXT("闪电子弹命中后可跳一次，三次直击引发过载");
    case EElement::Acid: return TEXT("酸蚀持续 2.5 秒，外层受伤提高 11%");
    case EElement::Heat: return TEXT("点燃 2.4 秒，灼烧可叠三层");
    default: return TEXT("各层等效，击中转子可压制射击");
    }
}
inline const TCHAR* AffixName(EAffix Trait)
{
    static const TCHAR* Names[]={TEXT("标准"),TEXT("鹰眼"),TEXT("快机"),TEXT("扩容"),TEXT("重载"),TEXT("制退"),TEXT("快拆"),
        TEXT("收束"),TEXT("长管"),TEXT("穿盾"),TEXT("剥甲"),TEXT("穿芯"),TEXT("头弹"),TEXT("尾火"),TEXT("贴身"),
        TEXT("远猎"),TEXT("锚定"),TEXT("背水"),TEXT("回流"),TEXT("输弹"),TEXT("止血"),TEXT("截击"),
        TEXT("跨接"),TEXT("强酸"),TEXT("余烬")};
    static_assert(sizeof(Names)/sizeof(*Names)==int(EAffix::Count));
    return Names[int(Trait)];
}
inline FString Rule(FWeaponMod M)
{
    const int V=M.Units;
    switch(M.Type)
    {
    case EAffix::Precision: return FString::Printf(TEXT("弱点倍率 +%d%%"),V);
    case EAffix::Rapid: return FString::Printf(TEXT("射速 +%d%%"),V);
    case EAffix::Extended: return FString::Printf(TEXT("弹匣容量 +%d 发"),V);
    case EAffix::Brutal: return FString::Printf(TEXT("基础伤害 +%d%%"),V);
    case EAffix::Handling: return FString::Printf(TEXT("后坐力 -%d%%"),V);
    case EAffix::Loader: return FString::Printf(TEXT("换弹时间 -%d%%"),V);
    case EAffix::Choke: return FString::Printf(TEXT("腰射与瞄准散布 -%d%%"),V);
    case EAffix::LongBarrel: return FString::Printf(TEXT("有效射程 +%d%%"),V);
    case EAffix::ShieldBane: return FString::Printf(TEXT("对护盾伤害 +%d%%"),V);
    case EAffix::PlatingBane: return FString::Printf(TEXT("对装甲伤害 +%d%%"),V);
    case EAffix::CoreBane: return FString::Printf(TEXT("对裸露核心伤害 +%d%%"),V);
    case EAffix::Opener: return FString::Printf(TEXT("满匣第一发伤害 +%d%%"),V);
    case EAffix::Closer: return FString::Printf(TEXT("弹匣剩余不超过 30%% 时伤害 +%d%%"),V);
    case EAffix::Breach: return FString::Printf(TEXT("距离 9 米以内伤害 +%d%%"),V);
    case EAffix::Sniper: return FString::Printf(TEXT("距离至少 16 米时伤害 +%d%%"),V);
    case EAffix::Braced: return FString::Printf(TEXT("蹲姿射击伤害 +%d%%"),V);
    case EAffix::Grit: return FString::Printf(TEXT("生命低于 50 时伤害 +%d%%"),V);
    case EAffix::Siphon: return FString::Printf(TEXT("直接击毁目标后恢复 %d 点护盾"),V);
    case EAffix::Scavenge: return FString::Printf(TEXT("直接击毁时从备弹装入 %d 发"),V);
    case EAffix::Surgeon: return FString::Printf(TEXT("命中弱点恢复 %d 点生命，冷却 1.5 秒"),V);
    case EAffix::Hammer: return FString::Printf(TEXT("命中蓄力中的目标伤害 +%d%%"),V);
    case EAffix::Conduit: return FString::Printf(TEXT("跳弧伤害 +%d%%"),V);
    case EAffix::Solvent: return FString::Printf(TEXT("酸蚀使外层额外承伤增加 %d 个百分点"),V);
    case EAffix::Furnace: return FString::Printf(TEXT("每层灼烧伤害 +%d%%"),V);
    default: return FString();
    }
}
inline FLinearColor Color(EElement Elem)
{
    static const FLinearColor Tints[]={{1.f,.68f,.34f},{.105f,.66f,1.f},{.44f,1.f,.08f},{1.f,.125f,.012f}};
    return Tints[int(Elem)];
}
inline FLinearColor Rarity(int Grade)
{
    static const FLinearColor Grades[]={{.8f,.85f,.7f},{.16f,.67f,1.f},{.72f,.2f,1.f},{1.f,.4f,.035f}};
    return Grades[FMath::Clamp(Grade,0,3)];
}
inline FString Hit(const FGunRoll& G)
{
    return G.Pellets>1?FString::Printf(TEXT("%.1f x %d"),G.Damage,G.Pellets):FString::Printf(TEXT("%.1f"),G.Damage);
}
inline FString Affixes(const FGunRoll& G)
{
    FString Row;
    for(int i=0;i<=G.Grade;++i)
    {
        if(i) Row+=TEXT("  ");
        Row+=AffixName(G.Mods[i].Type);
    }
    return Row;
}
inline FString Detail(const FGunRoll& G)
{
    return FString::Printf(TEXT("%s  /  %s  /  %s"),WeaponName(int(G.Kind)),ElementName(G.Element),*Affixes(G));
}
}
