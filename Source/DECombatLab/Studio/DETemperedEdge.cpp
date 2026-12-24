#include "Studio/DESignatures.h"

namespace DEPaint
{
using Demi::Action;
using Demi::WakeNode;
// Each pass keeps one material signature. Hot steel, the colder opposite
// edge, and its broken reflection all use the same subframe weapon track.
struct Filings
{
    V Inner,Hot,Outer,Strands[3],Spark;
    float Width,Age,Gain,Stray;
    Filings(const WakeNode& N,const Signature& M)
    {
        using namespace Demi;
        Age=Sat(N.age/N.life);
        const float Angle=N.roll+float(N.serial%32)*1.52f;
        const float Flicker=std::sin(Angle*9.7f+Age*4.61f);
        const float Hiss=std::sin(Angle*23.7f-3.89f*Age)*std::cos(Angle*5.6f+2.1f*Age);
        const float Rake=.58f*Flicker+.42f*Hiss;
        const V Long=N.outer-N.inner;
        const V Tangent=Long.unit().cross(N.motion).unit();
        const float Breadth=M.span*(1.f-.61f*Age)*(.968f+.04f*Rake);
        const V Tip=N.outer+Tangent*(M.thread*Rake*(.46f+Age))-
            N.motion*(Age*Age*(.087f+.044f*Rake));
        // Keep the brightest filament just inside the measured edge. A thin
        // shoulder at the outside dissolves before the darker interior.
        Outer=Tip+Long*(Breadth*.033f);
        Hot=Tip-Long*(Breadth*(.171f+.079f*Rake));
        Inner=Tip-Long*Breadth;
        Width=M.thread*(1-.685f*Age)*(1.f+.281f*Rake);
        Gain=N.fade()*(.91f+.09f*Rake)*M.power;
        for(int I=0;I<3;I++)
        {
            const float Coil=std::sin(Angle*(3.421f+I*1.71f)+I*1.989f+Age*4.41f);
            Strands[I]=Mix(Hot,Inner,.179f+.261f*I+Coil*(.058f+Age*.091f))+
                Tangent*(Width*(I-1)*.9f*Coil);
        }
        Stray=Ease(.22f,.92f,Rake)*Gain*Ease(.026f,.19f,Age);
        Spark=Tip+Long*(Age*.218f)+N.motion*(Age*(.595f+.10f*Hiss))+Up*(Age*.088f);
    }
};
}
void ADELightPaint::TemperedEdge(const Demi::WakeNode& A,const Demi::WakeNode& B)
{
    using namespace DEPaint;
    const Signature M=Stroke(B.move,B.serial%32);
    const Filings X(A,M),Y(B,M);
    // Flat shade behind the bright metal preserves the hue on light grass.
    const Tint Ink=M.base;
    Silk.Quad(X.Inner,Y.Inner,Y.Outer,X.Outer,Alpha(Ink,0),Alpha(Ink,0),
        Alpha(Ink,M.density*Y.Gain),Alpha(Ink,M.density*X.Gain));
    Fire.Quad(X.Inner,Y.Inner,Y.Outer,X.Outer,
        Alpha(M.edge,X.Gain*.058f),Alpha(M.edge,Y.Gain*.058f),
        Alpha(M.edge,Y.Gain*.615f),Alpha(M.edge,X.Gain*.615f),58,1-X.Age,1-Y.Age);
    Light.Quad(X.Inner,Y.Inner,Y.Hot,X.Hot,Alpha(M.base,0),Alpha(M.base,0),
        Alpha(M.edge,.486f*Y.Gain),Alpha(M.edge,.486f*X.Gain));
    Light.Quad(X.Hot,Y.Hot,Y.Outer,X.Outer,Alpha(M.edge,X.Gain*.641f),Alpha(M.edge,Y.Gain*.641f),
        Alpha(M.hot,Y.Gain*.069f),Alpha(M.hot,X.Gain*.069f));
    Light.Strip(X.Hot,Y.Hot,X.Width,Y.Width,Alpha(M.hot,X.Gain),Alpha(M.hot,Y.Gain));
    for(int I=0;I<3;I++)
    {
        const float Viscous=.65f-I*.145f;
        const auto C=MixColor(M.hot,M.edge,.331f*I+.271f);
        Light.Strip(X.Strands[I],Y.Strands[I],.52f*X.Width,.52f*Y.Width,
            Alpha(C,X.Gain*Viscous),Alpha(C,Y.Gain*Viscous));
    }
    // Peel one strand off the cutting lip. The twin blades of Raking Dash
    // comb two narrow slits in the slipstream, the Wheel leaves torn spurs.
    const bool Rake=B.move==Action::HartRakingDash;
    const bool Thorn=B.move==Action::HartThornWheel;
    const bool Tide=B.move==Action::HeroReapingCircle;
    if(Rake||Thorn||Tide)
    {
        const int count=Rake?2:1;
        for(int i=0;i<count;i++)
        {
            auto Flow=[&](const WakeNode& n,const Filings& f)
            {
                const float Fray=f.Age*(.44f+.326f*std::sin(n.roll*5.81f+1.74f*i));
                const float Step=Rake?.137f*(i+1):Tide?.126f+Fray*.11f:.085f;
                const V Tangent=Rake?Demi::Up:n.wing.unit();
                return f.Hot+Tangent*Step-n.motion*Fray*(Tide?.217f:.16f);
            };
            const V Start=Flow(A,X),End=Flow(B,Y);
            Light.Strip(Start,End,X.Width*.528f,Y.Width*.528f,
                        Alpha(M.edge,X.Gain*.754f),Alpha(M.edge,Y.Gain*.754f));
            if(Thorn)
            {
                const float Tooth=Demi::Sat((.56f+std::cos(B.roll*10.8f))*1.24f);
                V Spur=End+(B.outer-B.inner).unit()*(.27f*Tooth);
                Silk.Quad(Start,End,Spur,Spur,Alpha(M.base,X.Gain),Alpha(M.edge,Y.Gain),
                         Alpha(M.hot,Y.Gain*Tooth),Alpha(M.hot,0));
            }
        }
    }
    if(X.Stray>.045f||Y.Stray>.045f)
    {
        Light.Strip(X.Spark,Y.Spark,X.Width*.48f,Y.Width*.54f,Alpha(M.hot,X.Stray),Alpha(M.edge,Y.Stray));
        if(X.Stray>.27f&&Y.Stray<X.Stray)Fire.Flare(X.Spark,.087f,Alpha(M.hot,X.Stray),49);
    }
}
