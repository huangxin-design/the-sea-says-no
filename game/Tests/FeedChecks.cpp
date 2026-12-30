// Standalone hand, cartridge and receiver motion tests. No engine or game loop.
#include <cassert>
#include <cmath>
#include <cstdio>
#include "Handling.h"

static void CheckStep(FDockLoadOffset A,FDockLoadOffset B,float Limit)
{
    assert(std::abs(A.X-B.X)<=Limit && std::abs(A.Y-B.Y)<=Limit && std::abs(A.Z-B.Z)<=Limit);
    assert(std::abs(A.Pitch-B.Pitch)<=Limit && std::abs(A.Yaw-B.Yaw)<=Limit && std::abs(A.Roll-B.Roll)<=Limit);
}

int main()
{
    for(int Slot=0;Slot<7;++Slot)
    {
        const float S=DockSeat(Slot),R=DockRelease(Slot);
        assert(R>0 && R<.29f && S>.50f && S+.165f<1.f);
        const auto Start=DockFeed(Slot,R),Away=DockFeed(Slot,.305f),Seat=DockFeed(Slot,S),Lock=DockFeed(Slot,S+.096f);
        assert(Start.Pull==0 && Start.Open==1 && Start.Reach==1);
        assert(Away.Pull==1 && Away.Reach==1 && Away.Open==1);
        assert(DockFeed(Slot,.33f).Pull==1 && DockFeed(Slot,.50f).Pull>0);
        assert(Seat.Pull==0 && Seat.Seat==1 && Seat.Reach==1 && Seat.Open==1);
        assert(Lock.Open==0 && Lock.Rack==1);
        const auto M=DockCartridge(Slot,Away);
        switch(Slot)
        {
        case 0: assert(M.Z<-45 && std::abs(M.Y)<3 && M.Roll==0); break;
        case 1: assert(M.Pitch<-65 && M.Roll==0); break;
        case 2: assert(M.Pitch<0 && M.Y<-10 && M.Roll>0); break;
        case 3: assert(M.Y<-14 && M.Roll>15 && M.Pitch==0); break;
        case 4: assert(M.Yaw<-60 && DockCartridge(Slot,Start).Yaw<-50); break;
        case 5: assert(M.Pitch>15 && M.Z>-50); break;
        case 6: assert(M.Roll<-45 && M.Y<-35 && M.X<-7); break;
        }
        const auto Closed=DockCartridge(Slot,Lock);
        CheckStep(Closed,{},0);
        if(Slot==0 || Slot==5)
            assert(DockPalm(Slot,Lock,Closed,true).Z>DockPalm(Slot,Lock,Closed,false).Z+10);
        for(int Empty=0;Empty<2;++Empty)
        {
            FDockLoadOffset Gun{},Mag{},Hand{};
            for(int J=0;J<=2000;++J)
            {
                const auto F=DockFeed(Slot,J/2000.f);
                assert(F.Pull>=0 && F.Pull<=1 && F.Open>=0 && F.Open<=1 && F.Reach>=0 && F.Reach<=1);
                const auto A=DockPresent(Slot,F,Empty!=0),B=DockCartridge(Slot,F),C=DockPalm(Slot,F,B,Empty!=0);
                // A .0005 step must never jump even 1 cm or 1 degree, including the old .335 reversal.
                CheckStep(A,Gun,1); CheckStep(B,Mag,1); CheckStep(C,Hand,1);
                if(J==0 || J==2000){ CheckStep(A,{},0); CheckStep(B,{},0); CheckStep(C,{},0); }
                Gun=A; Mag=B; Hand=C;
            }
        }
    }
    std::puts("PASS: 7 mechanisms, 2 load states, 28,014 poses. Release / seat / lock, continuity and return to zero.");
}
