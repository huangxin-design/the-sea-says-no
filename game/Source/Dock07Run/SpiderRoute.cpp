#include "SpiderRoute.h"
#include "FirstShift.h"
#include "Engine/World.h"

FVector ADockRunner::RouteStep(FSpiderRoute& Route,const FVector& From,const FVector& Target,float Speed,float dt) const
{
    unsigned Live=0;
    for(int i=0;i<int(UE_ARRAY_COUNT(Panels));++i) if(Panels[i].Stop) Live|=1u<<i;
    // Fixtures are sorted along the pier. Keep the slots of removed capacitors.
    unsigned Bit=1u<<UE_ARRAY_COUNT(Panels);
    for(const auto& F:Fixtures) if(F.Kind==EDockFixture::Capacitor)
    {
        if(!F.Used) Live|=Bit;
        Bit<<=1;
    }
    return Route.Advance(From,Target,Live,Speed,dt,[this](const FVector& A,const FVector& B,float R)
    {
        FHitResult Hit;
        return !TraceWorld(A,B,Hit,nullptr,R);
    });
}

bool ADockRunner::SpiderCanLeap(const FVector& Start,FVector& LeapEnd) const
{
    return FSpiderRoute::CanLeap(Start,LeapEnd,[this](const FVector& A,const FVector& B,float R)
    {
        FHitResult Hit;
        return !TraceWorld(A,B,Hit,nullptr,R);
    });
}

void ADockRunner::SettleSpider(FDroneState& E)
{
    E.Pos=FSpiderRoute::Settle(E.Pos,E.Takeoff,[this](const FVector& A,const FVector& B,float R)
    {
        FHitResult Hit;
        return !TraceWorld(A,B,Hit,nullptr,R);
    });
    E.Route={};
}
