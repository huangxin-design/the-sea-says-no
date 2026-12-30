#pragma once
#include <cmath>

// Dimensionless shape; both endpoints must be exact, including on the first frame of a pull.
namespace DockLine
{
constexpr int Maximum=18;
constexpr float Recovery=.26f;
inline double Unit(double t){ return t<=0?0:t>=1?1:t; }
inline double Ease(double t){ t=Unit(t); return t*t*(3.-2.*t); }
inline double PayOut(double t){ t=Unit(t); return t*(1.55-.55*t); }
inline int Links(double cm,bool green)
{
    const int n=int(cm/(green?65.:98.)+.5);
    return n<1?1:n>Maximum?Maximum:n;
}
struct FCurve
{
    double Sag, Offset;
};
inline FCurve Sample(double u,double length,double slack,double age,bool green)
{
    const double arch=4.*u*(1.-u);
    const double scale=Unit(length/360.)*(green?.68:1.);
    const double sag=scale*(6.+31.*slack);
    const double flick=std::sin(6.283185307*u*1.5-17.*age);
    return {arch*sag,arch*scale*((1.5+13.*slack)*flick+(green?5.:-3.))};
}
inline double WindBack(double secondsLeft)
{
    return Ease(secondsLeft/Recovery);
}
}
