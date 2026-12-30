// Ammunition for the nine outer-harbor targets. No actors, frame simulation or engine.
#include "Breakwater.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main()
{
    constexpr int N=4096;
    std::puts("hit_pct,plan,seeds,all_9,minimum_defeated,k7_remaining50,p8_used_seeds");
    for(int Rate:{65,45,35,25})
    {
        int ClearedByPlan[6]{};
        for(int Plan=0;Plan<6;++Plan)
        {
            std::array<int,N> Left;
            int Cleared=0,MinKills=27,UsedPistol=0;
            const bool Mill=Plan==2 || Plan==3 || Plan==5;
            const bool Spare=Plan==4 || Plan==5;
            for(int Seed=0;Seed<N;++Seed)
            {
                FDockPack Pack; auto& W=Pack.Belt[0]; W.Equip(DockRoll(Seed,EGunKind::Carbine,EElement::Arc,0));
                FDockKit Kit;
                auto& Pistol=Pack.Belt[1];
                Pistol.Equip(DockRoll(0x924f7321u+Seed,EGunKind::Pistol,EElement::Kinetic,1));
                bool Switched=false;
                if(Mill) Pistol.Restock(2);
                if(Mill) W.Restock(2); // use the compactor; deliberately ignore its area damage
                int Shots=0,Hits=0,Kills=0;
                for(int n=0;n<27;++n)
                {
                    const int i=DockOrder(n);
                    auto Target=DockPatrolArmor(i);
                    while(Target.HP>0)
                    {
                        const bool Backup=Spare && W.Loaded+W.Reserve==0;
                        auto& Active=Backup?Pistol:W;
                        if(Active.Loaded==0) Active.Load();
                        const FShotState State={Active.Loaded};
                        if(!Active.Spend()) break;
                        Switched|=Backup;
                        const bool Hit=((Shots+1)*Rate+Seed%100)/100!=(Shots*Rate+Seed%100)/100;
                        ++Shots;
                        if(!Hit) continue;
                        const bool Weak=(Hits++ +Seed)%5==0;
                        Target.Impact(DockDamage(Active.Gun,Target.Layer(),Weak,14,State),DockDamage(Active.Gun,EDefense::Core,Weak,14,State));
                    }
                    if(Target.HP>0) break;
                    ++Kills;
                    if(n==26) break;
                    if(Plan>=1) Pack.ReturnCell(0); // switch back to K7 before collecting each cell
                    if((Plan==3 || Plan==5) && (i==13 || i==14 || i==17)) Kit.Salvage(W,i==17?2:1,100);
                }
                UsedPistol+=Switched;
                MinKills=std::min(Kills,MinKills);
                Left[Seed]=W.Reserve+W.Loaded;
                Cleared+=Kills==27;
            }
            constexpr int Base[]={0,0,1,2,1,3};
            assert(Cleared>=ClearedByPlan[Base[Plan]]);
            ClearedByPlan[Plan]=Cleared;
            std::sort(Left.begin(),Left.end());
            const char* Labels[]={"initial","cells","cells_and_compactor","also_three_cases","cells_p8","cells_compactor_cases_p8"};
            std::printf("%d,%s,%d,%d,%d,%d,%d\n",Rate,Labels[Plan],N,Cleared,MinKills,Left[N/2],UsedPistol);
        }
    }
}
