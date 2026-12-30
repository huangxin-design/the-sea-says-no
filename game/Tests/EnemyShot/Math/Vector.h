#pragma once
// Only for the standalone shot arithmetic test. Do not add this path to UE builds.
struct FVector
{
    double X, Y, Z;
    FVector operator-(const FVector& B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
};
