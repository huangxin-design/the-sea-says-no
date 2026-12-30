void AShiftHUD::BattleUI(const FFireHUD& D)
{
    using Ink::Fade;
    const FLinearColor Coal(.005f,.008f,.011f), Steel(.025f,.032f,.036f), Rule(.095f,.115f,.12f);
    const FLinearColor Paper(.89f,.88f,.81f), Ash(.48f,.54f,.54f), Ice(.38f,.69f,.81f);
    const FLinearColor Rust(1.f,.235f,.044f), Alert(1.f,.055f,.017f), Back=Fade(Coal,.87f);
    const TCHAR* Elements[]={TEXT("动能"),TEXT("闪电"),TEXT("腐蚀"),TEXT("火焰")};
    const TCHAR* Ranks[]={TEXT("常规"),TEXT("改良"),TEXT("稀有"),TEXT("特制")};
    const FLinearColor Tints[]={Paper,FLinearColor(.17f,.82f,1.f),FLinearColor(.54f,1.f,.105f),FLinearColor(1.f,.235f,.052f)};
    const FLinearColor BlackInk(.002f,.004f,.008f),Yellow(1.f,.664f,.052f),Sky(.21f,.85f,.96f),Red(1,.089f,.043f);
    auto symbol=[](int Type)
    {
        const ESheet Icons[]={ESheet::Kinetic,ESheet::Arc,ESheet::Acid,ESheet::Heat};
        return Icons[Type];
    };
    auto shadow=[&](const FString& Value,float L,float T,float Height,FLinearColor Tint,float Align=0,float Limit=0)
    {
        Text(Value,L+2,T+3,Height,BlackInk,Align,Limit);
        Text(Value,L,T,Height,Tint,Align,Limit);
    };
    auto rarity=[](int Level)
    {
        const FLinearColor Colors[]={{.84f,.91f,.84f},{.12f,.63f,1.f},{.81f,.21f,1.f},{1.f,.348f,.026f}};
        return Colors[Level];
    };
    auto tone=[](FLinearColor C)
    {
        return FLinearColor(.12f+C.R*.88f,.13f+C.G*.87f,.18f+C.B*.82f);
    };
    const int Elem=FMath::Clamp(D.Element,0,3), Grade=FMath::Clamp(D.GunGrade,0,3);
    const float Left=FMath::Max(46.f,X-1110.f), Right=W-Left;
    auto number=[](int N){return FString::Printf(TEXT("%02d"),N);};

    // One sheared corner, built from non-overlapping strips even on translucent ink.
    auto cut=[&](float L,float T,float B,float Height,FLinearColor C)
    {
        Rect(L,T,B,Height-10,C);
        for(int i=0;i<10;++i) Rect(L,T+Height-10+i,B-i-1,1,C);
    };
    auto meter=[&](float L,float T,float B,float Height,float Fraction,FLinearColor C,int Parts)
    {
        Rect(L,T,B,Height,Rule);
        if(Fraction>0) Rect(L,T,B*FMath::Min(1.f,Fraction),Height,C);
        for(int i=1;i<Parts;++i) Rect(L+B*i/Parts-1,T,2,Height,Coal);
    };
    auto element=[&](float L,float T,int Type)
    {
        Plate(symbol(Type),L-8,T-17,34,34,Tints[Type]);
        shadow(Elements[Type],L+31,T,21,Tints[Type]);
    };
    auto strip=[&](const FString& Value,float T,float Size,float Limit,FLinearColor C)
    {
        if(Value.IsEmpty()) return;
        float B=0;
        for(TCHAR Ch:Value) B+=Ink::Advance(Ch)*Size;
        B=FMath::Min(B,Limit)+44;
        cut(X-B*.5f,T-22,B,44,Back);
        Rect(X-B*.5f,T-22,4,44,C);
        Text(Value,X,T,Size,C,.5f,Limit);
    };

#include "PackUI.inl"
    auto radio=[&]()
    {
        if(D.Caption.IsEmpty()) return;
        const float Span=FMath::Min(842.f,W-870.f);
        cut(X-Span*.5f,H-100,Span,52,Fade(Coal,.86f));
        Text(TEXT("宝藏之城"),X-Span*.5f+22,H-74,21,Yellow,0,109);
        Rect(X-Span*.5f+132,H-87,3,26,Rust);
        Text(D.Caption,X-Span*.5f+151,H-74,23,Paper,0,Span-172);
    };
    if(D.Outro){radio();return;}
    if(D.Paused || D.Won)
    {
        const float A=X-600,B=X+600, T=D.Won?Y-306:Y-332, Foot=H-T-49;
        Rect(0,0,W,H,Fade(Coal,.57f));
        Plate(ESheet::Journal,A,T,1200,H-2*T);
        Plate(ESheet::Ribbon,A+18,T+18,482,87,D.Won?Yellow:Sky);
        Plate(ESheet::Badge,A+43,T+24,72,71);
        Text(D.Won?TEXT("行动完成"):TEXT("行动暂停"),A+129,T+61,41,Coal);
        shadow(TEXT("电子废港   /   v0.6.0 R6.1"),B-64,T+48,20,Yellow,1);
        Text(D.Objective,B-64,T+79,22,Ice,1,529);
        {
            if(D.Won)
            {
                const auto Mint=FLinearColor(.20f,.92f,.69f);
                const int Items=D.Returned+D.RecycledGuns;
                const int Animals=D.FreedFish+D.FreedCrabs;
                for(int i=0;i<2;++i)
                {
                    const float L=A+55+i*550;
                    const auto Color=i?Mint:Yellow;
                    cut(L,T+132,530,173,Fade(Coal,.75f));
                    Rect(L,T+132,7,173,Color);
                    for(int j=0;j<3;++j) Line(L+25+j*11,T+174,L+35+j*11,T+151,5,Color);
                    Text(i?TEXT("解救动物"):TEXT("回收电子垃圾"),L+76,T+165,32,Color);
                    shadow(number(i?Animals:Items),L+418,T+201,74,Paper,1,155);
                    Text(i?TEXT("只"):TEXT("件"),L+435,T+217,28,Color);
                    Rect(L+31,T+247,459,1,Rule);
                    Text(i?FString::Printf(TEXT("寄居蟹   %d 只     /     海鱼   %d 条"),D.FreedCrabs,D.FreedFish):
                           FString::Printf(TEXT("废电池   %d 节     /     拆解武器   %d 把"),D.Returned,D.RecycledGuns),
                         L+31,T+275,22,Paper,0,461);
                }
                const TCHAR* Headings[]={TEXT("击毁"),TEXT("拾取"),TEXT("中继"),TEXT("阵亡"),TEXT("行动时间")};
                const FString Values[]={FString::Printf(TEXT("%02d / %02d"),D.Eliminations,D.Total),
                                        number(D.Salvaged),number(D.Locks),number(D.Deaths),Ink::Stopwatch(D.Age)};
                for(int i=0;i<5;++i)
                {
                    const float U=A+76+218*i;
                    if(i) Rect(U-28,T+350,2,76,Rule);
                    Text(Headings[i],U,T+357,21,Ice);
                    shadow(Values[i],U,T+404,37,Paper,0,174);
                }
                Rect(A+66,T+461,1058,1,Rule);
                Text(TEXT("海洋退运处    /    寄件人   大海    /    收件人   我们"),A+74,T+494,22,Mint,0,800);
                Text(FString::Printf(TEXT("游戏成就   %02d / %02d"),D.Honors,DockLedger::Badges),B-78,T+494,22,Ice,1);
            }
            else
            {
                const TCHAR* Keys[]={TEXT("鼠标左键"),TEXT("鼠标右键"),TEXT("R"),TEXT("1 / 2   滚轮"),TEXT("E"),TEXT("B  /  TAB"),
                                     TEXT("左 CTRL"),TEXT("左 SHIFT"),TEXT("F"),TEXT("G"),TEXT("Q"),TEXT("- / =")};
                const TCHAR* Actions[]={TEXT("开火"),TEXT("按住瞄准"),TEXT("换弹"),TEXT("切换武器"),TEXT("交互 / 拾取"),TEXT("背包 / 按住速览"),
                                        TEXT("蹲下"),TEXT("冲刺"),TEXT("使用医疗包"),TEXT("投掷手雷"),TEXT("切换破片 / 电磁"),TEXT("降低 / 提高灵敏度")};
                for(int i=0;i<12;++i)
                {
                    const float U=A+52+573*(i/6), V=T+177+(i%6)*64;
                    Plate(ESheet::Mark,U,V-23,181,47);
                    Text(Keys[i],U+91,V,21,Yellow,.5f);
                    Text(Actions[i],U+258,V,23,Paper);
                    if(i%6!=5) Rect(U,V+31,531,1,Rule);
                }
                Text(TEXT("V   副射击     /     B 后按 V 查看回路     /     C 切换回路     /     黄区按 R 快装并充能"),
                    X,T+546,20,Yellow,.5f,1034);
                shadow(TEXT("ESC   继续"),A+62,Foot-3,24,Yellow);
                Text(D.Toast.IsEmpty()?FString(TEXT("F8 重载枪械手感")):D.Toast,A+230,Foot,19,Ash,0,342);
            }
            if(D.Won) Text(TEXT("ENTER   返回标题"),A+76,Foot,22,Yellow);
            Text(D.Muted?TEXT("M   恢复声音"):TEXT("M   静音"),B-586,Foot,21,Ash);
            Text(D.MenuKey=='R'?TEXT("再按 R 确认重开"):TEXT("R   重新开始"),B-355,Foot,22,D.MenuKey=='R'?Yellow:Paper);
            Text(D.MenuKey=='Q'?TEXT("再按 Q 退出"):TEXT("Q   退出"),B-40,Foot,22,D.MenuKey=='Q'?Yellow:Paper,1);
        }
        if(D.Won) radio();
        return;
    }
    if(!D.Ready || D.Down)
    {
        strip(D.Down?TEXT("已倒地"):TEXT("行动中断"),Y-58,27,600,Rust);
        strip(D.Toast,Y+6,22,720,Paper);
        strip(D.Prompt,Y+62,22,720,Paper);
        return;
    }

    if(D.LowPulse>0) DamageMask(3,D.LowPulse);
    if(D.DamagePulse>0) DamageMask(D.ShieldHit?0:2,D.DamagePulse);
    if(D.PlateBreak>0) DamageMask(1,FMath::Min(1.f,D.PlateBreak*1.36f));
    for(int i=0;i<D.TagCount;++i)
    {
        const auto& Tag=D.Tags[i];
        const float L=Tag.X-137,T=Tag.Top;
        const FLinearColor Tint=rarity(Tag.Grade);
        Line(Tag.X,T+62,Tag.X,Tag.Anchor,4,Coal);
        Line(Tag.X,T+62,Tag.X,Tag.Anchor,2,Tint);
        cut(L,T,274,66,Fade(Coal,.95f));
        Rect(L,T,6,66,Tint);
        for(int j=0;j<=Tag.Grade;++j) Line(L+18+j*8,T+28,L+23+j*8,T+12,4,Tint);
        Text(DockGear::WeaponName(Tag.Slot),L+62,T+20,23,Paper,0,148);
        Text(Ranks[Tag.Grade],L+259,T+20,19,Tint,1);
        Plate(symbol(Tag.Element),L+18,T+33,28,28,Tints[Tag.Element]);
        Text(Elements[Tag.Element],L+62,T+47,18,Tints[Tag.Element]);
        Text(FString::Printf(TEXT("%d m"),Tag.Meters),L+257,T+47,19,Ash,1);
    }

    if(D.Roles && !D.Stage && D.OfferGrade<0 && D.AimAlpha<.24f)
    {
        const TCHAR* Roles[]={TEXT("盾手"),TEXT("狙击手"),TEXT("裂线蛛"),TEXT("治疗机")};
        const FLinearColor RoleInk[]={Sky,Yellow,Red,FLinearColor(.08f,1.f,.52f)};
        float L=Left;
        for(int j=0;j<4;++j) if(D.Roles&(1<<j))
        {
            cut(L,56,105,40,Back);
            Rect(L+12,69,12,12,RoleInk[j]);
            Text(Roles[j],L+34,76,21,Paper);
            L+=111;
        }
    }
    if(D.Lesson!=FFieldGuide::None && D.DamagePulse<=0 && D.PlateBreak<=0 && !D.Locked &&
       !D.Pounce && !D.Snared && D.Fuse<=0 && D.Hazard.IsEmpty() && D.SpiderTime<=0)
    {
        const TCHAR* Title[]={TEXT(""),TEXT("瞄准"),TEXT("反击抢修蟹"),TEXT("突破蓝盾"),
            TEXT("回收废电池"),TEXT("快速装填"),TEXT("回收器满电"),TEXT("武器箱")};
        const TCHAR* Hint[]={TEXT(""),TEXT("按住右键瞄准亮点，左键射击"),TEXT("击碎绿色电池，反噬中继并补弹"),
            TEXT("绕到侧后方，或用电磁雷破盾"),TEXT("靠近残骸补弹，给放生闸供电"),TEXT("换弹条进入黄区，再按 R 快装"),
            TEXT("按 V 放出副射击，不消耗弹药"),TEXT("E 换手中枪，旧枪落地。长按 X 拆解")};
        static_assert(sizeof(Hint)/sizeof(*Hint)==FFieldGuide::Count && sizeof(Title)==sizeof(Hint));
        const float T=D.Stage?175.f:117.f;
        cut(Left,T,382,79,Back);
        Rect(Left,T,5,79,Sky);
        Text(Title[D.Lesson],Left+20,T+21,20,Sky);
        Text(TEXT("H  收起提示"),Left+360,T+21,17,Ash,1);
        const TCHAR* Tip=D.Lesson==FFieldGuide::Burst && D.GunSlot==1?
            TEXT("V 三段点射，从备弹回填最多半匣"):Hint[D.Lesson];
        Text(Tip,Left+20,T+53,21,Paper,0,344);
        Rect(Left+6,T+76,355*FMath::Clamp(D.LessonTime/FFieldGuide::Duration,0.f,1.f),3,Yellow);
    }
    if(!D.Stage || W>=1900)
    {
        Plate(ESheet::Label,Right-426,38,435,98);
        Plate(ESheet::Badge,Right-406,47,72,72);
        shadow(TEXT("N   港区图"),Right-319,74,21,Yellow);
        Text(FString::Printf(TEXT("第 %02d 波   %02d/%02d"),D.Wave,D.Eliminations,D.Total),Right-53,74,19,Ice,1,149);
        shadow(D.Objective,Right-320,103,23,Paper,0,248);
    }
    if(D.Stage)
    {
        const float U=X-456;
        const bool Rage=D.Stage==3;
        const auto Tone=Rage?Alert:D.Stage==2?Rust:FLinearColor(1,.49f,.125f);
        Plate(ESheet::Battle,U-14,22,945,137);
        Plate(ESheet::Ribbon,U+17,42,107,39,Tone);
        Text(FString::Printf(TEXT("阶段 %d"),D.Stage),U+69,61,21,Coal,.5f);
        shadow(TEXT("潮汐暴君"),U+134,59,29,Paper);
        shadow(D.Banner,U+288,59,24,Tone,0,330);
        Text(FString::Printf(TEXT("%04d / %d"),D.Vital,FBreakwater::Segment*3),U+893,60,24,Paper,1);
        Rect(U+18,84,876,16,Rule);
        if(D.BossEcho>0) Rect(U+18,84,876*D.BossEcho,16,Paper);
        if(D.BossHP>0) Plate(ESheet::Bar,U+17,80,877*D.BossHP,24,Tone);
        for(int k=1;k<3;++k) Rect(U+15+292*k,81,6,22,Coal);
        shadow(D.Relay,U+169,123,19,Paper);
        Text(D.NestWarning.IsEmpty()?FString(TEXT("全身可打   /   亮点增伤")):D.NestWarning,U+849,123,19,D.NestWarning.IsEmpty()?Ice:Yellow,1,375);
        if(D.Shout>0)
        {
            const float Y0=Y-243;
            Rect(X-241,Y0-29,482,58,Fade(Coal,D.Shout*.89f));
            for(float Side:{-1.f,1.f}) Line(X+Side*226,Y0+19,X+Side*216,Y0-19,6,Fade(Tone,D.Shout));
            Text(Rage?TEXT("狂暴   /   立即移动"):D.Stage==2?TEXT("升压   /   留意地面"):TEXT("中继启动   /   侧炮就位"),
                X,Y0,27,Fade(Tone,D.Shout),.5f);
        }
        if(D.Fuse>0)
        {
            const auto Warning=D.InZone?Alert:Ice;
            Plate(ESheet::Caution,X-209,Y-178,418,74);
            shadow(D.InZone?D.Counter?TEXT("地面放电  横移"):TEXT("离开落点"):TEXT("已避开落点"),X-128,Y-143,21,Paper);
            Text(FString::Printf(TEXT("%.2f s"),D.Fuse),X+117,Y-143,22,Paper,1);
            meter(X-154,Y-125,308,4,D.Fuse/D.FuseMax,Warning,1);
        }
        if(D.Chill>0 || D.Tethered)
        {
            const bool Iced=D.Chill>0;
            const auto Tint=Iced?Ice:FLinearColor(.17f,1.f,.48f);
            const float Span=Iced?D.Chill/FCrabClock::FrostTime:1.f;
            const FString Sign=Iced?FString::Printf(TEXT("冰冻减速   %.1f s"),D.Chill):FString(TEXT("牵引减速   /   射击绿蟹"));
            const float Center=D.OfferGrade>=0?Y+388:Y+228;
            strip(Sign,Center,22,398,Tint);
            meter(X-136,Center+23,272,4,Span,Tint,1);
            for(int Side:{-1,1})
                for(int j=-1;j<=1;++j)
                {
                    const float L=Side<0?0:2*X,T=Y+84*j;
                    Line(L,T+49,L-Side*(j?44:67),T-47,12,Fade(Tint,.16f+.52f*Span));
                    Line(L,T+22,L-Side*(j?30:47),T-44,4,Fade(Paper,.41f*Span));
                }
        }
        strip(D.Toast,Y-301,20,560,Ash);
    }
    else strip(D.Toast,83,21,460,Paper);
    if(D.Fuse<=0)
    {
        if(D.SpiderTime>0 && (D.InBlast || !D.Locked))
        {
            const auto Warning=D.InBlast?Alert:Ice;
            const FString Status=D.InBlast?TEXT("狼蛛自爆   /   离开红齿区"):TEXT("狼蛛自爆   /   已避开");
            strip(Status+FString::Printf(TEXT("   %.1f s"),D.SpiderTime),Y-147,23,480,Warning);
            meter(X-204,Y-122,408,5,D.SpiderTime/FSpiderFuse::Delay,Warning,1);
        }
        else if(!D.Hazard.IsEmpty())
        {
            strip(D.Hazard,Y-147,23,490,D.SweepETA>.48f?Yellow:Alert);
            if(D.SweepETA>=0) meter(X-176,Y-122,352,5,FMath::Min(1.f,D.SweepETA/2.5f),Yellow,1);
        }
        else if(D.Shear) strip(TEXT("主炮横切   /   按住 CTRL 蹲下"),Y-147,23,490,Alert);
        else if(D.Snared) strip(TEXT("磁索拖拽   /   射击黄卷盘"),Y-147,23,420,Yellow);
        else if(D.Sighted && D.Pounce) strip(TEXT("狙击与扑击   /   立即横移"),Y-147,23,420,Alert);
        else if(D.Pounce) strip(TEXT("裂线蛛扑击   /   避开红齿区"),Y-147,23,420,Yellow);
        else if(D.Locked) strip(TEXT("射线锁定   /   立即横移"),Y-147,23,420,Alert);
        else if(D.Acid) strip(TEXT("废酸落点   /   立即离开"),Y-147,23,420,Tints[2]);
        else if(D.Harpoon) strip(TEXT("电弧缆钉   /   横移避开"),Y-147,23,420,Ice);
        else if(D.Pull) strip(TEXT("磁索蓄力   /   打断黄卷盘"),Y-147,22,420,Yellow);
        else if(D.Sighted) strip(TEXT("射线追踪   /   寻找掩体"),Y-147,22,420,Ice);
        else if(D.Returning) strip(TEXT("齿轮回切   /   离开原位"),Y-147,22,420,Yellow);
        else if(D.Slag) strip(TEXT("爆裂火球   /   移入掩体"),Y-147,22,420,Rust);
        else if(D.Disc) strip(TEXT("齿轮飞盘   /   横移避开"),Y-147,22,420,Yellow);
        else if(D.Fireball) strip(TEXT("火球来袭   /   移入掩体"),Y-147,22,420,Rust);
        else if(D.Rain) strip(TEXT("废酸雨   /   避开绿标区"),Y-147,22,420,Tints[2]);
        else if(D.Repairing && D.Status.IsEmpty()) strip(TEXT("敌方治疗中   /   射击绿机打断"),Y-147,21,420,FLinearColor(.08f,1.f,.52f));
    }

    radio();
    const float Base=H-178;
    const int HP=FMath::Clamp(FMath::RoundToInt(D.Health),D.Health>0?1:0,100);
    const auto Vital=HP<=25?Alert:Red;
    Plate(ESheet::Life,Left-12,Base,411,139);
    Plate(ESheet::Shield,Left+15,Base+22,49,49,Sky);
    Plate(ESheet::Hp,Left+9,Base+69,47,47,Red);
    shadow(number(FMath::RoundToInt(D.Shield)),Left+134,Base+47,32,Paper,1,75);
    shadow(number(HP),Left+126,Base+91,43,HP<=25?Yellow:Paper,1,79);
    auto charge=[&](float U,float T,float Width,float Fraction,float Prior,FLinearColor Color)
    {
        Plate(ESheet::Bar,U,T,Width,31,Rule);
        if(Prior>Fraction) Plate(ESheet::Bar,U,T,Width*FMath::Min(Prior,1.f),31,Paper);
        if(Fraction>0) Plate(ESheet::Bar,U,T,Width*FMath::Min(Fraction,1.f),31,Color);
        for(int i=1;i<5;++i) Line(U+i*Width*.2f+3,T+3,U+i*Width*.2f-5,T+26,2,Fade(BlackInk,.86f));
    };
    charge(Left+144,Base+34,216,D.Shield/FMath::Max(1.f,D.MaxShield),D.PriorShield/65.f,Sky);
    charge(Left+136,Base+76,218,HP*.01f,D.PriorLife*.01f,Vital);
    if(D.PlateBreak>0 || D.DamagePulse>0 || D.LowPulse>0)
    {
        const bool Broken=D.PlateBreak>0;
        const bool Bleed=D.LifeLost>0 && D.DamagePulse>0;
        const bool Danger=D.LowPulse>0 && !Broken && !Bleed;
        const auto Notice=Bleed||Danger?Alert:Sky;
        const float V=Base-73;
        cut(Left+12,V-21,345,44,Fade(BlackInk,.92f));
        Rect(Left+12,V-21,7,44,Notice);
        Text(Broken?TEXT("护盾破裂"):Danger?TEXT("生命垂危"):Bleed?TEXT("生命受损"):TEXT("护盾受击"),Left+33,V,24,Broken?Sky:Notice);
        if(Bleed || D.DamagePulse>0)
        {
            const int Lost=FMath::Max(1,FMath::RoundToInt(Bleed?D.LifeLost:D.ArmorLost));
            Text(Bleed?FString::Printf(TEXT("生命 -%d"),Lost):FString::Printf(TEXT("护盾 -%d"),Lost),Left+334,V,24,Notice,1);
        }
        else if(Danger) Text(D.Medkits?TEXT("F  急救"):TEXT("寻找补给"),Left+334,V,22,Paper,1);
    }
    else if(D.Receipt || D.NearCell)
    {
        const float V=Base-73;
        const bool Ammo=D.Receipt && D.LastAmmo>0;
        const bool Tight=Ammo && D.OfferGrade>=0 && W<1600;
        cut(Left+12,V-21,Tight?386.f:Ammo?455.f:345.f,44,Fade(BlackInk,.92f));
        Rect(Left+12,V-21,7,44,Sky);
        if(D.Receipt)
        {
            Text(D.Returned<=3?FString::Printf(TEXT("放生闸  %d / 3"),D.Returned):
                 FString::Printf(TEXT("废电池  %02d 节"),D.Returned),Left+33,V,22,Sky);
            Text(D.LastCharge?FString::Printf(TEXT("充能 +%d"),D.LastCharge):FString(TEXT("充能已满")),Left+(Tight?269:333),V,21,Yellow,1,112);
            if(Ammo) Text(FString::Printf(TEXT("备弹 +%d"),D.LastAmmo),Left+(Tight?382:449),V,20,Paper,1,102);
        }
        else Text(TEXT("回收电池   /   补弹并供电放生闸"),Left+33,V,21,Sky,0,309);
    }
    Plate(ESheet::Mark,Left+17,Base-34,135,43);
    Plate(ESheet::Hp,Left+29,Base-26,26,26,Red);
    shadow(number(D.Medkits),Left+67,Base-12,22,Paper);
    Text(TEXT("F"),Left+119,Base-12,20,Yellow);
    Plate(ESheet::Mark,Left+171,Base-34,144,43);
    shadow(TEXT("B   背包"),Left+242,Base-12,21,Paper,.5f);

    const float Gun=Right-373;
    if(!D.EmptyHint.IsEmpty())
    {
        cut(Gun-3,Base-144,365,46,Back);
        Rect(Gun-3,Base-144,5,46,Rust);
        Text(D.EmptyHint,Gun+178,Base-121,21,Yellow,.5f,336);
    }
    const bool Low=D.Mag*4<=D.MagSize;
    const bool Ready=D.Charge>=100;
    const auto CellTone=Ready?Yellow:Sky;
    cut(Gun-3,Base-93,365,47,Back);
    Rect(Gun-3,Base-93,5,47,CellTone);
    Text(FString::Printf(TEXT("V   %s"),DockGear::Burst(D.GunSlot-1)),Gun+17,Base-73,21,Ready?Yellow:Paper,0,144);
    Text(DockGear::Plug(D.Socket),Gun+184,Base-73,18,Ice);
    shadow(Ready?FString(TEXT("就绪")):FString::Printf(TEXT("%d%%"),D.Charge),Gun+339,Base-73,21,CellTone,1);
    meter(Gun+17,Base-57,322,5,D.Charge*.01f,CellTone,10);
    Plate(ESheet::Counter,Gun-14,Base,397,137);
    Plate(ESheet::Mark,Gun+4,Base-45,138,54);
    shadow(FString::Printf(TEXT("%d 号位  /  2"),D.Hand+1),Gun+73,Base-17,20,Sky,.5f,111);
    Plate(ESheet::Mark,Gun+150,Base-45,215,54);
    Plate(D.EMP?ESheet::EM:ESheet::Frag,Gun+169,Base-36,35,35,D.EMP?Sky:Yellow);
    Text(D.EMP?TEXT("电磁雷"):TEXT("破片雷"),Gun+216,Base-17,20,Paper);
    shadow(number(D.Grenades),Gun+331,Base-17,27,D.Grenades?Yellow:Rust,1);
    shadow(D.GunName,Gun+27,Base+57,25,rarity(Grade),0,158);
    element(Gun+28,Base+91,Elem);
    Text(Ranks[Grade],Gun+127,Base+91,19,Ice);
    shadow(number(D.Mag),Right-99,Base+58,63,Low?Red:Paper,1,89);
    Line(Right-88,Base+76,Right-79,Base+47,3,Yellow);
    shadow(number(D.Reserve),Right-25,Base+66,26,D.Reserve<D.MagSize?Yellow:Paper,1,51);
    Plate(ESheet::Bar,Gun+194,Base+91,146,14,Rule);
    if(D.Mag>0) Plate(ESheet::Bar,Gun+194,Base+91,146.f*D.Mag/FMath::Max(1,D.MagSize),14,Low?Red:Yellow);

    const float Hip=D.ADS?0.f:1.f-D.AimAlpha, Gap=D.Spread*Hip;
    if(!D.TargetName.IsEmpty() && Gap+28<Y-218)
    {
        Plate(ESheet::Legend,X-233,147,466,75);
        Text(D.TargetName,X-201,172,24,Paper,0,190);
        Text(D.LayerName,X+5,172,20,Ash,0,84);
        Text(D.Vulnerable,X+201,172,21,Tints[D.WeakElement],1,105);
        if(D.Guard01>0) meter(X-201,192,402,5,D.Guard01,D.WeakElement==2?FLinearColor(.94f,.58f,.17f):Ice,1);
        meter(X-201,201,402,7,D.HP01,Rust,1);
    }

    if(D.Far && D.OfferGrade<0 && !D.Reloading) strip(TEXT("超出喷焰射程"),Y+65,20,380,Rust);
    if(!D.Status.IsEmpty() && D.OfferGrade<0) strip(D.Status,D.Stage?Y+163:250,18,428,Paper);
    if(D.DamagePulse>0)
    {
        // Clockwise in screen space, with zero at 12 o'clock.
        const float DX=FMath::Sin(D.DamageAngle), DY=-FMath::Cos(D.DamageAngle);
        const float Radius=124+22*D.DamagePulse;
        const float U=X+DX*Radius,V=Y+DY*Radius;
        for(int Side : {-1,1})
        {
            const float A=U-18*DX-42*DY*Side,B=V-18*DY+42*DX*Side;
            Line(U,V,A,B,17,Fade(Coal,D.DamagePulse));
            Line(U,V,A,B,11,Fade(D.ShieldHit?Sky:Alert,D.DamagePulse));
            Line(U+DX*14,V+DY*14,A+DX*10,B+DY*10,3,Fade(Paper,D.DamagePulse*.9f));
        }
    }
    if(Hip>0)
    {
        for(int Pass : {0,1})
        {
            const float Stroke=Pass?2.5f:6.5f;
            const auto C=Fade(Pass?(D.WeakAim?Rust:Paper):Coal,Hip);
            for(float Sign : {-1.f,1.f})
            {
                const float A=Sign*Gap,B=Sign*(Gap+16*Hip);
                Line(X+A,Y,X+B,Y,Stroke,C);
                Line(X,Y+A,X,Y+B,Stroke,C);
            }
        }
    }
    const bool Dot=D.AimAlpha>.5f || D.ADS;
    if(D.ADS)
    {
        const float Rise=FMath::Clamp(D.Spread,22.f,124.f);
        const auto Glass=D.WeakAim?FLinearColor(.31f,1,.8f):Paper;
        for(int Pass : {0,1})
        {
            const float Stroke=Pass?2.f:5.f;
            const auto C=Pass?Glass:Fade(Coal,.86f);
            for(float Side : {-1.f,1.f})
            {
                auto Mark=[&](float A,float B,float U,float V)
                {
                    Line(X+Side*A,Y+B,X+Side*U,Y+V,Stroke,C);
                };
                switch(D.GunSlot)
                {
                    case 1:
                        Mark(16,0,39,0); Mark(39,0,45,6);
                        break;
                    case 2:
                        Mark(Rise,-10,Rise,10);
                        for(float J : {-1.f,1.f}) Mark(Rise,10*J,Rise-8,18*J);
                        break;
                    case 3:
                        Mark(12,0,114,0); Mark(0,Side*12,0,Side*96);
                        for(int i=1;i<=4;++i)
                        {
                            const float Ht=i%2?4.f:8.f;
                            Mark(24.f*i,-Ht,24.f*i,Ht);
                            if(Side>0) Mark(-Ht,21.f*i,Ht,21.f*i);
                        }
                        break;
                    case 4:
                        Mark(13,-6,26,-6); Mark(26,-6,22,5); Mark(22,5,43,5);
                        break;
                    case 5:
                        Mark(17,9,35,27); Mark(28,-7,54,19);
                        break;
                    case 6:
                        Mark(2,10,14,20);
                        break;
                    case 7:
                        Mark(14,0,40,0); Mark(40,0,40,-6);
                        Mark(3,D.Rocket40,23,D.Rocket40); Mark(23,D.Rocket40,23,D.Rocket40-4);
                        Mark(3,D.Rocket60,15,D.Rocket60); Mark(15,D.Rocket60,15,D.Rocket60-4);
                        break;
                }
            }
            if(D.GunSlot==1) Line(X,Y+16,X,Y+33,Stroke,C);
            if(D.GunSlot==7)
            {
                Text(TEXT("40"),X+31-Pass,Y+D.Rocket40+1-Pass,16,C);
                Text(TEXT("60"),X+23-Pass,Y+D.Rocket60+1-Pass,16,C);
            }
        }
    }
    Rect(X-4,Y-4,8,8,Coal);
    Rect(X-2,Y-2,4,4,Dot?FLinearColor(1,.008f,.004f):D.WeakAim?Rust:Paper);
    if(D.HitAlpha>0)
    {
        const float R=9+5*(1-D.HitAlpha), End=R+(D.Eliminated?15:9);
        const auto C=D.Eliminated?Alert:D.ContactTone==1?Ice:D.Critical||D.ContactTone==2?Rust:Paper;
        if(!D.Eliminated && !D.Contact.IsEmpty())
        {
            Text(D.Contact,X+50,Y-29,18,Fade(Coal,D.HitAlpha));
            Text(D.Contact,X+49,Y-31,18,Fade(C,D.HitAlpha));
        }
        for(int i : {-1,1}) for(int j : {-1,1})
        {
            Line(X+R*i,Y+R*j,X+End*i,Y+End*j,6,Fade(Coal,D.HitAlpha));
            Line(X+R*i,Y+R*j,X+End*i,Y+End*j,3,Fade(C,D.HitAlpha));
        }
    }
    if(D.Reloading)
    {
        const float T=Y+(D.OfferGrade>=0?-99.f:75.f);
        cut(X-108,T,216,65,Back);
        Text(D.Seated?TEXT("精准换弹"):D.Tried?TEXT("换弹中"):TEXT("R   黄区快装"),X,T+21,20,D.Seated?Sky:Paper,.5f);
        meter(X-87,T+41,174,7,D.Reload01,Rust,1);
        if(!D.Tried) Rect(X-87+174*FRecycler::Start,T+41,174*(FRecycler::End-FRecycler::Start),7,Yellow);
        Rect(X-89+174*D.Reload01,T+36,4,17,Paper);
    }
    if(D.OfferGrade>=0)
    {
        const auto& G=D.Offer;
        const int Slot=int(G.Kind);
        const float L=X-263.5f,T=Y+43;
        const auto Tint=rarity(G.Grade);
        Plate(ESheet::LightPanel,L,T,527,257);
        Plate(ESheet::Ribbon,L+9,T+7,508,54,Tint);
        Text(D.GroundAmmo.IsEmpty()?TEXT("掉落"):TEXT("旧枪"),L+34,T+34,19,Coal);
        Text(DockGear::WeaponName(Slot),L+111,T+34,26,Coal,0,212);
        Text(Ranks[G.Grade],L+476,T+34,21,Coal,1);
        Portrait(Slot,L+29,T+68,212);
        element(L+262,T+83,int(G.Element));
        Text(D.GroundAmmo.IsEmpty()?FString::Printf(TEXT("弹匣  %d"),G.MagSize):D.GroundAmmo,L+486,T+83,19,Paper,1,139);
        shadow(FString::Printf(TEXT("伤害 %s"),*DockGear::Hit(G)),L+260,T+135,23,Paper,0,224);
        Text(FString::Printf(TEXT("射速 %.1f/s    换弹 %.2fs    弱点 %.2fx    %.0fm"),1/G.Interval,G.Reload,G.Crit,G.Range),
            L+35,T+174,19,Ice,0,460);
        shadow(DockGear::Affixes(G),L+34,T+204,21,Tint,0,451);
        Text(DockGear::Type(Slot),L+34,T+230,17,Ash);
        Text(FString::Printf(TEXT("%d 条词条"),G.Grade+1),L+477,T+230,17,Ice,1);
        cut(L,T+258,527,48,Back);
        Text(D.Prompt,L+22,T+281,21,Yellow,0,315);
        Text(D.GroundInfo,L+505,T+281,19,Ash,1,154);
        if(D.Use01>0) meter(L+22,T+298,483,5,D.Use01,Rust,1);
    }
    else strip(D.Prompt,Y+(D.Chill>0 || D.Tethered?302:218),22,580,Paper);
}
