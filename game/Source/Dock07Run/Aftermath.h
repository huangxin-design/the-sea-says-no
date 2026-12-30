#pragma once

enum class EDockBlast : unsigned char { Fire, Arc, Acid, Ice, Shred, Steel };

struct FBlastCut
{
    const char* Key;
    float Delay, Life, Width, Height, Speed, Spin;
};

// Width/height scale the authored mesh. Speed in cm/s follows the impact normal.
inline constexpr FBlastCut DockBlasts[][4]={
    {{"X_Ignition",0,.22f,1.65f,1.9f,116,1.6f},{"X_Splinter",.027f,.22f,1.93f,1.47f,51,-.53f},
     {"X_Exhaust",.052f,.25f,1.72f,1.36f,185,-2},{"X_Soot",.135f,.57f,1.81f,1.41f,132,.81f}},
    {{"X_Fault",0,.14f,2.1f,1.73f,24,1},{"X_Fault",.069f,.16f,1.58f,3.48f,70,-3},
     {"X_Fault",.162f,.126f,2.54f,1.73f,48,4},{"X_Sparks",.15f,.24f,.88f,.96f,116,1}},
    {{"X_AcidJet",0,.32f,1.44f,2.61f,75,1.73f},{"X_AcidJet",.065f,.36f,2.18f,1.72f,63,-.9f},
     {"X_Grit",.12f,.32f,2.5f,.94f,21,.4f},{"X_AcidJet",.243f,.35f,1.63f,.74f,0,1.74f}},
    {{"X_Rime",0,.45f,1.3f,2.95f,0,0},{"X_Rime",.064f,.51f,2.51f,1.83f,0,0},
     {"X_Fault",.048f,.166f,2.68f,.48f,5,.31f},{"X_Rime",.13f,.42f,3.35f,.93f,0,0}},
    {{"X_Splinter",0,.163f,1.83f,2.26f,101,-1.62f},{"X_Ignition",.014f,.15f,1.17f,2.25f,131,2.47f},
     {"X_Sparks",.038f,.28f,3.23f,1.7f,162,-1.61f},{"X_Grit",.055f,.39f,3.88f,1.85f,26,.27f}},
    {{"X_Sparks",0,.198f,2.22f,1.63f,124,-1.2f},{"X_Sparks",.072f,.22f,1.39f,.97f,185,2.7f},
     {"X_Grit",.034f,.24f,1.82f,1.18f,38,.2f},{"X_Soot",.129f,.37f,.84f,.74f,95,.54f}}
};

namespace DockAfter
{
    inline constexpr int Limit=80, BroodLimit=6;
    inline float Width(float T)
    {
        if(T<0 || T>=1) return 0;
        if(T<.22f){ const float K=1-T/.22f; return 1-.76f*K*K; }
        if(T<.56f) return 1;
        const float Tail=(T-.56f)/.44f;
        return 1-Tail*Tail;
    }
    inline float Drop(float T)
    {
        if(T<=0 || T>=1) return 0;
        if(T<.78f) return 174*T*(.78f-T);
        return 303*(T-.78f)*(1-T);
    }
}
