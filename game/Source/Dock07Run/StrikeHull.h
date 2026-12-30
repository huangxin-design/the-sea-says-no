#pragma once
#include <cstdint>

// The same local ray works on moving, mirrored and scaled parts. Box zero rejects the whole mesh.
namespace DockContact
{
struct FDockBounds
{
    int16_t X,Y,Z,U,V,W,Slants[20];
};
#include "StrikeShell.inl"

struct FRay
{
    double Start[3], Axis[3], Extent[3];
    double Entry(const FDockBounds& Box,double Limit) const
    {
        double A=0, B=Limit;
        auto Clip=[&](double S,double D,double R,double Lo,double Hi)
        {
            double L=Lo*.1-R-S, H=Hi*.1+R-S;
            if(D==0) return L<=0 && H>=0;
            L/=D; H/=D;
            const double Near=D>0?L:H, Far=D>0?H:L;
            if(Near>A) A=Near;
            if(Far<B) B=Far;
            return A<=B;
        };
        if(!Clip(Start[0],Axis[0],Extent[0],Box.X,Box.U) ||
           !Clip(Start[1],Axis[1],Extent[1],Box.Y,Box.V) ||
           !Clip(Start[2],Axis[2],Extent[2],Box.Z,Box.W)) return Limit;
        // Bevel the corners of each box to avoid hits in the gaps between claws and antennae.
        static constexpr int8_t Directions[][3]={
            {1,1,0},{1,-1,0},{1,0,1},{1,0,-1},{0,1,1},{0,1,-1},
            {1,1,1},{1,1,-1},{1,-1,1},{1,-1,-1}
        };
        for(int i=0;i<10;++i)
        {
            const auto& N=Directions[i];
            auto Dot=[&](const double* V){ return V[0]*N[0]+V[1]*N[1]+V[2]*N[2]; };
            const double R=(N[0]?Extent[0]:0)+(N[1]?Extent[1]:0)+(N[2]?Extent[2]:0);
            if(!Clip(Dot(Start),Dot(Axis),R,Box.Slants[2*i],Box.Slants[2*i+1])) return Limit;
        }
        return A;
    }
    template<int N> double Trace(const FDockBounds (&Boxes)[N],double Limit) const
    {
        if(Entry(Boxes[0],Limit)<Limit)
            for(int i=1;i<N;++i) Limit=Entry(Boxes[i],Limit);
        return Limit;
    }
};
}
