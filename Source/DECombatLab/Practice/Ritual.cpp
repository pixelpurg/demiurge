#include "Practice/Illumination.h"
#include "Practice/BriarEffects.h"
#include "Motion/Warning.h"
#include "Motion/RitualPose.h"

namespace DEPlay
{
void FLightshow::Field(Pointing Pointer)
{
    if(B.commands.placing)
    {
        bool Can=Pointer.clear&&B.landing(Pointer.point)==Denied::Free;
        const Tint Hue=Can?Tint(.093f,1,.254f):Ember;
        Mark(Pointer.point,Rule::Nova,1,Hue,!Can);
        Halo(Pointer.point,Rule::Nova-.11f,.014f,Alpha(Hue,.72f));
        V Start=H.at(),End=Pointer.point;
        for(int I=1;I<13;I++)
        {
            const float T=(I+Cycle(Now*2.6f))/14;
            V At=Mix(Start,End,T)+Up*(Rule::Arch(T,.96f)+.11f);
            P.Fire.Flare(At,.071f,Alpha(Hue,.787f),49);
        }
    }
    if(B.groundMark>0)
    {
        float Age=1-B.groundMark/.68f;
        float Intensity=1-Ease(.16f,1,Age);
        Halo(B.marker,.275f+Age*.29f,.022f,Alpha(Wheat,Intensity),0,Tau,21);
        P.Fire.Flare(Ground(B.marker),.198f,Alpha(Marine,Intensity),50,Now);
    }
    int Target=B.targetable(Pointer.hover)?Pointer.hover:B.commands.focus;
    if(B.targetable(Target)&&!B.commands.placing)
    {
        const auto& F=B.bodies[Target];float Size=F.giant?1.66f:F.wolf()?.767f:.67f;
        for(int I=0;I<4;I++)
        {
            float Start=I*Pi*.5f+.335f;
            Halo(F.at(),Size,.018f,Alpha(Honey,.61f),Start,Start+.91f,10);
        }
    }
    if(H.live()&&B.engaged()&&H.at().flat().len()>16.23f)
    {
        float A=Ease(16.23f,19.67f,H.at().flat().len());
        float Angle=H.at().yaw();
        Halo({},B.radius(),.034f,Alpha(Gold,.374f*A),Angle-.69f,Angle+.69f,60);
        for(int I=0;I<33;I++)
        {
            float Rate=Cycle(Now*.686f+Random(I,6)),Yaw=Angle-.56f+1.12f*I/32;
            V Foot=Ground(Face(Yaw)*B.radius());
            P.Light.Strip(Foot,Foot+Up*(.107f+.91f*Rate),.017f,.012f,
                Alpha(Gold,A*.514f*(1-Rate)),Alpha(Wheat,0));
        }
    }
    // Drifting dandelion seeds stay fixed to the grove when the camera leads the player.
    const int Count=201+116*Quality;
    for(int I=0;I<Count;I++)
    {
        float T=Cycle(Random(I,13)+Now*(.047f+.12f*Random(I,17)));
        V Point={Random(I,4)*52-26+5.2f*T,Random(I,3)*54-27+2.7f*T,0};
        if((Point-H.at()).flat().sq()>224)continue;
        Point=Ground(Point,.19f+T*1.76f+.117f*std::sin(8*T+I));
        float A=std::sin(T*Pi)*(.134f+.59f*Random(I,27));
        float Gleam=.5f+.5f*std::sin(I+Now*2.471f);
        if(I%7==0)P.Fire.Flare(Point,.121f,Alpha(Wheat,A*Gleam*.79f),50,Now);
        P.Fire.Flare(Point,.019f+.039f*Random(I),Alpha(Wheat,A),49);
    }
}
void FLightshow::Breath(const Fighter& F)
{
    V At=F.at(),Facing=F.dir(),Right=Facing.right();
    if(F.lift>.06f)
        P.Cloud.Brush(Ground(At),V{.64f,0,0}*F.root.size,V{0,.59f,0}*F.root.size,Alpha(Ash,.47f),48);
    if(F.pull>0)Reel(F);
    if(F.stun>.03f)
    {
        V Top=At+Up*(F.wolf()?1.42f:F.root.size*1.89f);
        float Radius=F.giant?1.14f:.442f;
        for(int I=0;I<3;I++)
        {
            float Angle=I*2.094f+Now*5.37f;
            V A=Top+Face(Angle)*Radius+Up*(.11f*std::sin(Angle));
            P.Fire.Flare(A,Radius*.422f,Alpha(Gold,.873f),51,Angle);
            for(int Y=1;Y<10;Y++)
            {
                float Q=Y*.092f;
                V C=Top+Face(Angle-Q)*Radius+Up*(.11f*std::sin(Angle-Q));
                P.Light.Line(A,C,.015f,Alpha(Wheat,.356f*(1-Q)));A=C;
            }
        }
    }
    if(!F.traveler())return;
    ReadyRelic();
    if(H.busy()&&(H.act.action==Action::HeroExecutioner||H.storm()))SteelCharge();
    Techniques();
}
// The dark strip, rim and rising sparks are sampled on the actual ground.
// Nothing here advances the attack or extrapolates where the player will be.
void FLightshow::WarningLane(V Start,V End,float Radius,float Fill,EForewarning Sign)
{
    V Dir=Toward(Start,End),Side=Dir.right();
    const bool Ray=Sign==EForewarning::Judgement,Shock=Sign==EForewarning::Rift;
    const Tint Base=Ray?Tint(.066f,.011f,.018f):Shock?Tint(.009f,.029f,.065f):Tint(.044f,.013f,.004f);
    const Tint Rim=Ray?Tint(1,.123f,.154f):Shock?Ice:Honey;
    const Tint Crest=Shock?Moon:Wheat;
    const float Extent=Gap(Start,End);
    const float FadeIn=.52f+.48f*Ease(0,.66f,Fill);
    const float Heat=Ease(.08f,1.f,Fill);
    const float Width=Ray?.041f:Shock?.026f:.038f;
    if(Extent<.13f)return;
    const int Span=FMath::Clamp(1+int(Extent*2.18f),2,96);
    auto Sample=[&](float Distance,float Across,float Bias=0.f){return Ground(Start+Dir*Distance+Side*Across,.079f+Bias);};
    const float PhaseOffset=Cycle(Fill*(Shock?1.35f:Ray?2.06f:1.62f));
    auto Power=[&](float D)
    {
        float U=D/Extent;
        float EmberTravel=Ease(.795f,1.f,Cycle(1.f-PhaseOffset+U*3.f));
        return FadeIn*(.505f+EmberTravel*.43f+.061f*std::sin(6.4f*D-Now*13.f));
    };
    V LastCore=Sample(0,0);
    for(int J=0;J<Span;J++)
    {
        const float D0=Extent*J/Span,D1=Extent*(J+1)/Span;
        const float A0=Power(D0),A1=Power(D1);
        const float Density=Ray?.58f:Shock?.34f:.46f;
        const Tint Dark=Alpha(Base,Density*FadeIn);
        const V Core=Sample(D1,(.21f-Random(J,7)*.42f)*Radius);
        if(Ray||Shock)
        {
            // Branching light gathers inside the warning as it nears release.
            const float Height=.014f+Heat*(Ray?.17f:.083f);
            P.Fire.Strip(LastCore,Core,Height,Height,Alpha(Rim,A0*Heat*.381f),Alpha(Rim,A1*Heat*.381f),58);
            if(J%4==1)
                P.Light.Strip(LastCore,Core,.014f,.003f,Alpha(Crest,Heat*.576f*A0),Alpha(Rim,A1*Heat*.119f));
        }
        LastCore=Core;
        for(float Q:{-1.f,1.f})
        {
            const float At=Radius*Q;
            V A=Sample(D0,At),B0=Sample(D1,At);
            V C=Sample(D0,(Radius-Width)*Q,.007f),D=Sample(D1,(Radius-Width)*Q,.007f);
            V E=Sample(D0,(Radius+Width)*Q,.007f),F=Sample(D1,(Radius+Width)*Q,.007f);
            P.Silk.Quad(Sample(D0,0),A,B0,Sample(D1,0),Alpha(Base,Density*FadeIn*.529f),Dark,Dark,Alpha(Base,Density*FadeIn*.529f));
            // Light bleeds toward danger only. The center of the bright stroke is the threshold.
            Tint Zero=Alpha(Rim,0.f),LR=Alpha(Rim,A0*.19f),RR=Alpha(Rim,A1*.19f);
            P.Light.Quad(A,Sample(D0,At*.78f),Sample(D1,At*.78f),B0,LR,Zero,Zero,RR);
            P.Light.Quad(C,E,F,D,Alpha(Rim,A0*.6f),Alpha(Rim,A0*.32f),Alpha(Rim,A1*.32f),Alpha(Rim,A1*.6f));
            if(J%4==1)
            {
                const float L=Width*(Ray?2.41f:3.27f);
                V Left=A-Side*L,Right=A+Side*L;
                P.Light.Quad(Left,A-Dir*(L*1.89f),Right,A+Dir*(L*1.89f),Alpha(Rim,A0),Alpha(Crest,A0),Alpha(Rim,A0),Alpha(Crest,A0));
                float Ascent=Cycle(Now*1.623f+Random(J+(Q>0?923:725)));
                V Tip=A+Up*(Ascent*(.48f+.36f*Heat))+Dir*Ascent*.213f;
                float Spark=A0*(1.f-Ascent);
                P.Light.Strip(Tip,Tip+Up*(.083f+.12f*Heat),.018f,.002f,Alpha(Crest,Spark),Alpha(Rim,Spark*.41f));
                if(Q>0||Ray)P.Fire.Flare(A,.31f,Alpha(Rim,A0*.297f),49);
            }
        }
    }
    if(Ray)return;
    const int Glyphs=FMath::Max(2,int(Extent/2.068f));
    for(int J=0;J<Glyphs;++J)
    {
        float Distance=(J+PhaseOffset)*Extent/Glyphs;
        const V Front=Sample(Distance,0,.05f);
        const float Visibility=Ease(0,.71f,Distance)*(1.f-Ease(Extent-.59f,Extent,Distance))*(.61f+.39f*Heat);
        for(float Q:{-1.f,1.f})
        {
            V Spur=Sample(Distance-.38f,Q*Radius*.49f,.039f);
            V Tip=Sample(Distance-.61f,Q*Radius*.632f,.03f);
            V Knee=Sample(Distance-.5f,Q*Radius*.233f,.032f);
            P.Light.Quad(Front,Spur,Tip,Knee,Alpha(Crest,.71f*Visibility),Alpha(Rim,.33f*Visibility),Alpha(Rim,0),Alpha(Rim,.042f*Visibility));
            P.Light.Strip(Front,Spur,.041f,.01f,Alpha(Crest,Visibility),Alpha(Rim,Visibility*.382f));
        }
    }
}
void FLightshow::Charge(V Start,V End,float Radius,float Age)
{
    const V Lead=Toward(Start,End)*Rule::RushLead;
    WarningLane(Start+Lead,End+Lead,Radius,Age,EForewarning::Charge);
    const float Yaw=Lead.yaw();
    Halo(End+Lead,Radius,.034f,Alpha(Honey,.81f),Yaw-Pi*.5f,Yaw+Pi*.5f,24);
    Halo(Start+Lead,Radius,.034f,Alpha(Honey,.59f),Yaw+Pi*.5f,Yaw+Pi*1.5f,24);
}
void FLightshow::Score(const Fighter& F)
{
    if(!F.busy())return;
    Action A=F.act.action;
    float T=F.act.clock;
    const auto& Time=B.book.time(A);
    float Windup=Ramp(0,Time.open,T);
    if(F.wolf())
    {
        if(T<Time.open&&(A==Action::WolfPounce||A==Action::WolfSpring||A==Action::WolfRushBite))
        {
            V Chin=F.motion().pose(B.book,1).end;
            P.Fire.Flare(Chin,.144f,Alpha(Gold,Windup*.82f),52,.1f);
            for(int I=0;I<6;I++)
            {
                float U=Cycle(Now*2.12f+Random(I+F.id*3));
                V Dot=Chin+F.dir()*(.029f+.468f*U)+F.dir().right()*((Random(I)-.5f)*U*.53f)-Up*.18f*U;
                P.Fire.Flare(Dot,.039f,Alpha(Moon,.45f*(1-U)),49);
            }
        }
        return;
    }
    if(Ordinary(A))
    {
        if(T<Time.open)
        {
            V Edge=F.motion().pose(B.book,1).end;
            float Glow=Ease(.24f,.932f,Windup);
            P.Fire.Flare(Edge,F.giant?.88f:.38f,Alpha(B.interruptible(F)?Wheat:Honey,Glow*.873f),52,.258f);
            if(A==Action::HartLowSweep)
            {
                V Base=Ground(F.at());
                Halo(Base,3.177f,.017f,Alpha(Honey,Glow*.71f),F.dir().yaw()-1.233f,F.dir().yaw()+1.233f,32);
            }
        }
        return;
    }
    if(!F.primary())return;
    Calling(F);
    if(A==Action::HartFireFlask&&T>.216f&&T<Time.open)
    {
        // Draw from the belt, bring up the wick, then pass to the projectile.
        const auto Hand=F.motion().pose(B.book,1).offhand;
        Flask(Hand,F.dir(),.39f*Windup,Ease(.309f,.487f,T));
    }
    if(A==Action::HartJudgement){Sentence();return;}
    if(A==Action::HartNightfall&&T<Rule::Drop)
    {
        Downdraft(F);
        FaultMark(Cast.goal,T);
    }
    if(A==Action::HartHartCharge&&T<Rule::RunAt)Charge(Cast.origin,Cast.goal,Rule::Girth,Ramp(0,Rule::RunAt,T));
    if(A==Action::HartStomp&&T<Time.open)Mark(Cast.goal,Rule::Heel,Windup,Honey);
    if(A==Action::HartEchoCall&&T<Time.open)FBriarEffects{*this}.Call(Windup);
    if(A==Action::HartFireFront&&T<Time.open)FBriarEffects{*this}.FlareHand(Windup);
    if(A==Action::HartStormRift&&T>Rule::Spring&&T<Rule::Strike)
    {
        float Intensity=Ease(Rule::Spring,Rule::Align,T);
        auto Plant=Ritual::read(B,F);
        V Tip=Mix(F.motion().pose(B.book,1).end,Plant.heart,Plant.mix);
        Glisten(Tip,.807f,Intensity,Ice);
        if(T<Rule::Align)return;
        for(int I=0;I<(F.life<Rule::PackTwo?3:1);I++)
        {
            const V Dir=Rule::WaveCourse(Cast.heading,I);
            const float Radius=Rule::WaveWidth(I)*.5f+Rule::WaveMargin;
            const V Near=F.at()+Cast.heading*Rule::WaveLead;
            float Reach=0;
            for(float Across:{-Radius,0.f,Radius})
            {
                V Foot=Near+Dir.right()*Across;
                float Length=Gap(Foot,Land.halt(Foot,Foot+Dir*(Rule::WavePace*Rule::WaveSeconds),B.radius()));
                Reach=FMath::Max(Reach,Length);
            }
            WarningLane(Near,Near+Dir*Reach,Radius,Ramp(Rule::Align,Rule::Strike,T),EForewarning::Rift);
        }
    }
}
void FLightshow::Sentence()
{
    float T=Cast.clock;
    if(T>Rule::Caution+Rule::Circuit)return;
    bool Charging=T<Rule::Caution;
    const float Glow=Ease(0,Rule::Caution,T);
    const auto Stroke=Ritual::read(B,K);
    const V Root=Cast.goal,Source=Stroke.heart;
    const Tint Copper(1.f,.231f,.026f),Pearl(1.f,.937f,.781f),Rust(.431f,.029f,.005f);
    if(Stroke.mix>.1f)
    {
        // The two inset coals on the bit and the hub under them are one
        // emitter. It follows the axe down, then stays fixed in the ground.
        const V Axis=YawBy(Stroke.axe.forward.cross(Stroke.axe.side),K.dir());
        const float Heat=(.81f+.179f*std::cos(27.14f*T))*Stroke.mix*Glow;
        for(float Side:{1.f,-1.f})
        {
            const V Coal=Source+Axis*(Side*.112f*K.root.size);
            Glisten(Coal,.491f+Stroke.ring*.728f,Heat,Wheat);
            P.Fire.Flare(Coal,.979f,Alpha(Copper,.725f*Heat),50,-T*1.17f);
            P.Fire.Flare(Coal,.41f,Alpha(Pearl,.91f*Heat),49);
        }
        Lights.Offer(Source+Up*.28f,Gold,(9.1f+Stroke.ring*6.92f)*Heat,4.31f,2.81f*Heat);
    }
    if(!Charging)
    {
        const float Age=T-Rule::Caution;
        if(Age<.64f)
        {
            EarthBreak(Root,Age,1.35f,Cast.id,Honey,.836f);
            Hail(Source,Up,Age,33,Cast.id+73,8.16f,Wheat);
            Spray(Ground(Root),Age,.59f,Cast.id,Tint(.35f,.201f,.12f));
        }
        for(int J=0;J<14+Quality*4;++J)
        {
            const float U=Cycle(Age*1.93f+Random(Cast.id*167+J));
            const V Out=Face(J*2.39996f);
            V Dart=Ground(Root+Out*(.53f+U*.647f),.21f+U*U*(.95f+1.54f*Random(J,1)));
            V Drift=Up*(.07f+.19f*U)+Out*.03f;
            P.Light.Strip(Dart-Drift,Dart,.007f,.022f,Alpha(Copper,0),Alpha(Wheat,1-U));
            P.Fire.Flare(Dart,.089f,Alpha(Honey,.81f*(1-U)),49);
        }
    }
    for(int I=0;I<2;I++)
    {
        V Dir=B.rites.ray*(I?-1.f:1.f),Side=Dir.right();
        const float Length=Rule::RayReach;
        const V End=Root+Dir*Length;
        if(Charging)
        {
            WarningLane(Root,Land.halt(Root,End,B.radius()),Rule::RayHalf,Glow,EForewarning::Judgement);
            const float Angle=Dir.yaw();
            for(float R:{3.27f,7.24f,10.86f})
            {
                float Travel=.474f*Cycle(T*1.37f)+.24f;
                Halo(Root,R,.036f,Alpha(Honey,.648f),Angle,Angle+Travel,32);
                V Normal=Face(Angle+Travel),Step=Normal.right();
                V Peak=Ground(Root+Normal*R);
                for(float Sign:{-1.f,1.f})
                    Road(Peak,Peak-Step*.421f+Normal*(Sign*.235f),.041f,Alpha(Gold,.842f));
            }
            V Peak=Ground(Root+Dir*.511f,.13f);
            if(Stroke.drive>.01f)Thunder(Source,Peak,.034f,I+11,Stroke.drive);
            Glisten(Peak,.972f*Glow,Glow,Honey);
            Lights.Offer(Peak,Honey,4*Glow,3.35f,.72f);
            continue;
        }
        // The rotating diameter and damage use the same heading, with the
        // ground reference in the center and spent light always trailing.
        const float Backspin=(Tau/Rule::Circuit)*B.rites.turn;
        const float Live=T-Rule::Caution;
        const int Cuts=Quality?47:35;
        V Before=Source,PrevTwist{};
        V LastFloor=Ground(Before),LastEdge=LastFloor;
        V Strand=Before;
        const int Band=Cast.id*111+I*29;
        for(int J=1;J<=Cuts;J++)
        {
            const float U=float(J)/Cuts;
            const float Dist=Length*U;
            const V Base=Root+Dir*Dist;
            const V At=Ground(Base,Mix(Source.z-Root.z,.994f,Ease(0,.097f,U)));
            const float A=Ease(.024f,.108f,U);
            const float Wave=U*37.9f-Now*16.4f+I*Pi;
            const V Twist=(Side*std::cos(Wave)+Up*std::sin(Wave))*(.197f+.078f*A);
            const V Foot=Ground(Base,.077f);
            const float Pulse=.6f+.31f*std::cos(Wave*.77f);
            P.Silk.Strip(Before,At,.283f,.28f,Alpha(Rust,.852f),Alpha(Rust,.784f));
            P.Fire.Strip(Before,At,.483f+.11f*Pulse,.49f+.12f*Pulse,Alpha(Ember,.611f),Alpha(Copper,.695f),58);
            // Hot moving knots under a broken vapor sheath. The centre
            // and the floor shadow still use the measured ray exactly.
            const float Heat=.5f+.5f*std::sin(Wave*1.78f+1.39f*std::sin(Wave*.712f));
            const float TwistPhase=Wave*.596f;
            const V Outer=At+(Up*std::cos(TwistPhase)+Side*std::sin(TwistPhase))*(.243f+.139f*Heat);
            P.Light.Strip(Strand,Outer,.018f+.008f*Heat,.012f,Alpha(Wheat,.57f*Heat),Alpha(Ember,.8f*Heat));
            Strand=Outer;
            if(Quality&&J%2==1)
            {
                const float Scatter=Random(Band+J,3);
                const float Flame=Cycle(.14f*Dist-3.5f*Now+.18f*Scatter);
                const V Drift=Up*(.244f+.159f*Heat)-Side*(Backspin*(.18f+.1f*Scatter));
                P.Fire.Brush(Outer+Drift*.339f,Dir*(.367f+.209f*Heat),Drift,Alpha(Honey,.427f*Pulse),
                       (int(Now*29+Scatter*31)+J)&31);
                const V Vapour=Foot+Up*(.116f+.519f*Flame)-Side*(Backspin*.45f);
                P.Cloud.Flare(Vapour,.328f+.433f*Flame,Alpha(Ash,.478f*std::sin(Flame*Pi)),32+int(15*Flame),J*.739f);
            }
            P.Light.Line(Before,At,.153f,Alpha(Copper,.942f));
            P.Light.Line(Before,At,.078f,Alpha(Pearl,.981f));
            P.Light.Line(Before+PrevTwist,At+Twist,.034f,Alpha(Wheat,.847f));
            P.Light.Line(Before-PrevTwist,At-Twist,.027f,Alpha(Gold,.803f));
            P.Fire.Strip(Before+PrevTwist,At+Twist,.217f,.19f,Alpha(Ember,.482f),Alpha(Copper,.32f),59);
            P.Light.Quad(LastFloor,Foot,At,Before,Alpha(Ember,.24f),Alpha(Honey,.16f),Alpha(Copper,.133f),Alpha(Ember,.13f));
            // Edge of the lit band is the half width used by the hit check.
            const V Boundary=Foot+Side*Rule::RayHalf;
            if(J>1)P.Light.Line(LastEdge,Boundary,.019f,Alpha(Gold,.36f+.34f*Pulse));
            P.Fire.Brush(Foot,Side*.643f,Dir*.541f,Alpha(Ember,.453f),48);
            const int Id=Cast.id*157+J*29+I;
            const float Age=Cycle(Now*3.27f+Random(Id));
            const V Scorch=Ground(Root+YawBy(Dir,-Backspin*FMath::Min(.16f,Live))*Dist,.065f);
            P.Cloud.Strip(Scorch,Foot,.33f,.413f,Alpha(Flint,0),Alpha(Flint,.72f),49);
            P.Fire.Strip(Scorch,Foot,.084f,.29f,Alpha(Ember,0),Alpha(Honey,.593f*A),56+(J&3));
            // Debris from the sweeping wall always follows its angular motion.
            // No forecasting light falls on the safe side of the moving diameter.
            if(J%3==0&&J>2)
            {
                const float Fly=Cycle(2.743f*Now+Random(Band+J,9));
                const V Old=YawBy(Dir,-Backspin*FMath::Min(.231f*Fly,Live));
                const V Coal=Ground(Root+Old*Dist,.098f+Fly*(1-Fly)*(1.44f+2.23f*Random(J,4)));
                const float Flare=std::sin(Pi*Fly);
                P.Steel.Facet(Coal,Old*.067f*Flare,Old.right()*.043f*Flare,.039f*Flare,Flint);
                P.Fire.Flare(Coal,.132f,Alpha(Honey,Flare*.713f),49);
            }
            if(J%2==0)
            {
                const V Old=YawBy(Dir,-Backspin*FMath::Min(.31f*Age,Live));
                const V Point=Ground(Root+Old*(Dist+.34f*Age),.071f+Age*(1-Age)*(1.9f+2.61f*Random(Id,7)));
                P.Light.Strip(Point,Point-Old.right()*(.13f+.31f*Age),.025f,.003f,Alpha(Wheat,1-Age),Alpha(Ember,0));
                P.Fire.Flare(Point,.154f,Alpha(Gold,1-Age),49);
                if(Quality>0&&J%6==0)P.Cloud.Flare(Point,.38f+.54f*Age,Alpha(Ash,.523f*(1-Age)),32+int(Age*15),J*.621f);
            }
            if(J%4==0)P.Fire.Flare(At,.419f,Alpha(Gold,.365f*Pulse),52+J%3,Wave*.12f);
            if(J%(Cuts/3)==3)Lights.Offer(At,Honey,6.67f,4.3f,Fade(At)*2.05f/(1+.24f*Gap(At,H.at())));
            PrevTwist=Twist;
            Before=At;LastFloor=Foot;LastEdge=Boundary;
        }
        Glisten(Source+Dir*.517f,.874f,.77f,Gold);
    }
}
void FLightshow::Coronation()
{
    if(B.phase>4.56f)return;
    const V Origin=H.at();
    float T=B.phase;
    float Burst=Ease(.04f,.367f,T)*(1-Ease(.396f,1.21f,T));
    float Ribbon=Ease(.03f,.71f,T)*(1-Ease(1.172f,3.95f,T));
    Glisten(Origin+Up,2.68f,Burst,Gold);
    Lights.Offer(Origin+Up*1.36f+P.View.toEye*.41f,Gold,11.4f*Burst+3.7f*Ribbon,5.46f,1.86f);
    Hail(Origin+Up,Up,T,55,92,9.21f,Wheat);
    for(int I=0;I<85;I++)
    {
        float Rate=Random(I,44)*.43f+.511f;
        float U=Cycle(T*Rate+Random(I,36));
        float R=(.38f+Random(I,22)*1.153f)*(.863f+.41f*U);
        V Dir=Face(I*2.398f+U*Pi);
        V Base=Origin+Dir*R+Up*(U*3.91f);
        float A=std::sin(Pi*U)*Ribbon;
        if(I%4==0)
            P.Fire.Flare(Base,.136f+.271f*Random(I,19),Alpha(Wheat,A),50,U*1.24f);
        else
            P.Light.Strip(Base,Base-Up*(.056f+U*.487f),.017f,.004f,Alpha(Gold,A),Alpha(Honey,0));
    }
    for(int I=0;I<16;I++)
    {
        V Dir=Face(I*Pi*.125f);
        V At=Ground(Origin+Dir*.73f),Side=Dir.right()*.078f;
        float Rise=5.75f*Burst*(1-.477f*Random(I,4));
        P.Light.Quad(At+Side,At-Side,At+Up*Rise-Side*.16f,At+Up*Rise+Side*.16f,
            Alpha(Gold,.187f*Burst),Alpha(Gold,.24f*Burst),Alpha(Wheat,0),Alpha(Wheat,0));
    }
    float Progress=Ease(.164f,1.18f,T);
    if(T<1.18f)Halo(Origin,.317f+Progress*4.24f,.067f,Alpha(Gold,Burst*(1-Progress)));
}
}
