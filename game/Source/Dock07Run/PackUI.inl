    if(D.Loadout && !D.Down && D.Ready && !D.Won && !D.Paused)
    {
        const float A=X-900,T=Y-500,L=A+29,M=A+502,R=A+1314,V=T+113;
        Rect(0,0,W,H,Fade(Coal,.76f));
        Plate(ESheet::Manifest,A,T,1800,1000);
        Plate(ESheet::Steel,L,V,455,786);
        Plate(ESheet::File,M,V-11,795,808);
        Plate(ESheet::Steel,R,V,455,786);
        shadow(D.CircuitPage?TEXT("V  /  回路与副射击"):TEXT("V  /  武器词条"),A+548,T+64,24,Sky);
        Plate(D.EMP?ESheet::EM:ESheet::Frag,A+1003,T+43,43,43,Yellow);
        shadow(D.EMP?TEXT("电磁手雷"):TEXT("破片手雷"),A+1053,T+67,23,Paper);
        shadow(number(D.Grenades),A+1187,T+67,30,Yellow);
        Plate(ESheet::Hp,A+1278,T+43,43,43,Red);
        shadow(TEXT("医疗包"),A+1328,T+67,23,Paper);
        shadow(number(D.Medkits),A+1433,T+67,30,Yellow);
        shadow(TEXT("已暂停"),A+1727,T+69,21,Ice,1);

        shadow(TEXT("随身武装"),L+31,V+38,30,Paper);
        shadow(TEXT("限带两把    /    1   2"),L+409,V+38,19,Sky,1);
        for(int i=0;i<DockCarry;++i)
        {
            const auto& Item=D.Pack[i];
            const auto& GunData=Item.Gun;
            const int Model=int(GunData.Kind);
            const auto Card=FDockCell::Slot(i);
            const float U=A+Card.Left,B=T+Card.Top;
            const auto C=rarity(GunData.Grade);
            const bool Pick=D.Selection==i;
            Plate(ESheet::Spare,U,B,Card.Width,Card.Height,tone(C));
            if(Pick) Plate(ESheet::PickSquare,U,B,Card.Width,Card.Height);
            shadow(number(i+1),U+29,B+37,29,Pick?Yellow:Paper);
            shadow(DockGear::WeaponName(Model),U+78,B+37,28,Paper,0,200);
            shadow(i==D.Hand?TEXT("手持"):TEXT("副武器"),U+384,B+38,20,i==D.Hand?Yellow:Ice,1);
            Portrait(Model,U+36,B+63,344);
            Plate(symbol(int(GunData.Element)),U+26,B+206,29,29,Tints[int(GunData.Element)]);
            shadow(DockGear::ElementName(GunData.Element),U+64,B+220,20,Tints[int(GunData.Element)]);
            shadow(Ranks[GunData.Grade],U+127,B+220,20,C);
            shadow(FString::Printf(TEXT("%d 条词条"),GunData.Grade+1),U+382,B+220,19,Paper,1);
            meter(U+30,B+257,192,7,float(Item.Loaded)/GunData.MagSize,C,8);
            Rect(U+235,B+242,157,35,Fade(BlackInk,.94f));
            shadow(FString::Printf(TEXT("%02d / %02d"),Item.Loaded,Item.Reserve),U+385,B+259,21,Paper,1,139);
        }
        Text(TEXT("拾取替换手持枪，旧枪落地"),L+224,V+738,21,Ice,.5f,386);

        shadow(TEXT("单次火力"),R+29,V+38,30,Paper);
        shadow(TEXT("10 m    /    全弹命中"),R+409,V+38,19,Ice,1);
        const TCHAR* LayerLabels[]={TEXT("护盾"),TEXT("装甲"),TEXT("核心"),TEXT("正面拦截盾")};
        const FLinearColor Bars[]={Sky,Yellow};
        for(int i=0;i<DockCarry;++i)
        {
            const float U=R+33+205*i;
            Rect(U,V+86,10,21,Bars[i]);
            Text(FString::Printf(TEXT("%d   %s"),i+1,DockGear::WeaponName(int(D.Pack[i].Gun.Kind))),U+21,V+97,21,Paper,0,163);
        }
        for(int i=0;i<4;++i)
        {
            const float Y0=V+153+109*i;
            const auto Layer=i==3?EDefense::Shield:EDefense(i);
            float Hits[DockCarry];
            for(int j=0;j<DockCarry;++j)
            {
                const auto& Other=D.Pack[j].Gun;
                Hits[j]=DockDamage(Other,Layer,false,10)*Other.Pellets*(i==3?FDockPlate::Pass(Other.Element):1.f);
            }
            Text(LayerLabels[i],R+32,Y0,20,i==3?Sky:Ice);
            const float High=FMath::Max(1.f,FMath::Max(Hits[0],Hits[1]));
            for(int j=0;j<DockCarry;++j)
            {
                const float At=Y0+31+j*30;
                meter(R+33,At-5,272,10,Hits[j]/High,Bars[j],1);
                shadow(FString::Printf(TEXT("%.1f"),Hits[j]),R+409,At,21,Bars[j],1,92);
            }
        }
        Text(TEXT("直击理论值，未计弱点和爆炸溅射"),R+32,V+592,18,Ash,0,383);
        cut(R+22,V+630,407,121,Fade(BlackInk,.72f));
        Rect(R+22,V+630,6,121,Yellow);
        shadow(TEXT("元素搭配"),R+43,V+660,22,Yellow);
        const int Mix=(1<<int(D.Pack[0].Gun.Element))|(1<<int(D.Pack[1].Gun.Element));
        const TCHAR* Combo=Mix==6?TEXT("电与酸   /   短路瘫痪"):Mix==10?TEXT("电与火   /   闪燃伤核心"):
            Mix==12?TEXT("酸与火   /   蒸裂破甲"):TEXT("切换枪械，衔接不同的射程");
        Text(Combo,R+43,V+699,22,Paper,0,363);
        Text(TEXT("正面拦截盾可用电磁雷击破"),R+43,V+731,18,Sky,0,363);

        const auto& Choice=D.Pack[D.Selection];
        const auto& G=Choice.Gun;
        const int Slot=int(G.Kind);
        const auto& Worn=D.Pack[D.Hand].Gun;
        const int Kind=int(G.Element);
        const bool Compare=D.Selection!=D.Hand;
        const auto Tint=rarity(G.Grade);
        Plate(ESheet::Ribbon,M+5,V+3,789,85,Tint);
        Text(DockGear::WeaponName(Slot),M+49,V+47,42,Coal,0,304);
        Text(DockGear::Type(Slot),M+360,V+47,23,Coal,0,244);
        Text(Ranks[G.Grade],M+737,V+46,29,Coal,1);
        Plate(ESheet::Blueprint,M+24,V+91,539,213,tone(Tint));
        Portrait(Slot,M+41,V+96,503);
        Rect(M+568,V+104,2,179,Rule);
        Plate(symbol(Kind),M+590,V+103,44,44,Tints[Kind]);
        shadow(DockGear::ElementName(G.Element),M+646,V+125,25,Tints[Kind]);
        const TCHAR* DefenceLabels[]={TEXT("护盾"),TEXT("装甲"),TEXT("核心")};
        for(int i=0;i<3;++i)
        {
            const float Y0=V+172+i*44;
            const float Rate=DockMultiplier(G.Element,EDefense(i));
            Text(DefenceLabels[i],M+597,Y0,21,Ice);
            shadow(FString::Printf(TEXT("x %.2f"),Rate),M+750,Y0,24,Rate>1?Yellow:Rate<1?Ash:Paper,1);
        }
        shadow(DockGear::Effect(G),M+44,V+333,22,Tints[Kind],0,548);
        Plate(ESheet::Ammo,M+611,V+314,35,35,Paper);
        shadow(FString::Printf(TEXT("%02d/%02d"),Choice.Loaded,Choice.Reserve),M+754,V+332,25,Paper,1,106);

        if(D.CircuitPage)
        {
            const auto Energy=Tints[Kind];
            cut(M+35,V+367,724,94,Fade(BlackInk,.79f));
            Rect(M+35,V+367,6,94,Energy);
            shadow(FString::Printf(TEXT("V   /   %s"),DockGear::Burst(Slot)),M+59,V+395,29,Energy);
            const float Damage=FRecycler::Power(G);
            const auto Value=Slot==0?FString::Printf(TEXT("%.0f  x  3"),Damage):FString::Printf(TEXT("%.0f"),Damage);
            Text(TEXT("基础伤害"),M+500,V+397,19,Ash);
            shadow(Value,M+730,V+395,25,Paper,1,129);
            Text(DockGear::BurstRule(Slot),M+58,V+435,21,Paper,0,664);
            shadow(TEXT("C   /   切换回路"),M+43,V+494,23,Yellow);
            Text(TEXT("切换立即生效，随这把枪保留"),M+741,V+494,18,Ice,1);
            for(int i=0;i<3;++i)
            {
                const bool Active=i==G.Socket;
                const float U=M+35+245*i;
                cut(U,V+517,232,89,Active?Sky:Fade(BlackInk,.68f));
                Text(DockGear::Plug(i),U+16,V+545,24,Active?Coal:Paper);
                if(Active) Text(TEXT("已接入"),U+212,V+545,18,Coal,1);
                Text(DockGear::PlugRule(i),U+16,V+581,18,Active?Coal:Ice,0,201);
            }
            shadow(TEXT("充能与元素反应"),M+43,V+641,22,Yellow);
            Text(FString::Printf(TEXT("共用电容  %d / 100"),D.Charge),M+737,V+641,20,Paper,1);
            meter(M+43,V+665,697,7,D.Charge*.01f,Sky,10);
            Text(TEXT("命中或拆解可充能。黄区再按 R，装入后最多充 18 点"),M+44,V+704,20,Paper,0,697);
            Text(TEXT("酸火蒸裂破甲    /    电火闪燃伤核心    /    酸电短路瘫痪"),M+44,V+747,20,Ice,0,697);
        }
        else
        {
            auto spec=[&](int Index,const TCHAR* Key,const FString& Value,float Advantage)
            {
                const float U=M+43+184*(Index%4), Y0=V+385+80*(Index/4);
                const bool Changed=Compare && FMath::Abs(Advantage)>.001f;
                const auto C=Changed?(Advantage>0?FLinearColor(.23f,1.f,.57f):FLinearColor(1,.22f,.13f)):Paper;
                Text(Key,U,Y0,18,Ice);
                shadow(Value,U,Y0+33,25,C,0,147);
                if(Changed)
                {
                    const float DX=U+157, DY=Y0+33, Sign=Advantage>0?1.f:-1.f;
                    Line(DX-6,DY+Sign*4,DX,DY-Sign*4,3.6f,C);
                    Line(DX+6,DY+Sign*4,DX,DY-Sign*4,3.6f,C);
                }
            };
            spec(0,TEXT("单发伤害"),DockGear::Hit(G),G.Damage*G.Pellets-Worn.Damage*Worn.Pellets);
            spec(1,TEXT("每秒射击"),FString::Printf(TEXT("%.2f"),1/G.Interval),1/G.Interval-1/Worn.Interval);
            spec(2,TEXT("弹匣容量"),FString::FromInt(G.MagSize),float(G.MagSize-Worn.MagSize));
            spec(3,TEXT("换弹时间"),FString::Printf(TEXT("%.2f s"),G.Reload),Worn.Reload-G.Reload);
            spec(4,TEXT("弱点倍率"),FString::Printf(TEXT("x %.2f"),G.Crit),G.Crit-Worn.Crit);
            spec(5,TEXT("有效射程"),FString::Printf(TEXT("%.1f m"),G.Range),G.Range-Worn.Range);
            const float SpreadX=M+411, SpreadY=V+465;
            Text(TEXT("腰射 / 举枪散布"),SpreadX,SpreadY,18,Ice);
            auto spreadValue=[&](float X0,float Value,float Old)
            {
                const int Diff=FMath::RoundToInt(Old*100)-FMath::RoundToInt(Value*100);
                const auto TintValue=!Compare || !Diff?Paper:Diff>0?FLinearColor(.23f,1.f,.57f):FLinearColor(1,.22f,.13f);
                shadow(FString::Printf(TEXT("%.2f"),Value),X0,SpreadY+33,24,TintValue,0,62);
            };
            spreadValue(SpreadX,G.HipSpread,Worn.HipSpread);
            Text(TEXT("/"),SpreadX+70,SpreadY+33,18,Ice);
            spreadValue(SpreadX+87,G.AimSpread,Worn.AimSpread);
            spec(7,TEXT("后坐力"),FString::Printf(TEXT("%.2f"),G.Recoil),Worn.Recoil-G.Recoil);
            shadow(TEXT("武器词条"),M+43,V+576,24,Yellow);
            Text(Compare?TEXT("箭头对比手持武器"):TEXT("常驻加成已计入上方数值"),M+747,V+576,18,Ice,1);
            for(int i=0;i<=G.Grade;++i)
            {
                const auto& Mod=G.Mods[i];
                const float Y0=V+619+43*i;
                Rect(M+35,Y0-18,722,37,Fade(BlackInk,.49f));
                Line(M+45,Y0+11,M+53,Y0-11,5,Tint);
                shadow(DockGear::AffixName(Mod.Type),M+69,Y0,23,Tint);
                Text(DockGear::Rule(Mod),M+159,Y0,21,Paper,0,511);
                Text(Mod.Type<=EAffix::LongBarrel?TEXT("常驻"):Mod.Type>=EAffix::Conduit?TEXT("元素"):TEXT("触发"),M+738,Y0,18,Ice,1);
            }
        }
        auto keycap=[&](const TCHAR* Value,float U,float Width)
        {
            Plate(ESheet::Mark,U,T+923,Width,42);
            Text(Value,U+Width*.5f,T+944,21,Paper,.5f);
        };
        keycap(TEXT("W / S"),A+66,101);
        Text(TEXT("或滚轮浏览"),A+178,T+944,22,Paper);
        keycap(TEXT("E"),A+365,54);Text(TEXT("装备"),A+431,T+944,22,Yellow);
        const TCHAR* Controls=D.CircuitPage?TEXT("V   返回词条     /     C   更换回路"):
            D.HoldTab?TEXT("V   副射击与回路"):TEXT("V   副射击与回路     /     右键装备");
        Text(D.PackHint.IsEmpty()?FString(Controls):D.PackHint,
            M+381,T+944,21,D.PackHint.IsEmpty()?Ice:Yellow,.5f,708);
        shadow(D.HoldTab?TEXT("松开 TAB 返回"):TEXT("B  /  ESC 返回"),A+1627,T+944,23,Paper,1);
        return;
    }
