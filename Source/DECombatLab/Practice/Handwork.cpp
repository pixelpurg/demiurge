#include "Motion/Handwork.h"
#include "Practice/Illumination.h"

namespace DEPlay
{
namespace
{
const Tint Iron(.096f,.138f,.175f),Black(.018f,.022f,.029f),Silver(.65f,.743f,.796f),
    Brass(.827f,.44f,.101f),Ochre(.335f,.141f,.043f),GripHide(.092f,.039f,.017f);

// Eight-sided bevels let metal catch the key light independently of the trailing sparks.
struct FSmith
{
    ADELightPaint& P;
    void Lathe(V A,V B,V Right,V Forward,float R,float S,Tint Near,Tint Far,int N=8)
    {
        V X=Right;
        for(int I=1;I<=N;++I)
        {
            const float T=Tau*float(I)/N;
            V Y=Right*std::cos(T)+Forward*std::sin(T);
            P.Steel.Quad(A+X*R,A+Y*R,B+Y*S,B+X*S,Near,Near,Far,Far);
            X=Y;
        }
    }
    void Hammer(const Flight::FrameOfIron& Frame,float Size,float Heat)
    {
        const V C=Frame.center;
        const V U=Frame.handle*Size,D=Frame.along*Size,S=Frame.across*Size;
        const V Base=C-U*.453f;
        Lathe(Base,C,D,S,.032f,.039f,GripHide,Ochre);
        Lathe(Base-U*.03f,Base+U*.009f,D,S,0,.052f,Iron,Brass);
        Lathe(Base+U*.009f,Base+U*.045f,D,S,.052f,.035f,Brass,Black);
        for(int I=0;I<5;I++)
        {
            V At=Base+U*(.073f+.051f*I);
            Lathe(At,At+U*.012f,D,S,.038f,.036f,I==4?Brass:Black,I==4?Gold:Ochre);
        }
        Lathe(C-U*.161f,C-U*.114f,D,S,.057f,.095f,Brass,Silver);
        Lathe(C-U*.114f,C+U*.147f,D,S,.097f,.069f,Iron,Silver);
        Lathe(C+U*.147f,C+U*.187f,D,S,.071f,0,Brass,Wheat);
        for(float Sign:{-1.f,1.f})
        {
            const V Vane=D*Sign;
            // A broad hollow cheek between a gilt ferrule and the hardened striking face.
            Lathe(C,C+Vane*.087f,S,U,.129f,.146f,Iron,Iron);
            Lathe(C+Vane*.087f,C+Vane*.112f,S,U,.148f,.148f,Gold,Brass);
            Lathe(C+Vane*.112f,C+Vane*.148f,S,U,.136f,.115f,Black,Silver);
            Lathe(C+Vane*.148f,C+Vane*.212f,S,U,.115f,.153f,Iron,Iron);
            Lathe(C+Vane*.212f,C+Vane*.235f,S,U,.155f,.17f,Brass,Wheat);
            Lathe(C+Vane*.235f,C+Vane*.262f,S,U,.17f,.146f,Silver,Iron);
            Lathe(C+Vane*.262f,C+Vane*.265f,S,U,.146f,.115f,Iron,Silver);
            Lathe(C+Vane*.265f,C+Vane*.266f,S,U,.115f,.057f,Silver,Iron);
            Lathe(C+Vane*.266f,C+Vane*.277f,S,U,.057f,0,Gold,Brass);
            const V FacePlate=C+Vane*.268f;
            for(int I=0;I<8;++I)
            {
                const float Angle=I*Pi*.25f;
                V Tooth=S*std::cos(Angle)+U*std::sin(Angle);
                V Tangent=U*std::cos(Angle)-S*std::sin(Angle);
                P.Steel.Facet(FacePlate+Tooth*.085f,Tooth*.045f,Tangent*(.019f*Sign),.008f*Size,Brass);
            }
            V Boss=C+S*(.131f*Sign);
            P.Steel.Facet(Boss,U*.142f,D*(.096f*Sign),.042f*Size,Brass);
            Boss+=S*(.034f*Sign);
            P.Steel.Facet(Boss,U*.079f,D*(.054f*Sign),.035f*Size,Frost);
            P.Light.Facet(Boss+S*(.014f*Sign),U*.072f,D*(.049f*Sign),.036f*Size,Alpha(Ice,.95f*Heat));
            P.Fire.Flare(Boss+S*(.048f*Sign),Size*.156f,Alpha(Moon,.68f*Heat),50);
            P.Fire.Flare(C+Vane*.245f,Size*.143f,Alpha(Ice,.69f*Heat),52,Sign*.32f);
        }
    }
    void Claw(V Tip,V Aim,float Size,float Turn)
    {
        V Side=Aim.flat().right().unit(),Lift=Aim.cross(Side);
        if(Side.sq()<.1f){Side={1,0,0};Lift=Aim.cross(Side);}
        Side*=Size;Lift*=Size;
        V Axis=Aim*Size,Hub=Tip-Axis*.147f,Collar=Tip-Axis*.201f;
        Lathe(Tip-Axis*.281f,Collar,Side,Lift,.014f,.044f,Black,Brass);
        Lathe(Collar,Hub,Side,Lift,.061f,.064f,Gold,Ochre);
        Lathe(Hub,Tip-Axis*.065f,Side,Lift,.059f,.042f,Iron,Silver);
        Lathe(Tip-Axis*.065f,Tip,Side,Lift,.044f,0,Gold,Wheat);
        for(int I=0;I<3;I++)
        {
            const float T=Turn+Tau*float(I)/3.f;
            V Radial=Side*std::cos(T)+Lift*std::sin(T);
            V Tangent=Lift*std::cos(T)-Side*std::sin(T);
            V Point=Hub;
            V Plane=Radial;
            float Thick=.038f;
            for(int J=1;J<=8;++J)
            {
                float Q=J*.125f,R=Q*Pi*1.22f;
                V Next=Hub+Radial*(.099f*(1.f-std::cos(R)))+Axis*(.126f*std::sin(R));
                V Width=Radial*std::cos(R)-Axis*std::sin(R);
                float R2=(.036f+.016f*std::sin(Pi*Q))*(1-Ease(.585f,1,Q));
                for(float Sign:{-1.f,1.f})
                {
                    Tint Highlight=J<5?Silver:Wheat;
                    Tint Bevel=J<5?Black:Brass;
                    const V A=Point+Tangent*(Sign*Thick*.65f),B=Next+Tangent*(Sign*R2*.65f);
                    P.Steel.Quad(A,B,Next+Width*R2,Point+Plane*Thick,Bevel,Bevel,Highlight,Highlight);
                    P.Steel.Quad(A,B,Next-Width*R2,Point-Plane*Thick,Iron,Iron,Silver,Silver);
                }
                Point=Next;Thick=R2;Plane=Width;
            }
            P.Fire.Flare(Point,.095f*Size,Alpha(Gold,.67f),51,T);
        }
    }
    void Cable(V Start,V End,float Tight)
    {
        // Advance links from the claw. The glove takes up the partial link during the pull.
        const V Span=Start-End;
        const float Distance=Span.len();
        if(Distance<.071f)return;
        const V Axis=Span/Distance;
        V Side=Axis.cross(Up).unit();
        if(Side.sq()<.1f)Side={1,0,0};
        const V Rise=Side.cross(Axis);
        const float Slack=Mix(.236f,.023f,Tight)*Ease(.22f,1.79f,Distance);
        const float Phase=P.View.time*21.81f;
        const int Count=FMath::Min(106,FMath::CeilToInt(Distance/.121f));
        V A=End;
        for(int I=0;I<Count;++I)
        {
            float U=Sat((I+1)*.121f/Distance);
            const float Travel=Phase-U*Distance*3.74f;
            const float Bow=std::sin(Pi*U)*(.013f+.089f*(1.f-Tight));
            const V B=Flight::bow(End,Span,U,Slack)+(Side*std::sin(Travel)+Rise*std::cos(Travel))*Bow;
            const V D=B-A;
            if(D.sq()<.00005f)break;
            const float Yaw=(I&1?1.326f:-.245f)+.433f*std::sin(4.32f*U);
            const V Normal=Side*std::cos(Yaw)+Rise*std::sin(Yaw);
            const V Broad=Normal*.067f;
            const V Out=A-D*.106f,In=B+D*.106f;
            P.Silk.Strip(Out,In,.064f,.061f,Alpha(Black,.74f),Alpha(Black,.79f));
            // Alternating highlights travel toward the point as the links
            // pay out, rather than drawing a second straight energy line.
            const float Sheen=.5f+.49f*std::cos(U*13.31f-Phase*1.653f);
            P.Fire.Flare(B,.103f,Alpha(Brass,.067f+.279f*Sheen),49);
            for(float Sign:{-1.f,1.f})
            {
                V Left=Out+D*.211f+Broad*Sign,Right=In-D*.211f+Broad*Sign;
                Tint Tone=(I%4==0)?Brass:Iron;
                Tint Glint=Sign>0?(I%4==0?Wheat:Silver):Tone;
                P.Steel.Strip(Out,Left,.015f,.016f,Black,Tone);
                P.Steel.Strip(Left,Right,.025f,.025f,Tone,Glint);
                P.Steel.Strip(Right,In,.016f,.014f,Glint,Black);
                if(Sign>0)
                {
                    float Gleam=Ease(.3f,.99f,std::cos(Travel*.62f));
                    P.Light.Line(Left,Right,.019f,Alpha(I%4==0?Gold:Moon,.308f+.64f*Gleam));
                    if(Gleam>.86f&&I%5==2)P.Fire.Flare(Right,.155f,Alpha(Wheat,Gleam*.79f),50,Yaw);
                    P.HiddenEdge.Strip(Left,Right,.019f,.022f,Alpha(Moon,.37f),Alpha(Wheat,Gleam*.563f));
                }
            }
            A=B;
        }
    }
};
V ThrowPalm(const Fight& B)
{
    const Fighter& H=B.hero();
    if(H.busy(Action::HeroChainHook)||H.busy(Action::HeroStormHammer))
        return H.motion().pose(B.book,1.f).offhand;
    // A late latch may outlive the original cast. Fall back to the gauntlet
    // side of the chest instead of tying the chain to a second attack's edge.
    return H.at()+H.dir()*.349f-H.dir().right()*.214f+Up*1.175f;
}
}

void FLightshow::LastChain(V Wrist,V Horn)
{
    const auto& Word=B.finale;
    float T=Word.poseTime();
    if(T<LastWord::Cast-.102f||T>=.937f)return;
    const float Launch=Ramp(LastWord::Cast,LastWord::Catch,T);
    const float Back=Ease(.789f,.937f,T);
    const float Pull=Ease(LastWord::Catch-.092f,LastWord::Catch,T);
    const V Aim=(Horn-Wrist).unit();
    const V Latch=Mix(Wrist+Aim*.24f,Horn,Launch*(1-Back))+Up*(.361f*Launch*(1-Launch));
    FSmith Forge{P};
    const float Size=Ease(.133f,.238f,T)*(1-Back);
    Forge.Claw(Latch,Aim,Size*1.39f,.712f+Pull*1.27f);
    Forge.Cable(Wrist,Latch-Aim*(.264f*Size),Pull*(1-Back));
    const float Bind=Ease(.418f,.46f,T)*(1-Ease(.477f,.747f,T));
    if(Bind>0)
    {
        Glisten(Horn,.944f,Bind,Wheat);
        Lights.Offer(Horn,Gold,6.39f*Bind,2.1f,2.84f*Bind);
        if(T>LastWord::Catch)Hail(Horn,-Aim,T-LastWord::Catch,16,731,6.4f,Honey);
    }
}
void FLightshow::ReadyRelic()
{
    const bool Hook=H.busy(Action::HeroChainHook);
    if((!Hook&&!H.busy(Action::HeroStormHammer))||H.act.released||H.act.clock<.12f)return;
    const float Time=H.act.clock,Through=B.book.time(H.act.action).open;
    const float Size=Ease(.12f,.167f,Time);
    if(Size<.003f)return;
    const V A=ThrowPalm(B);
    const float Power=Ease(.12f,Through,Time);
    FSmith Forge{P};
    V Head;
    if(Hook)
    {
        Head=A+H.dir()*(Flight::Claw*Size);
        Forge.Claw(Head,H.dir(),Size,(Time-Through)*6.24f);
    }
    else
    {
        const auto Frame=Flight::drawn(A,H.dir(),(std::max)(0.f,Through-Time),Size);
        Head=Frame.center;
        Forge.Hammer(Frame,Size,Power);
    }
    const Tint Dye=Hook?Gold:Ice;
    if(!Hook)
    {
        ArcFlash(A,Head+H.dir().right()*.207f,H.act.id,Power,.017f);
        Glisten(Head,.372f,.82f*Power,Moon);
    }
    P.Fire.Flare(A,.233f,Alpha(Dye,3.f*Size*(1.f-Size)),50);
    P.Fire.Flare(Head,.212f,Alpha(Dye,.223f*Power),48);
    Lights.Offer(Head,Dye,2.1f*Power,.86f,.42f);
}

void FLightshow::Reel(const Fighter& F)
{
    const V Palm=ThrowPalm(B);
    const auto Body=F.motion().target(B.book,1.f);
    const V Mark=Mix(Body.low,Body.high,F.wolf()?.694f:.794f);
    const V PullDir=(Mark-Palm).unit();
    const V Catch=Mark-PullDir*(Body.radius*.69f);
    const float Size=Ease(0,.035f,F.pull);
    if(Size<.001f)return;
    FSmith Forge{P};
    Forge.Claw(Catch,PullDir,Size,.407f);
    Forge.Cable(Palm,Catch-PullDir*(.245f*Size),1.f);
    // The dragged heel tears a furrow, even when the front of the
    // coat hides the hook in the player view.
    const V Drag=Toward(F.at(),Palm);
    for(int I=0;I<9;I++)
    {
        float R=Cycle(Random(F.id*113+I)+Now*2.59f);
        const V Toe=Ground(F.at()-Drag*(.26f+1.57f*R)+Drag.right()*((I%2?1.f:-1.f)*(.11f+R*.447f)),
                           .083f+.41f*R*R);
        P.Cloud.Flare(Toe,.31f+.49f*R,Alpha(Tint(.459f,.312f,.163f),.579f*(1-R)*Size),32+int(R*15),I*.432f,.83f);
        P.Steel.Facet(Toe+Up*(R*(1-R)),Drag*.069f,Drag.right()*.042f,.031f,Flint);
    }
    P.Fire.Flare(Catch-PullDir*.12f,.189f,Alpha(Gold,Size*.56f),52,.4f);
}

void FLightshow::Projectile(const Hazard& Z)
{
    const V C=Z.at;
    FSmith Forge{P};
    if(Z.kind==Risk::Hook)
    {
        const V Direction=Mix(H.dir(),(C-Z.was).unit(),Ease(0,.046f,Z.age)).unit();
        Forge.Claw(C,Direction,1.f,Z.age*6.24f);
        Forge.Cable(ThrowPalm(B),C-Direction*.245f,Ease(0,.154f,Z.age));
        P.Fire.Flare(C,.268f,Alpha(Gold,.751f),52,Z.age*6.24f);
        const V Upwind=Direction.cross(P.View.toEye).unit();
        for(float S:{-1.f,1.f})
        {
            const V Spur=C+Upwind*(.153f*S)-Direction*.191f;
            const V Tail=Spur+Upwind*(.081f*S)-Direction*.646f;
            P.Light.Strip(Spur,Tail,.021f,.001f,Alpha(Moon,.775f),Alpha(Ice,0));
        }
        P.Light.Strip(C-Direction*.48f,C-Direction*.061f,.011f,.04f,Alpha(Ember,0),Alpha(Wheat,.744f));
        return;
    }
    // Trace both shoulders of the spinning head through the same arc used for contact.
    const float Rise=Gap(Z.origin,Z.target)*.048f;
    const V Along=Mix(H.dir(),Z.heading,Ease(0,.057f,Z.age)).unit();
    auto Current=Flight::tumbling(C,Along,Z.age);
    Forge.Hammer(Current,1.f,1.f);
    const V HeadAxis=Current.along;
    const int N=Quality==0?5:11;
    const float Duration=FMath::Min(Z.age,.097f);
    const V Spark=C-Z.heading*(Duration*Z.speed);
    for(int I=1;I<=N;++I)
    {
        float U=float(I)/N,T=Z.age-U*Duration,Q=Sat(T/Z.end);
        V Trail=Mix(Z.origin,Z.target,Q)+Up*Rule::Arch(Q,Rise);
        auto Previous=Flight::tumbling(Trail,Z.heading,T);
        for(float Sign:{-1.f,1.f})
        {
            V Start=Current.center+Current.along*(.218f*Sign);
            V End=Previous.center+Previous.along*(.218f*Sign);
            float Glow=Sign>0?.612f:.428f;
            Tint Dye=Sign>0?Ice:Frost;
            P.HiddenEdge.Strip(Start,End,.036f,.034f,Alpha(Dye,.657f*(1-U)),Alpha(Dye,.568f*(1-U)));
            P.Fire.Strip(Start,End,.157f,.112f,Alpha(Frost,.486f*(1-U)),Alpha(Ice,.414f*(1-U)),58);
            P.Light.Strip(Start,End,.043f*(1.f-U)+.011f,.032f*(1.f-U)+.011f,
                Alpha(Dye,Glow*(1.f-U+1.f/N)),Alpha(Dye,Glow*(1.f-U)));
        }
        Current=Previous;
    }
    P.Fire.Strip(Spark,C,.014f,.127f,Alpha(Ice,0),Alpha(Moon,.335f),59);
    const float Tail=FMath::Min(.146f,Z.age);
    float Lead=Sat((Z.age-Tail)/Z.end);
    ArcFlash(Mix(Z.origin,Z.target,Lead)+Up*Rule::Arch(Lead,Rise),C,Z.id,.981f,.033f);
    P.Fire.Flare(C,.37f,Alpha(Moon,.499f),52,Z.age*7.12f);
    Glisten(C,.31f,.86f,Ice);
    P.HiddenEdge.Strip(C-HeadAxis*.211f,C+HeadAxis*.211f,.039f,.052f,Alpha(Ice,.841f),Alpha(Moon,.782f));
    Lights.Offer(C,Ice,6.37f,1.76f,.94f);
}
}
