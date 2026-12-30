// Offline chart renderer. Emulate the HUD canvas with the actual baked type atlas.
#include "CoreMinimal.h"
#include "FireHUD.h"
#include "Dispatch.h"
#include "Ballistics.h"
#include "Handling.h"
#include "Breakwater.h"
#include "Sheets.h"
#include "InkPalette.h"
#include "Gear.h"
#include "Marks.inl"
#include <cstdio>
#include <cassert>

static unsigned RGBA(FLinearColor C)
{
    auto srgb=[](float x){return unsigned(std::round(255*(x<=.0031308f?12.92f*x:1.055f*std::pow(x,1/2.4f)-.055f)));};
    return (srgb(C.R)<<24)|(srgb(C.G)<<16)|(srgb(C.B)<<8)|unsigned(std::round(C.A*255));
}
struct AShiftHUD
{
    float W=1920,H=1080,X=960,Y=540;
    int Cards=0, Portraits=0, LastSlot=-1;
    float CardCenter=0;
    void Rect(float x,float y,float w,float h,FLinearColor c)
    {
        assert(x>=0 && y>=0 && w>=0 && h>=0 && x+w<=W && y+h<=H);
        printf("R %.4f %.4f %.4f %.4f %08x\n",x,y,w,h,RGBA(c));
    }
    void Line(float x,float y,float a,float b,float w,FLinearColor c)
    {
        assert(x>=0 && y>=0 && a>=0 && b>=0 && x<=W && y<=H && a<=W && b<=H);
        printf("L %.4f %.4f %.4f %.4f %.4f %08x\n",x,y,a,b,w,RGBA(c));
    }
    void Text(const FString& Value,float L,float T,float Size,FLinearColor Color,float Align=0,float Limit=0);
    void Plate(ESheet Id,float L,float T,float Width,float Height,FLinearColor C=FLinearColor(1,1,1,1))
    {
        if(Width<=0 || Height<=0) return;
        if(Id==ESheet::LightPanel) { ++Cards; CardCenter=L+Width*.5f; }
        assert(L>=0 && T>=0 && L+Width<=W && T+Height<=H);
        printf("S %d %.4f %.4f %.4f %.4f %08x\n",int(Id),L,T,Width,Height,RGBA(C));
    }
    void DamageMask(int Id,float Alpha)
    {
        assert(Id>=0 && Id<=3 && Alpha>0 && Alpha<=1);
        printf("V %d %.4f\n",Id,Alpha);
    }
    void Portrait(int Slot,float L,float T,float Width)
    {
        ++Portraits; LastSlot=Slot;
        assert(Slot>=0 && Slot<DockSlots && L>=0 && T>=0 && L+Width<=W && T+.4f*Width<=H);
        printf("P %d %.4f %.4f %.4f\n",Slot,L,T,Width);
    }
    void BattleUI(const FFireHUD&);
    void DeskUI(const FDockDesk&,const FString&);
    void Cover(int I){assert(I>=0 && I<=4);printf("D %d\n",I);}
};
void AShiftHUD::Text(const FString& Value,float L,float T,float Size,FLinearColor Color,float Align,float Limit)
{
    if (Value.IsEmpty()) return;
    float Length=0;
    for(TCHAR Ch:Value) Length+=Ink::Advance(Ch);
    if (Limit>0 && Length*Size>Limit) Size=Limit/Length;
    L-=Size*Length*Align;
    assert(L>=-1 && L+Length*Size<=W+1 && T-Size*.5f>=0 && T+Size*.5f<=H);
    assert(Size>=15);
    const float Cell=Size*80/60;
    for(TCHAR Ch:Value)
    {
        float Next=Ink::Advance(Ch)*Size;
        if(Ch!=' ')
        {
            const TCHAR* At=std::wcschr(GDockMarks,Ch);
            assert(At);
            const int Offset=int(At-GDockMarks);
            const float Extent=Cell*.975f;
            printf("T %.4f %.4f %.4f %d %08x\n",L+(Next-Extent)*.5f,T-Extent*.5f+Size*Ink::Baseline(Ch),Extent,Offset,RGBA(Color));
        }
        L+=Next;
    }
}

#include "BattleUI.inl"
#include "DeskUI.inl"
static void DeskShots()
{
    FDockDesk D;
    auto Draw=[&](const char* Name,EDispatch Next,int Focus=0,const TCHAR* Notice=TEXT(""))
    {
        D.Show(Next,Focus);
        AShiftHUD UI;
        printf("F %s bureau 1920\n",Name);
        UI.DeskUI(D,Notice);
    };
    Draw("Menu",EDispatch::Title);
    Draw("Blank",EDispatch::Load);
    D.Options.Medals=0x16;
    Draw("Medals",EDispatch::Medals);
    Draw("Setup",EDispatch::Tune,3);
    const char* Shots[][2]={{"Pollution","Dump"},{"Shell","Host"},{"Duty","Agent"}};
    for(int i=0;i<3;++i) for(int j=0;j<2;++j)
    {
        D.Page=i;D.Lead=D.Split[i]+(j?1.f:-1.f);
        Draw(Shots[i][j],EDispatch::File,j);
    }
    for(int i=0;i<2;++i)
    {
        D.Valid[i]=true;
        auto& R=D.Runs[i];
        R.Day=827;R.Clock=1227-i;R.Weapon=i;R.Pack[i].Kind=i?6:1;R.Seconds=191-125.f*i;R.Cells=i?2:8;
        for(int j=0;j<(i?48:1);++j) R.Drones[DockOrder(DockPatrolCount-j-1)].HP=144;
    }
    Draw("Save",EDispatch::Load,0);
    Draw("Second",EDispatch::Title,1);
    D.InField=true;D.Region=1;D.Kills=15;D.Seconds=47;
    Draw("Paused",EDispatch::Pause,1,TEXT("手动保存完成   /   读取时从检查点出发"));
    D.Action=ERequisition::Write;
    Draw("Confirm",EDispatch::Confirm);
    auto& Map=D.Plan;
    using Pin=FDockDesk::FPoint;
    Map.Player=Pin::At(-7240,136); Map.Yaw=-.37f;
    Map.Device[0]=Pin::At(-10006,-586); Map.Device[1]=Pin::At(-5832,-1356); Map.Device[2]=Pin::At(-2834,-640);
    Map.Enemy[0]=Pin::At(-6450,464); Map.Enemy[1]=Pin::At(-5080,392); Map.Enemy[2]=Pin::At(-5720,-328);
    for(int i=0;i<3;++i)
    {
        const auto& Wing=DockWings[16+i];
        Map.Enemy[3+i]=Pin::At(Wing.X,Wing.Y);
    }
    Map.Active=6;Map.Loose=1;Map.Cells=8;Map.Used[0]=true;
    Map.Battery[0]=Pin::At(-9150,250);
    for(int i=0;i<4;++i){Map.Station[i]=Pin::At(700+2375*i,-265); Map.Charged[i]=true;}
    D.Kills=9;
    Draw("Chart",EDispatch::Chart);
}

