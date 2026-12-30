#include "Rigging.h"
#include "FirstShift.h"
#include "Gear.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void ADockRunner::StepReceiver(float Progress)
{
    // One pool for both hands. Keep every add-on in the same projection as the receiver.
    auto Mount=[this](int Id,const TCHAR* Key,FVector At,FRotator Orientation,FVector Scale,double Spin=0.)
    {
        auto* P=ReceiverParts[Id].Get();
        if(!P)
        {
            P=NewObject<UStaticMeshComponent>(this);
            ReceiverParts[Id]=P;
            AddInstanceComponent(P);
            P->SetupAttachment(Weapon.Get());
            P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            P->SetGenerateOverlapEvents(false);
            P->SetCanEverAffectNavigation(false);
            P->SetCastShadow(false);
            P->SetOnlyOwnerSee(true);
            P->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            P->SetStaticMesh(Meshes.FindRef(Key));
            if(Id>=3) P->CreateDynamicMaterialInstance(0,SignalMaterial);
            P->RegisterComponent();
        }
        else if(Id<3 && ReceiverSlot!=Current) P->SetStaticMesh(Meshes.FindRef(Key));
        FQuat Q=Orientation.Quaternion();
        if(Spin!=0.) Q=Q*FQuat(FVector::UpVector,Spin);
        P->SetRelativeTransform(FTransform(Q,At,Scale));
    };

    const auto Feed=DockFeed(Current,Progress);
    const float Power=Cell.Level*.01f;
    const float Flare=FMath::Square(1.f-FMath::Clamp(LastShot/.176f,0.f,1.f));
    const bool Reloading=Loading>0 && Progress>0 && Progress<1;
    const bool Retain=Reloading && !bEmptyReload && (Current==0 || Current==5);
    const float Cycle=FMath::Max(Kick,Retain?0.f:Feed.Rack);
    const float Closed=1.f-Feed.Pull;
    const float Gain=(1.f-.72f*ADS)*(1.f-.89f*Feed.Pull);
    const float Ready=Cell.Level==100?.27f+.18f*FMath::Sin(Age*5.7f):0.f;
    const auto Tint=DockGear::Color(Gun().Gun.Element);
    // Inset lamps. The outer channel reads charge, the second follows the loaded chamber.
    FLinearColor Lamps[]={
        Tint*(.31f+Power*.92f+Ready+Flare*1.52f),
        Gun().Loaded>0?FLinearColor::White*(.19f+.24f*Closed+1.97f*Flare+1.53f*Feed.Seat)+Tint*.41f:
                        FLinearColor(1.f,.082f,.012f)
    };
    auto Lamp=[&](int Side,FVector At,double Width,double Height,double Tilt=0.)
    {
        const int Id=Side<0?3:4;
        Mount(Id,TEXT("Cube"),At,FRotator(0,0,Tilt),FVector(.0022,Width*.01,Height*.01));
        if(auto* M=Cast<UMaterialInstanceDynamic>(ReceiverParts[Id]->GetMaterial(0)))
        {
            FLinearColor Light=Lamps[Id-3]*Gain;
            Light.A=1.f;
            M->SetVectorParameterValue(TEXT("Tint"),Light);
        }
    };

    switch(EGunKind(Current))
    {
    case EGunKind::Carbine:
        // Reciprocating rod and return drum, coupled through the rear cap.
        Mount(0,TEXT("H_Post"),{17,-8.1,-4.85},{-90,-6,0},{.14,.18,.143});
        Mount(1,TEXT("H_Shuttle"),{23-2.1*Cycle,-9.45,-3.42},{-90,0,0},{.206,.206,.34});
        Mount(2,TEXT("H_Spool"),{10-1.18*Cycle,-9.45,-3.42},{32.*Cycle,-90,0},{.204,.28,.204});
        for(int s:{-1,1}) Lamp(s,{4.51-1.18*Cycle,-9.45+s*.44,-3.42},.51,1.38,-10);
        break;
    case EGunKind::Scatter:
        // Shell bank rocks open as the extractor unlocks.
        Mount(0,TEXT("H_Post"),{12,0,-6.4},{0,0,-90},{.52,.175,.099});
        Mount(1,TEXT("H_Primer"),{13,0,-5.76},{-79.-26.*Feed.Open,0,0},{.183,.325,.286});
        Mount(2,TEXT("H_Jaw"),{8-2.86*Cycle,-7.8,-5.4},{-80.+22.*Feed.Open,0,90},{.34,.391,.44});
        for(int s:{-1,1}) Lamp(s,{-4.042,5.48*s,-.47},.365,1.48,s*7.);
        break;
    case EGunKind::Marksman:
        // Ratcheting side rangefinder. Leave the scope tube untouched.
        Mount(0,TEXT("H_Post"),{10.6,-7.25,-1},{-90,0,0},{.112,.142,.115});
        Mount(1,TEXT("H_Fairlead"),{4,-8.44,1.37},{90,0,0},{.159,.159,.28},.73*Cycle+.39*ADS);
        Mount(2,TEXT("H_Spool"),{14-2.4*Cycle-2.*Feed.Rack,-8.44,1.37},{74.*Feed.Open-23.*Feed.Rack-46.*ADS,-90,0},{.218,.293,.218});
        for(int s:{-1,1}) Lamp(s,{4.23,-8.44,1.37+s*.39},1.25,.37);
        break;
    case EGunKind::Tesla:
        // Two opposing contacts ride the insulating crossbar.
        Mount(0,TEXT("H_Post"),{13,0,-4.78},{0,0,-90},{.55,.157,.095});
        for(int s:{-1,1})
        {
            const double Slide=s*(1.24*Cycle+.91*Feed.Open+.38*Power);
            Mount(s<0?1:2,TEXT("H_Plug"),{13.9+Slide,7.45*s,-2.23},{-90,0,0},{.237,.237,.306});
            Lamp(s,{6.82+Slide,7.45*s,-2.23},.48,1.12);
        }
        break;
    case EGunKind::Kiln:
        Mount(0,TEXT("H_Post"),{19,-6.9,-4.27},{-90,0,0},{.182,.22,.17});
        Mount(1,TEXT("H_Fairlead"),{8,-7.8,-1.9},{90,0,0},{.2,.2,.4});
        Mount(2,TEXT("H_Vent"),{8.72-.22*Cycle,-7.8,-1.9},{90,0,0},{.19,.19,.27},
              .48*Cycle+1.27*Feed.Open+.75*Power);
        for(int s:{-1,1}) Lamp(s,{8.33,-7.8+s*.45,-1.9},.52,1.38);
        break;
    case EGunKind::Pistol:
    {
        // Tactical reloads keep a chambered round. Release an empty slide only after the magazine seats.
        const double Slide=DockPistolSlide(LastShot,Progress,Kick,bEmptyReload,Gun().Loaded>0);
        Sight->SetRelativeLocation(FVector(-2.6*Slide,0,0));
        Mount(0,TEXT("H_Post"),{10-2.6*Slide,-2.56,-4.68},{-90,0,0},{.11,.108,.114});
        Mount(1,TEXT("H_Jaw"),{-.2-2.6*Slide,-3.2,-4.88},{-81.+17.*Feed.Pull,0,90},{.19,.156,.209});
        Mount(2,TEXT("H_Case"),{14-1.46*Slide,-3.19,-4.34},{-90,0,0},{.79,.79,1.88});
        for(int s:{-1,1}) Lamp(s,{-4.365-2.6*Slide,0,-6.31+s*.453},1.33,.213);
        break;
    }
    case EGunKind::Rocket:
        Mount(0,TEXT("H_Post"),{13,-6.31,-7.15},{-90,-5.5,0},{.185,.22,.216});
        Mount(1,TEXT("H_Iris"),{13,-8.54,-5.76},{-98,0,0},{.226,.226,.4},1.28*Feed.Open+.68*Cycle);
        Mount(2,TEXT("H_Shuttle"),{6-1.6*Cycle,-7.62,-4.62},{-90,0,0},{.34,.34,.45});
        for(int s:{-1,1}) Lamp(s,{-4.43-1.6*Cycle,-7.62+s*.45,-4.62},.51,1.3,-15);
        break;
    }
    ReceiverSlot=Current;
}

