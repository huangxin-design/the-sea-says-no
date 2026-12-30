#pragma once
#include <algorithm>

// Centimetres, matching the inclined FBX hulls. The same heights drive movement and metal footfalls.
namespace Quay
{
struct FBank
{
    int Low,Rise,Drop,High,Left,Right,Top;

    double Height(double X) const
    {
        return Top*std::clamp(std::min((X-Low)/(Rise-Low),(High-X)/(High-Drop)),0.,1.);
    }
    bool Contains(double X,double Y) const
    {
        return X>=Low && X<=High && Y>=Left && Y<=Right;
    }
};
inline constexpr FBank Banks[]={
    {-11340,-10590,-9340,-8570,-1770,-1190,213},
    {-8060,-7330,-5100,-4400,1350,1980,245},
    {-3760,-3020,-1510,-740,-1760,-1060,263}};
inline double Height(double X,double Y)
{
    for(const auto& Bank:Banks) if(Bank.Contains(X,Y)) return Bank.Height(X);
    return 0.;
}
inline bool Grating(double X,double Y)
{
    return (X>=-6300 && X<=-5890 && Y>=-753 && Y<=-51) || Height(X,Y)>0;
}
inline bool Pit(double X,double Y)
{
    return X>-7510 && X< -4700 && Y>-753 && Y< -51 && (X< -6300 || X> -5890);
}
// When the next patrol is not active yet, point to a crossing instead of
// extending the player's current lane straight into the canal or shutter.
inline void Guide(double X,double Y,double& GoalX,double& GoalY)
{
    if(GoalX==0 && X<0)
    {
        if(X>=-880 && X<=-595 && Y>410){ GoalX=-776; GoalY=130; return; }
        if(X> -595 && Y>864 && X< -316){ GoalX=-274; GoalY=950; return; }
        GoalX=X>=-680 && (Y< -240 || Y>205)?std::clamp(X,-518.,-262.):118.;
        GoalY=-30;
    }
    else if(GoalX>=-4430 && X< -4700 && Y> -835 && Y<38)
    {
        if(X< -7510)
        {
            GoalX=std::max(X,-7740.);
            GoalY=Y< -441?-925:135;
        }
        else if(X>=-6300 && X<=-5890)
        {
            GoalX=-6100;
            GoalY=124;
        }
    }
}
inline bool Inside(double X,double Y,double Z)
{
    if(X>=0) return X<=8600 && Y>=-1280 && Y<=730 && Z>=-110;
    if(X< -11942 || Z< -110) return false;
    if(X< -8290) return Y>=-1940 && Y<=1600;
    if(X< -3880) return Y>=-2320 && Y<=2150;
    return Y>=-1960 && Y<=1450;
}
}