static void Shot(const char* output,const char* scene,const FFireHUD& D,float W=1920.f)
{
    printf("F %s %s %d\n",output,scene,int(W));
    AShiftHUD UI;
    if(D.Loadout && W<1920.f){UI.H=1080.f*1920/W;UI.Y=UI.H*.5f;W=1920.f;}
    UI.W=W;UI.X=W*.5f;
    UI.BattleUI(D);
    if(D.OfferGrade>=0 && !D.Loadout && !D.Paused && !D.Won && !D.Down && D.Ready && !D.Outro)
    {
        assert(UI.Cards==1 && UI.CardCenter==UI.X);
        assert(UI.Portraits==1 && UI.LastSlot==int(D.Offer.Kind));
    }
}
static void Active(FFireHUD& D,FGunRoll G)
{
    D.GunSlot=int(G.Kind)+1; D.Socket=G.Socket;
    D.GunName=DockGear::WeaponName(D.GunSlot-1);
    D.GunGrade=G.Grade;D.Element=int(G.Element);
    D.Mag=D.MagSize=G.MagSize;D.Reserve=G.MagSize*4;
    D.Spread=960.f*std::tan(G.HipSpread*.017453293f)/std::tan(46.5f*.017453293f);
}
// Mixed pressure cases. Mirrors the world-hint exclusions, then exercises the actual HUD draw code.
static void Pressure()
{
    for(int i=0;i<DockSlots;++i)
    {
        auto G=DockRoll(43021+i,EGunKind(i),EElement(i%4),3);
        FFireHUD H;
        Active(H,G);
        H.Caption=L"欢迎来到宝藏之城。这里的每一件垃圾，都曾是您的梦想。";
        H.Objective=L"过滤潮池   警戒机 6/9";H.Wave=2;H.Roles=15;
        H.Toast=L"潮池净化   /   放生海鱼  +1   /   护盾已满";
        H.Receipt=true;H.Returned=12;H.LastCharge=16;H.LastAmmo=68;
        H.Mag=H.Reserve=0;
        H.EmptyHint=L"弹尽    2   破港 R4";
        H.Disc=true; H.Eliminations=15;
        H.TargetName=L"侧翼·针塔狙击手"; H.LayerName=L"护盾"; H.Vulnerable=L"闪电破盾";
        H.Status=L"电击瘫痪";
        H.AddTag(G,251,869,3,1920,1080);
        H.AddTag(G,1660,843,4,1920,1080);
        H.AddTag(G,964,385,9,1920,1080);
        char Name[48];
        std::snprintf(Name,sizeof(Name),"Cluster%d",i);
        Shot(Name,"Arrival",H);
        H.TagCount=0;H.DamagePulse=.7f;H.Shield=0;H.PlateBreak=.6f;H.LifeLost=39;
        H.AddTag(G,268,869,5,1920,1080);
        H.AddTag(G,1651,799,4,1920,1080);
        std::snprintf(Name,sizeof(Name),"Hit%d",i);
        Shot(Name,"Guard",H);
        H.TagCount=0;H.Disc=false;H.Roles=0;H.Stage=3;H.Vital=136;H.BossHP=.025f;
        H.Banner=L"狂暴  /  熔断横扫";H.Relay=L"中央主炮   火焰打核心";
        H.Objective=L"击退潮汐暴君    2 / 3";H.NestWarning=L"红蟹自爆   /   蓝蟹冰冻   /   绿蟹牵引";
        H.Toast=L"接地放电   /   清除幼蟹   中继瘫痪";
        H.Tethered=true;H.Fuse=.61f;H.FuseMax=.96f;H.InZone=true;
        H.ShowDrop(G,true,0,231);
        H.Use01=.94f;
        std::snprintf(Name,sizeof(Name),"Crab%d",i);
        Shot(Name,"Guard",H);
    }
    FDockDesk D;
    auto Draw=[&](const char* Name,EDispatch Type,const TCHAR* Notice)
    {
        D.Show(Type);
        AShiftHUD UI;
        printf("F %s pressure 1920\n",Name);
        UI.DeskUI(D,Notice);
    };
    D.Recovered[0]=D.Valid[0]=D.Damaged[1]=true;
    D.Runs[0].Day=1231;D.Runs[0].Clock=2359;D.Runs[0].Seconds=1200;D.Runs[0].Nodes=3;D.Runs[0].Cells=DockPatrolCount;
    D.Imported[0]=D.Legacy[0]=true;D.Runs[0].Pack[0].Kind=2;
    Draw("Repaired",EDispatch::Load,L"此记录无法读取");
    D.Options.Medals=255;
    Draw("AllBadges",EDispatch::Medals,L"");
    for(int i=0;i<DockLedger::Size;++i) D.Options.Value[i]=DockLedger::High[i];
    Draw("Loud",EDispatch::Tune,L"设置无法写入磁盘");
    D.InField=true;D.Region=6;D.Kills=DockPatrolCount;D.Seconds=3607;
    Draw("SaveFail",EDispatch::Pause,L"保存失败   /   请检查磁盘空间");
    auto& M=D.Plan;
    using Point=FDockDesk::FPoint;
    M.Device[0]=Point::At(-10006,-586);M.Device[1]=Point::At(-5832,-1356);M.Device[2]=Point::At(-2834,-640);
    for(int i=0;i<4;++i){M.Station[i]=Point::At(700+2375*i,-265); M.Charged[i]=true;}
    for(int i=0;i<3;++i)
    {
        M.Active=1;M.Loose=1;
        M.Player=M.Device[i];M.Player.X-=8;M.Yaw=.4f;
        M.Battery[0]=M.Device[i];M.Battery[0].X-=6;
        M.Enemy[0]=M.Device[i];M.Enemy[0].X+=10;
        Draw(i==0?"PressClose":i==1?"FilterClose":"CraneClose",EDispatch::Chart,L"");
    }
}
// Draw combinations of a player, a battery and a hostile at consoles, supply stations and the quay limits.
static void Markers(bool Crowded)
{
    FDockDesk D;
    D.Show(EDispatch::Chart);
    auto& M=D.Plan;
    using Pin=FDockDesk::FPoint;
    M.Device[0]=Pin::At(-10006,-586);M.Device[1]=Pin::At(-5832,-1356);M.Device[2]=Pin::At(-2834,-640);
    for(int i=0;i<4;++i) M.Station[i]=Pin::At(700+2375*i,-265);
    const Pin Sites[]={M.Device[0],M.Device[1],M.Device[2],M.Station[0],M.Station[1],M.Station[2],M.Station[3],
                       Pin::At(-11820,1380),Pin::At(-7000,-2120),Pin::At(-6400,2000),Pin::At(8400,465)};
    for(int i=0;i<11;++i)
    for(int a=0;a<16;a+=Crowded?4:1)
    for(int Mode=0;Mode<5;++Mode)
    {
        M.Player=Sites[i]; M.Yaw=a*.39269908f;
        M.Loose=1;M.Active=i==6?0:1;M.Nodes=i==6?3:0;
        M.Enemy[0]=M.Battery[0]=M.Player;
        M.Enemy[0].X+=(Mode-2)*9.f; M.Battery[0].Y+=(2-Mode)*9.f;
        if(Crowded)
        {
            const Pin Leads[]={Pin::At(747,-258.5),Pin::At(1810,225),Pin::At(2376,-36),Pin::At(3410,32),Pin::At(3810,81),Pin::At(4140.0002,147),Pin::At(4360,10),Pin::At(4078,299),Pin::At(5100,-75),Pin::At(6060,-215),Pin::At(5725,24),Pin::At(6310,38),Pin::At(6550,-263),Pin::At(-10470,16),Pin::At(-9555,201),Pin::At(-8980,131),Pin::At(-6450,464),Pin::At(-5080,392),Pin::At(-5720,-328),Pin::At(-1958,-164),Pin::At(-2510,-28),Pin::At(-2190,321)};
            const int Loose[]={0,58,66,14,7};
            M.Active=i==6 || Mode==2?0:8;
            M.Loose=Loose[Mode];
            for(int k=0;k<M.Active;++k)
            {
                const auto& At=DockWings[(i*3+k)%44];
                M.Enemy[k]=Mode==4?M.Player:Mode==3?Pin{M.Player.X+k*6.f,M.Player.Y+k*3.f}:Pin::At(At.X,At.Y);
            }
            for(int k=0;k<M.Loose;++k)
            {
                const int Drone=(DockOrder((k+i*4)%66));
                if(Mode==4) M.Battery[k]=M.Player;
                else if(Mode==3) M.Battery[k]={M.Player.X-4.f*k,M.Player.Y+3.f*k};
                else if(Drone<DockLeadCount) M.Battery[k]=Leads[Drone];
                else M.Battery[k]=Pin::At(DockWings[Drone-DockLeadCount].X,DockWings[Drone-DockLeadCount].Y);
            }
        }
        AShiftHUD UI;
        printf("F %d %d %d %.4f %.4f %.6f %d %d %d\n",i,a,Mode,M.Player.X,M.Player.Y,M.Yaw,M.Active,M.Loose,M.Nodes);
        UI.DeskUI(D,L"");
    }
}
static void Pace()
{
    const TCHAR* Read[]={
        L"旧电视已停播。里面的铅，还在往海里漏。",
        L"本港水质检测合格。取样地点，饮水机。",
        L"净水阀已开启。今天，鱼可以自己选条路了。",
        L"这卷废电缆，曾经缠住三只海龟。",
        L"七号码头，只拦船。旧电视，免检通行。",
        L"排污管已延长两公里。现在，岸上闻不到了。",
        L"小螃蟹换了六次壳。每次，都是我们的旧家电。",
        L"请勿向海里丢弃旧家电。这项业务，本市专营。"};
    for(int Width:{1440,1600,1920,2560,3840})
    for(int i=0;i<18;++i)
    {
        FFireHUD D;
        const auto K=DockRoll(5,EGunKind::Carbine,EElement::Arc,0);
        Active(D,K);
        D.Age=34; D.Wave=2; D.LessonTime=3.17f;
        D.Objective=L"过滤潮池   警戒机 3/9";
        D.Caption=Read[i%8];
        D.Lesson=i<7?FFieldGuide::Lesson(i+1):FFieldGuide::None;
        if(i==0) D.Objective=L"碎屏场   警戒机 0/9";
        if(i==1 || i==10 || i==14)
        {
            D.Stage=2; D.Vital=2814; D.BossHP=.52f; D.BossEcho=.55f;
            D.Relay=L"中央主炮   火焰打核心"; D.Banner=L"破堤重钳";
            D.Objective=L"击退潮汐暴君    1 / 3"; D.NestWarning=L"抢修蟹   /   击碎绿色电池";
            D.Shear=i!=1; D.Sighted=D.Locked=D.Shear;
        }
        if(i==2 || i==11 || i==12 || i==15)
        {
            D.Roles=11; D.HitAlpha=.95f; D.Contact=L"格挡"; D.ContactTone=1;
            D.TargetName=L"举盾重装"; D.LayerName=L"拦截盾"; D.Vulnerable=L"闪电破盾";
            D.Guard01=.72f; D.WeakElement=1; D.Repairing=true;
            D.Status=i==11?L"G  电磁破盾   /   绕到侧后方":i==12?L"正面格挡   /   绕到侧后方":L"Q  切电磁雷   /   绕到侧后方";
            D.Locked=i==15;
        }
        if(i==3) D.NearCell=true;
        if(i==4 || i==16)
        {
            D.Reloading=true; D.Mag=0; D.Reload01=i==4?.42f:.75f;
            D.Seated=D.Tried=i==16;
            D.Toast=i==4?L"":L"精准换弹   /   充能 +18";
        }
        if(i==5 || i==8) D.Charge=100;
        if(i==6 || i==12 || i==17) D.ShowDrop(DockRoll(201,EGunKind::Rocket,EElement::Heat,2));
        D.Slag=D.Fireball=i==7;
        D.Returning=D.Disc=i==8;
        D.Harpoon=i==9;
        if(i==13 || i==14)
        {
            D.EmptyHint=L"备弹低   /   打幼蟹电池补弹";
            D.Mag=2;D.Reserve=0;
            if(i==13) D.EmptyHint=L"备弹低   /   靠近废电池补弹";
            D.AddTag(K,Width-254.f,869,6,float(Width),1080);
        }
        if(i==15){ D.PlateBreak=.7f; D.Shield=0; D.DamagePulse=.81f; D.LifeLost=18; D.ArmorLost=20; }
        if(i==17)
        {
            Active(D,DockRoll(31,EGunKind::Pistol,EElement::Kinetic,1));
            D.Receipt=true; D.Returned=3; D.LastCharge=16; D.LastAmmo=104;
            D.EmptyHint=L"1 号位   /   备弹 +24";
        }
        char Key[48];
        std::snprintf(Key,sizeof(Key),"Guide%02d_%d",i,Width);
        Shot(Key,"quay",D,float(Width));
    }
}

