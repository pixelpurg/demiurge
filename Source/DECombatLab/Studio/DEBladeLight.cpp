#include "Studio/DESignatures.h"
#include "Studio/DELightPaint.h"

namespace DEPaint
{
// The two hot cores separate, cross and tear off. Noise is parameterized by
// integrated blade travel. Redrawing a held frame produces the very same trails.
struct RibbonSection
{
    V Inside,Outside,Ridge,Filament,Spray,Silhouette;
    float Power,Width,Grain,Flash,Fill;
    Tint Color;
    RibbonSection(const Demi::WakeNode& N,bool Blue)
    {
        using namespace Demi;
        V A,B;
        N.band(Blue,A,B);
        const float T=Sat(N.age/N.life),Phi=N.roll+(Blue?2.4f:0.f);
        // The first pass reads as heated steel. The cool echo only appears
        // behind the tip, after it has built up angular momentum.
        const float Arc=std::abs(N.roll);
        const float Delayed=Blue?Ease(4.5f,9.3f,Arc):1.f;
        const float CurlTime=Ease(.001f,.241f,T);
        const float Cross=std::sin(.797f*N.roll-.49f+1.17f*T);
        const float Bank=std::sin(.348f*N.roll-.27f);
        const float Fold=std::sin(8.1f*Phi+8*T);
        const float Tear=std::sin(16.36f*Phi+4.73f*T)*std::sin(5.7f*Phi+9.36f*T);
        const float Curl=std::sin(Phi*3.86f+6*T);
        const float Riff=.61f*Fold+.39f*Tear;
        const float Heat=.56f+.44f*std::cos(1.82f*Phi-3.1f*T);
        const V Original=B-A,Out=Original.unit();
        // The travelling echo rolls up off the leading edge; it is a
        // curved wake, not a solid disk at the hero's feet.
        const float Trim=Blue?.237f:.222f;
        A+=Original*Trim;B-=Original*Trim;
        const V Axis=B-A;
        const float FoldHeight=Blue?(1.28f+.26f*Bank):-.307f;
        const float Pitch=Blue?.38f*Out.y:-.16f*Out.y;
        const V Twist=Up*((Cross*FoldHeight+Pitch+.042f*Curl+.021f*Riff)*CurlTime)
            +Out*((Blue?-.26f:.172f)*Bank*CurlTime);
        const V Wake=Twist+N.motion*((.11f+.088f*Riff)*T-(Blue?.27f:.035f)*CurlTime);
        const float Dissolve=Ease(.12f,.77f,T);
        Inside=A-Axis*(.075f+.055f*Curl)+Wake*.84f;
        Outside=B+Axis*(.127f+.083f*Riff*Dissolve)+Wake;
        Ridge=Mix(Inside,Outside,.684f+.096f*Curl+.041f*Fold);
        Silhouette=Mix(Inside,Outside,.28f+.065f*Fold);
        Filament=Outside+Out*(.016f+.063f*Riff+.134f*T*Heat);
        Spray=Outside+N.motion*(.12f+.36f*T)+Out*(.071f+.26f*T)+Up*(.6f*T*T);
        Width=(.021f+.008f*Heat+.005f*Curl)*(1-.72f*Dissolve);
        Grain=Sat((.47f+.78f*Riff)*(.55f+.81f*Heat));
        Flash=Sat(.68f*Fold+.67f*Tear-.13f)*Ease(.052f,.26f,T);
        const float Tip=Ease(0,.058f,T);
        Power=Delayed*N.fade()*(.86f+.24f*Heat)*(1-.931f*Dissolve)*(.893f+.107f*Curl)
            *(Blue?(.14f+.86f*Tip):1.f);
        Fill=Power*(.82f+.18f*Heat);
        Color=Blue?MixColor(Tint(.001f,.047f,1),Tint(.004f,.391f,1),.10f+.48f*Heat):
                   MixColor(Tint(1,.116f,.001f),Tint(1,.535f,.019f),.21f+.57f*Heat);
    }
};
static void FlameRibbon(FSheet& Fire,FSheet& Light,FSheet& Silk,const RibbonSection& L,const RibbonSection& R,bool Blue)
{
    using Demi::Mix;
    const Tint Glass=Blue?Tint(.055f,.47f,1.f):Tint(1.f,.65f,.17f);
    const Tint Edge=Blue?Tint(.43f,.99f,1.f):Tint(1,.97f,.72f);
    // A thin pigmented layer keeps the blue visible over sunlit grass.
    // The luminous edge can cross the other trail without erasing both hues.
    const Tint Ink=Blue?Tint(.002f,.019f,.155f):Tint(.286f,.054f,.003f);
    Silk.Quad(L.Inside,R.Inside,R.Outside,L.Outside,
        Alpha(Ink,.06f*L.Fill),Alpha(Ink,.06f*R.Fill),Alpha(Ink,.81f*R.Fill),Alpha(Ink,.81f*L.Fill));
    auto A=Alpha(L.Color,L.Power*.565f),B=Alpha(R.Color,R.Power*.565f);
    // Asymmetric cross section. Soft broad interior, pin-hot torn exterior.
    Light.Quad(L.Inside,R.Inside,R.Ridge,L.Ridge,Alpha(A,0),Alpha(B,0),B,A);
    Light.Quad(L.Ridge,R.Ridge,R.Outside,L.Outside,A,B,Alpha(B,.031f),Alpha(A,.031f));
    Light.Strip(L.Ridge,R.Ridge,L.Width,R.Width,Alpha(Glass,L.Power*.615f),Alpha(Glass,R.Power*.615f));
    const Tint Little=Alpha(Edge,L.Power*L.Grain),Next=Alpha(Edge,R.Power*R.Grain);
    Light.Strip(L.Filament,R.Filament,L.Width*.42f,R.Width*.42f,Little,Next);
    Light.Strip(L.Silhouette,R.Silhouette,.009f,.01f,Alpha(Glass,L.Power*.344f),Alpha(Glass,R.Power*.344f));
    if(L.Grain>.48f||R.Grain>.48f)
        Light.Strip(Mix(L.Inside,L.Silhouette,.61f),Mix(R.Inside,R.Silhouette,.61f),
                    .006f,.009f,Alpha(Edge,L.Power*L.Grain*.56f),Alpha(Edge,R.Power*R.Grain*.56f));
    if(L.Flash>.09f)
    {
        Light.Strip(L.Spray,R.Spray,.011f,.003f,Alpha(Glass,L.Power*L.Flash),Alpha(Glass,R.Power*R.Flash));
        if(L.Flash>R.Flash&&L.Flash>.5f)
            Fire.Flare(L.Spray,.114f,Alpha(Edge,L.Power),49);
    }
}
}
void ADELightPaint::StormWake(const Demi::BladeWake& Trace)
{
    using namespace DEPaint;
    for(int K=0;K<2;K++)
    {
        const bool Blue=K!=0;
        const Demi::WakeNode* Prev=nullptr;
        TOptional<RibbonSection> Section;
        for(int I=0;I<Trace.size();I++)
        {
            const auto& N=Trace[I];
            if(N.move!=Demi::Action::HeroBladestorm){Prev=nullptr;continue;}
            RibbonSection R(N,Blue);
            if(Prev&&Prev->link(N)&&Section->Power+R.Power>.014f)
                FlameRibbon(Fire,Light,Silk,Section.GetValue(),R,Blue);
            Section.Emplace(R);
            Prev=&N;
        }
    }
}
void ADELightPaint::FallingEdge(const Demi::WakeNode& A,const Demi::WakeNode& B)
{
    using namespace DEPaint;
    using Demi::Mix;
    // The compact crescent lives on the swept steel. Misses get no hit star.
    const float U=A.fade(),W=B.fade();
    const float T=A.age/A.life,S=B.age/B.life;
    const auto Dye=Stroke(B.move);
    const Tint Rim=Dye.edge,Hot(.926f,.006f,.016f),Glass(1,.101f,.072f);
    auto Path=[](const Demi::WakeNode& X,float Age,float Level)
    {
        const float Bend=Age*Age*(.91f-Level)*.25f;
        return Mix(X.inner,X.outer,Level+Bend)+X.wing*(Age*.057f);
    };
    const V L=Path(A,T,.866f),R=Path(B,S,.866f);
    auto Fold=[&](const Demi::WakeNode& N,float Age)
    {
        float Direction=(N.outer-N.inner).unit().z;
        float Crease=std::sin(Direction*22.39f+Age*5.18f)*std::sin(Direction*13.71f-Age*3.29f);
        return Path(N,Age,.368f+(.04f+.134f*Age)*Crease);
    };
    const V X0=Fold(A,T),X1=Fold(B,S);
    const V Y0=Path(A,T,1.036f),Y1=Path(B,S,1.036f);
    const Tint Ink(.061f,.00032f,.0031f);
    Silk.Quad(X0,X1,Y1,Y0,Alpha(Ink,0),Alpha(Ink,0),Alpha(Ink,W*.97f),Alpha(Ink,U*.97f));
    const V A0=Path(A,T,.556f),A1=Path(B,S,.556f);
    Silk.Quad(A0,A1,R,L,Alpha(Ink,U*.334f),Alpha(Ink,W*.334f),Alpha(Dye.base,W*.91f),Alpha(Dye.base,U*.91f));
    Light.Quad(X0,X1,R,L,Alpha(Rim,0),Alpha(Rim,0),Alpha(Rim,W*.329f),Alpha(Rim,U*.329f));
    Light.Quad(L,R,Y1,Y0,Alpha(Hot,.338f*U),Alpha(Hot,.338f*W),Alpha(Rim,.03f*W),Alpha(Rim,.03f*U));
    Light.Strip(L,R,.026f*U,.026f*W,Alpha(Glass,U),Alpha(Glass,W));
    Fire.Quad(X0,X1,Y1,Y0,Alpha(Rim,.05f*U),Alpha(Rim,.05f*W),Alpha(Hot,.423f*W),Alpha(Hot,.423f*U),58,1-T,1-S);
    auto Crest=[](const Demi::WakeNode& Q,float Age)
    {
        float Height=(Q.outer-Q.inner).unit().z;
        float Air=.53f+.47f*std::sin(Height*35.f-8.71f*Age);
        return Q.outer+Q.wing*(Age*.177f*Air)+Demi::Up*(Age*.284f)-Q.motion*(Air*.195f*Age);
    };
    const V E0=Crest(A,T),E1=Crest(B,S);
    Light.Strip(E0,E1,.016f*U,.016f*W,Alpha(Hot,.621f*U),Alpha(Hot,.621f*W));
    if(U>.22f&&std::sin(A.outer.z*22.1f+A.roll*.81f)>.636f)
    {
        const V Tail=E0-(B.outer-A.outer).unit()*(.04f+T*.26f);
        Light.Strip(Tail,E0,.001f,.012f*U,Alpha(Rim,0),Alpha(Glass,.697f*U));
    }
    for(int K=0;K<5;K++)
    {
        auto Thread=[&](const Demi::WakeNode& Q,float Age)
        {
            float Bend=std::sin(Age*8.2f+K*5.5f);
            return Path(Q,Age,.421f+.129f*K+.102f*Bend*Age)+Q.wing*((K-2.5f)*.052f*Age);
        };
        float Brilliance=(K%2?.398f:.172f);
        Light.Strip(Thread(A,T),Thread(B,S),.008f,.016f,Alpha(Hot,U*Brilliance),Alpha(Hot,W*Brilliance));
        if(K==1||K==3)
        {
            const V M=Thread(A,T),N=Thread(B,S);
            const V I=M-A.motion*(.285f*T)+A.wing*(T*.239f);
            const V J=N-B.motion*(.285f*S)+B.wing*(S*.239f);
            Fire.Quad(M,N,J,I,Alpha(Rim,.27f*U),Alpha(Rim,.27f*W),Alpha(Rim,0),Alpha(Rim,0),58,1-T,1-S);
        }
    }
}
