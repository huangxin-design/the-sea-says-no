#pragma once

// Preserve the first 114 cue IDs, including ten PA calls. Physical Foley starts at 115.
namespace DockSFX
{
enum : int
{
    Tide=59, Shed, K7, Scatter, Marksman, Arc, Flame,
    Pistol, Rocket, K7V, ScatterV, MarksmanV, ArcV, FlameV,
    PistolV, RocketV, Empty, Seat, Tube, CRT, Spider,
    Guard, Lock, Acid, Reel, Cutter, Medic, Fix,
    Interrupt, Pounce, Disarm, Countdown, SpiderBoom, ThrowFire, FireNear,
    FireHit, ThrowDisc, SawNear, SawHit, Tear, Collapse, Die,
    Rise, Claws, Wave, Mine, Sweep, Rage, Scuttle,
    Gravel, GravelB, Grate, GrateB, Chains, RocketBoom, Freeze,
    Cast, Bite, Winch, Snap, Rebound, ClipOut, LeadOn,
    LeadOff, Injector, Spill, Sizzle, Iris, GuardLock, Flaps,
    Skitter, Stake, Guillotine, BrassA, BrassB, Hull, Bolt,
    Hinge, PackOpen, PackClose, Salvage, Deny, ThrowSwitch, Glass,
    Plate, CoilDrop, PodDrop, Tarp, Gulls, Pilings, Wash,
    Valve, Land, Cinder, CutPlate, Locker, Bridge, CryoVent, PrimerTick,
    CycleA, CycleB=CycleA+7, LastK7=CycleB+7, LastP8,
    ReloadStart, SeatedK7=ReloadStart+21, SeatedP8,
    DentA, DentB=DentA+7, Lift=DentB+7, LandHit, ShortOut, AshA, AshB, Etch, Brace, ContactArc, LastCue=ContactArc
};
inline constexpr int Weapon(int Slot,bool Driven=false) { return (Driven?K7V:K7)+Slot; }
inline constexpr int Shot(int Slot,int Count,bool Last)
{
    if(Last && Slot==0) return LastK7;
    if(Last && Slot==5) return LastP8;
    return Count<=1?Weapon(Slot):((Count&1)?CycleB:CycleA)+Slot;
}
}
