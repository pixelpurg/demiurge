#pragma once
#include "Ground/Lens.h"
#include "Motion/Expression.h"
#include "Simulation/Exchange.h"

namespace DEPlay
{
// The combat log runs at 120 Hz. These values exist only on frames the player
// saw. Keep one sample per distinct tick and interpolate only between drawn poses.
struct FScreenTake
{
    struct Frame
    {
        int Step=-1;
        Demi::Expression Face;
        Demi::Lens View;
    };
    std::vector<Frame> Samples;
    static constexpr int Capacity=Demi::Exchange::Retain;
    void Clear(){Samples.clear();}
    void Record(int Tick,const Demi::Expression& Face,const Demi::Lens& Camera)
    {
        if(Samples.empty())Samples.resize(Capacity);
        Samples[Tick%Capacity]={Tick,Face,Camera};
    }
    bool Read(int At,Frame& Output)const
    {
        if(Samples.empty()||At<0)return false;
        int A=At,B=At;
        // Recording can be sparse in a fast developer capture. Do not bridge
        // a long discontinuity or read stale data after wrapping the ring.
        while(A>0&&A>At-48&&Samples[A%Capacity].Step!=A)--A;
        while(B<At+48&&Samples[B%Capacity].Step!=B)++B;
        const Frame& L=Samples[A%Capacity];
        const Frame& R=Samples[B%Capacity];
        if(L.Step!=A&&R.Step!=B)return false;
        if(A==B||R.Step!=B){Output=L;return true;}
        if(L.Step!=A){Output=R;return true;}
        Output=L;Output.Step=At;
        float T=float(At-A)/(B-A);
        for(int I=0;I<Demi::Expression::Count;++I)Output.Face.value[I]=Demi::Mix(L.Face.value[I],R.Face.value[I],T);
        Output.View.focus=Demi::Mix(L.View.focus,R.View.focus,T);
        Output.View.pitch=Demi::Mix(L.View.pitch,R.View.pitch,T);
        Output.View.front=Demi::Mix(L.View.front,R.View.front,T).unit();
        Output.View.up=Output.View.front.cross(Output.View.right);
        Output.View.range=Demi::Mix(L.View.range,R.View.range,T);
        Output.View.width=Demi::Mix(L.View.width,R.View.width,T);
        return true;
    }
};
}
