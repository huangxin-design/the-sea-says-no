// Pixel hit tests at fractional DPI and aspect ratios. No UE viewport is opened.
#include "Dispatch.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <utility>
int main()
{
    FDockDesk D;
    int n=0,keys=0;
    constexpr int resolutions[][2]={{1280,720},{1280,960},{1366,768},{1600,900},{1680,1050},
        {1920,1080},{2560,1440},{3440,1440},{3840,2160},{5120,1440},{2160,3840}};
    for(auto& size:resolutions)
    {
        float w=float(size[0]),h=float(size[1]);
        float s=std::min(w/1920,h/1080);
        for(int k=0;k<=int(EDispatch::Travel);++k)
        {
            D.Show(EDispatch(k));
            if(D.Count()==0){assert(!D.Active() || D.Screen==EDispatch::Travel);continue;}
            D.Move(-1);assert(D.Focus==D.Count()-1);D.Move(1);assert(D.Focus==0);
            for(int i=0;i<D.Count();++i)
            {
                const auto a=D.Button(i);
                assert(a.X>=0 && a.Y>=0 && a.W>=190 && a.H>=65 && a.X+a.W<=1920 && a.Y+a.H<=1080);
                for(int j=0;j<i;++j)
                {
                    const auto b=D.Button(j);
                    assert(a.X+a.W<=b.X || b.X+b.W<=a.X || a.Y+a.H<=b.Y || b.Y+b.H<=a.Y);
                }
                for(float x:{.02f,.28f,.5f,.98f}) for(float y:{.03f,.5f,.97f})
                {
                    const float X=std::round(w*.5f+(a.X+x*a.W-960)*s);
                    const float Y=std::round(h*.5f+(a.Y+y*a.H-540)*s);
                    assert(D.Hit((X-w*.5f)/s+960,(Y-h*.5f)/s+540)==i);++n;
                }
                D.Move(1);++keys;
            }
            assert(D.Focus==0);
            assert(D.Hit(-1,0)==-1 && D.Hit(1930,540)==-1);
        }
    }
    D.Show(EDispatch::Title);
    D.Hover(222,559);assert(D.Focus==0);
    D.Hover(227,559);assert(D.Focus==1);
    D.Move(1);D.Hover(227,559);assert(D.Focus==2);
    D.Ask(ERequisition::Begin);
    assert(D.Screen==EDispatch::Confirm && D.Focus==0 && D.Previous==EDispatch::Title && D.Prior==2);
    D.Show(EDispatch::Tune);
    for(int i=0;i<DockLedger::Size;++i)
    {
        const int prev=D.Options.Value[i];
        if(i<=DockLedger::Angle)
        {
            int last=-1;
            for(int x=368;x<=694;++x)
            {
                D.Options.Adjust(i,D.OptionStep(i,D.Button(i).X+x));
                assert(D.Options.Valid() && D.Options.Value[i]>=last);
                last=D.Options.Value[i];
            }
            assert(last==DockLedger::High[i]);
            for(int j=0;j<50;++j) D.Options.Adjust(i,-1);
            assert(D.Options.Value[i]==DockLedger::Low[i]);
        }
        else
        {
            D.Options.Adjust(i,1);assert(prev!=D.Options.Value[i]);
            D.Options.Adjust(i,-1);assert(prev==D.Options.Value[i]);
        }
    }
    D.Options.Reset();assert(D.Options.Valid());
    D.Show(EDispatch::File);
    for(int i=0;i<3;++i)
    {
        assert(D.Split[i]>1 && D.Duration[i]-D.Split[i]>2);
        D.Page=i;D.Lead=D.Duration[i];assert(!D.PageOver());
        D.Lead+=D.Tail+.001f;assert(D.PageOver());
        D.PageHold=true;assert(!D.PageOver()); D.PageHold=false;
    }
    const auto a=FDockDesk::FPoint::At(-11552,-118),b=FDockDesk::FPoint::At(8600,600);
    assert(a.X>100 && a.Y>450 && b.X<1856 && b.Y<710);
    std::printf("%d pointer targets, %d focus moves, 11 aspect/size pairs, %d settings and 3 caption splits passed\n",n,keys,DockLedger::Size);
}