void ADockRunner::Fit(UStaticMeshComponent*& Piece,FName Key,const FVector& At,const FQuat& Q,double Scale)
{
    if(!Piece) Piece=Part(Key);
    Piece->SetWorldTransform(FTransform(Q,At,FVector(Scale)));
    Piece->SetVisibility(true);
}

FVector ADockRunner::CatchPoint(const FVector& Source,const FVector& Target,bool Green) const
{
    // Keep the terminal off the sight axis. Facing away leaves the hook in the world behind the player.
    const FVector Toward=(Source-Target).GetSafeNormal2D();
    const FVector Left=FVector::CrossProduct(Toward,FVector::UpVector);
    const double Reach=FMath::Min(1.,FVector::Dist2D(Source,Target)/172.);
    const double Collar=View().Z-GetActorLocation().Z-(Green?40.:35.5);
    return Target+(Toward*(Green?61.:64.)+Left*(Green?27.:33.)+FVector(0,0,Collar))*Reach;
}

void ADockRunner::DrawLine(FLineRig& Rig,bool Green,const FVector& A,const FVector& B,double Open,double Slack)
{
    const FVector Span=B-A;
    const double Length=Span.Size();
    if(Length<7.){ ReleaseLine(Rig,Green,true); return; }
    const FVector Axis=Span/Length;
    const FVector Cross=FVector::CrossProduct(Axis,FVector::UpVector);
    const FVector Side=Cross.IsNearlyZero()?FVector::RightVector:Cross.GetSafeNormal();
    const FQuat Facing=FRotationMatrix::MakeFromZY(Axis,Side).ToQuat();
    const double Dist=FVector::Distance(B,View());
    const double S=(Green?.69:1.)*FMath::Clamp(Dist/148.,.46,1.)*FMath::Min(1.,Length/31.);
    const int Count=DockLine::Links(Length,Green);
    FVector Last=A;
    FQuat LastTurn=Facing;
    for(int j=0;j<Count;++j)
    {
        const double u=double(j+1)/Count;
        const auto Bow=DockLine::Sample(u,Length,Slack,Age,Green);
        const FVector Here=A+Span*u+Side*Bow.Offset-FVector(0,0,Bow.Sag);
        const FVector Bone=Here-Last;
        const double L=Bone.Size();
        const FVector N=Bone/L;
        LastTurn=FRotationMatrix::MakeFromZY(N,Side).ToQuat();
        auto*& Piece=Rig.Segments[j];
        if(!Piece) Piece=Part(Green?TEXT("H_Lead"):TEXT("H_Wire"));
        // Small overlap buries the butt joint when the wire whips around a bend.
        const double R=FMath::Clamp(FVector::Distance(Here,View())/175.,.63,1.);
        Piece->SetWorldTransform(FTransform(LastTurn,Last-N*.44,FVector(R,R,(L+.88)*.01)));
        Piece->SetVisibility(true);
        Last=Here;
    }
    for(int i=Count;i<Rig.Shown;++i) Rig.Segments[i]->SetVisibility(false);
    Rig.Shown=Count;
    Fit(Rig.Head,Green?TEXT("H_Plug"):TEXT("H_Shuttle"),B,LastTurn,S);
    for(int k=0;k<2;++k)
    {
        const FQuat Hinge=LastTurn*FQuat(FVector::UpVector,k?PI:0.);
        const FVector Pin=B+Hinge.RotateVector(FVector(0,5.64,1.41)*S);
        const FQuat Swing=Hinge*FQuat(FVector::ForwardVector,.108-.73*Open);
        Fit(Rig.Grips[k],Green?TEXT("H_Clip"):TEXT("H_Jaw"),Pin,Swing,S);
    }
    if(Rig.Captured)
    {
        const FVector Up=LastTurn.GetAxisZ();
        const FVector Pivot=B+Up*(16.1*S);
        const FVector Toward=(A-GetActorLocation()).GetSafeNormal2D();
        const FVector Left=FVector::CrossProduct(Toward,FVector::UpVector);
        const FVector Strap=Pivot-(View()-FVector(0,0,88)+Toward*14+Left*19);
        const FQuat Q=FRotationMatrix::MakeFromZY(Strap,Left.IsNearlyZero()?FVector::RightVector:Left).ToQuat();
        Fit(Rig.Eye,TEXT("H_TowEye"),Pivot,Q);
        Rig.Eye->SetWorldScale3D(FVector(S,S,Strap.Size()*.01));
    }
    if(Rig.Rewind<=0){ Rig.Root=A; Rig.End=B; }
}

