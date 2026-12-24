#include "Practice/Illumination.h"
#include "Studio/DESignatures.h"
namespace DEPlay
{
// A short hot core holds still at the joint. The broken halo can travel,
// but neither changes the range or the lifetime of the flight.
void FLightshow::ArcFlash(V At,V End,int Seed,float Intensity,float Width)
{
    const V Span=End-At;
    const float Distance=Span.len();
    if(Intensity<.018f||Distance<.044f)return;
    const V Along=Span.unit();
    V Side=Along.cross(P.View.toEye).unit();
    if(Side.sq()<.001f)Side=P.View.right;
    const V Rise=Along.cross(Side);
    const int Nodes=FMath::Clamp(int(6+Distance*4.f),7,34);
    const float Life=Now*19.2f;
    const int Frame=int(Life);
    const float Blur=Ease(.33f,1,Cycle(Life));
    auto Bias=[&](int Key,int L)
    {
        return Mix(Random(Key+Frame*439,L),Random(Key+(Frame+1)*439,L),Blur)-.5f;
    };
    V Last=At;
    for(int I=1;I<=Nodes;I++)
    {
        const float Q=float(I)/Nodes;
        const int Key=Seed+I*283;
        float Scale=I==Nodes?0:std::sin(Pi*Q)*(.125f+.064f*Distance);
        V X=At+Span*Q+(Side*Bias(Key,3)+Rise*(Bias(Key,4)*.583f))*Scale;
        const float White=(.875f+.214f*Bias(Key,1))*Intensity;
        P.Silk.Strip(Last,X,Width*3.1f,Width*3.4f,Alpha(Tint(.004f,.026f,.147f),.43f*White),Alpha(Frost,.28f*White));
        P.Fire.Strip(Last,X,Width*6.4f,Width*6.1f,Alpha(Ice,.28f*Intensity),Alpha(Frost,.24f*Intensity),58);
        P.Light.Line(Last,X,Width*1.48f,Alpha(Ice,.81f*White));
        P.Light.Line(Last,X,Width*.44f,Alpha(Tint(.81f,.981f,1.f),White));
        if(I%4==2&&I<Nodes-1)
        {
            V Joint=X+Side*Bias(Key,5)*(.211f+Scale)+Along*.173f;
            V Fork=Joint+Along*.14f+Rise*Bias(Key,6)*.214f;
            P.Light.Strip(X,Joint,Width*.71f,Width*.331f,Alpha(Moon,White*.76f),Alpha(Ice,White*.67f));
            P.Light.Strip(Joint,Fork,Width*.34f,.002f,Alpha(Ice,White*.67f),Alpha(Frost,0));
        }
        Last=X;
    }
}

void FLightshow::ForgedContact(const FResidue& E,V At,V Along,V Across)
{
    const auto A=E.Info.move;
    const bool Guard=E.Info.what==Signal::Deflect;
    const bool Fist=A==Action::HeroPummel;
    const bool Hook=A==Action::HeroChainHook;
    const bool Hammer=A==Action::HeroStormHammer;
    const bool Rush=A==Action::HeroCharge||A==Action::HartHartCharge;
    const bool Pair=A==Action::HeroCrosscut;
    const bool Sword=Basic(A)||Pair||A==Action::HeroReapingCircle;
    const bool Boss=E.Info.from==King&&E.Info.scale>2.f;
    const bool Ray=A==Action::HartJudgement;
    if(!Fist&&!Hook&&!Hammer&&!Rush&&!Sword&&!Guard&&!Ray&&!(E.Info.from==King&&Ordinary(A)))return;
    const float T=Now-E.Born;
    const int Seed=E.Hash;
    const float Level=(Rush||Ray)?.95f:Guard?.86f:Basic(A)?.55f:Fist?.65f:Hook?.688f:.794f;
    const float Blast=1-Ease(.018f,Rush?.16f:Guard?.116f:.091f,T);
    const auto Style=DEPaint::Stroke(Guard?Action::HeroBrace:A,E.Info.pass);
    const Tint Heat=Hammer?Ice:Guard?Moon:Ray?Orchid:Style.edge;
    const Tint Edge=Style.hot;
    const V Warm=At+P.View.toEye*(Boss?.432f:.177f);
    if(Blast>.003f)
    {
        const float Angle=std::atan2(Across.dot(P.View.up),Across.dot(P.View.right));
        P.Fire.Flare(Warm,(Guard?.424f:.67f)*Level,Alpha(Heat,Blast*(Guard?.304f:.428f)),48);
        P.Fire.Flare(Warm,(Guard?.139f:.22f)*Level,Alpha(Edge,Blast*.668f),49);
        P.Fire.Flare(Warm,1.18f*Level,Alpha(Edge,Blast*.856f),50,Angle,.183f);
        P.Fire.Flare(Warm,.894f*Level,Alpha(Heat,Blast*.763f),50,Angle+1.52f,.151f);
        Lights.Offer(At+Up*.18f,Heat,11.4f*Level*Blast,Level*3.096f,4.16f*Blast);
    }
    if(Hammer&&T<.477f)
    {
        // Let two current paths run down the target after the initial
        // contact. The throw remains at its recorded impact coordinate.
        const float Hot=1-Ease(.036f,.348f,T);
        const float Withdraw=Ease(.029f,.176f,T);
        const float Live=Ease(.009f,.068f,T)*(1-Ease(.244f,.477f,T));
        const V Path=Warm-E.Socket;
        V Incoming=Path.unit();
        if(Incoming.sq()<.01f)Incoming=Along;
        ArcFlash(Mix(E.Socket,Warm,Withdraw),Warm,Seed,Hot,.026f);
        for(int I=0;I<2+Quality;I++)
        {
            const int Key=Seed+I*71;
            const float Sign=I%2?1.f:-1.f;
            const float Q=Ease(.014f*I,.099f+.028f*I,T);
            const float Out=I<2?1.f:.48f;
            const float W=.85f+.127f*std::sin(32*T+I);
            const V Side=P.View.right*Sign;
            const V Joint=Warm+Side*(Out*(.326f+.422f*Random(Key)))+Up*(I<2?.389f:-.39f);
            const V Tail=Ground(Warm+Side*(Out*(.62f+.618f*Random(Key,3)))-Incoming*(.13f+.545f*Random(Key,2)),.081f);
            const V Knot=Mix(Warm,Joint,Ease(0,.62f,Q));
            const V End=Mix(Joint,Tail,Ease(.412f,.94f,Q));
            const V Slip=Mix(Knot,End,Ease(.235f,.417f,T));
            ArcFlash(Mix(Warm,Knot,Ease(.161f,.301f,T)),Knot,Key,Hot*W,.018f);
            if(Q>.413f)ArcFlash(Slip,End,Key+43,Live*W,.019f);
            if(Q>.894f)
            {
                V Branch=Ground(Tail+Side*.46f-Incoming*.661f,.056f);
                ArcFlash(End,Branch,Key+132,Live*.73f,.011f);
                P.Fire.Brush(Tail,Side*.48f,Side.right()*.74f,Alpha(Frost,.55f*Live),49);
                P.Fire.Flare(End,.162f,Alpha(Moon,.52f*Live),49);
            }
        }
        Lights.Offer(Warm,Ice,8.76f*Hot+Live*1.12f,2.63f,2.4f*Hot);
    }
    // The second pass alone tears across the fading wake of the first.
    // Both diagonal flares are born on the actual target, never on a miss.
    if(Pair&&E.Info.pass>0&&(E.Info.detail&Demi::Linked)&&T<.228f)
    {
        const float Length=.473f+1.126f*Ease(.0f,.162f,T);
        const float Glow=1.f-Ease(.029f,.176f,T);
        for(float Side:{-1.f,1.f})
        {
            const V Arm=(P.View.right*Side+P.View.up*.83f).unit();
            for(float Flip:{-1.f,1.f})
            {
                V D=Arm*(Length*Flip);
                Tint Accent=Side>0?Tint(.083f,.729f,1):Tint(.161f,.086f,1);
                P.Silk.Strip(Warm,Warm+D,.118f,.004f,Alpha(Style.base,Glow*.81f),Alpha(Style.base,0));
                P.Fire.Strip(Warm,Warm+D,.172f,.003f,Alpha(Accent,Glow*.733f),Alpha(Accent,0),58);
                P.Light.Strip(Warm,Warm+D,.034f,.002f,Alpha(Edge,Glow),Alpha(Accent,Glow*.378f));
            }
        }
    }
    const int Count=(Rush?31:Guard?26:Basic(A)?9:Fist?10:16)+Quality*2;
    const V Normal=E.Info.normal.sq()>.001f?E.Info.normal.unit():-Along;
    for(int I=0;I<Count;I++)
    {
        const int Key=Seed+I*173;
        const float Time=T-.036f*Random(Key);
        const float Life=(.171f+.333f*Random(Key,1))*(Basic(A)?.75f:1.f);
        if(Time<0||Time>=Life)continue;
        float Q=Time/Life;
        float Curve=Random(Key,3);
        const float Yaw=2.399963f*I;
        V Radial=P.View.right*std::cos(Yaw)+P.View.up*std::sin(Yaw);
        V Dir=(Radial*(Rush||Hammer?1.f:.5f)+Along*(Guard?-.42f:.36f)+
               Across*((2.f*Curve-1.f)*(Rush?.49f:.82f))+Up*(.82f*Random(Key,2)-.24f)-
               Normal*(Guard?.45f:.11f)).unit();
        const float Speed=(8.5f+17.f*Curve)*Level;
        float Air=std::exp(-5.f*Time);
        V Head=At+Dir*(Speed*(1-Air)*.2f)+Up*(Time*(1.2f-10.8f*Time));
        const float Floor=Land.level(Head);
        float HeatOut=1-Ease(.135f,1.f,Q);
        if(Head.z<Floor)
        {
            Head.z=Floor+.021f+(Floor-Head.z)*.119f;
            HeatOut*=.56f;
        }
        V Trail=Head-Dir*(Speed*Air*(.024f+.026f*Random(Key,5)));
        float W=Level*HeatOut*(.009f+.021f*Curve);
        P.Light.Strip(Trail,Head,.002f,W,Alpha(Heat,0),Alpha(Edge,HeatOut));
        if(I%2==0)P.Fire.Flare(Head,W*4.57f,Alpha(Heat,HeatOut*.81f),49);
    }
    if(Rush&&T<.44f)Spray(Ground(At),T,.44f,Seed+101,Ash);
}
}
