#include "FirstShift.h"
#include "Squad.h"
#include "Gear.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"

void ADockRunner::RaiseShield(FDroneState& E,float dt)
{
    const bool Active=E.Inbound<.86f && E.Stagger<=0 && E.Armor.Guard>0 &&
        FVector::Dist2D(E.Pos,View())>186;
    if(Active && E.Deploy==0) Cue(DockSFX::Guard,.88f,E.Pos);
    const float Previous=E.Deploy;
    E.Deploy=Active?FMath::Min(1.f,E.Deploy+dt*4.9f):0.f;
    E.Frame->SetVisibility(Active); E.Screen->SetVisibility(Active);
    if(!Active)
    {
        for(auto* Side:E.Trim) if(Side) Side->SetVisibility(false);
        return;
    }
    if(E.Deploy>=1 && Previous<1) Cue(DockSFX::GuardLock,.64f,E.Pos);
    FRotator Aim=(E.Pos-View()).Rotation();
    Aim.Yaw=FMath::Clamp(Aim.Yaw,-double(FDockPlate::Yaw),double(FDockPlate::Yaw));
    Aim.Pitch=FMath::Clamp(Aim.Pitch,-double(FDockPlate::Pitch),double(FDockPlate::Pitch));
    const float Brace=FMath::Max(0.f,1.f-E.Hit.Motion.Age*5.f)*E.Flinch;
    Aim.Roll=2.5f*Brace*E.Tilt;
    const FVector Center=E.Pos-Aim.Vector()*(119-9*Brace);
    E.Frame->SetWorldLocationAndRotation(Center,Aim);
    E.Frame->SetWorldScale3D(FVector(1,1,E.Deploy));
    const FVector Across=Aim.RotateVector(FVector::RightVector);
    for(int s=0;s<2;++s)
    {
        Fit(E.Trim[s],TEXT("H_Post"),Center+Across*(s?144.:-144.),Aim.Quaternion());
        E.Trim[s]->SetWorldScale3D(FVector(1,1,E.Deploy));
    }
    E.Screen->SetWorldLocationAndRotation(Center,FRotationMatrix::MakeFromZX(-Aim.Vector(),Across).Rotator());
    E.Screen->SetWorldScale3D(FVector(3.07,1.99*E.Deploy,1));
    E.Screen->SetScalarParameterValueOnMaterials(TEXT("Opacity"),.48f+.3f*E.Armor.Guard/E.Armor.MaxGuard+.16f*E.Flinch);
    E.Frame->SetScalarParameterValueOnMaterials(TEXT("Hit"),E.Flinch*.48f);
}

float ADockRunner::SpiderDamage(const FDroneState& E) const
{
    const FVector P=GetActorLocation();
    const float Amount=FSpiderFuse::Damage(FVector::Dist2D(E.Pos,P),FMath::Abs(P.Z-E.Pos.Z));
    return Amount>0 && Clear(E.Pos,P)?Amount:0.f;
}

void ADockRunner::PrimeSpider(FDroneState& E)
{
    Hush(E);
    E.Detonator.Time=E.Recovery=FSpiderFuse::Delay;
    E.Wind=E.Leap=0;
    E.BlastRing->SetWorldLocation(E.Pos-FVector(0,0,36));
    E.BlastRing->SetVisibility(true);
    E.Warning=Cue(DockSFX::Countdown,.96f,E.Pos);
    Cue(DockSFX::Flaps,.61f,E.Pos);
}

void ADockRunner::DisarmSpider(FDroneState& E)
{
    if(!E.Detonator.Active()) return;
    E.Detonator.Time=0;
    E.Recovery=1.42f;
    E.FireIn=.69f;
    Hush(E);
    E.Hull->SetScalarParameterValueOnMaterials(TEXT("Fuse"),0);
    E.BlastRing->SetVisibility(false);
    if(E.Trim[0]) E.Trim[0]->SetVisibility(false);
    Event(EFireFX::Hex,E.Pos,FVector(0,0,27),FLinearColor(.18f,1.f,.85f),.26f,113);
    Cue(DockSFX::Disarm,.85f,E.Pos);
}

