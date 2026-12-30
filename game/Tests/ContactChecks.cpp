#include <cstdio>
#include <cassert>
#include <cmath>
#include "StrikeHull.h"
using namespace DockContact;
struct Part { int key; double t[3][4]; };
int main(int argc,char** argv)
{
    std::FILE *f,*out;
    if(fopen_s(&f,argc>1?argv[1]:"Saved/Contact/rays.raw","rb") || fopen_s(&out,argc>2?argv[2]:"Saved/Contact/readback.raw","wb")) return 1;
    constexpr int Span=161*99+1;
    for(int view=0;view<81;++view){
        int phase,n;
        double at[3]; Part p[20];
        if(fread(&phase,4,1,f)!=1 || fread(&n,4,1,f)!=1 || fread(at,8,3,f)!=3 || n<1 || n>20) return 2;
        for(int j=0;j<n;++j)
        {
            if(fread(&p[j].key,4,1,f)!=1 || fread(&p[j].t,8,12,f)!=12)return 3;
        }
        for(int k=0;k<Span;++k){
            float v[5];
            if(fread(v,4,5,f)!=5) return 4;
            int which=-1;
            double min=13500;
            for(int j=0;j<n;++j){
                FRay ray{};
                for(int i=0;i<3;++i){
                    auto a=p[j].t[i];
                    ray.Start[i]=at[0]*a[0]+at[1]*a[1]+at[2]*a[2]+a[3];
                    ray.Axis[i]=(v[0]*a[0]+v[1]*a[1]+v[2]*a[2])/100.;
                }
                double d=0;
                switch(p[j].key){
                case 0: d=ray.Trace(T_Leviathan,min); break;
                case 1: d=ray.Trace(T_Carapace,min); break;
                case 2: d=ray.Trace(T_Crusher,min); break;
                case 3: d=ray.Trace(S_Carapace,min); break;
                case 4: d=ray.Trace(S_Cuff,min); break;
                case 5: d=ray.Trace(S_Dish,min); break;
                case 6: d=ray.Trace(S_Furnace,min); break;
                case 7: d=ray.Trace(F_Rack_1,min); break;
                case 8: d=ray.Trace(F_Rack_2,min); break;
                case 9: d=ray.Trace(F_Rack_3,min); break;
                case 10: d=ray.Trace(F_Eye_L,min); break;
                case 11: d=ray.Trace(F_Eye_R,min); break;
                case 12: d=ray.Trace(F_Heavy,min); break;
                case 13: d=ray.Trace(T_Ray,min); break;
                case 14: d=ray.Trace(T_Spire,min); break;
                default:return 5;}
                if(d<min){which=j;min=d;}
            }
            const float result[]={float(which),float(min*.01)};
            if(fwrite(result,4,2,out)!=2) return 6;
        }
    }
    fclose(f);fclose(out);
    std::puts("81 views against the FBX triangle reference. Results saved.");
}