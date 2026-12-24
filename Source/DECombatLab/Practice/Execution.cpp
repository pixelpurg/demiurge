#include "Practice/Illumination.h"
#include "Studio/DESignatures.h"

namespace DEPlay
{
// The cut itself is painted by FallingEdge. Everything here is born only
// on a confirmed blade hit. All fragments share the event clock on replay.
void FLightshow::Verdict(const FResidue& E,V Contact,V Velocity,V Side)
{
    const bool Final=E.Info.empoweredBlow;
    const float Age=Now-E.Born;
    const float Life=Final?.704f:.543f;
    if(Age<0||Age>Life)return;
    const float Size=Final?1.34f:1.f;
    const float Cut=1-Ease(.021f,.186f,Age);
    const float Peak=1-Ease(.012f,.073f,Age);
    const float Scar=1-Ease(.089f,Final?.495f:.341f,Age);
    const auto S=DEPaint::Stroke(Action::HeroExecutioner);
    const Tint Lacquer(.361f,.001f,.01f),Coal(.059f,.001f,.004f),Cherry(1,.014f,.023f);
    const Tint Rim(1,.36f,.317f);
    const V Eye=P.View.toEye;
    V Down=(Velocity-Eye*Velocity.dot(Eye)).unit();
    if(Down.sq()<.09f)Down=-P.View.up;
    if(Down.dot(P.View.up)>.2f)Down=-Down;
    V Cross=Eye.cross(Down).unit();
    if(Cross.dot(Side)<0.f)Cross=-Cross;
    const V Bind=Contact+Eye*(.335f*Size);
    const int Hash=E.Hash;
    if(Cut>.001f)
    {
        P.Fire.Flare(Bind,.921f*Size,Alpha(S.edge,.438f*Cut),48);
        P.Fire.Flare(Bind,.419f*Size,Alpha(Cherry,.627f*Cut),49);
        P.Fire.Flare(Bind,.152f*Size,Alpha(Rim,.914f*Peak),49);
        Lights.Offer(Bind,S.edge,(8.22f*Cut+7.31f*Peak)*Size,3.16f*Size,Cut*5.2f);
    }
    if(Scar>.0001f)
    {
        // A pair of tapered red shards split across the struck surface.
        // The darker back is readable even when the lane is in full sun.
        for(int I=0;I<2;++I)
        {
            const float Sign=I==0?1.f:-1.f;
            const float Span=(I==0?1.464f:.935f)*Size*(.237f+Ease(0,.087f,Age)*.763f);
            V At=Bind+Down*Age*.414f;
            for(int J=0;J<9;++J)
            {
                const float U=float(J+1)/9.f;
                const float Thick=1.f-U;
                const float Flex=.087f*std::sin(U*2.85f+Age*.81f)+.026f*Random(Hash+I*29,J);
                V Next=Bind+Down*(Span*Sign*U+Age*.414f)+Cross*(Flex*U*Sign);
                const float W=Size*Thick*Scar;
                P.Silk.Strip(At,Next,.156f*W+.018f*Scar,.156f*W,Alpha(Coal,.92f*Scar),Alpha(Lacquer,.74f*Scar));
                P.Light.Strip(At,Next,.082f*W+.008f,.079f*W,Alpha(S.edge,.85f*Scar),Alpha(S.edge,.93f*Scar));
                P.Light.Strip(At,Next,.024f*W,.017f*W,Alpha(S.hot,Cut),Alpha(Cherry,Scar));
                if((J+I)%3==0)
                {
                    V Spur=Next+(Down*.78f*Sign+Cross*Sign*.6f)*W*.458f;
                    P.Fire.Strip(Next,Spur,.086f*W,.004f,Alpha(S.edge,Scar),Alpha(S.edge,0),58);
                }
                At=Next;
            }
        }
        // Under the real health threshold two shorter wing-like flukes
        // open out from the bind a beat after the descending edge.
        if(Final&&Age>.025f)
        {
            const float Burst=Ease(.025f,.105f,Age);
            for(float Sign:{-1.f,1.f})
            {
                V A=Bind;
                for(int J=1;J<=15;++J)
                {
                    const float U=float(J)/15.f;
                    const float T=U*Burst;
                    const float L=Scar*(1-U);
                    const V Q=Bind+Cross*(Sign*T*1.96f)+Down*(T*(1.12f-T*1.63f));
                    P.Silk.Strip(A,Q,L*.094f+.015f,L*.089f,Alpha(Coal,L),Alpha(Coal,L));
                    P.Light.Strip(A,Q,L*.052f+.013f,L*.047f,Alpha(Cherry,L),Alpha(S.edge,L));
                    if(J%4==1)P.Fire.Flare(Q,.18f*L,Alpha(S.hot,Cut),49);
                    A=Q;
                }
            }
        }
    }
    const int Count=(Final?31:21)+Quality*4;
    for(int I=0;I<Count;++I)
    {
        const int Key=Hash+71*I;
        const float Pick=Random(Key,1),SideSign=I%2?1.f:-1.f;
        const float T=Age-.037f*Random(Key);
        const float Duration=Life*(.412f+.583f*Random(Key,3));
        if(T<0.f||T>=Duration)continue;
        const float Energy=1-Ease(.034f,Duration,T);
        const V Direction=(Cross*(SideSign*(.412f+Pick))+Down*(Random(Key,5)*1.71f-.65f)+
                           Up*(Random(Key,6)*1.19f-.34f)+Eye*(.117f+Random(Key,7)*.68f)).unit();
        const float Speed=(5.4f+13.71f*Pick)*Size;
        const float Drag=std::exp(-5.49f*T);
        V Tip=Contact+Direction*((1.f-Drag)*Speed/5.49f)+Up*(T*(1.08f-9.1f*T));
        V Delta=Direction*(Drag*Speed)+Up*(1.08f-18.2f*T);
        const float Floor=Land.level(Tip)+.026f;
        if(Tip.z<Floor)
        {
            Tip.z=Floor+(Floor-Tip.z)*.158f;
            Delta.z*=-.219f;
        }
        V Root=Tip-Delta*(.036f+.019f*Pick);
        const float R=Energy*(.009f+Pick*.024f);
        P.Silk.Strip(Root,Tip,.004f,R*1.88f,Alpha(Coal,0),Alpha(Lacquer,.98f*Energy));
        P.Light.Strip(Root,Tip,.003f,R,Alpha(S.edge,.041f),Alpha(I%5?Cherry:S.hot,Energy));
        if(I%3==0)
        {
            P.Fire.Flare(Tip,.105f*Energy,Alpha(S.edge,.78f*Energy),49);
            V Shard=(Down*std::cos(I+51*T)+Cross*std::sin(I+51*T)).unit();
            P.Steel.Facet(Tip,Shard*(R*2.37f),Eye*R*.73f,R*.548f,Tint(.224f,.055f,.026f));
        }
    }
    // A small roll of oxide, swept in the direction of travel. No pool,
    // warning mark or persistent damage is implied by the mark.
    if(Quality>0)
    {
        for(int I=0;I<5;++I)
        {
            float T=Ramp(.015f*I,Life-.067f*I,Age);
            if(T>=1||T<=0)continue;
            const float D=Random(Hash,I)-.5f;
            V AshAt=Contact+Down*(T*.812f)+Side*(D*T*3.3f)+Up*(T*T*.96f);
            P.Cloud.Flare(AshAt,(.32f+.556f*T)*Size,Alpha(I%2?Lacquer:Coal,.488f*std::sin(T*Pi)),32+int(T*15.9f),D*7,.64f);
        }
    }
}
}
