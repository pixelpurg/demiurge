#include "Practice/Illumination.h"

namespace DEPlay
{
// Launch debris keeps its world-space footprint, even if the rush is
// interrupted. The kick and the shoulder collision are separate events.
void FLightshow::DriveOff(const FResidue& E)
{
    const float T=Now-E.Born-.022f;
    if(T<0||T>=.62f)return;
    const V Forward=E.Info.normal.flat().unit(),Side=Forward.right();
    const V Origin=Ground(E.Info.at);
    for(int I=0;I<12+Quality*4;++I)
    {
        const int Seed=E.Hash+I*107;
        const float R=Random(Seed,6);
        float U=Sat(T/(.27f+.32f*R));
        if(U>=1)continue;
        const V Out=Side*((I%2?-1.f:1.f)*(.23f+.78f*Random(Seed,1)))-Forward*(.23f+1.03f*R);
        const V Base=Ground(Origin+Out*(.12f+1.38f*U-.52f*U*U));
        const V Spot=Base+Up*(U*(1-U)*(.79f+1.77f*Random(Seed,2)));
        const float FadeOut=1-Ease(.41f,1,U);
        if(I%3==0)
        {
            P.Cloud.Flare(Base+Up*(.074f+.37f*U),.184f+.59f*U,Alpha(Tint(.372f,.28f,.20f),.81f*FadeOut),
                          32+int(15*U),I*1.498f+U*.741f,.81f);
        }
        const V Twist=Side*std::cos(U*9.76f+I)+Up*std::sin(U*9.76f+I);
        const float Size=(.032f+R*.048f)*FadeOut;
        P.Steel.Facet(Spot,Out*Size,Twist*(Size*.64f),Size*.48f,I%4?Flint:Tint(.324f,.35f,.043f));
        if(I%4==0)P.Light.Strip(Spot,Spot+Out*Size,.012f,.002f,Alpha(Honey,FadeOut),Alpha(Wheat,0));
    }
}

void FLightshow::Sunlance()
{
    const auto& Attack=H.act;
    const auto& Clock=B.book.time(Attack.action);
    if(Attack.hit||Attack.halted||Attack.clock>Clock.stepOut+.045f)return;
    const float U=Ramp(Clock.stepIn,Clock.stepOut,Attack.clock);
    const float Reach=Gap(Attack.origin,H.at());
    const float Power=Ease(Clock.stepIn-.088f,Clock.stepIn+.063f,Attack.clock)*(1-Ease(.88f,1.f,U));
    if(Power<.003f)return;
    const V Forward=Toward(Attack.origin,H.at(),Attack.heading);
    const V Side=Forward.right();
    const auto Pose=H.motion().pose(B.book,1);
    const V Shoulder=Pose.shoulder;
    const V Nose=Shoulder+Forward*(.113f+.217f*Power)+Up*.027f;
    const float Length=FMath::Min(Reach+.22f,3.54f);
    const float Phase=Attack.clock*18.35f;
    const Tint Blue(.021f,.28f,.945f),Bronze(1.f,.306f,.028f),Ivory(1.f,.907f,.691f);
    // The leading point is attached to the animated pauldron. Split
    // gold vanes peel open behind it, leaving the face and cloak legible.
    for(float S:{-1.f,1.f})
    {
        const V Out=Side*S;
        V Old=Nose,Inside=Nose,Jet=Nose;
        const int Pieces=Quality?15:10;
        for(int I=1;I<=Pieces;++I)
        {
            const float V0=float(I)/Pieces;
            const float Curve=std::sin(3.38f*V0);
            const float Bend=.035f*std::sin(Phase-4.8f*V0+S)*V0;
            const float Spread=(.62f*Curve+.94f*V0+Bend)*Power;
            const float D=V0*Length;
            const V Center=Nose-Forward*D+Up*((.116f*Curve-.153f*V0)*Power);
            const V Rim=Center+Out*Spread;
            const V Inner=Center+Out*(Spread*(.31f+.54f*V0))-Up*(.263f*Curve);
            const float A=Power*(1-Ease(.085f,.927f,V0));
            const float OldA=Power*(1-Ease(.085f,.927f,V0-1.f/Pieces));
            P.Silk.Quad(Old,Rim,Inner,Inside,Alpha(Bronze,.72f*OldA),Alpha(Gold,.69f*A),
                        Alpha(Flint,0),Alpha(Flint,0));
            P.Fire.Strip(Old,Rim,.16f*OldA,.154f*A,Alpha(Gold,OldA*.73f),Alpha(Bronze,A*.69f),58);
            P.Light.Strip(Old,Rim,.041f*OldA,.041f*A,Alpha(Ivory,OldA),Alpha(Wheat,A));
            P.Light.Strip(Inside,Inner,.014f*OldA,.016f*A,Alpha(Gold,.87f*OldA),Alpha(Ivory,A));
            const float Drape=Ease(0,.31f,V0);
            const float Draft=Drape*(1-Ease(.51f,1,V0))*Power;
            const float Flutter=std::sin(Phase*1.075f-8.21f*V0+S*.97f);
            const V Wisp=Center+Out*(Drape*(.255f+.12f*Flutter+.246f*V0))+
                         Up*((.17f+.22f*Flutter)*Drape);
            P.Fire.Strip(Jet,Wisp,.115f,.135f,Alpha(Blue,Draft*.66f),Alpha(Ice,Draft*.37f),58);
            P.Light.Strip(Jet,Wisp,.025f*Draft,.032f*Draft,Alpha(Ice,Draft),Alpha(Moon,Draft));
            Jet=Wisp;Old=Rim;Inside=Inner;
        }
    }
    // Chips kicked out of two rolling heels stay in the traveled lane.
    const int Chips=18+Quality*4;
    for(int I=0;I<Chips;++I)
    {
        const int Seed=Attack.id*89+I*53;
        const float R=Random(Seed),Wind=Random(Seed,1);
        const float At=.03f+FMath::Max(.31f,Attack.reach*2.f/Chips)*(I/2)+R*.16f;
        const float Age=(Reach-At)/16.8f;
        if(Age<=0||Age>.381f)continue;
        const float S=I%2?1.f:-1.f;
        const float Q=Age/.381f;
        const float Hot=(1-Ease(.21f,.997f,Q))*Power;
        V Base=Ground(Attack.origin+Forward*At+Side*(S*(.14f+Age*(1.75f+2.03f*Wind))));
        V Speck=Base+Up*(Age*((2.1f+R*2.9f)-Age*5.f));
        V Spin=Up*std::sin(Phase+I)+Side*std::cos(Phase+I);
        float Size=(.056f+.061f*Wind)*Hot;
        P.Steel.Facet(Speck,Spin*Size,Forward*Size*.53f,Size*.27f,I%3?Tint(.24f,.191f,.078f):Tint(.181f,.274f,.046f));
        P.Cloud.Flare(Base+Up*(.128f+.33f*Q),.264f+.53f*Q,Alpha(Tint(.42f,.31f,.21f),.49f*Hot),
                      32+int(15*Q),2.f*Q*S+R*Pi,.727f);
        if(I%2)P.Light.Strip(Speck,Speck-Forward*(.35f+.81f*Wind),.022f,.001f,Alpha(Wheat,Hot),Alpha(Gold,0));
    }
    Glisten(Nose,.56f,Power*.846f,Gold);
    Lights.Offer(Nose+Up*.081f,Gold,5.31f*Power,2.41f,1.91f*Power);
}

// A tightly timed flash, a wider fragment fan, then the return of weight.
// The effect is only issued by the real shoulder contact.
void FLightshow::ShoulderBreak(const FResidue& E,V At,V Aim)
{
    const float T=Now-E.Born;
    if(T<0||T>.52f)return;
    const V Right=P.View.right,UpView=P.View.up;
    const V Origin=At+P.View.toEye*.135f;
    const float Spike=1-Ease(.023f,.148f,T);
    const float Glow=1-Ease(.014f,.255f,T);
    const Tint Core(1,.932f,.72f),Copper(1,.228f,.025f);
    if(Glow>.001f)
    {
        Glisten(Origin,1.12f*Glow+.23f,Glow,Wheat);
        P.Fire.Flare(Origin,2.6f*Spike,Alpha(Gold,.98f*Spike),50,0,.137f);
        for(int I=0;I<13;++I)
        {
            const float Y=I*2.399963f,Size=(.49f+Random(E.Hash+I)*1.32f)*Spike;
            const V D=Right*std::cos(Y)+UpView*std::sin(Y);
            P.Light.Strip(Origin,Origin+D*Size,.073f*Spike,.003f,Alpha(Core,Spike),Alpha(Gold,0));
        }
        Lights.Offer(Origin+Up*.16f,Gold,18.73f*Glow,3.72f,5.16f*Glow);
    }
    const int Count=30+Quality*7;
    for(int I=0;I<Count;++I)
    {
        const int Key=E.Hash+I*67;
        const float R=Random(Key,2),Speed=9.6f+13.f*R;
        const float Delay=.069f*Random(Key,4);
        const float Age=T-Delay;
        if(Age<0)continue;
        float U=Age/(.18f+.266f*Random(Key,7));
        if(U>=1)continue;
        const float A=I*2.399963f+.16f*Random(Key);
        const V Delta=(Right*std::cos(A)+UpView*std::sin(A)+Aim*(Random(Key,6)*1.02f-.23f)).unit();
        const float Drag=std::exp(-6.35f*Age),Power=1-Ease(.202f,.964f,U);
        V Point=At+Delta*(Speed*(1-Drag)/6.35f)-Up*(5.08f*Age*Age);
        const float Floor=Land.level(Point);
        if(Point.z<Floor)Point.z=Floor+.062f+.24f*(Floor-Point.z);
        V Tail=Point-(Delta*(Drag*Speed)-Up*(Age*10.16f))*(.027f+.036f*Random(Key,9));
        P.Light.Strip(Tail,Point,.003f,.014f+.021f*R,Alpha(Copper,Power*.27f),Alpha(Core,Power));
        P.Fire.Strip(Tail,Point,.059f,.068f,Alpha(Copper,0),Alpha(Gold,Power*.69f),58);
        if(I%2==0)P.Fire.Flare(Point,.093f+.04f*R,Alpha(Wheat,Power*.83f),49);
    }
    Spray(Ground(At),T,.477f,E.Hash+100,Tint(.293f,.172f,.107f));
}
}
