namespace Bureau
{
static const TCHAR* Routes[]={TEXT("碎屏场"),TEXT("过滤潮池"),TEXT("吊装区"),TEXT("七号闸门"),TEXT("干船坞"),TEXT("吊车栈桥"),TEXT("防波堤")};
static const TCHAR* Honors[]={TEXT("第一张退单"),TEXT("拆旧换新"),TEXT("临时工头"),TEXT("港区断电"),
    TEXT("拆壳专家"),TEXT("大海拒收"),TEXT("一网不留"),TEXT("全身而退")};
static const TCHAR* Tasks[]={TEXT("回收一节废电池"),TEXT("一次行动拆解三把枪"),TEXT("操作外港的三台设备"),TEXT("击毁所有警戒机"),
    TEXT("切断蟹背的三座中继"),TEXT("关停排污泵"),TEXT("救回四条鱼和寄居蟹"),TEXT("零阵亡完成行动")};
}

void AShiftHUD::DeskUI(const FDockDesk& D,const FString& Notice)
{
    using Ink::Fade;
    const float U=X-960,V=Y-540;
    const FLinearColor Night(.004f,.008f,.016f), Coal(.008f,.018f,.029f), Oil(.018f,.032f,.045f);
    const FLinearColor Amber(1,.51f,.031f), Paper(1,.849f,.56f), Aqua(.12f,.91f,.73f), Moss(.51f,.59f,.6f);
    const FLinearColor Rule(.071f,.092f,.113f), Danger(1,.16f,.04f);
    const auto ScreenId=D.Screen;
    Rect(0,0,W,H,Night);
    Cover(ScreenId==EDispatch::File?D.Page+1:ScreenId==EDispatch::Chart?4:0);
    auto say=[&](const FString& Message,float L,float T,float Size,FLinearColor Color,float Align=0,float Limit=0)
    {
        Text(Message,U+L,V+T,Size,Color,Align,Limit);
    };
    auto icon=[&](float L,float T,FLinearColor C)
    {
        for(int i=0;i<3;++i) Line(U+L+i*12,V+T+11,U+L+i*12+9,V+T-11,7,C);
    };
    auto row=[&](int I,const TCHAR* Label,bool Small=false,bool Disabled=false)
    {
        const auto B=D.Button(I);
        const bool Pick=I==D.Focus;
        const float L=U+B.X,T=V+B.Y,M=T+B.H*.5f;
        const auto Color=Pick?Night:Disabled?Moss:Paper;
        if(Pick)
        {
            Rect(L,T,B.W-17,B.H,Amber);
            for(int i=0;i<17;++i) Rect(L+B.W-17+i,T,1,B.H-(i+1)*B.H/18,Amber);
            Rect(L-10,T,5,B.H,Amber);
        }
        else
        {
            Rect(L,T,B.W-18,B.H,Fade(Night,.83f));
            Rect(L,T+B.H-2,B.W-18,2,Rule);
        }
        if(!Small)
        {
            Text(FString::Printf(TEXT("%02d"),I+1),L+23,M,23,Pick?Night:Amber);
            Line(L+64,M+16,L+73,M-16,2,Pick?Night:Rule);
        }
        Text(Label,L+(Small?22:101),M,Small?26.f:38.f,Color,0,B.W-(Small?45:180));
        if(Pick && !Small) icon(B.X+B.W-80,B.Y+B.H*.5f,Color);
    };
    if(ScreenId==EDispatch::Chart)
    {
        auto Map=D.Plan;
        say(FString::Printf(TEXT("警戒机   %d / %d     电池   %d 节     中继   %d / 3"),D.Kills,DockPatrolCount,
            Map.Cells,Map.Nodes),1828,94,27,Paper,1);
        const float Mark[]={-11900,-8250,-3920,0,2700,4550,6600,8600};
        const auto A=FDockDesk::FPoint::At(Mark[D.Region],0),B=FDockDesk::FPoint::At(Mark[D.Region+1],0);
        Rect(U+A.X+8,V+258,B.X-A.X-16,7,Amber);
        auto player=[&](float L,float T,float Angle)
        {
            float DX=FMath::Cos(Angle),DY=FMath::Sin(Angle);
            for(int Pass:{0,1}) for(int i:{-1,1})
            {
                const float TailX=U+L-11*DX-12*i*DY,TailY=V+T-11*DY+12*i*DX;
                Line(TailX,TailY,U+L+17*DX,V+T+17*DY,Pass?7.f:15.f,Pass?Aqua:Night);
            }
        };
        auto threat=[&](float L,float T)
        {
            for(int i:{-1,1}) for(int j:{-1,1})
            {
                Line(U+L+i*12,V+T,U+L,V+T+j*12,7,Night);
                Line(U+L+i*12,V+T,U+L,V+T+j*12,4,Danger);
            }
            Rect(U+L-5,V+T-5,10,10,Danger);
        };
        auto station=[&](float L,float T,FLinearColor C)
        {
            Rect(U+L-15,V+T-15,30,30,Night);
            Rect(U+L-10,V+T-3,20,6,C);
            Rect(U+L-3,V+T-10,6,20,C);
        };
        auto cell=[&](float L,float T)
        {
            Rect(U+L-7,V+T-12,14,24,Night);
            Rect(U+L-3,V+T-15,6,3,Night);
            Rect(U+L-4,V+T-8,8,17,Amber);
        };
        // Keep the player fixed. Offset crowded icons only on this drawing, with a leader to the real point.
        using Pin=FDockDesk::FPoint;
        struct Marker { Pin At; float Radius; };
        Marker Placed[9+2*DockPatrolCount]={{Map.Player,25}};
        int Count=1;
        auto place=[&](Pin& P,FLinearColor Tint,float Radius)
        {
            auto ClearAt=[&](Pin Q)
            {
                if(Q.X<61+Radius || Q.X>1859-Radius || Q.Y<269+Radius || Q.Y>739-Radius) return false;
                for(int j=0;j<Count;++j)
                {
                    const float Pad=Placed[j].Radius+Radius+2;
                    if(FMath::Abs(Placed[j].At.X-Q.X)<Pad && FMath::Abs(Placed[j].At.Y-Q.Y)<Pad) return false;
                }
                return true;
            };
            if(!ClearAt(P))
            {
                Pin Best=P;
                int Score=999;
                for(int Ring=1;Ring<=8 && Ring*Ring<Score;++Ring)
                for(int DX=-Ring;DX<=Ring;++DX)
                for(int DY=-Ring;DY<=Ring;++DY)
                {
                    if(FMath::Abs(DX)!=Ring && FMath::Abs(DY)!=Ring) continue;
                    const int Cost=DX*DX+DY*DY;
                    if(Cost>=Score) continue;
                    Pin Q{P.X+44.f*DX,P.Y+44.f*DY};
                    if(ClearAt(Q)){ Best=Q; Score=Cost; }
                }
                Line(U+Best.X,V+Best.Y,U+P.X,V+P.Y,5,Night);
                Line(U+Best.X,V+Best.Y,U+P.X,V+P.Y,2,Tint);
                P=Best;
            }
            Placed[Count++]={P,Radius};
        };
        for(auto& P:Map.Station) place(P,Aqua,15);
        for(auto& P:Map.Device) place(P,Amber,22);
        Pin Outlet=Map.Station[3];
        if(Map.Nodes==3)
        {
            Outlet.Y+=Map.Player.Y>Outlet.Y?-54.f:54.f;
            place(Outlet,Amber,37);
        }
        for(int i=0;i<Map.Active;++i) place(Map.Enemy[i],Danger,16);
        for(int i=0;i<Map.Loose;++i) place(Map.Battery[i],Amber,15);
        for(int i=0;i<4;++i) station(Map.Station[i].X,Map.Station[i].Y,Map.Charged[i]?Aqua:Moss);
        for(int i=0;i<3;++i)
        {
            const auto P=Map.Device[i];
            Rect(U+P.X-22,V+P.Y-19,44,38,Night);
            say(FString::Printf(TEXT("0%d"),i+1),P.X,P.Y,23,Map.Used[i]?Moss:Amber,.5f);
        }
        if(Map.Nodes==3)
        {
            Rect(U+Outlet.X-37,V+Outlet.Y-18,74,36,Night);
            say(TEXT("总闸"),Outlet.X,Outlet.Y,24,Amber,.5f);
        }
        for(int i=0;i<Map.Loose;++i) cell(Map.Battery[i].X,Map.Battery[i].Y);
        for(int i=0;i<Map.Active;++i) threat(Map.Enemy[i].X,Map.Enemy[i].Y);
        player(Map.Player.X,Map.Player.Y,Map.Yaw);
        player(108,800,-.49f);say(TEXT("你的位置"),144,800,25,Paper);
        threat(337,800);say(TEXT("已出现的敌人"),372,800,25,Paper);
        station(611,800,Aqua);say(TEXT("补给站"),645,800,25,Paper);
        cell(809,800);say(TEXT("可回收电池"),837,800,25,Paper);
        Rect(U+1046,V+790,51,20,Amber);say(TEXT("高架侧路"),1118,800,25,Paper);
        say(TEXT("靠近电池自动补弹，前三节给放生闸供电"),1824,800,24,Aqua,1,514);
        Rect(U+91,V+848,1732,2,Rule);
        const TCHAR* Stations[]={TEXT("碎屏机"),TEXT("净水阀"),TEXT("抓斗")};
        const TCHAR* Perks[]={TEXT("停机反冲   /   全枪补弹"),TEXT("解救海鱼   /   护盾充满"),TEXT("砸击敌人   /   放下武器箱")};
        for(int i=0;i<3;++i)
        {
            const float L=91+446.f*i;
            say(FString::Printf(TEXT("0%d   %s"),i+1,Stations[i]),L,910,29,Map.Used[i]?Moss:Amber);
            say(Map.Used[i]?TEXT("已操作"):TEXT("可操作"),L+344,910,21,Map.Used[i]?Moss:Aqua,1);
            say(Perks[i],L,966,24,Paper,0,379);
        }
        row(0,TEXT("N  /  ESC    返回"),true);
        return;
    }
    if(ScreenId==EDispatch::Title)
    {
        const TCHAR* Labels[]={TEXT("进入游戏"),TEXT("读取游戏"),TEXT("游戏成就"),TEXT("游戏设置"),TEXT("退出游戏")};
        for(int i=0;i<5;++i) row(i,Labels[i]);
        if(!Notice.IsEmpty()) say(Notice,94,927,24,Amber,0,535);
        else if(D.Valid[0] || D.Valid[1])
        {
            const auto& R=D.Runs[D.Valid[0]?0:1];
            say(FString::Printf(TEXT("%s   /   %s    %s"),D.Valid[0]?TEXT("自动存档"):TEXT("手动存档"),
                Bureau::Routes[DockWave(R.Stop())-1],*Ink::Stopwatch(R.Seconds)),94,927,23,Aqua);
        }
        say(TEXT("W S  选择      ENTER  确认"),94,1000,21,Paper);
        Rect(U+1623,V+972,244,55,Night);
        say(TEXT("DOCK 07   /   V0.6.0 R6.1"),1745,999,18,Paper,.5f,213);
        return;
    }
    if(ScreenId==EDispatch::File)
    {
        static const TCHAR* Reads[][2]={
            {TEXT("本市报废电器，连续三年，零填埋。"),TEXT("怎么做到的？我们把它们倒进了海里。")},
            {TEXT("七号码头，旧电视活了。"),TEXT("一位顾客背着两百吨家电，正在申请退货。")},
            {TEXT("回收员，该你了。拆掉中继，关掉排污泵。"),TEXT("请让这位顾客，活着回家。")}};
        const float Played=FMath::Min(D.Lead/D.Duration[D.Page],1.f);
        Rect(U,V+954,1920,6,Oil);
        Rect(U,V+954,1920*Played,6,Amber);
        const bool Captions=D.Options.Value[DockLedger::Captions]!=0;
        if(Captions)
        {
            icon(66,1018,Amber);
            say(Reads[D.Page][D.Lead>=D.Split[D.Page]],130,1018,35,Paper,0,938);
        }
        else say(TEXT("宝藏之城   /   港务广播"),67,1018,28,Amber);
        row(0,D.Page==2?TEXT("ENTER  出发"):TEXT("ENTER  下一页"),true);
        row(1,TEXT("ESC  跳过"),true);
        row(2,D.PageHold?TEXT("空格  继续"):TEXT("空格  暂停"),true);
        return;
    }
    if(ScreenId==EDispatch::Travel)
    {
        Rect(0,0,W,H,Fade(Night,.79f));
        say(TEXT("正在进入七号废港"),960,540,39,Amber,.5f);
        return;
    }
    if(ScreenId==EDispatch::Confirm)
    {
        static const TCHAR* Heads[]={TEXT("重新进入碎屏场？"),TEXT("要读取这个存档吗？"),TEXT("覆盖手动存档？"),
            TEXT("返回标题？"),TEXT("从头开始？"),TEXT("离开七号废港？")};
        const auto Id=int(D.Action);
        const bool Start=D.Action==ERequisition::Begin || D.Action==ERequisition::Replay;
        const TCHAR* Hint=Start?TEXT("通过首个检查点后会更新自动存档。手动存档保留。"):
            D.Action==ERequisition::Write?TEXT("这会替换此前的手动存档。自动存档保留。"):
            D.InField?TEXT("上次保存后取得的进度将丢失。"):TEXT("设置和成就已经保存在本机。");
        Rect(0,0,W,H,Fade(Night,.78f));
        Rect(U+488,V+309,944,462,Coal);
        Rect(U+488,V+309,944,7,Danger);
        icon(557,375,Danger); say(TEXT("海洋退运处    /   操作确认"),619,375,23,Moss);
        say(Heads[Id],557,470,59,Paper);
        say(Hint,557,552,27,Paper,0,819);
        row(0,TEXT("取消"),true); row(1,TEXT("确认"),true);
        return;
    }
    const bool Halt=ScreenId==EDispatch::Pause,Records=ScreenId==EDispatch::Load,Tasks=ScreenId==EDispatch::Medals;
    Rect(U,V,1920,1080,Fade(Night,.22f));
    Rect(U,V,1323,1080,Fade(Night,.966f));
    Rect(U+1324,V,5,1080,Amber);
    for(int i=0;i<6;++i) Line(U+1324,V+874+i*26,U+1347,V+844+i*26,9,Amber);
    icon(161,77,Amber);
    say(Halt?TEXT("港务调度    /    SHIFT  07"):Records?TEXT("行动记录    /    LOG  07"):
        Tasks?TEXT("员工档案    /    HONORS  07"):TEXT("设备校准    /    SETUP  07"),220,77,23,Amber);
    say(Halt?TEXT("行动暂停"):Records?TEXT("读取游戏"):Tasks?TEXT("游戏成就"):TEXT("游戏设置"),158,164,66,Paper);
    Rect(U+161,V+222,1087,3,Rule);
    if(!Notice.IsEmpty()) say(Notice,163,1010,23,Amber,0,853);
    else say(ScreenId==EDispatch::Tune?TEXT("W S  选择      <  >  调整      改动自动保存"):
             TEXT("W S  选择      ENTER  确认"),163,1010,21,Moss);
    say(Halt?TEXT("ESC   继续"):TEXT("ESC   返回"),1243,1010,22,Paper,1);
    if(Halt)
    {
        say(FString::Printf(TEXT("%s    /    击毁 %02d 台    /    %s"),Bureau::Routes[D.Region],
            D.Kills,*Ink::Stopwatch(float(D.Seconds))),1246,170,28,Aqua,1);
        const TCHAR* Labels[]={TEXT("继续行动"),TEXT("手动保存"),TEXT("读取游戏"),TEXT("游戏成就"),
            TEXT("游戏设置"),TEXT("返回标题"),TEXT("退出游戏")};
        for(int i=0;i<7;++i) row(i,Labels[i],false,i==1 && !D.CanSave);
        static const TCHAR* Keys[]={TEXT("鼠标左键"),TEXT("鼠标右键"),TEXT("E"),TEXT("B"),TEXT("R"),TEXT("Q / G"),
            TEXT("V"),TEXT("F"),TEXT("SHIFT"),TEXT("CTRL"),TEXT("空格")};
        static const TCHAR* Moves[]={TEXT("开火"),TEXT("瞄准"),TEXT("交互拾取"),TEXT("背包"),TEXT("换弹"),TEXT("切换雷 / 投掷"),
            TEXT("过载"),TEXT("医疗"),TEXT("冲刺"),TEXT("下蹲"),TEXT("跳跃")};
        for(int i=0;i<11;++i)
        {
            say(Keys[i],881,337+51.f*i,23,Amber);
            say(Moves[i],1246,337+51.f*i,23,Paper,1);
        }
        row(7,TEXT("N   港区图"),true);
        say(TEXT("R  重新开始      Q  退出游戏"),176,944,22,Moss);
        return;
    }
    if(Records)
    {
        say(TEXT("读取后从当前区域的检查点出发"),1246,168,24,Moss,1);
        for(int i=0;i<2;++i)
        {
            const auto B=D.Button(i);
            const auto& R=D.Runs[i];
            const bool Pick=i==D.Focus;
            const float L=B.X,T=B.Y;
            Rect(U+L,V+T,B.W,B.H,Pick?Amber:Oil);
            const auto InkColor=Pick?Night:Paper;
            say(i?TEXT("手动存档"):TEXT("自动存档"),L+33,T+47,32,InkColor);
            if(!D.Valid[i])
            {
                say(D.Damaged[i]?TEXT("文件损坏或版本不兼容"):TEXT("暂无记录"),L+33,T+122,42,InkColor);
                say(i?TEXT("在暂停菜单选择手动保存"):TEXT("通过检查点时自动保存"),L+34,T+190,23,InkColor);
                continue;
            }
            const auto Clock=FString::Printf(TEXT("%02d/%02d   %02d:%02d"),R.Day/100,R.Day%100,R.Clock/100,R.Clock%100);
            say(Clock,L+1045,T+47,25,InkColor,1);
            say(Bureau::Routes[DockWave(R.Stop())-1],L+32,T+116,48,InkColor);
            say(FString::Printf(TEXT("击毁 %02d/%02d     中继 %d/3     回收 %d 节     %s"),R.Kills(),DockPatrolCount,
                R.Nodes,R.Cells,*Ink::Stopwatch(R.Seconds)),L+34,T+188,24,InkColor,0,713);
            if(D.Recovered[i]) say(TEXT("备份已恢复"),L+242,T+47,23,InkColor);
            if(D.Imported[i]) say(TEXT("旧档转入   /   保留原档"),L+434,T+47,22,InkColor);
            const int Model=FMath::Max(0,R.Pack[R.Weapon].Kind);
            Portrait(Model,U+L+766,V+T+63,261);
            say(DockGear::WeaponName(Model),L+902,T+192,24,InkColor,.5f,273);
        }
        row(2,TEXT("返回"),true);
        return;
    }
    if(Tasks)
    {
        int Done=0;
        for(int i=0;i<DockLedger::Badges;++i)
        {
            const int Col=i/4,Row=i%4;
            const bool Got=(D.Options.Medals&(1<<i))!=0;
            const auto C=Got?Aqua:Moss;
            Done+=Got?1:0;
            const float L=161+553.f*Col,T=263+143.f*Row;
            Rect(U+L,V+T,526,132,Got?Oil:Coal);
            Rect(U+L,V+T,6,132,Got?Aqua:Rule);
            say(FString::Printf(TEXT("%02d"),i+1),L+29,T+49,30,C);
            say(Bureau::Honors[i],L+95,T+48,34,Paper);
            say(Bureau::Tasks[i],L+95,T+94,22,Moss,0,383);
            say(Got?TEXT("已完成"):TEXT("未完成"),L+497,T+49,21,C,1);
        }
        say(FString::Printf(TEXT("已完成   %d  /  %d"),Done,DockLedger::Badges),1246,169,29,Aqua,1);
        row(0,TEXT("返回"),true);
        return;
    }
    const TCHAR* Settings[]={TEXT("鼠标灵敏度"),TEXT("主音量"),TEXT("广播音量"),TEXT("水平视野"),
        TEXT("广播字幕"),TEXT("反转鼠标纵轴"),TEXT("卷宗自动翻页")};
    for(int i=0;i<DockLedger::Size;++i)
    {
        const auto B=D.Button(i);
        const float L=B.X,T=B.Y+B.H*.5f;
        const bool Pick=i==D.Focus;
        const int Val=D.Options.Value[i];
        auto C=Pick?Night:Paper;
        Rect(U+L,V+B.Y,B.W,B.H,Pick?Amber:Coal);
        say(Settings[i],L+31,T,31,C);
        if(i<=DockLedger::Angle)
        {
            const float Fill=float(Val-DockLedger::Low[i])/(DockLedger::High[i]-DockLedger::Low[i]);
            Rect(U+L+379,V+T-6,302,12,Pick?Fade(Night,.25f):Rule);
            if(Fill>0) Rect(U+L+379,V+T-6,302*Fill,12,Pick?Night:Aqua);
        }
        const FString Value=i==DockLedger::Angle?FString::FromInt(Val):i<DockLedger::Angle?
            FString::Printf(TEXT("%d%%"),10*Val):FString(Val?TEXT("开启"):TEXT("关闭"));
        say(TEXT("<"),L+759,T,37,C,.5f);
        say(Value,L+858,T,31,C,.5f);
        say(TEXT(">"),L+974,T,37,C,.5f);
    }
    row(DockLedger::Size,TEXT("恢复默认设置"),true);
    row(DockLedger::Size+1,TEXT("返回"),true);
}
