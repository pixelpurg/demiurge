#include "Practice/BriarEffects.h"
namespace DEPlay
{
namespace
{
const Tint Rind(.049f,.019f,.019f),Amber(.78f,.309f,.094f),Pith(.376f,.122f,.067f),
    Copper(.54f,.192f,.087f),Heart(.99f,.056f,.016f);
float Die(int I,int J=0){return FLightshow::Random(I,J);}
void Splinter(ADELightPaint& P,V A,V B,V Across,float Near,float Far,Tint Glow,float Energy)
{
    V Depth=Across.cross((B-A).unit())*.69f;
    V V0=A+Across*Near,V1=A-Across*Near,V2=B+Across*Far,V3=B-Across*Far;
    V M0=A+Depth*Near,M1=B+Depth*Far;
    P.Steel.Quad(V0,M0,M1,V2,Rind,Pith,Amber,Pith);
    P.Steel.Quad(M0,V1,V3,M1,Pith,Rind,Rind,Pith);
    P.Steel.Quad(V1,V0,V2,V3,Rind,Pith,Pith,Rind);
    if(Energy>.015f)
    {
        P.Light.Strip(M0,M1,Near*.268f,Far*.24f,Alpha(Glow,.58f*Energy),Alpha(Glow,Energy));
        P.Fire.Flare(M1,Far*1.15f,Alpha(Glow,.25f*Energy),48);
    }
}
}
void FBriarEffects::Thorns(V At,int Site,float Age)
{
    auto& P=L.P;
    // Negative ages grow a crooked rack around the breach. The physical
    // creature is deployed at zero. Buckle away from its shoulders at once.
    if(Age<-.944f||Age>.96f)return;
    const int K=16942+Site*136;
    const float Light=Ease(-.94f,-.58f,Age)*(1-Ease(.041f,.738f,Age));
    const float Rise=Ease(-.74f,-.007f,Age);
    const float Break=Ease(.001f,.52f,Age);
    const float Arc=1-Ease(.28f,.83f,Age);
    const float Force=1-Ease(0,.286f,std::abs(Age));
    const V Base=L.Ground(At,.023f);
    const int Count=5;
    for(int I=0;I<Count;++I)
    {
        const int Key=K+I*37;
        const float Angle=Tau*(I+.17f*Die(Key,2))/Count+.82f*Site;
        const V Out=Face(Angle),Side=Out.right();
        const float Hot=Light*(.733f+.265f*std::sin(3.8f*I+Age*11));
        // A line of live sap pushes under the soil before wood erupts.
        V A=Base;
        V Foot;
        for(int J=1;J<=6;J++)
        {
            const float Q=float(J)/6;
            V End=L.Ground(Base+Out*(Q*(.999f+.311f*Die(Key)))+Side*(.087f*std::sin(Key+J*2.52f)*Q),.061f);
            if(J==3)Foot=End;
            float Heat=Hot*(1-Ease(.48f,1,Q))*(.4f+1.4f*Force);
            P.Light.Strip(A,End,.046f*(1-Q)+.009f,.026f*(1-Q)+.005f,Alpha(Plum,Heat),Alpha(Orchid,Heat));
            if(J%2==0)P.Fire.Flare(A,.135f,Alpha(Plum,Heat*.724f),49);
            A=End;
        }
        float Growth=Ease(-.735f+Die(Key,2)*.263f,-.04f,Age);
        float Height=(.838f+.799f*Die(Key,3))*Growth*(1-Break*.726f);
        if(Height<.012f||Arc<.005f)continue;
        V Last=Foot-Up*.083f;
        float Width=.122f*Arc;
        for(int J=1;J<=7;J++)
        {
            float Q=float(J)/7;
            float W=Width*(1-Q)*(.813f+.17f*std::sin(Q*17.f+Key));
            V Bud=Foot+Up*(Q*Height)+Side*(Q*Growth*(.344f*std::sin(Q*3.69f+I)+.049f*std::sin(Q*14.52f)));
            Bud+=Out*(Q*Growth*(.437f*std::cos(4.29f*Q)+Break*1.133f));
            const Tint Hue=MixColor(Plum,Tint(.758f,.568f,1.f),Q*Q);
            Splinter(P,Last,Bud,Side,Width*(1.f-(J-1)/7.f),W,Hue,Hot*(.256f+Q*.772f));
            if((J==3||J==5)&&Growth>.179f)
            {
                float Sign=J==3?1.f:-1.f;
                V Spur=Bud+(Side*(Sign*.161f)+Out*.177f+Up*.318f)*(Growth*Arc);
                Splinter(P,Bud,Spur,Side,W,0,Amber,Hot);
                P.Fire.Flare(Spur,.103f,Alpha(Gold,Hot),49);
            }
            Last=Bud;
        }
        P.Fire.Flare(Last,.155f,Alpha(Honey,Hot),50,Angle);
        P.Cloud.Flare(Foot+Up*(.072f+.44f*Rise),.418f+.371f*Rise,Alpha(Ash,(.6f+.22f*Rise)*Light),32+(int((Age+1)*16.f)&15),Angle,1.38f);
        if(Age>0&&Age<.626f)
        {
            const float T=Age/.626f;
            for(int J=0;J<3;J++)
            {
                const float R=Die(Key,J+6);
                V C=Foot+Out*(T*(.35f+.608f*R))+Side*(.67f*T*(R-.48f))+Up*(.19f+T*(1-T)*(2.5f+3.63f*R));
                V Along=Out*std::cos(12*T+I)+Up*std::sin(12*T+I);
                P.Steel.Facet(C,Along*(.124f*(1-T)),Side*(.041f*(1-T)),.022f*(1-T),J==1?Copper:Rind);
                P.Light.Strip(C,C-Up*.114f,.013f,.003f,Alpha(Honey,1-T),Alpha(Heart,0));
            }
        }
    }
    P.Fire.Flare(Base+Up*.37f,.742f,Alpha(Plum,.517f*Light),48);
    for(int I=0;I<(L.Quality?9:5);I++)
    {
        const float Phase=Cycle(Die(K+921,I)+Age*1.483f);
        const float Ebb=std::sin(Phase*Pi)*Light;
        const V Wind=Face(I*2.4f+Phase*1.066f);
        const V Wisp=Base+Wind*(.71f-.353f*Phase)+Up*(.27f+1.296f*Phase);
        P.Cloud.Flare(Wisp,.434f+.54f*Phase,Alpha(Tint(.053f,.014f,.083f),.763f*Ebb),32+int(15.9f*Phase),I,1.273f);
        P.Fire.Strip(Wisp-Up*.317f,Wisp,.062f,.027f,Alpha(Plum,.327f*Ebb),Alpha(Moon,Ebb),58);
    }
    if(Force>.01f)L.Glisten(Base+Up*.32f,.587f,.59f*Force,Honey);
    L.Lights.Offer(Base+Up*.41f,Plum,Light*(4.63f+8.47f*Force),1.83f,Light*.82f);
}

void FBriarEffects::Call(float T)
{
    const auto& K=L.K;
    const auto& B=L.B;
    const auto& Sites=B.rites.sites;
    const float Span=B.book.time(K.act.action).open;
    const V Hand=K.motion().pose(B.book,1).offhand;
    const float Wake=Ease(.14f,.27f,T);
    const float Flame=Wake*(1-Ease(.73f,1.f,T));
    for(int N=0;N<3;N++)
    {
        const V At=Sites[N];
        Thorns(At,N,(T-1.f)*Span);
        if(Wake<=.006f)continue;
        // Three brief violet filaments, broken into drifting hooks. The tail
        // pulls free of the palm as the seed reaches the ground.
        V Dir=Toward(Hand,At),Side=Dir.right();
        float Q=Ramp(.209f+.048f*N,.68f+.043f*N,T);
        if(Q<=0||Q>=1.f)continue;
        float Advance=1-(1-Q)*(1-Q);
        auto Place=[&](float U)
        {
            return Mix(Hand,At,U)+Up*(U*(1-U)*(2.3f-.31f*N))+
                Side*(std::sin(Pi*U)*(.307f+.17f*N)+.052f*std::sin(U*12.56f+N));
        };
        V Last=Place(Advance);
        L.P.Fire.Flare(Last,.346f,Alpha(Plum,.874f),48,T*4);
        L.P.Fire.Flare(Last,.211f,Alpha(Moon,.816f),50,T*4);
        for(int I=1;I<=11;I++)
        {
            float U=I/11.f;
            float Tip=(std::max)(0.f,Advance-.57f*U*(1-Ease(.854f,1,Q)));
            V Next=Place(Tip);
            if((Last-Next).sq()>.0001f)
            {
                L.P.Silk.Strip(Last,Next,.106f*(1-U),.089f*(1-U),Alpha(Rind,.887f*(1-U)),Alpha(Rind,.712f*(1-U)));
                L.P.Fire.Strip(Last,Next,.297f*(1-U),.228f*(1-U),Alpha(Plum,.653f*(1-U)),Alpha(Plum,.83f*(1-U)),58);
                L.P.Light.Strip(Last,Next,.034f*(1-U)+.009f,.013f*(1-U),Alpha(Moon,.72f*(1-U)),Alpha(Plum,.841f*(1-U)));
                if(I%4==0)L.P.Fire.Flare(Next+Side*.068f,.078f,Alpha(Wheat,1-U),49);
            }
            Last=Next;
        }
    }
    if(Flame>.002f)
    {
        L.Glisten(Hand,.617f,Flame,Plum);
        L.Lights.Offer(Hand,Plum,Flame*5.43f,2.42f,Flame);
        for(int I=0;I<9;I++)
        {
            V TowardGlove=Face(I*2.4f+3.71f*T);
            float Q=Cycle(I*.374f+T*2.64f);
            V A=Hand+TowardGlove*(Q*.549f)+Up*((Q-.5f)*.67f);
            L.P.Light.Strip(A,A+TowardGlove*.135f,.018f,.003f,Alpha(Wheat,Flame*(1-Q)),Alpha(Honey,0));
        }
    }
}
void FBriarEffects::FlareHand(float Phase)
{
    if(Phase<.21f)return;
    V Hand=L.K.motion().pose(L.B.book,1).offhand;
    float Heat=Ease(.21f,1.f,Phase);
    V Away=L.K.dir();
    // Pull the flame off the fingers as the signal becomes the sweeping ground fire.
    for(int I=0;I<6;I++)
    {
        V Drift=Face(I*2.406f);
        float Q=Cycle(L.Now*3.21f+.337f*I);
        V At=Hand+(Drift*.213f+Up*Q*.86f-Away*.51f*Q)*Heat;
        L.P.Fire.Flare(At,(.243f+.314f*Heat)*(1-.496f*Q),Alpha(I?Ember:Honey,Heat*(1-Q)),int(L.Now*23+I*3)&31,0,1.49f);
    }
    L.Lights.Offer(Hand,Honey,Heat*4.78f,1.75f,Heat*.68f);
}

void FBriarEffects::Mend(float Age,int Seed)
{
    if(!L.H.live()||Age>=1.41f)return;
    const V AxisToEye=L.P.View.toEye;
    // A heal is personal feedback. If a large opponent is on the near
    // side, keep the wisps in front of that overlap along the view ray.
    const V Occluder=L.K.at()+Up*(.72f*L.K.root.size)-L.H.at()-Up*.91f;
    const float Lead=Occluder.dot(AxisToEye);
    const float GapToScreen=(Occluder-AxisToEye*Lead).len();
    const float Emphasis=L.K.live()&&L.K.giant?Ease(-.51f,.37f,Lead)*(1-Ease(.91f,2.06f,GapToScreen)):0;
    const V TowardLens=AxisToEye*(Emphasis*(.8f+FMath::Max(Lead,0.f)));
    const V Base=L.H.at()+TowardLens;
    const auto Chest=L.H.motion().target(L.B.book,1).high;
    const V Seat=Mix(Base+Up*1.32f,Chest+TowardLens,.54f)+L.H.dir()*.174f;
    const float TintIn=Ease(0,.056f,Age)*(1-Ease(.514f,1.341f,Age));
    const float Flash=1-Ease(.08f,.39f,Age);
    const Tint Sun(.074f,1,.495f),Filigree(.006f,.485f,.342f),Ivory(.677f,1.f,.749f);
    const Tint Sap(.007f,.077f,.036f);
    const V Brooch=L.H.busy(Action::HeroLastStand)?
          Mix(Seat,L.H.motion().pose(L.B.book,1.f).offhand+TowardLens,Ease(.049f,.12f,Age)*(1-Ease(.27f,.39f,Age))):Seat;
    L.Glisten(Brooch,.438f+.261f*Flash,TintIn*(.67f+Flash*.31f),Sun);
    L.P.Fire.Flare(Brooch,.866f,Alpha(Ivory,Flash*.635f),50,.15f,.194f);
    const V North=L.P.View.right;
    // Two wings of the same laurel carried on the tabard. The paired traces
    // gather up the flanks and leave room to read the stance and direction.
    for(int Side=0;Side<2;Side++)
    {
        const float Handed=Side?1.f:-1.f;
        const float Reach=Ramp(.008f,.531f,Age);
        const float Tail=Ease(.179f,1.026f,Age);
        auto Strand=[&](float U)
        {
            float Arc=.409f+std::sin(Pi*U)*.716f;
            float Twist=-.716f+3.287f*U+Age*2.78f;
            V Across=(North*std::cos(Twist)+North.right()*std::sin(Twist))*Handed;
            return Mix(Base+Up*.094f,Seat+Up*.548f,U)+Across*Arc;
        };
        V Last=Strand(Tail);
        for(int I=1;I<=19&&Tail<Reach;I++)
        {
            float Q=I/19.f,U=Mix(Tail,Reach,Q);
            V Next=Strand(U);
            float A=Ease(.0f,.3f,Q)*TintIn;
            L.P.Silk.Strip(Last,Next,.117f*Q,.139f*Q,Alpha(Sap,A*.816f),Alpha(Sap,A*.827f));
            L.P.Fire.Strip(Last,Next,.079f*Q,.128f*Q,Alpha(Filigree,A*.39f),Alpha(Sun,A*.669f),58);
            L.P.Light.Strip(Last,Next,.026f*Q,.03f*Q,Alpha(Filigree,A*.71f),Alpha(Sun,A*.85f));
            L.P.Light.Line(Last,Next,.013f,Alpha(Ivory,A));
            if(I%4==0)
            {
                V Leaf=(North*(Handed*(I%8?1.f:-1.f))+Up*.77f)*.173f*TintIn;
                V Width=North*(.043f*TintIn);
                L.P.Light.Quad(Last,Last+Leaf-Width,Last+Leaf*2.f,Last+Leaf+Width,
                    Alpha(Filigree,0),Alpha(Sun,A),Alpha(Sun,A*.44f),Alpha(Ivory,A*.68f));
            }
            Last=Next;
        }
        if(Tail<Reach)L.P.Fire.Flare(Last,.209f,Alpha(Ivory,TintIn*.729f),50,.44f*Handed);
    }
    for(int I=0;I<17;I++)
    {
        float U=Ramp(Die(Seed,I)*.576f,.665f+Die(Seed+I,2)*.695f,Age);
        if(U<=0||U>=1)continue;
        V Drift=Face(Die(I+Seed*2)*Tau+U*1.653f);
        V At=Base+Drift*(.41f+.273f*std::sin(U*Pi))+Up*(.12f+1.92f*U);
        float Weight=TintIn*std::sin(Pi*U);
        L.P.Fire.Flare(At,.077f+.058f*Weight,Alpha(I%3?Sun:Ivory,Weight),49);
        L.P.Light.Strip(At,At-Up*.164f,.014f,.001f,Alpha(Sun,Weight),Alpha(Filigree,0));
    }
    // The broken fans read from the top-down camera, even against the
    // sentry's pale skull. They mark the instant of recovery only.
    for(float S:{-1.f,1.f})
    {
        for(int I=0;I<5;I++)
        {
            const float Q=I*.25f;
            const float Rise=Ramp(.027f+.086f*Q,.53f+.317f*Q,Age);
            const float Alpha0=std::sin(Pi*Rise)*TintIn;
            if(Alpha0<=.01f)continue;
            const V Out=L.P.View.right*S*(1.11f-.59f*Q);
            const V Trail=Out*(.212f+.668f*Rise)+L.P.View.up*(.39f*Rise+.697f*Rise*Q-.35f*Q);
            V Tip=Brooch+Trail;
            V Root=Tip-(Out*.23f+L.P.View.up*(.13f+.31f*Q));
            const V Normal=L.P.View.toEye.cross(Tip-Root).unit()*(.054f*Alpha0);
            const V Center=Mix(Tip,Root,.516f);
            L.P.Light.Quad(Root,Center+Normal,Tip,Center-Normal,
                            Alpha(Sun,0),Alpha(Sun,.791f*Alpha0),Alpha(Ivory,Alpha0),Alpha(Sun,.48f*Alpha0));
            L.P.Fire.Flare(Tip,.129f+.027f*Q,Alpha(Sun,.66f*Alpha0),50,-S*.73f,.751f);
        }
    }
    L.P.Fire.Flare(Seat,.74f,Alpha(Sun,.553f*Flash),48);
    L.Lights.Offer(Seat-TowardLens+North.right()*.183f,Sun,TintIn*(7.13f+Flash*6.05f),2.63f,TintIn*1.97f);
}

void FBriarEffects::Shed(V At,float Age,int Seed,bool Winged)
{
    const float Power=Ease(0,.129f,Age)*(1-Ease(.376f,1.53f,Age));
    if(Power<.001f)return;
    const V Back=At+Up*(1.299f*L.K.root.size)-L.K.dir()*(.24f*L.K.root.size);
    L.Spray(At,Age,1.487f,Seed,Ash);
    // Curl dark fragments off the mantle, keeping the blade and antlers legible.
    for(int I=0;I<34;I++)
    {
        float Start=Die(Seed,I)*.643f;
        float U=Ramp(Start,Start+.519f+Die(Seed+4,I)*.442f,Age);
        if(U<=0||U>=1)continue;
        V Dir=Face(I*2.3999f+U*.924f);
        V Center=Winged?Back:At+Up*.097f;
        V To=Dir*(.51f+U*(.98f+.656f*Die(Seed+I,1)))+Up*(U*(2.176f+3.46f*Die(Seed+I,2)));
        float Stride=I%2?1.f:-1.f;
        if(Winged)To=L.K.dir().right()*(Stride*(.263f+U*3.41f))+Up*(U*(1-U)*5.35f-U*2.88f)+Dir*U;
        V C=Center+To;
        float A=Power*std::sin(Pi*U);
        V Needle=Dir*std::cos(U*7.86f)+Up*std::sin(U*7.86f);
        V Bright=Winged?-Up:Up;
        if(I%3!=0)
        {
            V Spine=Needle*(A*(Winged?.216f:.135f));
            L.P.Steel.Facet(C,Spine,Dir.right()*(.056f*A),.032f*A,I%2?Rind:Copper);
            L.P.Light.Strip(C,C+Spine,.014f,.004f,Alpha(Honey,.72f*A),Alpha(Wheat,.22f*A));
        }
        else
        {
            L.P.Fire.Flare(C,.151f,Alpha(Winged?Ember:Gold,A),50,Stride*U);
            L.P.Light.Strip(C,C-Bright*.247f,.025f,.003f,Alpha(Gold,A),Alpha(Ember,0));
        }
    }
    L.Lights.Offer(At+Up*(Winged?3.75f:1.42f),Winged?Ember:Honey,Power*9.73f,4.72f,Power);
}
}
