#include "Practice/Illumination.h"
namespace DEPlay
{
// The metal carries the charge to ground. Split the current back beneath
// the axe and keep the moving, damaging front completely distinct from it.
void FLightshow::EarthCurrent(V At,V Heading,float Age,int Seed)
{
    if(Age<0.f||Age>.717f)return;
    const V D=Heading.unit(),S=D.right();
    const V Root=Ground(At,.106f);
    const float First=1-Ease(.021f,.166f,Age);
    const float Linger=(1-Ease(.135f,.717f,Age));
    const Tint Coal(.004f,.013f,.081f),Azure(.047f,.197f,1.f);
    P.Mist.Brush(Root+Up*.014f,D*.732f,S*1.41f,Alpha(Coal,.86f*Linger),49);
    if(First>.035f)
    {
        V Head=Root+Up*(1.06f-.64f*Ease(.047f,.157f,Age))-D*.148f;
        ArcFlash(Head,Root,Seed+3713,.947f*First,.039f);
        ArcFlash(Head-S*.212f,Root,Seed+7623,.758f*First,.023f);
        const V FaceOfBit=Head+P.View.toEye*.33f;
        Glisten(FaceOfBit,.98f,First,Ice);
        P.Fire.Flare(FaceOfBit,3.48f*First,Alpha(Moon,.876f*First),51,.033f,.106f);
        P.Fire.Flare(FaceOfBit,.973f,Alpha(Moon,First),49);
        Lights.Offer(Head,Ice,19.2f*First,4.6f,First*3.23f);
    }
    for(int J=0;J<5;J++)
    {
        const int Id=Seed+67*J;
        const float Sign=J%2?1.f:-1.f;
        const float Step=Age-.039f*Random(Id,1);
        if(Step<0||Step>.41f)continue;
        const float Arc=1-Ease(.037f,.237f+.152f*Random(Id,6),Step);
        const V Wing=Root+S*(Sign*(1.31f+Random(Id,3)*1.32f))-D*(.086f+J*.27f);
        const V Tip=Ground(Wing,.106f);
        const V Joint=Mix(Root,Tip,.481f)+Up*(Arc*(.413f+.83f*Random(Id,5)));
        ArcFlash(Root+Up*.446f,Joint,Id+781,Arc,.047f);
        ArcFlash(Joint,Tip,Id+971,Arc*.886f,.032f);
        P.Fire.Flare(Tip,.503f,Alpha(Moon,Arc*.85f),51);
    }
    for(int I=0;I<(Quality?6:4);++I)
    {
        const int Key=Seed+I*137;
        const float Sign=I%2?1.f:-1.f;
        const float Timing=Age-.027f*Random(Key,2);
        const float Bloom=1-Ease(.042f,.291f+.089f*Random(Key,6),Timing);
        const float Span=.628f+Random(Key,1)*.877f;
        const float Depth=.197f+.415f*(I/2)+Random(Key,3)*.49f;
        const float Arc=Random(Key,5)*.66f-.33f;
        V Prev=Root;
        for(int J=1;J<=10;++J)
        {
            const float T=J*.1f;
            const float Live=Ease(T-.22f,T+.15f,Timing*16.5f);
            if(Live<=.003f)break;
            const float Turn=(Random(Key,25+J)-.5f)*.301f;
            V Tip=Ground(Root+S*(Sign*(T*Span+Turn*.434f))-
                D*(T*Depth+Arc*std::sin(T*Pi)+Turn),.083f);
            const float Line=(1-T*.686f)*Live;
            const float W=(.0137f+.011f*Random(Key,39+J))*Line;
            const float Hot=Line*(.22f*Linger+.775f*Bloom);
            P.Silk.Strip(Prev,Tip,.052f*Line,.038f*Line,Alpha(Coal,.851f*Linger),Alpha(Coal,.616f*Linger));
            P.Fire.Strip(Prev,Tip,W*6.41f,W*4.74f,Alpha(Azure,.51f*Hot),Alpha(Ice,.46f*Hot),58);
            P.Light.Strip(Prev,Tip,W,W*.537f,Alpha(Moon,Hot),Alpha(Ice,Hot));
            if(J==3||J==7)
            {
                const V Second=Ground(Tip-D*.161f-S*(Sign*.204f),.093f);
                const V Split=Ground(Second-D*.315f+S*(.094f*Sign),.068f);
                P.Light.Strip(Tip,Second,W*.749f,W*.327f,Alpha(Moon,Hot*.867f),Alpha(Ice,Hot));
                P.Light.Strip(Second,Split,W*.58f,.002f,Alpha(Ice,Hot),Alpha(Azure,.013f));
                if(J==3&&Bloom>.12f)ArcFlash(Tip,Split+Up*.109f,Key,Hot*.52f,.012f);
            }
            Prev=Tip;
        }
    }
}

// A point load lifts the surface in separate stages. Cold impacts crack
// first, heated ground sheds a low rolling dust skirt and scattered chips.
// This is geometry in the terrain frame, never a second damage volume.
void FLightshow::EarthBreak(V At,float Age,float Size,int Seed,Tint Color,float Strength)
{
    if(Age<0||Age>1.24f||Size<.02f)return;
    const V Root=Ground(At,.057f);
    const bool Cold=Color.B>Color.R;
    const Tint Coal(.052f,.019f,.009f);
    const Tint Hot=Cold?Moon:Wheat;
    const Tint Spall=Cold?Frost:Ember;
    const float Flash=(1-Ease(.027f,.167f,Age))*Strength;
    const float Heat=(1-Ease(.158f,1.033f,Age))*Strength;
    const float Burn=Ease(.0f,.091f,Age)*(1-Ease(.283f,1.24f,Age));
    const float Wind=Ease(0,.362f,Age);
    if(Flash>.01f)
    {
        Lights.Offer(Root+Up*.86f,Color,15.f*Flash,Size*1.89f,3.8f*Flash);
        P.Fire.Flare(Root+Up*.35f,Size*.775f,Alpha(Color,.91f*Flash),48,0,.72f);
        P.Fire.Flare(Root+Up*.274f,Size*.408f,Alpha(Hot,.914f*Flash),50,.094f,.22f);
    }
    const int Spokes=Cold?0:Quality?13:9;
    for(int I=0;I<Spokes;++I)
    {
        const int Key=Seed+I*73;
        V Dir=Face(Tau*(I+Random(Key)*.69f)/Spokes),Side=Dir.right();
        float Radius=Size*(.522f+.476f*Random(Key,1));
        V A=Root;
        for(int J=1;J<=6;J++)
        {
            float U=J/6.f;
            const float L=Sat(Age*8.27f+.37f-U);
            if(L<=.001f)break;
            V End=Ground(Root+Dir*(U*Radius)+Side*((Random(Key,6+J)-.5f)*U*.196f*Size),.087f);
            const float W=(.014f+.052f*(1-U))*Size*(.54f+.39f*Random(Key,4));
            const float Bright=L*Heat*(.59f+.37f*Random(Key,17+J));
            P.Silk.Strip(A,End,W*2.85f,W*2.27f,Alpha(Coal,.847f*Burn),Alpha(Flint,.763f*Burn));
            P.Light.Strip(A,End,W*1.52f,W*1.19f,Alpha(Spall,Bright),Alpha(Color,Bright*.81f));
            P.Light.Strip(A,End,W*.54f,W*.387f,Alpha(Hot,Bright),Alpha(Hot,Bright*.744f));
            if(J==3||J==5)
            {
                V Split=Ground(End+(Dir+Side*(J==3?.85f:-.92f))*(Size*(.069f+.104f*Random(Key,J+41))),.072f);
                P.Light.Strip(End,Split,W*.693f,.002f,Alpha(Hot,.82f*Bright),Alpha(Spall,0));
                P.Fire.Flare(End,.152f*Size,Alpha(Color,Bright*.74f),48);
            }
            A=End;
        }
        if(Age<.26f)
        {
            float Lift=Ramp(0,.156f+.073f*Random(Key,7),Age);
            float R=.18f+.75f*Ease(0,1,Lift);
            V Path=Dir*(R*Radius)+Up*(Lift*(1-Lift)*(.88f+1.13f*Random(Key,3)));
            V Tip=Root+Path;
            V Tail=Root+Path*(.352f+.626f*Lift*Lift);
            P.Fire.Strip(Tail,Tip,.167f,.044f,Alpha(Color,Flash*.91f),Alpha(Hot,.33f*(1-Lift)),58);
            P.Light.Strip(Tail,Tip,.054f*(1-Lift),.009f,Alpha(Hot,Flash),Alpha(Hot,Strength*(1-Lift)));
        }
    }
    // Turbulence lags behind the fractures. Keep the hero's head and
    // telegraph above the ground layer, even at max effects density.
    const int Plumes=Quality?26:17;
    for(int I=0;I<Plumes;I++)
    {
        int Key=Seed+I*53;
        float Salt=Random(Key),Q=Ramp(.02f*Salt,.54f+.67f*Salt,Age);
        if(Q>=1.f||Q<=0)continue;
        float A=Ease(0,.133f,Q)*(1-Ease(.209f,1.f,Q))*Strength;
        const V Dir=Face(2.399963f*I+Random(Key,7)*.19f);
        float R=Size*(.34f+(.48f+.32f*Salt)*Wind);
        V Spot=Ground(Root+Dir*R,.097f+Q*(.53f+.83f*Salt));
        Tint Hue=MixColor(Tint(.188f,.121f,.063f),Tint(.691f,.497f,.33f),Salt);
        if(Cold)Hue=MixColor(Hue,Marine,.18f);
        float W=Size*(.213f+.17f*Salt+.142f*Q);
        P.Cloud.Flare(Spot,W,Alpha(Hue,.785f*A),32+int(Q*15.f),Salt*Tau+Q*.63f,.75f);
        if(I%2==0)P.Mist.Brush(Ground(Spot,.03f),Dir*W,Dir.right()*(W*1.42f),Alpha(Flint,A*.78f),48);
        if(I%3==1)P.Fire.Flare(Spot,.91f*W,Alpha(Color,Flash*(Cold?.219f:.613f)),48);
    }
    for(int I=0;I<17+Quality*7;I++)
    {
        const int Key=Seed+I*41;
        float Stone=Random(Key,1);
        float T=Ramp(.052f*Random(Key),.41f+.44f*Stone,Age);
        if(T<=0||T>=1)continue;
        V Dir=Face(I*2.399963f+Stone*.933f);
        float W=(.04f+.135f*Stone)*Strength*(1-Ease(.84f,1,T));
        float Throw=4*T*(1-T);
        V Base=Ground(Root+Dir*(Size*(.187f+(.597f+.38f*Random(Key,4))*T*(1.67f-.67f*T))),.054f);
        const V Rock=Base+Up*(W+Throw*(.4f+1.05f*Stone)*Strength);
        float Spin=Stone*Tau+T*(13.f+4.6f*Random(Key,7));
        V Ridge=Dir*std::cos(Spin)+Up*std::sin(Spin);
        V Side=Dir.right();
        P.Steel.Facet(Rock,Ridge*W,Side*W*.81f,.62f*W,Cold?Ash:Coal);
        P.Steel.Facet(Rock,-Ridge*W,Side*W*.81f,.94f*W,Tint(.18f,.123f,.087f));
        P.Mist.Brush(Base,Dir*W*1.71f,Side*W*1.55f,Alpha(Flint,.81f-.26f*Throw),48);
        P.Light.Strip(Rock+Ridge*W,Rock+Side*W,.016f,.003f,Alpha(Hot,Heat),Alpha(Spall,.06f));
        if(I%3==0)P.Fire.Flare(Rock+Ridge*W,.121f,Alpha(Color,Flash*.89f),49);
    }
}

void FLightshow::Rebound(const FResidue& E)
{
    const auto& N=E.Info;
    const float T=Now-E.Born;
    const auto A=N.move;
    const V At=Ground(N.at);
    const int Key=E.Hash;
    if(N.what==Signal::Shift&&N.number==Rule::Second)
    {
        // The crown falls once, not on the later wing reveal.
        EarthBreak(At,T-.527f,2.72f,Key,Ember,1.f);
        return;
    }
    if(N.what==Signal::Arrival&&N.from>=Guests)
    {
        EarthBreak(At,T,.873f,Key,Honey,.59f);
        return;
    }
    if(N.what==Signal::Armed&&A==Action::HartFireFlask)
    {
        // An outward fan of curved clay fragments. Let the wick extinguish
        // as the oil bed ignites. The live pool keeps its true radius.
        for(int I=0;I<22;++I)
        {
            const int Salt=Key+I*97;
            float Scatter=Random(Salt,3);
            float U=Ramp(0,.317f+.475f*Scatter,T);
            if(U>=1)continue;
            V Dir=Face(I*2.399963f+Scatter);
            V Spot=Ground(At+Dir*(Rule::Oil*(.06f+U*(.68f+.32f*Scatter))),.067f+U*(1-U)*(.74f+3.57f*Random(Salt,1)));
            float Twist=U*13.76f+I;
            float Width=(.045f+.089f*Scatter)*(1-Ease(.778f,1,U));
            V Half=Dir.right()*Width;
            V Chip=(Dir*std::sin(Twist)+Up*std::cos(Twist))*Width;
            P.Steel.Facet(Spot,Half,Chip,.042f,Tint(.271f,.063f,.027f));
            P.Light.Strip(Spot+Half,Spot+Chip,.012f,.003f,Alpha(Gold,1-U),Alpha(Ember,.11f));
            if(I%2==0)P.Fire.Flare(Spot,.249f,Alpha(Honey,.61f*(1-U)),int(U*31));
        }
        return;
    }
    if(N.what!=Signal::JumpLand)return;
    if(A==Action::HeroHeroicLeap)
    {
        EarthBreak(At,T,Rule::Nova,Key,Gold,1.f);
    }
    else if(A==Action::HartBeamLeap||A==Action::HartStormRift)
    {
        // Dust without a blast for the non-damaging setup leap.
        for(int I=0;I<22;I++)
        {
            const float U=Ramp(0,.41f+.23f*Random(Key,I),T);
            if(U>=1)continue;
            const V D=Face(2.399963f*I+.368f*U);
            float Q=Ease(0,.16f,U)*(1-Ease(.21f,1,U));
            const V X=Ground(At+D*(.661f+1.55f*Ease(0,.79f,U)),.11f+U*.66f);
            P.Cloud.Flare(X,.79f+.33f*U,Alpha(Tint(.588f,.451f,.325f),Q*.64f),32+int(15*U),I*2.4f,.532f);
            P.Steel.Facet(X,D*(.127f*Q),D.right()*(.087f*Q),.061f*Q,Ash);
        }
    }
}
}
