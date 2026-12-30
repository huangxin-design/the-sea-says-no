#include "FirstShift.h"
#include "Quay.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Marks.inl"

#include "InkPalette.h"

#include "Gear.h"
#include "BattleUI.inl"
#include "DeskUI.inl"

AShiftHUD::AShiftHUD()
{
    for(const TCHAR* Name:{TEXT("Title"),TEXT("Page0"),TEXT("Page1"),TEXT("Page2"),TEXT("Chart")})
        Covers.Add(ConstructorHelpers::FObjectFinder<UTexture2D>(*(FString(TEXT("/Game/Dock07/Dispatch/T_D_"))+Name)).Object);
    Alphabet=ConstructorHelpers::FObjectFinder<UTexture2D>(TEXT("/Game/Dock07/Breakers/T_B_Type")).Object;
    Plates=ConstructorHelpers::FObjectFinder<UTexture2D>(TEXT("/Game/Dock07/Storm/T_S_Deck")).Object;
    Visor=ConstructorHelpers::FObjectFinder<UTexture2D>(TEXT("/Game/Dock07/Surge/T_S_Visor")).Object;
    Catalog=ConstructorHelpers::FObjectFinder<UTexture2D>(TEXT("/Game/Dock07/Breakers/T_B_Kits")).Object;
}

void AShiftHUD::Cover(int Index)
{
    if(Covers.IsValidIndex(Index) && Covers[Index])
        DrawTexture(Covers[Index],(X-960)*S,(Y-540)*S,1920*S,1080*S,0,0,1,1,FLinearColor::White);
}

void AShiftHUD::DamageMask(int Id,float Alpha)
{
    if(!Visor || Alpha<=0) return;
    DrawTexture(Visor,0,0,W*S,H*S,(Id%2)*.5f+.0005f,(Id/2)*.5f+.001f,.499f,.498f,FLinearColor(1,1,1,Alpha));
}

void AShiftHUD::Plate(ESheet Id,float L,float T,float Width,float Height,FLinearColor Tint)
{
    if(!Plates || Width<=0 || Height<=0) return;
    const auto& UV=DockSheet(Id);
    DrawTexture(Plates,L*S,T*S,Width*S,Height*S,UV.X/4096.f,UV.Y/4096.f,UV.W/4096.f,UV.H/4096.f,Tint);
}
void AShiftHUD::Portrait(int Slot,float L,float T,float Width)
{
    if(Catalog) DrawTexture(Catalog,L*S,T*S,Width*S,Width*.4f*S,
            ((Slot%2)*2048+24)/4096.f,((Slot/2)*1024+112)/4096.f,2000/4096.f,800/4096.f,FLinearColor::White);
}
void AShiftHUD::Text(const FString& Value,float L,float T,float Size,FLinearColor Color,float Align,float Limit)
{
    if (!Alphabet || Value.IsEmpty()) return;
    float Length=0;
    for(TCHAR Ch:Value) Length+=Ink::Advance(Ch);
    if (Limit>0 && Length*Size>Limit) Size=Limit/Length;
    L-=Size*Length*Align;
    const float Cell=Size*80/60;
    for(TCHAR Ch:Value)
    {
        float Next=Ink::Advance(Ch)*Size;
        if(Ch!=' ')
        {
            const TCHAR* At=FCString::Strchr(GDockMarks,Ch);
            const int Offset=At ? int(At-GDockMarks) : 0;
            const float U=(Offset%32*64+1)/2048.f;
            const float V=(Offset/32*64+1)/2048.f;
            const float Extent=Cell*.975f;
            DrawTexture(Alphabet,(L+(Next-Extent)*.5f)*S,(T-Extent*.5f+Size*Ink::Baseline(Ch))*S,Extent*S,Extent*S,
                U,V,62/2048.f,62/2048.f,Color);
        }
        L+=Next;
    }
}
void AShiftHUD::Rect(float L,float T,float Width,float Height,FLinearColor Color)
{
    DrawRect(Color,L*S,T*S,Width*S,Height*S);
}
void AShiftHUD::Line(float X0,float Y0,float X1,float Y1,float Width,FLinearColor Color)
{
    DrawLine(X0*S,Y0*S,X1*S,Y1*S,Color,Width*S);
}
void AShiftHUD::Ring(FVector2D P,float Radius,FLinearColor Color,float Progress,float Thickness,int Sides)
{
    for (int i=0;i<Sides && i<Progress*Sides;++i)
    {
        const float A=2*PI*i/Sides,B=2*PI*FMath::Min(float(i+1),Progress*Sides)/Sides;
        Line(P.X+Radius*FMath::Sin(A),P.Y-Radius*FMath::Cos(A),
             P.X+Radius*FMath::Sin(B),P.Y-Radius*FMath::Cos(B),Thickness,Color);
    }
}
FVector2D AShiftHUD::Screen(FVector P) const
{
    const FVector Point=Project(P);
    return FVector2D(Point.X/S,Point.Y/S);
}


