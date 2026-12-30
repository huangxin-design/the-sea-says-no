// Export the same four passes used by BurstArt at selected ages. Pure data, no renderer.
#include "Aftermath.h"
#include "Threat.h"
#include <cstdio>
#include <cassert>
#include <cstring>
#include <cmath>
#include <initializer_list>

int main()
{
    static const char* names[]={"Fire","Arc","Acid","Ice","Shred","Steel"};
    static_assert(sizeof(DockBlasts)/sizeof(*DockBlasts)==sizeof(names)/sizeof(*names));
    assert(DockAfter::Limit<=96 && DockAfter::BroodLimit+DockPatrolCount==72);
    int rows=0;
    std::puts("blast,age,slot,key,wide,tall,travel,spin");
    for(int i=0;i<6;++i)
    {
        for(int j=0;j<i;++j) assert(std::strcmp(DockBlasts[i][0].Key,DockBlasts[j][0].Key)!=0);
        assert(!DockBlasts[i][0].Delay);
        for(int ms:{0,37,69,92,114,145,176,215,270,310,480,590,720})
        {
            int slot=0,count=0;
            for(auto part:DockBlasts[i])
            {
                ++slot;
                assert(!std::strncmp(part.Key,"X_",2));
                assert(part.Delay>=0 && part.Life>.1f && part.Delay+part.Life<=.72f);
                assert(part.Width>0 && part.Height>0);
                float age=ms*.001f-part.Delay;
                if(age<0 || age>=part.Life) continue;
                float t=age/part.Life;
                float scale=DockAfter::Width(t);
                assert(scale>0 && scale<=1);
                float z=std::fmin(1.f,(1-t)*3.8f);
                std::printf("%s,%d,%d,%s,%.5f,%.5f,%.5f,%.5f\n",names[i],ms,slot,part.Key,scale*part.Width,z*part.Height,part.Speed*age,part.Spin*age);
                ++rows;
                ++count;
            }
            if(ms<=215) assert(count>0);
            if(ms==720) assert(!count);
        }
    }
    for(int j=0;j<10001;++j)
    {
        float t=j/10000.f;
        float v=DockAfter::Drop(t);
        assert(v>=0 && v<27);
        float width=DockAfter::Width(t);
        assert(width>=0 && width<=1);
    }
    assert(DockAfter::Drop(.78f)==0 && DockAfter::Drop(1)==0 && DockAfter::Width(1)==0);
    return rows<100;
}