int main(int argc,char**)
{
    if(argc>4){ Markers(true); return 0; }
    if(argc>3){ Pace(); return 0; }
    if(argc>2){ Markers(false); return 0; }
    if(argc>1){ Pressure(); return 0; }
    FFireHUD D;
    D.Loadout=true;
    const int Grades[]={0,1,2,3,3,1,2};
    const int Elements[]={1,2,3,1,3,0,3};
    auto Pair=[](FFireHUD& Page,FGunRoll A,FGunRoll B)
    {
        Page.Hand=Page.Selection=0;
        Page.Pack[0]={A,A.MagSize-1,A.MagSize*4,true};
        Page.Pack[1]={B,B.MagSize,B.MagSize*4,true};
        Active(Page,A);
    };
    const auto ArcGun=DockRoll(70,EGunKind::Tesla,EElement::Arc,3);
    const auto Kiln=DockRoll(75,EGunKind::Kiln,EElement::Heat,3);
    const auto Pistol=DockRoll(14,EGunKind::Pistol,EElement::Kinetic,1);
    Pair(D,ArcGun,Kiln);
    Shot("01_Pack","Arrival",D);
    D.CircuitPage=true;D.Charge=93;Shot("37_Circuit","Arrival",D);
    D.CircuitPage=false;D.Charge=45;D.Selection=1;Shot("02_Flame","Arrival",D);
    Pair(D,DockRoll(50,EGunKind::Carbine,EElement::Arc,0),DockRoll(83,EGunKind::Scatter,EElement::Acid,3));
    D.Selection=1;Shot("03_Compare","Arrival",D);
    D.PackHint=L"2 号位   /   已装备 破堤者 12";D.Hand=1;
    Shot("04_Recycle","Arrival",D);
    D.PackHint=L"";
    Pair(D,DockRoll(55,EGunKind::Carbine,EElement::Arc,0),Pistol);
    D.HoldTab=true;
    Shot("05_First","Arrival",D);
    D.HoldTab=false;
    Pair(D,Pistol,DockRoll(1,EGunKind::Pistol,EElement::Kinetic,1));
    D.Selection=1;Shot("99_Spread","HipP8",D);
    Pair(D,Pistol,DockRoll(24,EGunKind::Rocket,EElement::Heat,2));
    Shot("59_P8Pack","HipP8",D);
    D.Selection=1;Shot("60_R4Pack","HipR4",D);
    Pair(D,ArcGun,DockRoll(60,EGunKind::Scatter,EElement::Acid,1));
    D.Loadout=false;D.Eliminations=DockPatrolCount;D.Wave=4;
    D.Objective=L"击退潮汐暴君    0 / 3";
    D.Stage=1;D.BossHP=5186.f/5400;D.BossEcho=.989f;D.Vital=5186;D.Relay=L"一号侧炮   闪电破盾";D.Banner=L"破堤重钳";
    D.Shield=51;D.Health=87;D.Grenades=3;D.Medkits=2;D.Mag=11;
    D.TargetName=L"中继弱点";D.LayerName=L"护盾";D.Vulnerable=L"弱闪电";D.Guard01=.69f;D.HP01=1;D.WeakElement=1;
    Shot("06_Phase1","P1",D);
    {
        auto Brood=D;
        Brood.NestWarning=L"抢修蟹   /   击碎绿色电池";Brood.Charge=92;Brood.Caption=L"小螃蟹正在回收零件。请保管好您自己的。";
        Brood.TargetName=L"抢修蟹";Brood.LayerName=L"电池";Brood.Vulnerable=L"弱火焰";Brood.Guard01=0;Brood.WeakElement=3;
        Shot("38_Nest","Nest",Brood);
        Brood.NestWarning=L"红蟹自爆   /   离开红齿区";Brood.TargetName=L"自爆蟹";Brood.LayerName=L"甲壳";Brood.Charge=100;Brood.Caption=L"";
        Shot("39_Chase","Siphon",Brood);
        Brood=D; Brood.SweepETA=.391f; Brood.Hazard=L"空格   /   现在跳";
        Shot("40_Shock","Shock",Brood);
    }
    Active(D,D.Pack[1].Gun);
    D.Objective=L"击退潮汐暴君    1 / 3";D.Stage=2;D.BossHP=.616f;D.BossEcho=.643f;D.Vital=3326;
    D.Relay=L"三号侧炮   腐蚀破甲";D.Banner=L"蓄能浮雷";D.LayerName=L"装甲";D.Vulnerable=L"弱腐蚀";D.Guard01=.64f;D.WeakElement=2;
    D.Fuse=.79f;D.FuseMax=1.28f;D.InZone=true;D.EMP=true;D.Status=L"酸蚀";
    Shot("07_Phase2","P2",D);
    {
        auto Mine=D;Mine.Fuse=0;Mine.Hazard=L"击碎浮雷或离开蓝标区   1.6 s";
        Mine.Status=L"浮雷   /   一击反送中继";Mine.TargetName=L""; Mine.WeakAim=true;
        Shot("41_Mine","Mine",Mine);
    }
    Active(D,DockRoll(65,EGunKind::Marksman,EElement::Heat,2));D.Mag=5;
    D.Stage=3;D.Vital=1177;D.BossHP=1177.f/5400;D.BossEcho=.252f;D.Relay=L"中央主炮   火焰打核心";D.Banner=L"狂暴  /  熔断横扫";
    D.Objective=L"击退潮汐暴君    2 / 3";D.LayerName=L"核心";D.Vulnerable=L"弱火焰";D.Guard01=0;D.HP01=1177.f/1420;D.WeakElement=3;
    D.Fuse=.53f;D.FuseMax=.96f;D.Status=L"灼烧 x2";D.WeakAim=true;D.ADS=true;D.AimAlpha=1;
    D.Shout=0;D.DamageAngle=1.7f;D.DamagePulse=.6f;D.Health=62;D.Shield=0;
    Shot("08_Rage","P3",D);
    D.Fuse=0;D.Shout=1;D.DamagePulse=0;
    Shot("09_Burst","P3",D);
    D.SweepETA=.87f;D.AimAlpha=0;D.ADS=false;D.Hazard=L"熔断横扫   /   按住 CTRL 蹲下";
    D.Shout=0;D.WeakAim=false;D.Charge=100;
    Shot("42_Cutter","Cutter",D);
    D={};Active(D,DockRoll(115,EGunKind::Tesla,EElement::Arc,2));
    D.Objective=L"七号闸门   警戒机 3/9";D.Eliminations=30;D.Wave=4;D.Mag=10;D.WeakAim=true;D.Critical=true;D.HitAlpha=.98f;D.Contact=L"过载";D.ContactTone=1;
    D.TargetName=L"断翼鳐";D.LayerName=L"核心";D.Vulnerable=L"弱火焰";D.HP01=.61f;D.WeakElement=3;D.Status=L"瘫痪";
    Shot("10_Arc","Arc",D);
    Active(D,DockRoll(315,EGunKind::Kiln,EElement::Heat,2));
    D.Objective=L"吊车栈桥   警戒机 0/15";D.Eliminations=51;D.Wave=6;D.Mag=19;D.Critical=false;D.Contact=L"弱点";D.ContactTone=2;D.TargetName=L"绞线兽";D.Status=L"灼烧 x3";
    Shot("11_Kiln","Burn",D);
    D.Critical=false;D.HitAlpha=0;D.Status=L"";D.WeakAim=false;D.Sighted=true;D.TargetName=L"针塔狙击手";D.Locked=true;D.ShieldHit=true;D.DamagePulse=1;D.PlateBreak=.75f;
    Active(D,DockRoll(451,EGunKind::Marksman,EElement::Heat,2));
    D.Objective=L"干船坞   警戒机 0/15";D.Eliminations=36;D.Wave=5;
    D.LayerName=L"护盾";D.Guard01=1;D.HP01=1;D.Vulnerable=L"弱闪电";D.WeakElement=1;
    Shot("12_Aim","Spire",D);
    D={};D.Grenades=3;D.Medkits=2;Active(D,DockRoll(56,EGunKind::Carbine,EElement::Arc,0));
    D.Objective=L"碎屏场   警戒机 0/9";D.Wave=1;
    D.Caption=L"欢迎来到宝藏之城。这里的每一件垃圾，都曾是您的梦想。";D.Lesson=FFieldGuide::Aim;
    Shot("13_Entry","Arrival",D);
    D.Lesson=FFieldGuide::None;
    {
        auto Stow=D;
        Stow.Toast=L"";Stow.Caption=L"海岸零垃圾。海里的？海里的，不归我们管。";
        Stow.NearCell=true;Stow.Objective=L"碎屏场   警戒机 3/9";
        Shot("110_Cell","Screen",Stow);
        Stow.NearCell=false;Stow.Returned=1;Stow.LastCharge=8;Stow.Receipt=true;Stow.Charge=53;
        Stow.Caption=L"今晚的鱼，少了一节七号。";
        Shot("111_Credit","Credit",Stow);
        Stow.LastAmmo=36;
        Shot("117_Ammo","Credit",Stow);
        Stow.Receipt=false;Stow.Outro=true;
        Stow.Caption=L"您听。好久没听见海浪了。";
        Stow.Returned=3;Shot("112_Jump","Return",Stow);
        Stow.Caption=L"寄件人，大海。收件人，我们。";
        Stow.Returned=1;Shot("113_First","One",Stow);
    }
    D.Caption=L"";
    D.Toast=L"";D.Reloading=true;D.Mag=2;D.Reload01=.49f;D.Objective=L"七号闸门   警戒机 3/9";D.Eliminations=30;
    Shot("14_Load","Load",D);
    D.Reloading=false;
    Active(D,DockRoll(65,EGunKind::Scatter,EElement::Acid,1));
    D.Objective=L"七号闸门   警戒机 6/9";D.Eliminations=33;
    auto New=DockRoll(724,EGunKind::Tesla,EElement::Arc,2),Old=DockRoll(19,EGunKind::Tesla,EElement::Arc,1);
    D.ShowDrop(New);
    Shot("15_Drop","Trade",D);
    D.Paused=true;Shot("16_Pause","Arrival",D);
    D.Paused=false;
    {
        auto Done=D;Done.Won=true;Done.Age=233;Done.Salvaged=9;Done.Eliminations=DockPatrolCount;Done.Locks=3;Done.Deaths=1;
        Done.Objective=L"排污泵停机  /  寄居蟹脱困";
        Done.Returned=5;Done.RecycledGuns=2;Done.FreedFish=3;Done.FreedCrabs=1;
        Shot("17_Done","Port",Done);
        Done.Honors=8;Done.FreedFish=4;Done.Returned=DockPatrolCount;Done.RecycledGuns=10;Done.Deaths=0;
        Shot("116_Net","Port",Done);
        Done.Returned=0;Done.RecycledGuns=0;Done.FreedFish=0;Done.Caption=L"海水已恢复清澈。清理费用，已转给下一代。";
        Shot("114_Zero","Zero",Done);
        Done.Returned=1;Done.RecycledGuns=1;Done.FreedFish=1;Done.Caption=L"寄件人，大海。收件人，我们。";
        Shot("115_Return","Single",Done);
    }
    D.Down=true;D.Health=0;D.Shield=0;D.Toast=L"正在重组   /   已保留装备";D.Prompt=L"2.1 秒";
    Shot("18_Down","Arrival",D);
    D={};D.Medkits=1;D.Grenades=2;
    Active(D,DockRoll(94,EGunKind::Carbine,EElement::Arc,0));
    D.Objective=L"干船坞   警戒机 0/15";D.Eliminations=36;D.Wave=5;
    D.TargetName=L"举盾重装";D.LayerName=L"拦截盾";D.Vulnerable=L"闪电破盾";D.WeakElement=1;
    D.Guard01=.86f;D.HP01=1;D.Sighted=true;D.Pounce=true;D.Roles=15;
    Shot("19_Guard","Guard",D);
    D.Sighted=false;D.Roles=4;D.TargetName=L"裂线蛛";D.LayerName=L"核心";D.WeakElement=3;D.Vulnerable=L"弱火焰";D.Guard01=0;
    D.EMP=true;D.Grenades=1;
    Active(D,DockRoll(95,EGunKind::Scatter,EElement::Acid,1));
    Shot("20_Spider","Spider",D);
    D={};D.Wave=1;D.Grenades=2;D.Medkits=2;
    D.Objective=L"七号闸门   警戒机 6/9";D.Eliminations=33;Active(D,DockRoll(56,EGunKind::Carbine,EElement::Arc,0));
    {
        auto Labels=D;
        for(float width:{1440.f,1600.f,1920.f,2560.f,3840.f})
        {
            Labels.TagCount=0;
            Labels.AddTag(New,width/2,540,8,width,1080);assert(Labels.TagCount==0);
            Labels.AddTag(New,32,439,4,width,1080);assert(Labels.TagCount==0);
            Labels.AddTag(New,277,551,9,width,1080);assert(Labels.TagCount==1);
            Labels.AddTag(Old,271,563,7,width,1080);assert(Labels.TagCount==1);
            Labels.AddTag(Old,width-251,551,11,width,1080);assert(Labels.TagCount==2);
            Labels.AddTag(New,width-255,716,9,width,1080);assert(Labels.TagCount==3);
            Labels.AddTag(New,288,812,8,width,1080);assert(Labels.TagCount==3);
        }
        Labels=D;
        Labels.AddTag(DockRoll(713,EGunKind::Scatter,EElement::Acid,1),427,662,6,1920,1080);
        Labels.AddTag(New,1330,586,9,1920,1080);
        Shot("21_Tags","Tags",Labels);
    }
    D.Wave=2;D.Roles=7;D.Objective=L"干船坞   警戒机 3/15";D.Eliminations=39;D.Status=L"射击磁吊   /   大范围破盾";
    Shot("22_Hoist","Hoist",D);
    D.Status=L"";D.Toast=L"磁吊放电   /   截停 3 台";
    Shot("23_Release","Release",D);
    D.Toast=L"";D.Roles=0;D.Wave=3;D.Objective=L"吊车栈桥   警戒机 0/15";D.Eliminations=51;D.Status=L"燃料桶   /   持续灼烧    6.17 m";
    Shot("24_Heat","Fuel",D);
    D.Status=L"";
    Shot("25_Blast","Burst",D);
    D.Wave=2;D.Objective=L"干船坞   警戒机 3/15";D.Eliminations=39;Shot("26_Acid","Acid",D);
    D.Wave=1;D.Objective=L"七号闸门   警戒机 6/9";D.Eliminations=33;Shot("27_Storm","Volt",D);
    Active(D,DockRoll(155,EGunKind::Marksman,EElement::Heat,2));
    D.Wave=2;D.Objective=L"干船坞   警戒机 0/15";D.Eliminations=36;D.Roles=7;D.TargetName=L"针塔狙击手";D.LayerName=L"装甲";D.Vulnerable=L"弱腐蚀";D.Sighted=true;
    D.Guard01=.44f;D.HP01=1;D.WeakElement=2;
    Shot("28_Flank","High",D);
    D={}; D.Grenades=2; D.Medkits=1;
    D.Objective=L"干船坞   警戒机 3/15";D.Eliminations=39; Active(D,DockRoll(56,EGunKind::Carbine,EElement::Arc,0));
    {
        auto Wall=D; Wall.Wave=3; Wall.Objective=L"吊车栈桥   警戒机 0/15";Wall.Eliminations=51;
        Active(Wall,DockRoll(65,EGunKind::Scatter,EElement::Acid,1));
        Wall.TargetName=L"可破坏挡板";Wall.LayerName=L"薄钢板";Wall.WeakElement=0;Wall.Vulnerable=L"射击破拆";
        Wall.Status=L"打穿挡板   /   打开侧道";
        Shot("29_Wall","Grate",Wall);
    }
    D.Wave=2;D.Roles=15;D.DamageAngle=.97f;D.ShieldHit=true;D.PriorShield=65;D.Shield=33;D.ArmorLost=32;D.DamagePulse=.87f;
    Shot("30_Shield","Guard",D);
    D.Shield=0;D.Health=84;D.PriorLife=100;D.PriorShield=33;D.ArmorLost=33;D.LifeLost=16;D.ShieldHit=false;
    D.PlateBreak=.84f;D.DamageAngle=-.43f;D.DamagePulse=.68f;
    Shot("31_Crack","Guard",D);
    D.PlateBreak=0;D.ArmorLost=0;D.PriorShield=0;D.PriorLife=84;D.Health=51;D.LifeLost=33;D.DamageAngle=1.22f;D.DamagePulse=.88f;
    Shot("32_Wound","Guard",D);
    D.PriorLife=20;D.Health=18;D.LowPulse=.77f;D.Prompt=L"F   使用医疗包";D.DamagePulse=0;
    Shot("33_Critical","Guard",D);
    D={}; Active(D,DockRoll(56,EGunKind::Carbine,EElement::Arc,0));
    D.Objective=L"七号闸门   警戒机 3/9";D.Eliminations=30;D.Rain=true;
    Shot("34_Rain","Rain",D);
    D.Rain=false;D.Snared=true;Shot("35_Snare","Snare",D);
    {
        auto Cable=D;
        Cable.ADS=Cable.WeakAim=true;Cable.AimAlpha=1;
        Cable.TargetName=L"绞线兽";Cable.LayerName=L"护甲";Cable.HP01=.91f;
        Cable.WeakElement=2;Cable.Vulnerable=L"弱腐蚀";
        Shot("106_Winch","HookADS",Cable);
        Cable=D;Cable.Snared=false;Cable.Pull=true;
        Shot("107_Payout","HookOpen",Cable);
        Cable.Pull=false;Cable.Critical=true;Cable.HitAlpha=.91f;
        Cable.Toast=L"磁索断开";Cable.Contact=L"弱点";Cable.ContactTone=2;
        Shot("108_Cut","HookCut",Cable);
    }
    D.Snared=false;D.Status=L"空格   /   泄压板弹射至高台";Shot("36_Lift","Lift",D);
    D={};
    D.Wave=2; D.Objective=L"干船坞   警戒机 9/15";D.Eliminations=45; D.Roles=8;
    Active(D,DockRoll(56,EGunKind::Carbine,EElement::Arc,0));
    D.TargetName=L"治疗机";D.LayerName=L"核心";D.WeakElement=3;D.Vulnerable=L"弱火焰";
    D.Status=L"治疗中   /   命中打断";D.Repairing=true;
    Shot("43_Medic","MedicClose",D);
    D.Repairing=false;D.Status=L"治疗冷却";D.HP01=.79f;D.HitAlpha=.94f;D.Critical=D.WeakAim=true;D.Toast=L"已打断治疗";
    Shot("44_Interrupt","Rescue",D);
    D={};D.Wave=2;D.Objective=L"干船坞   警戒机 9/15";D.Eliminations=45;D.Roles=8;
    Active(D,DockRoll(56,EGunKind::Carbine,EElement::Arc,0));
    D.Disc=true;Shot("45_Disc","Disc",D);
    D={};Active(D,DockRoll(56,EGunKind::Carbine,EElement::Arc,0));D.Objective=L"七号闸门   警戒机 0/9";D.Eliminations=27;
    D.Fireball=true;Shot("46_Fireball","Fireball",D);
    D.Fireball=false;D.ADS=true;D.AimAlpha=1;D.WeakAim=true;
    D.TargetName=L"侦察拦截机";D.LayerName=L"核心";D.WeakElement=3;D.Vulnerable=L"弱火焰";
    Shot("47_Sight","ClearADS",D);
    D={};Active(D,DockRoll(65,EGunKind::Scatter,EElement::Acid,1));
    D.Wave=3;D.Objective=L"吊车栈桥   警戒机 0/15";D.Eliminations=51;D.Roles=7;
    D.TargetName=L"可破坏挡板";D.LayerName=L"薄钢板";D.WeakElement=0;D.Vulnerable=L"射击破拆";
    D.HP01=30.f/68.f;D.Status=L"打穿挡板   /   打开侧道";
    Shot("48_Shatter","Shatter",D);
    D.TargetName=L"";D.Status=L"";D.Mag-=1;Shot("49_Passage","Passage",D);
    D={};Active(D,DockRoll(155,EGunKind::Marksman,EElement::Heat,2));
    D.Wave=2;D.Objective=L"干船坞   警戒机 0/15";D.Eliminations=36;D.Roles=15;D.ADS=true;D.AimAlpha=1;
    D.TargetName=L"可破坏挡板";D.LayerName=L"薄钢板";D.WeakElement=0;D.Vulnerable=L"射击破拆";
    D.Status=L"打穿挡板   /   侧击狙击手";
    Shot("50_Upper","UpperZoom",D);
    D.TargetName=L"针塔狙击手";D.LayerName=L"装甲";D.Vulnerable=L"弱腐蚀";D.WeakElement=2;
    D.Guard01=1;D.Sighted=true;D.WeakAim=true;D.Status=L"";D.Mag-=1;
    Shot("51_Flank","CleanZoom",D);
    D={};Active(D,DockRoll(56,EGunKind::Carbine,EElement::Arc,0));D.Objective=L"七号闸门   警戒机 0/9";D.Eliminations=27;
    D.TargetName=L"可破坏挡板";D.LayerName=L"薄钢板";D.WeakElement=0;D.Vulnerable=L"射击破拆";
    D.Status=L"临时掩体   /   能挡住火球";
    Shot("52_EntryCover","EntryPlate",D);
    D.TargetName=L"";D.Status=L"";D.Fireball=true;Shot("53_Cover","Cover",D);
    D.Fireball=false;--D.Mag;Shot("54_Slug","Rifle",D);
    D.Wave=2;D.Objective=L"干船坞   警戒机 0/15";D.Eliminations=36;D.Roles=4;
    Active(D,DockRoll(65,EGunKind::Scatter,EElement::Acid,1));--D.Mag;
    Shot("55_Scatter","Scatter",D);
    D.Roles=2;Active(D,DockRoll(155,EGunKind::Marksman,EElement::Heat,2));--D.Mag;
    Shot("56_Dart","Dart",D);
    D.Roles=11;D.Repairing=true;D.TargetName=L"举盾重装";D.LayerName=L"拦截盾";D.WeakElement=1;
    D.Guard01=.57f;D.Vulnerable=L"闪电破盾";
    Active(D,DockRoll(65,EGunKind::Scatter,EElement::Acid,1));
    Shot("57_Guard","ShieldSkill",D);
    D={};Active(D,DockRoll(56,EGunKind::Carbine,EElement::Arc,0));D.Objective=L"七号闸门   警戒机 0/9";D.Eliminations=27;D.Mag-=4;
    Shot("58_EntryGone","EntryGone",D);
    D={};
    D.Objective=L"七号闸门   警戒机 0/9";D.Eliminations=27;
    for(int k=0;k<DockSlots;++k)
    {
        const auto G=DockRoll(55+5*k,EGunKind(k),EElement(Elements[k]),Grades[k]);
        const auto F=DockFeel(k);
        Active(D,G);
        D.ADS=true;D.AimAlpha=1;
        const float Zoom=960.f/std::tan(.5f*F.FOV*.017453293f);
        D.Spread=G.Pellets==1?5.f:Zoom*std::tan(G.AimSpread*.017453293f);
        D.Rocket40=Zoom*FDockRocket::Drop(4000)/4000;
        D.Rocket60=Zoom*FDockRocket::Drop(6000)/6000;
        const auto id=std::to_string(k+1);
        Shot(("6"+id+"_Optic"+id).c_str(),("ADS"+id).c_str(),D);
    }
    D.ADS=false;D.AimAlpha=0;
    const auto P8=DockRoll(80,EGunKind::Pistol,EElement::Kinetic,1);
    const auto R4=DockRoll(85,EGunKind::Rocket,EElement::Heat,2);
    Active(D,P8);
    Shot("68_P8","HipP8",D);
    Active(D,R4);
    Shot("69_R4","HipR4",D);
    --D.Mag;Shot("70_Launch","Launch",D);
    D.Reloading=true;D.Reload01=.44f;Shot("71_Tubes","ChangeR4",D);
    D.Reloading=false;Active(D,P8);
    --D.Mag;Shot("72_Rivet","Rivet",D);
    D.Reloading=true;D.Reload01=.47f;Shot("73_Slide","ChangeP8",D);
    D={};Active(D,P8);D.Wave=2;
    D.Objective=L"干船坞   警戒机 0/15";D.Eliminations=36;
    D.Pounce=true;Shot("74_Sprint","Lunge",D);
    D.Pounce=false;D.SpiderTime=.86f;D.InBlast=true;
    D.TargetName=L"裂线蛛";D.LayerName=L"核心";D.HP01=.73f;D.Vulnerable=L"弱火焰";D.WeakElement=3;D.Status=L"自爆   /   射击背部电芯";
    Shot("75_Fuse","Fuse",D);
    D.WeakAim=true;D.SpiderTime=.53f;D.HP01=.44f;
    Shot("76_Core","Core",D);
    D.SpiderTime=0;D.InBlast=false;D.WeakAim=false;D.HitAlpha=.87f;D.Critical=true;
    D.Status=L"瘫痪";D.Toast=L"电芯击破   /   自爆中止";Shot("77_Disarm","Safe",D);
    D={};Active(D,P8);D.Wave=2;D.Objective=L"干船坞   警戒机 3/15";D.Eliminations=39;
    D.Shield=0;D.PriorShield=65;D.Health=91;D.PriorLife=100;D.LifeLost=9;D.ArmorLost=65;D.DamagePulse=.8f;D.PlateBreak=.84f;
    Shot("78_Detonate","Detonate",D);
    D={};Active(D,P8);D.Wave=2;D.Objective=L"干船坞   警戒机 3/15";D.Eliminations=39;
    D.ShowDrop(R4);
    Shot("79_RocketDrop","RocketCase",D);
    // The same pistol and layer, switching only the impact point on the boss.
    D={};D.Wave=4;D.Eliminations=DockPatrolCount;D.Stage=1;D.BossEcho=1;
    D.Objective=L"击退潮汐暴君    0 / 3"; D.Relay=L"一号侧炮   闪电破盾"; D.Banner=L"破堤重钳";
    Active(D,P8);D.ADS=true;D.AimAlpha=1;D.Mag-=1;D.Spread=5;
    D.TargetName=L"潮汐暴君";D.LayerName=L"护盾";D.WeakElement=1;D.Vulnerable=L"弱闪电";
    const float Shell=DockDamage(P8,EDefense::Shield,false,14,{P8.MagSize});
    const float Crit=DockDamage(P8,EDefense::Shield,true,14,{P8.MagSize});
    assert(Shell>0 && Crit>Shell);
    D.Vital=int(std::ceil(5400-Shell));D.BossHP=(5400-Shell)/5400;D.Guard01=(690-Shell)/690;D.HP01=1;
    D.HitAlpha=.91f;D.Contact=L"护盾";D.ContactTone=1;
    Shot("80_Body","BossBody",D);
    D.Vital=int(std::ceil(5400-Crit));D.BossHP=(5400-Crit)/5400;D.Guard01=(690-Crit)/690;
    D.WeakAim=D.Critical=true;D.Contact=L"弱点";D.TargetName=L"中继弱点";D.ContactTone=2;
    Shot("81_Weak","BossWeak",D);
    D={};D.Stage=1;D.Wave=4;D.Eliminations=DockPatrolCount;
    D.Objective=L"击退潮汐暴君    0 / 3";D.Relay=L"一号侧炮   闪电破盾";D.Banner=L"破堤重钳";
    Active(D,DockRoll(70,EGunKind::Tesla,EElement::Arc,1));
    D.Vital=4921;D.BossHP=4921.f/5400;D.BossEcho=.926f;
    D.Tethered=true;D.NestWarning=L"切断牵引   /   打绿电池";
    D.TargetName=L"抢修蟹";D.LayerName=L"电池";D.Vulnerable=L"弱火焰";D.WeakElement=3;
    D.HP01=1;D.WeakAim=true;Shot("82_Tether","CrabCable",D);
    Active(D,DockRoll(60,EGunKind::Scatter,EElement::Acid,1));
    D.Tethered=false;D.Objective=L"击退潮汐暴君    1 / 3";D.Stage=2;
    D.Relay=L"三号侧炮   腐蚀破甲";D.Banner=L"蓄能浮雷";D.BossHP=.62f;D.BossEcho=.63f;D.Vital=3348;
    D.TargetName=L"冰冻蟹";D.NestWarning=L"冰冻脉冲   /   离开蓝标区";
    Shot("83_Frost","CrabFrost",D);
    {
        auto Cold=D;Cold.ADS=true;Cold.AimAlpha=1;
        Cold.NestWarning=L"松开瞄准横移   /   打蓝电池";
        Shot("109_Cold","ColdSight",Cold);
    }
    D.NestWarning=L"";D.TargetName=L"";D.WeakAim=false;D.Chill=1.5f;
    D.Shield=53;D.PriorShield=65;D.ArmorLost=12;D.DamagePulse=.58f;D.ShieldHit=true;
    Shot("84_Chill","CrabSlush",D);
    {
        auto Help=D;
        Help.DamagePulse=0; Help.HitAlpha=0;
        Help.Chill=1.43f; Help.Prompt=L"E   接地放电并补给";
        Help.NestWarning=L"松开瞄准横移   /   打红电池";
        Shot("85_ExitIce","CrabSlush",Help);
        Help.Chill=0; Help.Tethered=true; Help.NestWarning=L"切断牵引   /   打绿电池";
        Help.Reloading=true; Help.Reload01=.43f; Help.Mag=0;
        Shot("86_Dual","CrabCable",Help);
        Help.Reloading=false; Help.Reserve=0; Help.Mag=0;
        Help.EmptyHint=L"弹尽    2   铆钉 P8    10 发";
        Help.Tethered=false; Help.NestWarning=L""; Help.Prompt=L"";
        Help.Counter=true; Help.FuseMax=1.48f; Help.Fuse=1.24f; Help.InZone=true;
        Shot("87_Earth","Counter",Help);
        Help.InZone=false; Help.Fuse=.24f;
        Shot("88_Aside","Escaped",Help);
        Help.Fuse=0; Help.Counter=false; Help.Prompt=L"E   接地放电并补给";
        Shot("89_Ammo","P2",Help);
        Help.EmptyHint=L"弹尽    2   铆钉 P8    换弹";
        Shot("100_Restock","P2",Help);
        Help.EmptyHint=L"弹尽    2   破堤者 12    7 发";
        Shot("101_Spare","P2",Help);
        Help.EmptyHint=L""; Help.Paused=true; Help.MenuKey='R';
        Shot("90_Restart","Arrival",Help);
        Help.MenuKey='Q'; Shot("91_Quit","Arrival",Help);
    }
    {
        FFireHUD Debris;
        Active(Debris,P8);
        Debris.Eliminations=1; Debris.Objective=L"七号闸门   警戒机 3/9";Debris.Eliminations=30;
        Shot("92_Screen","Screen",Debris);
        Debris.Wave=2; Debris.Eliminations=5; Debris.Objective=L"干船坞   警戒机 6/15";Debris.Eliminations=42;
        Shot("93_Scrap","Waste",Debris);
        Debris.ShowDrop(R4,false); Debris.Reloading=true; Debris.Reload01=.23f;
        Shot("94_Card","ScrapDrop",Debris);
        Debris.ShowDrop(R4); Debris.Reloading=false;
        Shot("95_Bag","ScrapDrop",Debris);
        Debris.Use01=.57f;
        Shot("96_Reclaim","ScrapDrop",Debris);
        Debris.Use01=0;
        Debris.ShowDrop(R4,true,0,0);
        Shot("104_Return","ScrapDrop",Debris);
        Debris.ShowDrop(R4,true,1,6);
        Shot("105_Stock","ScrapDrop",Debris);
        Debris={}; Active(Debris,P8);
        Debris.Objective=L"七号闸门   警戒机 3/9";Debris.Eliminations=30;
        Debris.Toast=L"精准换弹   /   充能 +18";Debris.Mag=12;Debris.Charge=63;
        Debris.Reloading=true; Debris.Seated=Debris.Tried=true; Debris.Reload01=.59f;
        Shot("97_Seat","ChangeP8",Debris);
        Debris.Toast=L"精准换弹   /   充能 +5";Debris.Charge=100;
        Shot("102_Capped","ChangeP8",Debris);
        Debris.Toast=L"精准换弹   /   充能已满";
        Shot("103_Full","ChangeP8",Debris);
        Debris={};Active(Debris,P8);
        Debris.Toast=L"检查点  /  装备与击毁进度已保留";
        Debris.Eliminations=DockPatrolCount; Debris.Objective=L"前往海堤"; Debris.Wave=4;
        Shot("98_Checkpoint","Harbor",Debris);
    }

    D={};
    // Stress the same draw code with every trait, inventory density and aspect. Don't rerender these.
    DeskShots();
    FILE* nullFile=nullptr; freopen_s(&nullFile,"NUL","w",stdout); 
    for(float width:{1440.f,1600.f,1920.f,2560.f,3840.f})
    for(int slot=0;slot<DockSlots;++slot)
    for(int grade=0;grade<4;++grade)
    for(int state=0;state<DockCarry;++state)
    {
        FFireHUD Pickup;
        Active(Pickup,DockRoll(34,EGunKind((slot+1)%DockSlots),EElement::Heat,0));
        const auto Drop=DockRoll(724+slot,EGunKind(slot),EElement::Arc,grade);
        Pickup.Hand=state;
        Pickup.ShowDrop(Drop);
        assert(Pickup.GroundInfo==L"换下的枪落地");
        assert(Pickup.Prompt.find(state?L"替换 2 号位":L"替换 1 号位")!=FString::npos);
        assert(Pickup.Prompt.find(DockGear::WeaponName(slot))==FString::npos);
        assert(Pickup.Prompt.find(L"按住 X 拆解")!=FString::npos);
        Pickup.ADS=true;Pickup.AimAlpha=1;
        Shot("Pickup","test",Pickup,width);
        Pickup.Use01=.6f; Shot("Reclaim","test",Pickup,width);
        Pickup.Use01=0; Pickup.Reloading=true; Pickup.Reload01=.49f;
        Shot("ReloadPickup","test",Pickup,width);
        Pickup.ADS=false; Pickup.AimAlpha=0; Pickup.Reloading=false;
        Pickup.ShowDrop(Drop,true,0,0);
        assert(Pickup.GroundAmmo==L"匣 0   备 0" && Pickup.GroundInfo==L"换下的枪落地" && Pickup.Prompt.find(L"换回")!=FString::npos);
        Shot("Unloaded","test",Pickup,width);
        Pickup.ShowDrop(Drop,false,Drop.MagSize,7*Drop.MagSize);
        assert(Pickup.Prompt.find(L"按住 X 拆解")==FString::npos && !Pickup.GroundAmmo.IsEmpty());
        Shot("Returned","test",Pickup,width);
        Pickup.ShowDrop(Drop,false);
        assert(Pickup.GroundAmmo.IsEmpty() && Pickup.Prompt.find(L"换回")==FString::npos);
    }
    D.Down=false;D.Loadout=true;
    for(int i=0;i<DockCarry;++i)
    {
        auto G=DockRoll(73+i,EGunKind(i),EElement(Elements[i]),3);
        D.Pack[i]={G,G.MagSize,G.MagSize*7,true};
    }
    for(float width:{1440.f,1600.f,1920.f,2560.f,3840.f})
    for(int i=0;i<DockCarry;++i)
    {
        D.Selection=i;
        const auto R=FDockCell::Slot(i);
        const float Height=1080,Scale=std::min(width/1920.f,Height/1080.f);
        for(float fx:{.01f,.50f,.99f})
        for(float fy:{.01f,.50f,.99f})
        {
            const float x=std::round(width*.5f+Scale*(R.Left+fx*R.Width-900));
            const float y=std::round(Height*.5f+Scale*(R.Top+fy*R.Height-500));
            assert(FDockCell::Hit((x-width*.5f)/Scale+900,(y-Height*.5f)/Scale+500)==i);
        }
        assert(FDockCell::Hit(R.Left-1,R.Top+8)==-1);
        assert(FDockCell::Hit(R.Left+R.Width+1,R.Top+8)==-1);
        for(int j=1;j<25;++j)
        {
            D.Pack[i].Gun.Mods[0]={EAffix(j),25};
            Shot("Inventory","test",D,width);
            D.CircuitPage=true; Shot("Circuit","test",D,width);D.CircuitPage=false;
        }
        auto Fight=D;Fight.Loadout=false;Fight.Stage=i%3+1;Fight.Vital=330;Fight.BossHP=.115f;Fight.BossEcho=.23f;
        Fight.Fuse=.636f;Fight.FuseMax=.964f;Fight.InZone=true;Fight.Shout=1;
        Fight.Banner=L"狂暴  /  三连轰击";Fight.Relay=L"中央主炮   火焰打核心";
        Shot("Duel","test",Fight,width);
        Fight.Fuse=0;Fight.Health=18;Fight.LowPulse=.71f;
        Fight.LifeLost=82;Fight.ArmorLost=65;Fight.DamagePulse=.89f;Fight.PlateBreak=.80f;
        Fight.PriorLife=100;Fight.PriorShield=65;Fight.DamageAngle=i*.51f;
        Shot("Break","test",Fight,width);
        auto Result=FFireHUD{};
        Result.Won=true;Result.Returned=i;Result.RecycledGuns=2*i;Result.FreedFish=std::min(i,3);Result.FreedCrabs=1;
        Result.Age=1394;Result.Deaths=99;Result.Salvaged=89;Result.Eliminations=DockPatrolCount;Result.Locks=3;
        Result.Objective=L"排污泵停机  /  寄居蟹脱困";Result.Caption=L"海岸零垃圾。海里的？海里的，不归我们管。";
        Shot("Receipt","test",Result,width);
        Result.Won=false;Result.LastCharge=i%9;Result.Receipt=true;
        Result.Prompt=L"E   停止排污并放生   /   放生闸 3 / 3";
        Shot("Battery","test",Result,width);
    }
    for(float width:{1440.f,1600.f,1920.f,2560.f,3840.f})
    {
        AShiftHUD UI;
        UI.W=std::max(1920.f,width);UI.H=std::max(1080.f,1080.f*1920/width);
        UI.X=UI.W*.5f;UI.Y=UI.H*.5f;
        FDockDesk Desk;
        Desk.Options.Medals=0xFF;
        Desk.Plan.Nodes=3; Desk.Plan.Player=FDockDesk::FPoint::At(-11552,-118);
        for(int q=0;q<4;++q) Desk.Plan.Station[q]=FDockDesk::FPoint::At(944+2383*q,230);
        for(int q=0;q<3;++q) Desk.Plan.Device[q]=FDockDesk::FPoint::At(-10100+3500*q,-800);
        Desk.Options.Value[DockLedger::Captions]=0;
        Desk.Valid[0]=Desk.Valid[1]=Desk.Recovered[0]=true;
        for(auto& R:Desk.Runs){R.Nodes=3;R.Weapon=1;R.Pack[1].Kind=3;R.Seconds=7305;R.Cells=DockPatrolCount;}
        for(int s=int(EDispatch::Title);s<=int(EDispatch::Travel);++s)
        {
            Desk.Show(EDispatch(s));
            for(int i=0;i<std::max(1,Desk.Count());++i)
            {
                Desk.Focus=i;
                UI.DeskUI(Desk,TEXT("手动保存完成   /   读取时从检查点出发"));
            }
        }
        Desk.Damaged[0]=true;Desk.Valid[0]=false;Desk.Show(EDispatch::Load);
        UI.DeskUI(Desk,TEXT("此记录无法读取"));
        Desk.Show(EDispatch::Confirm);
        for(int i=0;i<=int(ERequisition::Quit);++i){Desk.Action=ERequisition(i);UI.DeskUI(Desk,TEXT(""));}
    }
    return 0;
}