void AShiftHUD::WorldHints(ADockRunner& R,FFireHUD& Frame)
{
    using namespace Ink;
    auto InFront=[&](FVector P){return FVector::DotProduct(R.Dir(),P-R.View())>9;};
    auto Within=[this](FVector2D P){return P.X>84&&P.X<W-84&&P.Y>151&&P.Y<H-123;};
    for(const auto& N:R.Numbers)
    {
        if(!InFront(N.P)) continue;
        const FVector2D P=Screen(N.P);
        const bool Timed=N.Contact==EContact::Burn || N.Contact==EContact::Acid;
        const float Size=Timed?19:N.Crit?35:25;
        const TCHAR* Label=N.Contact==EContact::Burn?TEXT("灼烧 "):N.Contact==EContact::Acid?TEXT("酸蚀 "):
            N.Contact==EContact::Chain&&N.Element==int(EElement::Arc)?TEXT("跳弧 "):N.Crit?TEXT("弱点 "):TEXT("");
        const FString Value=FString::Printf(TEXT("%s%d"),Label,FMath::Max(1,FMath::RoundToInt(N.Value)));
        const float L=P.X+(Timed?-122:N.Crit?-169:62)+18*(.68f-N.Left),T=P.Y-(Timed?21:62)-(.68f-N.Left)*58;
        Text(Value,L+2,T+2,Size,Fade(Black,N.Left*5));
        Text(Value,L,T,Size,Fade(N.Crit?Gold:DockGear::Color(EElement(N.Element)),N.Left*5));
    }
    for(const auto& B:R.Rounds)
    {
        if(!InFront(B.P) || !R.Clear(R.View(),B.P)) continue;
        const auto P=Screen(B.P);
        if(Within(P)) Ring(P,18,B.EMP?Blue:Red,B.Seconds/1.74f,2.5f,24);
    }
    if(R.Tide.Move==ESeaMove::Condenser && InFront(R.MineAt))
    {
        const FVector2D Pin=Screen(R.MineAt);
        if(Within(Pin)) Ring(Pin,41,Blue,1-R.Tide.Time/FTide::Fuse,4,32);
    }
    for(int j=0;j<FTide::MaxBrood;++j)
    {
        const auto& C=R.Crabs[j];
        if(!C.Clock.Live()) continue;
        const bool Repair=C.Clock.Repair;
        const auto Tone=Repair?FLinearColor(.14f,1,.5f):C.Clock.Frost?Blue:Red;
        const FVector P=C.Battery();
        const FVector2D Drop=Screen(P);
        if(InFront(P) && Within(Drop) && R.Clear(R.View(),P))
        {
            if(C.Clock.Fuse>0) Ring(Drop,31,Tone,1-C.Clock.Fuse/C.Clock.Duration(),4);
            if(Repair || C.Clock.Fuse>0 || Frame.AimAlpha<.24f)
            {
                const float U=Drop.X, V=Drop.Y-55;
                Line(U-10,V-9,U,V,7,Black); Line(U+10,V-9,U,V,7,Black);
                Line(U-10,V-9,U,V,3,Tone); Line(U+10,V-9,U,V,3,Tone);
                if(V>245 && (FMath::Abs(U-X)>104 || FMath::Abs(V-Y)>110))
                {
                    Rect(U-47,V-44,94,27,Fade(Black,.89f));
                    Text(Repair?TEXT("抢修蟹"):C.Clock.Frost?TEXT("冰冻蟹"):TEXT("自爆蟹"),U,V-31,18,Tone,.5f);
                }
            }
        }
        else
        {
            const float Angle=FMath::DegreesToRadians((P-R.View()).Rotation().Yaw-R.GetControlRotation().Yaw);
            const float U=X+FMath::Sin(Angle)*(X-94),V=Y-FMath::Cos(Angle)*.42f*Y+26*j;
            const float Side=U<X?-1.f:1.f;
            Text(Repair?TEXT("牵引"):C.Clock.Frost?TEXT("冰冻"):TEXT("自爆"),U+2,V+2,20,Black,.5f);
            Text(Repair?TEXT("牵引"):C.Clock.Frost?TEXT("冰冻"):TEXT("自爆"),U,V,20,Tone,.5f);
            for(int k:{-1,1}) Line(U+Side*26,V+9*k,U+Side*36,V,3,Tone);
        }
    }
    int Closest=-1;
    float Distance=1.e7f;
    for(int i=0;i<R.Drones.Num();++i)
    {
        const auto& E=R.Drones[i];
        if(E.Armor.HP<=0 || E.Inbound<0 || (E.Anchored&&!R.Boss.Exposed(i))) continue;
        const float Range=FVector::Dist(R.View(),E.Pos);
        if(Range<Distance){Closest=i;Distance=Range;}
        if(E.Anchored && InFront(E.Pos))
        {
            const auto Goal=Screen(R.WeakSpot(E));
            const float Size=FMath::Clamp(58500.f/Range,21.f,72.f);
            const auto Tone=R.Boss.Rage()?Red:Blue;
            if(Within(Goal))
                for(int Side:{-1,1}) for(int Vertical:{-1,1})
                {
                    const float U=Goal.X+Side*Size,V=Goal.Y+Vertical*Size;
                    Line(U,V,U-Side*12,V,3,Tone);
                    Line(U,V,U,V-Vertical*12,3,Tone);
                }
        }
        if(InFront(E.Pos) && Frame.OfferGrade<0 && Frame.AimAlpha<.24f && (E.Partner>=0 || E.Model==EBot::Medic || E.Model==EBot::Spire) &&
           E.Inbound<.24f && Range<3450 && R.Clear(R.View(),E.Pos))
        {
            const auto C=E.Model==EBot::Guard?FLinearColor(.21f,.85f,.96f):E.Model==EBot::Spire?Gold:Red;
            const FVector2D Pin=Screen(E.Pos+FVector(0,0,E.Model==EBot::Spider?79:E.Model==EBot::Spire?151:148));
            if(Within(Pin) && Pin.Y>255 && (FMath::Abs(Pin.X-X)>148 || FMath::Abs(Pin.Y-Y)>187))
            {
                if(E.Model==EBot::Medic)
                {
                    const FLinearColor Green(.08f,1.f,.52f);
                    for(int Pass:{0,1})
                    {
                        Line(Pin.X-11,Pin.Y,Pin.X+11,Pin.Y,Pass?5:10,Pass?Green:Black);
                        Line(Pin.X,Pin.Y-11,Pin.X,Pin.Y+11,Pass?5:10,Pass?Green:Black);
                    }
                }
                else for(int j:{-1,1})
                {
                    Line(Pin.X+j*11,Pin.Y-9,Pin.X,Pin.Y,7,Black);
                    Line(Pin.X+j*11,Pin.Y-9,Pin.X,Pin.Y,3,C);
                }
            }
        }
        if(E.Detonator.Active() && InFront(E.Pos) && R.Clear(R.View(),E.Pos))
        {
            const auto Cell=Screen(R.WeakSpot(E));
            if(Within(Cell)) for(float Side:{-1.f,1.f})
            {
                const float Offset=FMath::Clamp(43500.f/Range,29.f,124.f);
                const float A=Cell.X+Side*Offset;
                Line(A,Cell.Y-9,A-Side*6,Cell.Y,4,Gold);
                Line(A,Cell.Y+9,A-Side*6,Cell.Y,4,Gold);
            }
        }
        if(E.Wind<=.13f||!InFront(E.Pos)||!R.Clear(R.View(),E.Pos)) continue;
        const auto P=Screen(E.Pos+FVector(0,0,E.Anchored?232:103));
        const float Half=FMath::Clamp(21400.f/Range,12.f,36.f);
        Rect(P.X-Half-1,P.Y-1,Half*2+2,6,Black);
        Rect(P.X-Half,P.Y,Half*2*(1-E.Wind/E.WindMax),4,Red);
    }
    if(R.ADS>.24f || R.bTrigger) return;
    if(Frame.OfferGrade<0 && !Frame.Pounce && !Frame.Sighted && R.View().X<100 && R.AimDrop<0)
    {
        const TCHAR* Labels[]={TEXT("停机反冲"),TEXT("净水救鱼"),TEXT("落下抓斗")};
        for(int i=0;i<3;++i)
        {
            const auto& F=R.Fixtures[R.Terminal+1+i];
            const double Range=FVector::Dist(F.Position,R.View());
            if(F.Used || Range<282 || Range>2260 || !InFront(F.Position) || !R.Clear(R.View(),F.Position)) continue;
            auto P=Screen(F.Position+FVector(0,0,89));
            if(!Within(P) || P.X<143 || P.X>W-143 || P.Y>H-233) continue;
            if(FMath::Abs(P.X-X)<155 && FMath::Abs(P.Y-Y)<112) P.Y=Y-135;
            const auto Color=i==1?Blue:Gold;
            const FString Name=FString::Printf(TEXT("%s   %.0fm"),Labels[i],Range*.01);
            Rect(P.X-81,P.Y-17,162,35,FLinearColor(.009f,.009f,.015f,.85f));
            Text(Name,P.X,P.Y,19,Color,.5f,146);
            Line(P.X-9,P.Y+23,P.X,P.Y+30,3,Color);
            Line(P.X+9,P.Y+23,P.X,P.Y+30,3,Color);
        }
    }
    if(Frame.OfferGrade<0 && R.Hoist.Ready(R.Drones[3].Inbound,R.Drones[3].Armor.HP) && !R.Focus.Crane && !Frame.Sighted && !Frame.Pounce)
    {
        const FVector Place(3790,280,458);
        if(InFront(Place) && FVector::Dist(Place,R.View())<3070 && R.Clear(R.View(),Place))
        {
            const auto M=Screen(Place+FVector(0,0,84));
            if(Within(M) && M.Y>239 && (FMath::Abs(M.X-X)>192 || M.Y<Y-186))
            {
                Rect(M.X-89,M.Y-32,178,37,Black);
                Text(TEXT("射击磁吊"),M.X,M.Y-14,20,Gold,.5f);
                for(int j:{-1,1}) Line(M.X+j*9,M.Y+9,M.X,M.Y+17,3,Gold);
            }
        }
    }
    if(Frame.OfferGrade<0 && !Frame.Sighted && !Frame.Pounce && Frame.Fuse<=0)
    {
        TArray<const FLooseGear*,TInlineAllocator<DockLedger::DropLimit>> Nearby;
        const FVector Eye=R.View();
        for(const auto& Item:R.Drops)
            if(!Item.Collected && Item.Kind==EDockLoot::Weapon && Item.Life>=.55f &&
               FVector::DistSquared(Eye,Item.Destination)<=2160.*2160. && InFront(Item.Destination))
                Nearby.Add(&Item);
        Nearby.Sort([&](const FLooseGear& A,const FLooseGear& B)
        {
            return FVector::DistSquared(Eye,A.Destination)<FVector::DistSquared(Eye,B.Destination);
        });
        for(const auto* Item:Nearby)
        {
            if(Frame.TagCount>=3) break;
            const FVector Center=Item->Destination;
            if(!R.Clear(Eye,Center)) continue;
            const FVector2D Pin=Screen(Center+FVector(0,0,37));
            Frame.AddTag(Item->Weapon.Gun,Pin.X,Pin.Y,FMath::Max(1,FMath::RoundToInt(float(FVector::Dist(Eye,Center)*.01))),W,H);
        }
    }
    const bool Exit=R.Kills==DockPatrolCount && (!R.Boss.Awake || R.Boss.Cleared==3);
    FVector Goal=Exit?R.Fixtures[R.Terminal].Position:Closest>=0?R.Drones[Closest].Pos:R.View();
    bool GuideAhead=false;
    if(Closest<0 && R.Kills<DockPatrolCount)
    {
        // With no active patrol, the first pending unit's predecessor is down.
        for(int n=0;n<DockPatrolCount;++n)
        {
            const int i=DockOrder(n);
            if(R.Drones[i].Inbound>=0 || R.Drones[i].Armor.HP<=0) continue;
            Goal.X=DockEarly[DockAnchor(i)];
            GuideAhead=Goal.X>R.View().X;
            if(GuideAhead) Quay::Guide(R.View().X,R.View().Y,Goal.X,Goal.Y);
            break;
        }
    }
    if(GuideAhead || ((Exit||Closest>=0) && (Goal-R.View()).Size()>253))
    {
        const FVector V=Goal-R.View();
        const float Bearing=FRotator::NormalizeAxis(V.Rotation().Yaw-R.GetControlRotation().Yaw);
        const FVector Pin=GuideAhead?R.View()+V.GetSafeNormal2D()*500:Goal;
        const auto P=Screen(Pin);
        const bool Outside=!InFront(Pin)||!Within(P);
        const auto C=Exit||GuideAhead?Blue:Gold;
        const double Meters=FMath::Max(1.,V.Size()*.01);
        if(Outside)
        {
            const float Side=Bearing<0?-1:1;
            const float L=X+Side*(FMath::Min(X,940.f)-55);
            for(int k:{-1,1}) Line(L-Side*11,Y+14*k,L,Y,3,C);
            Text(FString::Printf(TEXT("%.0fm"),Meters),L-Side*31,Y+34,16,C,.5f);
        }
        else if(GuideAhead || Exit || Distance>1920 || (R.Kills>=DockPatrolCount && R.Focus.Enemy<0))
        {
            const FVector2D N=GuideAhead?FVector2D(P.X,Y-133):Screen(Goal+FVector(0,0,Exit?103:130));
            const FString Label=FString::Printf(TEXT("%s  %.0fm"),GuideAhead?TEXT("前进"):Exit?R.Boss.Awake?TEXT("排污总闸"):TEXT("海堤"):TEXT(""),Meters);
            Text(Label,N.X+1,N.Y+2,19,Black,.5f);
            Text(Label,N.X,N.Y,19,C,.5f);
            Line(N.X-6,N.Y+16,N.X,N.Y+22,2,C);
            Line(N.X+6,N.Y+16,N.X,N.Y+22,2,C);
        }
    }
}

void AShiftHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Runner=Cast<ADockRunner>(GetOwningPawn());
    if(!Runner||!Canvas || Canvas->SizeY<=0) return;
    if(Runner->bDeskReady && Runner->Desk.Active()) Runner->TickDesk();
    const bool Menu=Runner->bDeskReady && Runner->Desk.Active();
    S=FMath::Min(Canvas->SizeY/1080.f,Canvas->SizeX/(Runner->bReadout || Menu?1920.f:1440.f));
    if(S<=0) return;
    W=Canvas->SizeX/S; H=Canvas->SizeY/S;
    X=W*.5f; Y=H*.5f;
    if(Menu){ DeskUI(Runner->Desk,Runner->DeskNotice); return; }
    FFireHUD Frame;
    Runner->Describe(Frame);
    Frame.Spread*=W/1920.f;
    if(Runner->FinishTime>0&&!Frame.Won)
    {
        Frame.Outro=true;
        BattleUI(Frame);
        return;
    }
    if(Frame.Ready && !Frame.Paused && !Frame.Loadout && !Frame.Won && !Frame.Down) WorldHints(*Runner,Frame);
    BattleUI(Frame);
    if(Runner->BadgeLeft>0 && Runner->Badge>=0 && !Frame.Down && !Frame.Loadout)
    {
        const float L=W-381,T=Frame.Won?64.f:142.f;
        Rect(L,T,333,54,Ink::Black);
        Rect(L,T,5,54,Ink::Blue);
        Text(TEXT("成就"),L+25,T+27,20,Ink::Blue);
        Text(Bureau::Honors[Runner->Badge],L+104,T+27,25,Ink::Cream);
    }
}