void ADockRunner::BurstSpider(int Index)
{
    auto& E=Drones[Index];
    const FVector Center=E.Pos;
    const float Amount=SpiderDamage(E);
    E.Armor.HP=0;
    DestroyDrone(Index,true);
    Cue(DockSFX::SpiderBoom,.93f,Center);
    const FVector Base=Center-FVector(0,0,35);
    BurstArt(EDockBlast::Shred,Base,1.58f);
    Event(EFireFX::Scorch,Base,FVector::ZeroVector,FLinearColor(.054f,.031f,.019f),4.2f,198);
    Event(EFireFX::Billow,Center,FVector(0,0,231),FLinearColor(.32f,.17f,.12f),.56f,249);
    Stroke(TEXT("X_Soot"),Center,FVector::UpVector,FVector(1.38,1.38,1.83),.48f,.117f,FVector(0,0,209),-.77f);
    if(Amount>0) DamagePlayer(Amount,Center);
    // Resolve cover first. A panel that takes the blast still shields the player on this frame.
    BlastPanels(Center,FSpiderFuse::Radius);
}

void ADockRunner::Crawl(int Index,float dt)
{
    auto& E=Drones[Index];
    const auto Attack=DockAttack(EBot::Spider);
    const auto& Sniper=Drones[E.Partner];
    const FVector Self=GetActorLocation();
    const FVector Old=E.Pos;
    const FVector To=(Self-Old).GetSafeNormal2D();
    const double Dist=FVector::Dist2D(Self,Old);
    const bool Visible=Clear(Old+FVector(0,0,17),View());
    const bool Covering=Sniper.Armor.HP>0 && Sniper.Wind>0 && Sniper.Stagger<=0;
    if((bContact && Dist<2460) || Covering) E.Alert=true;
    if(E.Detonator.Active())
    {
        if(E.Detonator.Step(dt)){ BurstSpider(Index); return; }
        E.Recovery=E.Detonator.Time;
    }
    else if(E.Stagger>0 || Protection>0 || Offline>0 || !E.Alert || E.Recovery>0)
    {
        if(E.Leap>0) SettleSpider(E);
        E.Leap=E.Wind=0;
        E.Recovery=FMath::Max(0.f,E.Recovery-dt);
    }
    else if(E.Leap>0)
    {
        E.Leap=FMath::Min(1.f,E.Leap+dt/.40f);
        FVector Dest=FMath::Lerp(E.Takeoff,E.Viewpoint,E.Leap);
        Dest.Z+=4*E.Leap*(1-E.Leap)*FSpiderRoute::Height;
        FHitResult Obstacle;
        const bool Blocked=TraceWorld(Old,Dest,Obstacle,nullptr,FSpiderRoute::Radius);
        E.Pos=!Blocked?Dest:Obstacle.bStartPenetrating?E.Takeoff:Obstacle.Location+Obstacle.Normal*2.;
        const bool Contact=FMath::PointDistToSegmentSquared(Self,Old,E.Pos)<FMath::Square(112.) && Clear(E.Pos,Self);
        if(Contact || Blocked || E.Leap>=1)
        {
            SettleSpider(E);
            E.Leap=0;
            // No contact damage. The player can still escape or disable the exposed cell.
            if(FVector::Dist2D(E.Pos,Self)<185 && SpiderDamage(E)>0) PrimeSpider(E);
            else
            {
                E.Recovery=Blocked?.24f:.76f;
                E.FireIn=Attack.Gap-E.Recovery;
            }
            Event(EFireFX::Smoke,E.Pos-FVector(0,0,17),FVector(0,0,59),FLinearColor(.49f,.31f,.16f),.41f,147);
        }
    }
    else if(E.Wind>0)
    {
        E.Wind=FMath::Max(0.f,E.Wind-dt);
        if(E.Wind==0)
        {
            E.Takeoff=E.Pos;
            E.Leap=.0001f;
            Cue(DockSFX::Pounce,.82f,E.Pos);
        }
    }
    else if(Dist<=FSpiderFuse::Reach && SpiderDamage(E)>0) PrimeSpider(E);
    else
    {
        E.FireIn=FMath::Max(0.f,E.FireIn-dt*(Covering?1.6f:1.f));
        FVector Goal=Self+GetVelocity()*.12;
        if(E.FireIn<=0 && Dist<(Covering?789:631) && Visible && FMath::Abs(Self.Z-Old.Z)<172 &&
           SpiderCanLeap(Old,Goal) && ReserveWarning(E))
        {
            E.Viewpoint=Goal;
            E.Wind=E.WindMax=Attack.Wind;
            Stroke(TEXT("X_Teeth"),E.Viewpoint-FVector(0,0,35),FVector::UpVector,FVector(2.18),E.Wind);
            E.Warning=Cue(DockSFX::Spider,.89f,Old);
        }
        else
        {
            FVector Chase=Self;
            // Only offset the pursuit on open deck. The path finder takes the direct goal in a choke.
            if(Visible && Dist>690 && Dist<1980)
            {
                const FVector Side(-To.Y,To.X,0);
                const FVector Cut=DockSpider::Floor(Self+Side*(DockSquad::Flank(Index)*FMath::Min(323.,(Dist-690.)*.52)));
                if(Quay::Inside(Cut.X,Cut.Y,Cut.Z) && !Quay::Pit(Cut.X,Cut.Y) &&
                   FSpiderRoute::Walk(Old,Cut,[this](const FVector& A,const FVector& B,float Radius)
                   {
                       FHitResult Wall;
                       return !TraceWorld(A,B,Wall,nullptr,Radius);
                   })) Chase=Cut;
            }
            E.Pos=RouteStep(E.Route,E.Pos,Chase,Covering?650.f:Loading>0?606.f:520.f,dt);
        }
    }

    if(E.Detonator.Active())
    {
        const float U=1-E.Detonator.Time/FSpiderFuse::Delay;
        const float Flash=.5f+.5f*FMath::Sin(2*PI*(3*U+2*U*U));
        E.Hull->SetScalarParameterValueOnMaterials(TEXT("Fuse"),.73f+.19f*U+.08f*Flash);
        E.BlastRing->SetWorldRotation(FRotator(0,-14*U,0));
        Fit(E.Trim[0],TEXT("H_Vent"),WeakSpot(E),FQuat(FVector::UpVector,2.17*U),.78+.46*U+.08*Flash);
        if(int(U*5)>int((U-dt/FSpiderFuse::Delay)*5))
        {
            const FVector CellAt=WeakSpot(E);
            for(int j=0;j<4;++j)
            {
                const FVector In=FRotator(0,j*90+U*103,0).Vector();
                Stroke(TEXT("X_Sparks"),CellAt+In*76,-In,FVector(.32,.32,.68),.137f,0,-In*357,3.7f);
            }
        }
    }

    const float Step=FVector::Dist2D(Old,E.Pos);
    const int LastStep=int(E.Drive/5.4f);
    E.Drive+=Step*.071f;
    if(E.Leap<=0 && Dist<1190 && int(E.Drive/5.4f)!=LastStep)
        Cue(DockSFX::Skitter,.53f,E.Pos);
    const FVector Facing=Step>.01f && E.Leap==0 && Dist>214?Old-E.Pos:-To;
    if(E.Recovery<=0) E.Hit.Aim=FMath::RInterpTo(E.Hit.Aim,FRotator(0,Facing.Rotation().Yaw,0),dt,13.f);
    E.Facing=E.Hit.Aim+E.Hit.Offset(.73f);
    const float Tuck=E.Wind>0?1.f-E.Wind/E.WindMax:0.f;
    const float Jolt=E.Hit.Motion.Shock>0?3.1f*FMath::Sin(63*Age):0.f;
    const FVector Body=E.Pos+FVector(0,0,1.9f*FMath::Sin(2*E.Drive)-8*Tuck+Jolt);
    E.Hull->SetWorldLocationAndRotation(Body,E.Facing);
    const float Vent=E.Detonator.Active()?1.f:FMath::Min(1.f,E.Recovery*5);
    E.Mask->SetWorldLocationAndRotation(Body+E.Facing.Vector()*(28*Vent),E.Facing+FRotator(26*Vent,0,0));
    E.BackCell->SetVisibility(E.Recovery>0);
    if(E.Recovery>0) E.BackCell->SetWorldLocationAndRotation(WeakSpot(E),E.Facing);
    for(int j=0;j<2;++j)
    {
        const int Side=j?1:-1;
        const float Open=16.f*Tuck+(E.Leap>0?21.f*(1-E.Leap):0.f);
        const FVector Joint=Body+E.Facing.RotateVector(FVector(-37,29*Side,-9));
        E.Jaws[j]->SetWorldLocationAndRotation(Joint,E.Facing+FRotator(-Open*.16f,-Open*Side,0));
        E.Jaws[j]->SetWorldScale3D(FVector(1,Side,1));
    }
    E.Hull->SetScalarParameterValueOnMaterials(TEXT("Hit"),.66f*E.Flinch);
    E.Charge->SetVisibility(E.Wind>0);
    if(E.Wind>0)
    {
        E.Charge->SetWorldLocation(WeakSpot(E));
        E.Charge->SetWorldScale3D(FVector(.055f+.145f*Tuck));
    }

    // Alternating four-foot groups, two rigid segments per leg and a solved knee bend.
    auto Place=[&](int Index,const FVector& A,const FVector& B,float Rest)
    {
        const FVector Span=B-A;
        E.Legs[Index]->SetWorldLocationAndRotation(A,FRotationMatrix::MakeFromZ(Span).Rotator());
        E.Legs[Index]->SetWorldScale3D(FVector(1,1,Span.Size()/Rest));
    };
    for(int k=0;k<8;++k)
    {
        const int Row=k%4;
        const float Side=k<4?-1.f:1.f;
        const float Gait=E.Drive+PI*((Row+k/4)%2);
        const float Weight=E.Leap>0?0.f:FMath::Min(Step/(dt*275+.001f),1.f);
        const float Shift=Weight*FMath::Cos(Gait);
        const float TuckLeg=E.Leap>0?FMath::Sin(PI*E.Leap):E.Hit.Flight.Tuck();
        static const float Reach[]={-71.8f,-28.6f,24.9f,76.f};
        const FVector Hip=Body+E.Facing.RotateVector(FVector(-24.3+17*Row,34.8*Side,-6));
        const auto Feet=E.Hit.Flight.Active()?E.Facing:E.Hit.Aim;
        FVector Toe=E.Pos+Feet.RotateVector(FVector(Reach[Row]+14*Shift+16*TuckLeg,
            ((Row==0||Row==3)?74.4:95.1)*Side,-39.5+Weight*11*FMath::Max(0.f,FMath::Sin(Gait))+21*TuckLeg));
        const FVector Axis=(Toe-Hip).GetSafeNormal();
        const double D=FMath::Clamp(FVector::Distance(Hip,Toe),15.,105.);
        const double Along=(47*47-59*59+D*D)/(2*D);
        const FVector Up=(FVector::UpVector-Axis*Axis.Z).GetSafeNormal();
        const FVector Knee=Hip+Axis*Along+Up*FMath::Sqrt(FMath::Max(0.,47*47-Along*Along));
        Place(2*k,Hip,Knee,47);
        Place(2*k+1,Knee,Toe,59);
    }
}