void ADockRunner::ReleaseLine(FLineRig& Rig,bool Green,bool Immediate)
{
    if(!Immediate && Rig.Rewind>0) return;
    if(auto* Motor=Rig.Motor.Get()) Motor->FadeOut(.041f,0);
    Rig.Motor.Reset();
    if(Rig.Eye) Rig.Eye->SetVisibility(false);
    if(!Immediate && Rig.Out && Rig.Shown>0)
    {
        const int Sound=Green?DockSFX::LeadOff:Rig.Captured?DockSFX::Snap:DockSFX::Rebound;
        Cue(Sound,Rig.Captured?.86f:.54f,Rig.End);
        if(Rig.Captured)
            Stroke(TEXT("X_Sparks"),Rig.End,(Rig.Root-Rig.End).GetSafeNormal(),FVector(.34,.34,.5),.142f);
        Rig.Rewind=DockLine::Recovery;
    }
    else
    {
        for(int k=0;k<Rig.Shown;++k) Rig.Segments[k]->SetVisibility(false);
        for(auto* Piece:{Rig.Head,Rig.Grips[0],Rig.Grips[1]})
            if(Piece) Piece->SetVisibility(false);
        Rig.Shown=0;
        Rig.Rewind=0;
    }
    Rig.Captured=Rig.Out=false;
}

