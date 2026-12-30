#pragma once
// Stand-ins for the few CoreMinimal types used by FireHUD.h and InkPalette.h.
#include <algorithm>
#include <cmath>
#include <string>
#include <cwchar>
using TCHAR=wchar_t;
#define TEXT(v) L##v
using FName=const wchar_t*;

struct FString : std::wstring
{
    using std::wstring::wstring;
    FString(const std::wstring& Other):std::wstring(Other){}
    const wchar_t* operator*()const{return c_str();}
    static FString FromInt(int v){return std::to_wstring(v);}
    bool IsEmpty() const { return empty(); }
    template<class... Args>
    static FString Printf(const wchar_t* Format,Args... Values)
    {
        wchar_t Buf[256];
        swprintf_s(Buf,Format,Values...);
        return Buf;
    }
};
struct FLinearColor
{
    float R,G,B,A;
    FLinearColor(float r,float g,float b,float a=1):R(r),G(g),B(b),A(a){}
};
namespace FMath
{
    template<class T> T Min(T a,T b){return std::min(a,b);}
    template<class T> T Max(T a,T b){return std::max(a,b);}
    template<class T> T Clamp(T v,T a,T b){return std::clamp(v,a,b);}
    inline int FloorToInt(float f){return int(std::floor(f));}
    inline int RoundToInt(float f){return int(std::round(f));}
    template<class T> T Abs(T v){return std::abs(v);}
    inline float Sin(float f){return std::sin(f);}
    inline float Cos(float f){return std::cos(f);}
}
