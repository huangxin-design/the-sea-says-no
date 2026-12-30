#pragma once

#include "CoreMinimal.h"
namespace Ink
{
inline const FLinearColor Black(.009f,.009f,.017f,.94f);
inline const FLinearColor Cream(.99f,.849f,.614f);
inline const FLinearColor Blue(.113f,.974f,.792f);
inline const FLinearColor Gold(1.f,.563f,.038f);
inline const FLinearColor Red(1.f,.152f,.035f);
inline const FLinearColor Dim(.143f,.112f,.103f);
inline const FLinearColor Gray(.69f,.61f,.52f);
inline FLinearColor Fade(FLinearColor C,float A) { C.A*=FMath::Clamp(A,0.f,1.f);return C; }
inline FString Stopwatch(float Time)
{
    const int N=FMath::FloorToInt(Time);
    return FString::Printf(TEXT("%02d:%02d"),N/60,N%60);
}
inline float Baseline(TCHAR Ch)
{
    return Ch==0xff0c || Ch==0x3002 || Ch==0x3001 || Ch=='.' || Ch==','?.32f:0.f;
}
inline float Advance(TCHAR Ch)
{
    if(Ch==' ') return .34f;
    if(Ch<128) return .615f;
    return 1.f;
}
}