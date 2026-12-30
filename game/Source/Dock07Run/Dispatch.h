#pragma once
#include "HarborLedger.h"

enum class EDispatch { Field,Title,File,Load,Medals,Tune,Pause,Confirm,Chart,Travel };
enum class ERequisition { Begin,Reload,Write,Home,Replay,Quit };

struct FDockDesk
{
    struct FPoint
    {
        float X=0,Y=0;
        static FPoint At(double X,double Y){return {float(100+(X+11900)*.084),float(492+Y*.084)};}
    };
    struct FChart
    {
        FPoint Player,Enemy[DockPatrolCount],Battery[DockPatrolCount],Station[4],Device[3];
        float Yaw=0;
        bool Used[3]={},Charged[4]={};
        int Active=0,Loose=0,Cells=0,Nodes=0;
    };
    FChart Plan;
    DockLedger::FProfile Options;
    DockLedger::FRun Runs[2];
    bool Valid[2]={},Recovered[2]={},Damaged[2]={},Legacy[2]={},Imported[2]={};
    EDispatch Screen=EDispatch::Title, Previous=EDispatch::Title;
    ERequisition Action=ERequisition::Begin;
    bool InField=false, CanSave=true, PageHold=false, CursorReady=false;
    int Focus=0, Choice=0, Prior=0, Page=0, Region=0, Kills=0, Seconds=0;
    float PointerX=0,PointerY=0,Lead=0;
    double Changed=0,Time=0,PageStart=0;
    static constexpr float Duration[]={8.061f,8.391f,8.741f};
    static constexpr float Split[]={4.431f,3.331f,5.021f};
    static constexpr float Tail=.70f;
    bool Active() const { return Screen!=EDispatch::Field; }
    int Count() const
    {
        switch(Screen)
        {
        case EDispatch::Title: return 5;
        case EDispatch::Pause: return 8;
        case EDispatch::File: return 3;
        case EDispatch::Load: return 3;
        case EDispatch::Tune: return DockLedger::Size+2;
        case EDispatch::Chart: case EDispatch::Medals: return 1;
        case EDispatch::Confirm: return 2;
        default:return 0;
        }
    }

    // Common 1920 x 1080 reference coordinates for the art, mouse and keyboard focus.
    struct FBox2 {float X,Y,W,H;};
    FBox2 Button(int I) const
    {
        switch(Screen)
        {
        case EDispatch::Title:return {92,411+94.f*I,424,80};
        case EDispatch::Pause:return I==7?FBox2{876,881,375,67}:FBox2{176,302+86.f*I,667,74};
        case EDispatch::Chart:return {1500,932,352,80};
        case EDispatch::Confirm:return {557+424.f*I,645,378,79};
        case EDispatch::File: return I==0?FBox2{1369,979,250,76}:I==1?FBox2{1642,979,238,76}:FBox2{1107,979,241,76};
        case EDispatch::Tune:
            if(I<DockLedger::Size) return {161,248+85.f*I,1059,77};
            if(I==DockLedger::Size) return {161,875,485,80};
            return {725,875,495,80};
        case EDispatch::Load: if(I<2) return {161,261+257.f*I,1087,232}; break;
        default: break;
        }
        return {161,875,446,80};
    }
    int OptionStep(int I,float X) const
    {
        const float Local=X-Button(I).X;
        if(I<=DockLedger::Angle && Local>=368 && Local<=694)
        {
            const int Span=(DockLedger::High[I]-DockLedger::Low[I])/(I==DockLedger::Angle?3:1);
            const int Value=(Options.Value[I]-DockLedger::Low[I])/(I==DockLedger::Angle?3:1);
            const float Ratio=Local<379?0.f:Local>681?1.f:(Local-379)/302;
            return int(Ratio*Span+.5f)-Value;
        }
        return Local<Button(I).W-205?-1:1;
    }
    int Hit(float X,float Y) const
    {
        for(int i=0;i<Count();++i)
        {
            const auto B=Button(i);
            if(X>=B.X && X<B.X+B.W && Y>=B.Y && Y<B.Y+B.H) return i;
        }
        return -1;
    }
    void Show(EDispatch Next,int Index=0)
    {
        Screen=Next; Focus=Index; CursorReady=false; Changed=Time;
    }
    void Ask(ERequisition Request,int Slot=0)
    {
        Action=Request; Choice=Slot; Previous=Screen; Prior=Focus;
        Show(EDispatch::Confirm);
    }
    void Move(int Step)
    {
        const int N=Count();
        if(N) Focus=(Focus+Step+N)%N;
    }
    void Hover(float X,float Y)
    {
        if(CursorReady && (X!=PointerX || Y!=PointerY))
        {
            int I=Hit(X,Y);
            if(I>=0) Focus=I;
        }
        CursorReady=true; PointerX=X; PointerY=Y;
    }
    bool PageOver() const {return !PageHold && Lead>=Duration[Page]+Tail;}
};