void ADockRunner::StepLines(float dt)
{
    auto Reel=[this,dt](FLineRig& R,bool Green)
    {
        if(R.Rewind<=0) return;
        R.Rewind=FMath::Max(0.f,R.Rewind-dt);
        const double u=DockLine::WindBack(R.Rewind);
        if(u<=0){ ReleaseLine(R,Green,true); return; }
        const double Kick=4.*u*(1.-u);
        const FVector P=FMath::Lerp(R.Root,R.End,u)+FVector(0,0,43.*Kick);
        DrawLine(R,Green,R.Root,P,u,.2+.8*Kick);
    };
    for(auto& Unit:Drones) if(Unit.Model==EBot::Mill && Unit.Line.Rewind>0)
    {
        if(Unit.Armor.HP>0) Unit.Line.Root=Emitter(Unit)-FVector(0,0,23);
        Reel(Unit.Line,false);
    }
    Reel(Crabs[1].Line,true);
}

void ADockRunner::ArmWinch(FDroneState& E,bool Locked,double Freeze)
{
    auto& R=E.Line;
    const FVector A=Emitter(E)-FVector(0,0,23);
    const FVector CastDir=(E.Viewpoint-E.AttackStart).GetSafeNormal();
    const FVector Seat=A+CastDir*32.;
    if(!Locked)
    {
        DrawLine(R,false,A,Seat,DockLine::Ease(1.-(E.Wind-Freeze)/(E.WindMax-Freeze)),0.);
        return;
    }
    R.Out=true;
    R.Rewind=0;
    // The destination is the locked aim point, never a homing query. Damage stays in ReleaseAttack.
    FVector Goal=CatchPoint(A,E.Viewpoint-FVector(0,0,5),false);
    FHitResult Cover;
    if(TraceWorld(A,Goal,Cover)) Goal=Cover.ImpactPoint;
    const double t=DockLine::PayOut(1.-E.Wind/Freeze);
    DrawLine(R,false,A,FMath::Lerp(Seat,Goal,t),1.,1.-.7*t);
}

