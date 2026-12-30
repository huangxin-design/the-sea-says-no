#include "Rigging.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

#define CHECK(x) do { if(!(x)){ std::printf("failed line %d\n",__LINE__); return __LINE__; } } while(false)
int main()
{
    using namespace DockLine;
    int frames=0, points=0;
    CHECK(Ease(-1)==0. && Ease(2)==1. && WindBack(Recovery)==1. && WindBack(-.02)==0.);
    CHECK(PayOut(-.1)==0. && PayOut(1.4)==1. && PayOut(.5)>.5);
    CHECK(Links(0,false)==1 && Links(1740,false)==Maximum && Links(9000,true)==Maximum);
    for(bool green:{false,true}) for(double length:{7.01,18.,31.,50.,96.,172.,340.,412.,1024.,1739.,1850.})
    for(int rate:{10,30,60,90,144,240})
    {
        const double wind=green?.46:.34;
        double t=0, previous=0;
        for(;;t+=1./rate)
        {
            const double p=PayOut(t/wind);
            CHECK(p>=previous && p>=0 && p<=1);
            previous=p;
            const double span=std::max(7.01,length*p);
            const int n=Links(span,green);
            CHECK(n>=1 && n<=Maximum);
            FCurve before{};
            for(int j=0;j<=n;++j)
            {
                ++points;
                const auto c=Sample(double(j)/n,span,1.-.70*p,t,green);
                CHECK(std::isfinite(c.Offset) && std::isfinite(c.Sag));
                if(j==0 || j==n) CHECK(c.Sag==0. && c.Offset==0.);
                CHECK(c.Sag>=0 && c.Sag<=(green?25.17:37.01) && std::abs(c.Offset)<17.6);
                if(j) CHECK(std::hypot(span/n,c.Sag-before.Sag,c.Offset-before.Offset)>0.);
                before=c;
            }
            ++frames;
            if(p>=1) break;
        }
        double left=Recovery;
        while(left>0)
        {
            const double u=WindBack(left);
            CHECK(u>=0 && u<=previous && 4.*u*(1.-u)<=1.);
            previous=u;
            left-=1./rate;
            ++frames;
        }
        CHECK(WindBack(left)==0);
    }
    const auto loose=Sample(.5,700.,1.,.05,false), tight=Sample(.5,700.,0.,.05,false);
    CHECK(loose.Sag>tight.Sag*6 && tight.Sag==6);
    std::printf("2 lines, 11 lengths, 6 frame rates, %d frames, %d joint samples. Fixed ends, slack, payout and return passed.\n",frames,points);
}
