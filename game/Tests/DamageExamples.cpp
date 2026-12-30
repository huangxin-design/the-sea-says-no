#include <cmath>
#include <cstdio>
#include <cassert>
#include "Arsenal.h"
// Isolated first hits, each from a fresh nominal pool of 5400.
int main()
{
    std::puts("Seed,Slot,Grade,Element,Layer,DistanceM,Body,CritMultiplier,Weak,RemainingBody,RemainingWeak");
    int cases=0;
    for(int j=0;j<7;++j)
    for(int r=0;r<=3;++r)
    for(int e=0;e<4;++e)
    for(int layer=0;layer<3;++layer)
    {
        const auto g=DockRoll(80,EGunKind(j),EElement(e),r);
        if(int(g.Element)!=e) continue;
        const float d=DockDamage(g,EDefense(layer),false,14,{g.MagSize});
        const float w=DockDamage(g,EDefense(layer),true,14,{g.MagSize});
        if(g.Range>=14||g.Kind!=EGunKind::Kiln)assert(w>d && d>0);
        else assert(w==0 && d==0);
        std::printf("80,%d,%d,%d,%d,14,%.4f,%.4f,%.4f,%.0f,%.0f\n",j+1,r,e,layer,d,g.Crit,w,ceil(5400.-d),ceil(5400.-w));
        ++cases;
    }
    assert(cases==228);
}
