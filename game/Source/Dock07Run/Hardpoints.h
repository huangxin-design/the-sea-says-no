#pragma once
#include "CoreMinimal.h"
#include "Threat.h"

// UE centimetres, optical origin. Weapons face +X, drone fronts face -X.
struct FWeaponPose
{
    FVector Hip, Muzzle;
    float Eye, Pitch, Yaw;
};
inline const FWeaponPose& DockPose(int Slot)
{
    static const FWeaponPose Table[]={
        {FVector(42,17.8,-8.3),FVector(61.2,0,-8.7),26,5,-7},
        {FVector(42.6,18.3,-8.8),FVector(49.4,0,-9.1),26,6,-9},
        {FVector(43,17.6,-8.1),FVector(78.6,0,-8.3),26,4,-6},
        {FVector(41.4,17.1,-8.3),FVector(68.3,0,-6.9),26,5.3f,-7.6f},
        {FVector(42.9,17.7,-8.1),FVector(58.9,0,-9.8),26,5.3f,-8.4f},
        {FVector(42,12.9,-3.8),FVector(25.2,0,-5.35),29.7f,2.25f,-7.5f},
        {FVector(41.5,11.6,-6.1),FVector(53.1,4.8,-17.9),29.5f,4.5f,-6.8f}
    };
    return Table[Slot];
}
struct FDroneShape
{
    FVector Hull, Half, Socket, WeakHalf, Cannon, RotorL, RotorR, Axis;
};
inline const FDroneShape& DockShape(EBot Model)
{
    static const FDroneShape Drone[]={
        {FVector(1,0,4),FVector(52,46,40),FVector(-48,0,8),FVector(6,31,8),FVector(-53,0,8),FVector(7.9,-77.6,35.5),FVector(7.9,77.6,35.5),FVector::UpVector},
        {FVector(2.21,0,10.12),FVector(75.06,73.35,69.23),FVector(-60.55,0,-1.9),FVector(10,23.5,23.5),FVector(-89,-57.7,-33.8),FVector(9.5,-106,29.2),FVector(9.5,106,29.2),FVector(-.5,0,.8660254)},
        {FVector(-6,0,1),FVector(65,39,25),FVector(-70,0,0),FVector(8,19,12),FVector(-69,0,-10),FVector(-30.7,-70.1,-7.5),FVector(-30.7,70.1,-7.5),FVector(-1,0,0)},
        {FVector(-12,0,16),FVector(34,32,40),FVector(-42,-1,9),FVector(6,12,12),FVector(-46,-1,9),FVector(5.9,-36.4,25.6),FVector(9.3,33.6,-19.5),FVector::UpVector},
        {FVector(0,0,0),FVector(89,71,72),FVector(-86,0,14),FVector(9,24,11),FVector(-101,0,14),FVector(-89,-73.8,-21.7),FVector(-89,73.8,-21.7),FVector(1,0,0)},
        {FVector(4,0,5),FVector(67,73,71),FVector(-54,0,13),FVector(7,14,14),FVector(-65,0,13),FVector(9.5,-106,29.2),FVector(9.5,106,29.2),FVector(-.5,0,.8660254)},
        {FVector(2,0,0),FVector(49,47,27),FVector(-52,0,4),FVector(6,14,14),FVector(-56,0,2),FVector::ZeroVector,FVector::ZeroVector,FVector::UpVector},
        {FVector(0,0,0),FVector(34,56,55),FVector(-36,0,-22),FVector(7,12,12),FVector(-39,0,6),FVector(5,-87,39),FVector(5,87,39),FVector::UpVector}
    };
    return Drone[int(Model)];
}
