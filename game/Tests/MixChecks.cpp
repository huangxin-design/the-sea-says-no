#include "DockMix.h"
#include <cmath>
#include <cstdio>
#include <initializer_list>
#define CHECK(x) do { if(!(x)){ std::printf("failed line %d\n",__LINE__); return __LINE__; } } while(false)
int main()
{
    using namespace DockSFX;
    using namespace DockMix;
    static_assert(Cast==115 && Snap==118 && ClipOut==120 && Bridge==155 && PrimerTick==157 && Freeze==114);
    CHECK(Voice(true,0)==Voice(true,1) && Voice(false,1)>.52f && Voice(false,1)<Voice(false,0));
    int pairs=0;
    for(int X=-7510;X<=-4700;X+=10)
    for(int Gap=0;Gap<=1000;Gap+=10)
    {
        const auto A=NearestWater(X,-753-Gap),B=NearestWater(X,-51+Gap);
        CHECK(A.X==X && B.X==X && A.Y==-753 && B.Y==-51 && A.Edge==B.Edge);
        CHECK(A.Edge>0 && (Gap>457 || A.Edge==1));
        ++pairs;
    }
    CHECK(NearestWater(-7870,-409).X==-7510 && NearestWater(-4444,-216).X==-4700);
    CHECK(NearestWater(-5700,1850).Y==2140 && NearestWater(-9000,1410).Y==1580);
    CHECK(NearestWater(-1600,1200).Y==1440 && NearestWater(1600,120).Y==967);
    for(int Y=-1280;Y<=730;++Y)
        CHECK(std::abs(NearestWater(6311,Y).Edge-std::clamp((Y+550.f)/1060.f,0.f,1.f))<.0001f);
    std::printf("bank pairs=%d original pier levels=2011\n",pairs);
    int cases=0,protectedCount=0;
    for(int i=1;i<=LastCue;++i)
    {
        if(Priority(i)) ++protectedCount;
        for(bool talking:{false,true}) for(int step=0;step<=100;++step)
        {
            const float f=step*.01f;
            const float g=Gain(i,talking,f);
            CHECK(std::isfinite(g) && g>0 && g<=1);
            CHECK(g<=Gain(i,talking,0));
            if(Priority(i))
            {
                CHECK(FixedPitch(i) && Gap(i)==0 && Protect(i)>0);
                CHECK(Gain(i,false,0)==g);
            }
            if((i>=K7 && i<=RocketV) || (i>=CycleA && i<=LastP8)) CHECK(g>.60f && Gap(i)==0);
            ++cases;
        }
    }
    for(int i:{int(Cast),int(Bite),int(Snap),int(ClipOut),int(LeadOn),int(LeadOff),int(Countdown),int(Lock),int(Stake),int(Sweep),int(CryoVent),int(PrimerTick),40,41})
    {
        CHECK(Priority(i) && FixedPitch(i));
        for(int hz:{10,30,60,90,144,240})
        {
            float hold=Protect(i)+.22f,prev=1;
            for(int n=0;n<hz;++n)
            {
                const float f=Envelope(hold);
                CHECK(f<=prev && f>=0 && f<=1);
                if(n==0) CHECK(f==1 && Gain(i,true,f)>Gain(K7,true,f));
                if(n==hz-1) CHECK(f==0 && Gain(K7,false,f)==1.f);
                hold-=1.f/hz; prev=f;
            }
        }
    }
    CHECK(Grating(1000,-700) && !Grating(400,-700) && !Grating(1200,90));
    CHECK(Gap(BrassA)>.06f && Gap(Deny)>.2f && Gap(Deny)<.30f && Gap(Cast)==0 && Gap(Glass)>0);
    CHECK(Gain(Winch,true,1)>Gain(K7,true,1) && Gain(BrassA,true,1)<Gain(K7,true,1));
    std::printf("%d mix combinations, %d priority cues. Masks, timing, PA and release passed.\n",cases,protectedCount);
}
