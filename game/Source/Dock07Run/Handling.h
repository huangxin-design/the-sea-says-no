#pragma once

// Time in seconds, angles in degrees, offsets in centimetres.
struct FGunFeel
{
    float ADS, FOV, Rear, Rise, KickScale, Side, ReturnHz, Recovery, Spread, Settle;
};

inline FGunFeel DockFeel(int Slot)
{
    static constexpr FGunFeel Table[]={
        {.155f,64,2.7f,2.15f,.88f,.26f,15.f,.81f,.40f,3.25f},
        {.184f,74,5.1f,5.90f,1.04f,.24f,9.f,.76f,.44f,3.90f},
        {.222f,43,4.2f,4.52f,.97f,.15f,10.f,.85f,.32f,3.20f},
        {.170f,61,2.2f,1.60f,.81f,.31f,17.f,.89f,.38f,3.70f},
        {.169f,72,1.5f,1.12f,.64f,.22f,14.f,.93f,.31f,3.10f},
        {.115f,68,2.15f,3.32f,.88f,.16f,18.f,.89f,.26f,5.4f},
        {.267f,54,5.9f,5.75f,1.13f,.13f,7.5f,.70f,.57f,2.8f}
    };
    return Table[Slot];
}

inline float DockEase(float Time,float Start,float End)
{
    const float T=(Time-Start)/(End-Start);
    return T<=0?0.f:T>=1?1.f:T*T*(3-2*T);
}
struct FFeedPose
{
    float Roll, Reach, Pull, Seat, Rack, Swing, Open;
};
inline float DockSeat(int Slot)
{
    static constexpr float T[]={.56f,.68f,.59f,.52f,.67f,.53f,.65f};
    return T[Slot];
}
inline float DockRelease(int Slot)
{
    static constexpr float T[]={.145f,.168f,.134f,.112f,.172f,.106f,.154f};
    return T[Slot];
}
inline FFeedPose DockFeed(int Slot,float T)
{
    // The grip closes before the latch clears. The return arc starts out of view.
    static constexpr float Return[]={.344f,.419f,.366f,.339f,.405f,.352f,.394f};
    const float Release=DockRelease(Slot),Seat=DockSeat(Slot);
    const float Lift=DockEase(T,0,Release+.069f)-DockEase(T,Seat+.102f,1);
    const float Grab=DockEase(T,.008f,Release-.013f)-DockEase(T,Seat+.068f,.954f);
    const float Pull=DockEase(T,Release,.29f)-DockEase(T,Return[Slot],Seat);
    const float Swing=Pull*(2*DockEase(T,.251f,Return[Slot]+.04f)-1);
    const float Open=DockEase(T,Release-.068f,Release)-DockEase(T,Seat,Seat+.096f);
    const float Thump=DockEase(T,Seat-.042f,Seat)-DockEase(T,Seat,Seat+.052f);
    const float Rack=DockEase(T,Seat+.022f,Seat+.096f)-DockEase(T,Seat+.096f,Seat+.165f);
    return {Lift,Grab,Pull,Thump,Rack,Swing,Open};
}

// Local offsets about the receiver, cartridge grip and support palm respectively.
struct FDockLoadOffset { float X,Y,Z,Pitch,Yaw,Roll; };
inline FDockLoadOffset DockPresent(int Slot,const FFeedPose& F,bool Empty)
{
    static constexpr FDockLoadOffset Raise[]={
        {4,-5.6f,11.6f,9.5f,8,50}, {5.6f,1.1f,11,2.5f,10.3f,63},
        {8.8f,-1.7f,11.9f,1.8f,18.3f,38}, {4.8f,-4.3f,10.7f,13.5f,1.9f,54},
        {8.5f,-2,13.6f,-.6f,3.35f,59}, {2.2f,-6.2f,11,17.7f,15,42},
        {5.9f,4.4f,12.3f,7.8f,8,26}
    };
    const auto& R=Raise[Slot];
    const float L=F.Roll,Pull=F.Pull,Tap=F.Seat;
    const float Rack=F.Rack*(Empty || (Slot!=0 && Slot!=5)?1.f:.15f);
    return {R.X*L-1.7f*Rack,R.Y*L,R.Z*L+.7f*Tap,
        R.Pitch*L-2.6f*Rack+1.8f*Pull,R.Yaw*L+2*F.Swing,
        R.Roll*L-2*Tap+4*Rack+(Slot==5 && Empty?9.f*L:0.f)};
}
inline FDockLoadOffset DockCartridge(int Slot,const FFeedPose& F)
{
    const float D=F.Pull,T=F.Swing,U=F.Open;
    const float Deep=D*D*D; // Slow extraction at the well, fast sweep out of frame.
    switch(Slot)
    {
    case 0: return {-2*D+4*T,-2*D,-24*D-31*Deep,8*T,7*T,0};                  // straight box
    case 1: return {4*T,-4*D,-26*D-46*Deep,-62*D+34*T,0,0};                // drum axle is Y
    case 2: return {3*D-4*T,-D*(30-17*D),-19*D-36*Deep,-17*D,-14*T,8*D};         // short box
    case 3: return {4*D,-16*D+3*T,-28*D-31*Deep,0,-6*T,19*D};             // diagonal cell guide
    case 4: return {-4*D,-5*D,-29*D-23*Deep,2*T,-61*U+17*T,0};            // screw collar around Z
    case 5: return {-4*D+3*T,-6*D,-19*D-27*Deep,18*D,0,8*T};              // grip well
    default:return {-11*D+5*T,-10*D*(2-D)-13*D-23*Deep,-19*D-33*Deep,-6*D,8*T,-44*D-15*U}; // side tube around X
    }
}
inline FDockLoadOffset DockPalm(int Slot,const FFeedPose& F,const FDockLoadOffset& Mag,bool Empty)
{
    // After the seat, follow the catch, bolt, shutoff or breech before returning to the fore-end.
    static constexpr FDockLoadOffset Lock[]={
        {-3,-7,18,24,-7,-18}, {9,-4,7,5,-5,-8}, {-6,-10,17,27,-7,-19},
        {1,-4,6,10,-8,-13}, {-5,-9.5f,17.6f,28,-12,-16}, {1,-5,15.3f,16,-6,-14},
        {-7,-4,14,16,-9,-22}
    };
    const auto& L=Lock[Slot];
    const float H=F.Reach,Arch=4*H*(1-H);
    const float J=F.Rack*(Empty || (Slot!=0 && Slot!=5)?1.f:0.f);
    return {Mag.X+L.X*J,Mag.Y+L.Y*J-8*Arch,Mag.Z+L.Z*J-5*Arch+.6f*F.Seat,
        Mag.Pitch*(Slot==1?.42f:1.f)-9*H+L.Pitch*J,Mag.Yaw*(Slot==4?.46f:1.f)-15*H+L.Yaw*J,
        Mag.Roll*.57f+11*Arch-7*H+L.Roll*J};
}
inline float DockPistolSlide(float LastShot,float Progress,float Kick,bool EmptyStart,bool Loaded)
{
    const float Hold=DockEase(LastShot,0.f,.059f);
    const float Seat=DockSeat(5);
    const float Release=1.f-DockEase(Progress,Seat+.066f,Seat+.096f);
    const float Open=Progress>0 && Progress<1?(EmptyStart?Hold*Release:0.f):(Loaded?0.f:Hold);
    return Kick>Open?Kick:Open;
}
