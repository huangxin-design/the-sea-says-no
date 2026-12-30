#pragma once

// Centimetres. The outer rim stays fixed throughout the warning.
struct FSpiderFuse
{
    static constexpr float Reach=124.f, Radius=315.f, Delay=1.14f;
    float Time=0;
    bool Active() const { return Time>0; }
    bool Step(float dt)
    {
        if(!Active()) return false;
        Time-=dt;
        if(Time>0) return false;
        Time=0;
        return true;
    }
    static constexpr float Damage(float Range,float Height)
    {
        return Range<Radius && Height<180.f ? (Range<=110.f?74.f:74.f-50.f*(Range-110.f)/(Radius-110.f)) : 0.f;
    }
};