void ADockRunner::SurfaceTrace(FName Key,const FVector& At,const FVector& Normal,const FVector& Along,double Size)
{
    if(Normal.IsNearlyZero()) return;
    // Ejected meshes pivot halfway along local Z. Lie them on their rims.
    const bool Rifle=Key==TEXT("V_Brass"),Shell=Key==TEXT("V_Hull"),Cup=Key==TEXT("V_Cup");
    const bool Brass=Rifle || Shell || Cup || Key==TEXT("H_Case");
    const double HalfLength=Rifle?2.235:Shell?3.375:Cup?.9575:2.;
    const double Clearance=Rifle?.48*Size:Shell?1.124*Size:Cup?.498*Size:Brass?1.02:.37;
    FVector Axis=FVector::VectorPlaneProject(Along,Normal).GetSafeNormal();
    if(Axis.IsNearlyZero()) Axis=FRotationMatrix::MakeFromZ(Normal).GetUnitAxis(EAxis::X);
    const FQuat Q=Brass?FRotationMatrix::MakeFromZX(Axis,Normal).ToQuat():FRotationMatrix::MakeFromZX(Normal,Axis).ToQuat();
    const double Margin=(Brass?HalfLength:Key==TEXT("H_Spall")?4.:14.)*Size;
    const FVector Across=FVector::CrossProduct(Axis,Normal);
    for(const auto& Edge:{Axis,-Axis,Across,-Across})
    {
        const FVector P=At+Edge*Margin;
        FHitResult Check;
        if(!TraceWorld(P+Normal*2.5,P-Normal*2.5,Check) || FVector::DotProduct(Check.ImpactNormal,Normal)<.94 ||
           FMath::Abs(FVector::DotProduct(Check.ImpactPoint-P,Normal))>.76 || BreachIndex(Check.GetActor())>=0) return;
    }
    auto& M=ResidueMarks[NextResidue++];
    if(NextResidue==int(UE_ARRAY_COUNT(ResidueMarks))) NextResidue=0;
    if(M.Mesh) M.Mesh->SetStaticMesh(Meshes.FindRef(Key));
    M.Size=Size;
    M.Left=Brass?5.6f:10.f;
    Fit(M.Mesh,Key,At+Normal*Clearance,Q,Size);
}

void ADockRunner::DressPier()
{
    // Seats surveyed on the painted meshes. The existing gate and seawall own the collision.
    auto Place=[this](FName Key,FVector P,double Pitch,double Yaw,double Scale)
    {
        auto* Detail=Part(Key);
        Detail->SetWorldTransform(FTransform(FRotator(Pitch,Yaw,0),P,FVector(Scale)));
        Detail->SetCastShadow(true);
    };
    Place(TEXT("H_Bitts"),FVector(560,490,94),0,98,0.94);
    Place(TEXT("H_Fender"),FVector(483,462,95),-19,98,0.98);
    Place(TEXT("H_Fender"),FVector(962,460,95),-21,82,0.89);
    Place(TEXT("H_Bitts"),FVector(839,495,94),0,82,0.87);
    Place(TEXT("H_Cabinet"),FVector(1600,-443,181),0,-90,0.88);
    Place(TEXT("H_Bitts"),FVector(1400,488,94),0,91,0.94);
    Place(TEXT("H_Fender"),FVector(1370,470,95),-22,92,0.87);
    Place(TEXT("H_Bitts"),FVector(2700,479,94),0,85,0.98);
    Place(TEXT("H_Fender"),FVector(5815,443,95),-21,109,0.88);
    Place(TEXT("H_Cabinet"),FVector(4900,-441,223),0,-90,0.76);
    Place(TEXT("H_Cabinet"),FVector(5460,-493,143),0,-90,1.13);
    Place(TEXT("H_Cabinet"),FVector(6190,-493,218),0,-90,0.93);
}
