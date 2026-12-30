// All shots are direct hits at 14 m. No level, actor or input is constructed.
#include "Breakwater.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>

int main()
{
    using E=EElement;
    constexpr int N=4096;
    static_assert(FDockPlate::Pass(E::Kinetic)==.19f && FDockPlate::Pass(E::Arc)==.35f);
    std::puts("guard,shield,core,K7_element,seeds,unblocked_break50,front_break10,front_break50,front_break90,front_total50,flank_total50,EMP_3m_total50");
    for(int Id:{16,3,10})
    {
        const auto Base=DockPatrolArmor(Id);
        assert(DockRoster[Id]==EBot::Guard && Base.Layer()==EDefense::Shield);
        for(E Type:{E::Arc,E::Kinetic,E::Heat,E::Acid})
        {
            std::array<int,N> Flank{},Shield{},Front{},Straight{},EMP{};
            for(int Seed=0;Seed<N;++Seed)
            {
                const auto G=DockRoll(Seed,EGunKind::Carbine,Type,0);
                auto End=[&](bool Blocked,bool Shock,int& Layer)
                {
                    auto Target=Base;
                    if(Shock)
                    {
                        const float Raw=335*(1-.59f*300/755);
                        Target.Impact(Raw*3.2f,Raw*.47f);
                        assert(Target.Guard==0 && Target.HP>0);
                    }
                    int Hits=0;
                    while(Target.HP>0)
                    {
                        const FShotState State={G.MagSize-Hits%G.MagSize};
                        const float Damage=DockDamage(G,Target.Layer(),false,14,State);
                        const bool Covered=Target.Guard>0;
                        if(Blocked && Covered)
                        {
                            FDockPlate::Block(Target,Damage,Type);
                            assert(Target.HP==Base.HP);
                        }
                        else Target.Impact(Damage,DockDamage(G,EDefense::Core,false,14,State));
                        ++Hits;
                        if(Covered && Target.Guard==0) Layer=Hits;
                        assert(Hits<170);
                    }
                    return Hits;
                };
                Flank[Seed]=End(false,false,Shield[Seed]);
                Straight[Seed]=End(true,false,Front[Seed]);
                int Ignore=0;
                EMP[Seed]=End(false,true,Ignore);
                assert(Front[Seed]>=2*Shield[Seed] && Straight[Seed]>Flank[Seed] && EMP[Seed]<Flank[Seed]);
            }
            for(auto A:{&Flank,&Shield,&Front,&Straight,&EMP}) std::sort(A->begin(),A->end());
            const char* Label[]={"kinetic","arc","acid","fire"};
            std::printf("%d,%.1f,%.1f,%s,%d,%d,%d,%d,%d,%d,%d,%d\n",Id,Base.MaxGuard,Base.MaxHP,Label[int(Type)],N,
                Shield[N/2],Front[N/10],Front[N/2],Front[N*9/10],Straight[N/2],Flank[N/2],EMP[N/2]);
        }
    }
}
