#include "Practice/Illumination.h"
#include "Motion/Warning.h"
#include "Motion/RitualPose.h"

namespace DEPlay
{
// Currents follow actual weapon sockets and the support foot rather than a timer
// on the enemy's targeting cursor. All phase is derived from the combat clock.
void FLightshow::Calling(const Fighter& F)
{
    const Action A=F.act.action;
    const float T=F.act.clock;
    const V Here=F.at();
    const V Facing=F.dir(),Across=Facing.right();
    const int Token=F.act.id*73;
    if(A==Action::HartHartCharge)
    {
        const float Drive=Ease(.67f,Rule::RunAt+.17f,T)*(1-Ease(Rule::RunOff-.16f,Rule::RunOff+.09f,T));
        if(T>=Rule::RunAt)RushWind(F,Drive,true);
        if(T<Rule::RunOff)
        {
            const auto Pose=F.motion().pose(B.book,1);
            for(float Sign:{-1.f,1.f})
            {
                const float Rake=Ease(.29f,Rule::RunAt,T);
                V Shoulder=Pose.chest+Across*(Sign*.72f)+Facing*.23f;
                V Point=Shoulder+Facing*(.46f+.36f*Rake)+Up*(.59f-.71f*Rake);
                P.Fire.Strip(Shoulder,Point,.11f,.044f,Alpha(Orchid,.16f*Rake),Alpha(Ember,.73f*Drive),58);
                Glisten(Point,.38f,Rake*.77f,Honey);
                // A fork of air tears off each shoulder and lies back once
                // the charge commits. Its tip points along the chosen lane.
                V Last=Point;
                for(int J=1;J<=11;J++)
                {
                    const float U=J/11.f;
                    const float Pulse=Rake*(1-U*.67f);
                    const V X=Point+Across*(Sign*(.41f*U+.38f*std::sin(U*Pi)))+
                        Up*(U*(1.14f-U*.29f))-Facing*(U*U*(1.12f+1.57f*Drive));
                    P.Silk.Strip(Last,X,.081f*Pulse,.063f*Pulse,Alpha(Flint,.736f*Pulse),Alpha(Flint,.681f*Pulse));
                    P.Light.Strip(Last,X,.024f*Pulse,.017f*Pulse,Alpha(Ember,Pulse),Alpha(Wheat,.77f*Pulse));
                    if(J%3==1)
                    {
                        const V Tine=X+(Across*Sign*.28f+Up*.391f-Facing*Drive*.35f)*Rake;
                        P.Light.Strip(X,Tine,.033f*Pulse,.001f,Alpha(Honey,Pulse),Alpha(Wheat,0));
                    }
                    Last=X;
                }
                if(T<.81f)continue;
                for(int I=0;I<7;++I)
                {
                    const float U=Cycle((T-.81f)*3.71f+I/7.f);
                    V G=Ground(Here+Across*(Sign*(.64f+.71f*U))-Facing*(2.34f*U));
                    V Tip=G+Up*(.142f+U*(1-U)*Random(I,9)*1.86f);
                    P.Light.Strip(Tip,Tip+Facing*(.13f+.19f*Random(I,7)),.004f,.031f,Alpha(Ember,0),Alpha(Gold,Drive*(1-U)));
                }
            }
        }
        return;
    }
    if(A==Action::HartStormRift&&T<Rule::Strike)
    {
        const auto Pose=F.motion().pose(B.book,1);
        const float Q=Ease(.67f,Rule::Align,T);
        const float Flash=Ease(Rule::Align,Rule::Strike,T);
        const auto Plant=Ritual::read(B,F);
        const V End=Mix(Pose.end,Plant.heart,Plant.mix);
        const V Axis=YawBy(Plant.axe.side,F.dir());
        const V Grasp=Mix(Pose.grip,Plant.right,Plant.mix);
        ArcFlash(Grasp,End,Token,Q*.918f,.031f);
        ArcFlash(Mix(Pose.offhand,Plant.left,Plant.mix),End,Token+70,Flash,.019f);
        Lights.Offer(End,Ice,Q*(8.65f+7.1f*Flash),4.36f,Q*2.36f);
        if(T>Rule::Align)
        {
            const V Funnel=Ground(Here+F.act.heading*Rule::WaveLead);
            const V Pole=(End-Grasp).unit();
            const V Depth=Pole.cross(Axis).unit();
            // Electricity forks over both of the actual steel cheeks.
            for(float Sign:{-1.f,1.f})
            {
                V Horn=End+Axis*(Sign*.901f)+Pole*.348f;
                ArcFlash(End+Depth*.314f,Horn,Token+(Sign>0?19:37),.62f+.38f*Flash,.041f);
                ArcFlash(End-Depth*.314f,Horn,Token+(Sign>0?51:94),Flash,.031f);
                // The conductive edge catches before the cheeks. Match the
                // lightning to the bit as its plane rolls over the shoulder.
                const float Phase=Now*(11.16f+Sign*.617f);
                const float Surge=.57f+.41f*std::sin(Phase+Sign*.31f);
                const float Strain=Ease(Rule::Align,Rule::Align+.184f,T);
                const V Quill=End+Axis*Sign*(1.14f+.275f*Surge)+Depth*(.327f*std::sin(Phase));
                const V Beard=End+Axis*(.916f*Sign)-Pole*(.674f+.418f*Flash);
                const V Fore=Grasp+Depth*(.39f*Sign)-Pole*.196f;
                ArcFlash(Horn,Quill,Token+int(Sign*19),Strain,.026f+.013f*Surge);
                ArcFlash(Quill,Beard,Token+int(Sign*47),Strain,.034f+.013f*Surge);
                ArcFlash(Beard,Fore,Token+int(Sign*147),Strain*.75f,.024f);
                P.Fire.Flare(Quill,.794f,Alpha(Frost,.65f*Strain),49);
                P.Fire.Flare(Horn,.83f,Alpha(Moon,.481f*Strain),50,-Phase*.181f,.22f);
                P.Fire.Flare(Horn,.521f,Alpha(Ice,.867f*Flash),50,T*3.1f);
                if(Plant.drive>.01f)
                {
                    const float Past=T-.082f;
                    auto Previous=Ritual::sample(A,Past,F.root,Funnel-Up*.06f);
                    const V Old=Previous.heart+YawBy(Previous.axe.side,F.dir())*(Sign*.901f)+
                                YawBy(Previous.axe.forward,F.dir())*.348f;
                    P.Fire.Strip(Horn,Old,.241f,.069f,Alpha(Ice,.586f*Plant.drive),Alpha(Frost,0),59);
                    ArcFlash(Horn,Old,Token+int(Sign*936),Plant.drive,.036f);
                }
            }
            for(int I=0;I<12;I++)
            {
                float U=Cycle(T*1.36f+I/12.f);
                V X=Funnel+Face(I*2.3999f)*((1-U)*1.69f)+Up*(.083f+.91f*U*U);
                P.Fire.Flare(X,.091f,Alpha(Moon,std::sin(Pi*U)*Q),49);
            }
            // A downstroke only when the axe is actually arriving at the stone.
            if(T>Rule::Strike-.113f)ArcFlash(End,Funnel,Token+31,Ease(.85f,.99f,Flash),.056f);
        }
    }
    if(A==Action::HartStormRift||A==Action::HartBeamLeap)
    {
        const bool Volt=A==Action::HartStormRift;
        const float Height=Here.z-Ground(Here,0).z;
        const float Gain=Ease(.03f,.78f,Height);
        if(Gain>.03f)
        {
            const auto Pose=F.motion().pose(B.book,1);
            const V Back=Toward(Here,F.act.origin,Facing);
            const V Cross=Back.right();
            // The beam leap draws a pair of threads back to his palms.
            // Storm Rift stores a colder charge along the returning axe.
            for(float Sign:{-1.f,1.f})
            {
                const V Root=Mix(Pose.chest,Sign<0?Pose.grip:Pose.offhand,.393f)+Across*(Sign*.61f);
                V Last=Root;
                const Tint Fire=Volt?Ice:Orchid;
                for(int J=1;J<=17;++J)
                {
                    const float U=J/17.f;
                    const float Bend=U*(1-U);
                    const float Twist=T*7.5f-U*3.89f+1.14f*Sign;
                    const V At=Root+Back*(U*(Volt?2.64f:3.21f))+Cross*(Sign*Bend*1.94f)+
                        Up*(Bend*1.2f-U*.997f)+Across*(std::cos(Twist)*Bend);
                    float Energy=Gain*(1-U);
                    P.Silk.Strip(Last,At,.131f*Energy,.093f*Energy,Alpha(Flint,.58f*Energy),Alpha(Plum,.33f*Energy));
                    P.Fire.Strip(Last,At,.22f*Energy,.234f*Energy,Alpha(Fire,.64f*Energy),Alpha(Volt?Frost:Plum,.64f*Energy),58);
                    P.Light.Strip(Last,At,.026f*Energy,.012f*Energy,Alpha(Volt?Moon:Orchid,Energy),Alpha(Fire,Energy));
                    Last=At;
                }
            }
            for(int I=0;I<13;++I)
            {
                const float Pct=Cycle(T*2.67f+Random(Token+I));
                const float Strength=Gain*(1-Pct);
                const Tint Tone=Volt?Moon:Gold;
                V MarkAt=Mix(Here+Up*1.1f,Pose.chest,Random(I,2))+Cross*((Random(I)-.5f)*1.92f);
                MarkAt=MarkAt+Back*(Pct*2.33f)-Up*(Pct*.68f);
                P.Light.Strip(MarkAt,MarkAt+Back*(.07f+.6f*Random(I,6)),.016f,.002f,Alpha(Tone,Strength),Alpha(Tone,0));
                if(I%4==0)P.Cloud.Flare(MarkAt,.47f,Alpha(Ash,Strength*.56f),34+I);
            }
        }
        return;
    }
    if(A==Action::HartStomp&&T<B.book.time(A).open)
    {
        const float U=Ease(0,B.book.time(A).open,T);
        for(int I=0;I<20;++I)
        {
            const float R=Random(Token+I,2);
            V D=Face(I*2.3999f+R*.38f);
            V Pebble=Ground(F.act.goal+D*(.383f+R*1.25f),.07f+U*U*R*.535f);
            P.Steel.Facet(Pebble,D*(.105f*U),D.right()*(.073f*U),.082f*U,Flint);
            P.Fire.Flare(Pebble,.107f,Alpha(Honey,U*.84f),50);
        }
    }
    if(A==Action::HartEchoCall||A==Action::HartUnseal)
    {
        const auto Pose=F.motion().pose(B.book,1);
        const float U=Ramp(0,B.book.time(A).open,T);
        const float MixIn=Ease(.1f,.73f,U)*(1-Ease(.95f,1,U));
        if(MixIn<.01f)return;
        const bool Summon=A==Action::HartEchoCall;
        const V Anchor=Summon?Pose.offhand:Pose.chest;
        const Tint Kindled=Summon?Plum:Ember;
        for(int I=0;I<18;++I)
        {
            const float S=Cycle(Now*1.8f+Random(Token+I));
            const V D=Face(I*2.39996f+S*1.43f);
            const V Tip=Anchor+(D*(.6f+1.59f*Random(I,1))-Up*(.8f+1.4f*Random(I,3)))*(1-S);
            P.Silk.Strip(Tip,Tip+D*(.17f*(1-S)),.055f,.011f,Alpha(Flint,MixIn),Alpha(Flint,0));
            P.Fire.Flare(Tip,.135f,Alpha(I%4==0?Wheat:Kindled,MixIn*S),49);
        }
        Glisten(Anchor,.556f,MixIn,Summon?Plum:Honey);
        Lights.Offer(Anchor,Kindled,6.44f*MixIn,3.15f,MixIn);
    }
}

void FLightshow::ForkedGround(const Hazard& Z,float Weight)
{
    const bool Main=Z.kind==Risk::Front;
    const Tint Hue=Main?Tint(.039f,.364f,1):Tint(.403f,.104f,1);
    const Tint Hot=Main?Tint(.415f,.902f,1):Tint(.787f,.604f,1);
    const Tint Ink=Main?Tint(.008f,.021f,.146f):Tint(.058f,.009f,.122f);
    const V Run=Z.heading,Side=Run.right();
    const float Reach=Z.width*.5f+Rule::WaveMargin;
    const V Left=Ground(Z.at-Side*Reach,.116f),Right=Ground(Z.at+Side*Reach,.116f);
    const int Seed=Z.id*521;
    const float Clock=Z.age-Z.arm;
    const float Travel=FMath::Max(Z.speed*Clock,0.f);
    // A continuous thin filament marks the actual jump time. Broken crowns
    // and branches only form behind it, at differing heights and distances.
    const int Segments=Main?(Quality?26:18):14;
    const float Stage=Clock*13.7f;
    const int Cycle0=int(Stage);
    const float Blend=Ease(.13f,.88f,Cycle(Stage));
    auto Noise=[&](int Id,int Lane)
    {
        return Mix(Random(Id+Cycle0*41,Lane),Random(Id+(Cycle0+1)*41,Lane),Blend);
    };
    V Before=Left;
    for(int I=1;I<=Segments;++I)
    {
        const int Key=Seed+I*73;
        const float U=float(I)/Segments;
        const float Pulse=.517f+.428f*Noise(Key,0);
        const float Crest=std::sin(Pi*U);
        const float Height=(I==Segments?0:.072f*Crest+.157f*Noise(Key,1));
        const float Slip=FMath::Min(Travel,.232f-.413f*Crest+.07f*Noise(Key,3));
        const V Next=Ground(Mix(Left,Right,U)-Run*Slip,.113f+Height);
        const V Base=Ground(Mix(Left,Right,U),.049f);
        const V Prev=Ground(Mix(Left,Right,U-1.f/Segments),.048f);
        const float Gain=Weight*(.76f+.218f*std::sin(Pi*U));
        P.Silk.Quad(Prev,Base,Next,Before,Alpha(Ink,.103f*Gain),Alpha(Ink,.12f*Gain),
                    Alpha(Ink,.747f*Gain),Alpha(Ink,.761f*Gain));
        P.Fire.Strip(Before,Next,.33f,.296f,Alpha(Hue,.727f*Gain),Alpha(Hue,.704f*Gain),58);
        P.Light.Strip(Before,Next,.092f*Pulse,.086f*Pulse,Alpha(Hue,.943f*Gain),Alpha(Hot,.927f*Gain));
        P.Light.Line(Before,Next,.038f*Pulse,Alpha(Tint(.826f,.954f,1),Gain));
        if(I%2==0)
        {
            // Turbulent refraction immediately behind the lip. The actual
            // contact remains entirely inside the 32 cm sweep tolerance.
            const V Curl=Ground(Next-Run*FMath::Min(Travel,.32f+.41f*Noise(Key,4)),.087f);
            const V Rear=Curl-Run*.158f;
            P.Mist.Brush(Curl,Run*.581f,Side*.414f,Alpha(Ink,.637f*Gain),49);
            P.Fire.Strip(Next,Rear,.234f,.131f,Alpha(Hue,.615f*Gain),Alpha(Frost,0),59);
        }
        if(Main&&I%5==2)
        {
            const float Kick=Cycle(4.3f*Clock+Random(Key,2));
            const V Spur=Ground(Next-Run*FMath::Min(Travel,.207f+Kick*.973f)+
                         Side*(.157f-.314f*Noise(Key,1)),.031f+Kick*(1-Kick)*1.43f);
            V Kink=Mix(Next,Spur,.54f)+Up*(.27f*Noise(Key,9))+Side*(Noise(Key,7)*.45f-.22f);
            P.Light.Strip(Next,Kink,.035f,.015f,Alpha(Moon,Gain),Alpha(Ice,Gain));
            P.Light.Strip(Kink,Spur,.014f,.002f,Alpha(Ice,Gain),Alpha(Frost,.31f*Gain));
            P.Fire.Brush(Spur,Side*.261f,Run*.358f,Alpha(Hue,.318f*Gain),50);
            const float Chip=(.033f+.059f*Noise(Key,11))*(1-Kick);
            P.Steel.Facet(Spur,Side*Chip,Run*Chip*.84f,Chip*.73f,Flint);
        }
        if(I%4==2)
        {
            const float Spark=Cycle(Clock*4.36f+Random(Key,9));
            V Chip=Before-Run*(.476f*Spark)+Up*(.91f*Spark*(1.f-Spark));
            P.Steel.Facet(Chip,Side*.051f,Run*.062f,.042f,Flint);
            P.Fire.Flare(Next,.181f,Alpha(Hot,.741f*Gain),51,Noise(Key,5));
        }
        Before=Next;
    }
    if(Travel<.052f)return;
    const int Count=(Main?5:2)+(Quality?2:0);
    for(int I=0;I<Count;++I)
    {
        const int Key=Seed+I*2027;
        const float U=(I+.48f+.72f*(Noise(Key,3)-.5f))/Count;
        const float Pulse=.44f+.48f*Noise(Key,2);
        const V From=Ground(Mix(Left,Right,U),.136f);
        const float Radius=Main?2.741f:1.82f;
        const float Span=FMath::Min(Travel,Radius*(.306f+.44f*Random(Key,1)+.353f*Pulse));
        const float Bend=(U<.5f?-1.f:1.f)*(.791f+.21f*std::cos(Clock*6.21f+I));
        V Old=From;
        const int Nodes=Quality?12:7;
        for(int J=1;J<=Nodes;++J)
        {
            const int Salt=Key+J*53;
            const float Q=float(J)/Nodes;
            const float Across=(Noise(Salt,5)-.5f)*.443f+Bend*(.433f*Q+.26f*std::sin(8.19f*Q+I+Clock*6.64f));
            const V Next=Ground(From-Run*(Span*Q)+Side*(Across*Ease(0,.273f,Q)),.051f+.255f*Noise(Salt,8)*(1.f-Q));
            const float Power=Weight*(.46f+.54f*Pulse)*(1-Q*.75f);
            const float W=(Main?.039f:.027f)*(.51f+.49f*Noise(Salt,2));
            P.Silk.Strip(Old,Next,W*2.51f,W*2.66f,Alpha(Ink,Power),Alpha(Ink,.572f*Power));
            P.Fire.Strip(Old,Next,W*3.978f,W*3.7f,Alpha(Hue,Power*.479f),Alpha(Hue,Power*.486f),59);
            P.Light.Strip(Old,Next,W,W*.741f,Alpha(Hot,Power),Alpha(Hue,Power));
            if((J==4||J==8)&&Q<.85f)
            {
                V Branch=Ground(Next-Run*.387f-Side*(Bend*.318f),.084f);
                V Kink=Mix(Next,Branch,.39f)+Side*(Bend*.143f)+Up*.083f;
                P.Light.Strip(Next,Kink,.014f,.01f,Alpha(Hue,Power),Alpha(Hot,Power*.71f));
                P.Light.Strip(Kink,Branch,.01f,.001f,Alpha(Hot,Power*.68f),Alpha(Hue,0));
            }
            Old=Next;
        }
    }
    const V Point=Ground(Z.at,.412f);
    Lights.Offer(Point,Hue,(Main?14.45f:6.6f)*Weight,Main?3.91f:2.43f,Weight*(Main?2.517f:.77f));
}

void FLightshow::CinderCurl(const Hazard& Z,float Weight)
{
    // Stagger the curl across the width. A dark underside is discernible
    // against sunlit grass; the pale lip shows the same crest in blue hour.
    const V Run=Z.heading,Side=Run.right();
    const int Count=Quality>0?34:24;
    const float Time=Z.age-Z.arm;
    for(int I=0;I<Count;I++)
    {
        const float U=(I+.5f)/Count;
        const float R=Random(I+Z.id*113,11);
        const V Foot=Z.at+Side*((U-.5f)*Z.width);
        float Phase=Cycle(2.18f*Time+U*4.5f+.237f*R);
        float Glow=Weight*std::sin(Phase*Pi);
        const float Roll=.5f+.5f*std::sin(U*22.148f-Time*6.73f+1.47f*std::sin(U*19.7f+Time*3.9f));
        const float Lift=.287f+.193f*R+.151f*Roll;
        // The front is low enough to read as jumpable. Secondary flame,
        // smoke, ash and lift go into the slipstream, never ahead of it.
        const V Lip=Ground(Foot,.062f);
        const float Warm=(.32f+.37f*Roll+.25f*R)*Weight;
        const V Trail=Ground(Foot-Run*(.41f+.154f*R),.121f);
        const V Draft=Side*(.061f*std::sin(7.78f*Time+I*2.41f));
        const V Cowl=Trail+Up*(Lift*.43f)+Draft;
        const float Radiance=.7f+.254f*std::cos(23.64f*Time+U*65.91f);
        const Tint Core=MixColor(Tint(.943f,.089f,.012f),Tint(1,.447f,.098f),Roll*Radiance);
        const float Width=.277f+.102f*R;
        const int Frame=(int(Time*(25.f+R*5.1f)+I*7.81f))&31;
        P.Cloud.Brush(Trail,Side*(Width*1.34f),Run*.571f,Alpha(Tint(.039f,.009f,.003f),.871f*Weight),48);
        P.Mist.Brush(Cowl,P.View.right*Width,Up*(Lift*.74f)-Run*(.193f+.127f*Roll)+Draft,
                     Alpha(Core,Warm),Frame);
        P.Fire.Strip(Lip-Run*.426f,Lip-Run*.016f,.287f,.131f,Alpha(Ember,.026f),Alpha(Honey,Warm*.41f),56+(I&3));
        if(I%2&&Quality>0)
        {
            const float Burn=Cycle(2.79f*Time+.913f*R+U*2.61f);
            const float Heat=std::sin(Pi*Burn)*Warm;
            const V Start=Trail-Run*(.341f*Burn);
            const V Smoke=Start-Run*(.231f+.467f*Burn)+Up*(.197f+.422f*Burn);
            P.Cloud.Flare(Smoke,.29f+.321f*Burn,Alpha(Ash,.572f*Heat),32+int(15*Burn),I*1.17f);
            const V Sway=Up*(.141f+.163f*Roll)-Run*.23f-Draft;
            P.Fire.Brush(Start+Sway,P.View.right*Width*.793f,Sway,Alpha(Ember,.442f*Heat),Frame);
            const V Coal=Smoke+Side*(.249f*R-.125f)+Up*(.17f+.291f*R);
            P.Light.Strip(Coal,Coal+Run*(.081f+.198f*R)-Up*.142f,.017f,.002f,Alpha(Wheat,Heat),Alpha(Ember,0));
            P.Fire.Flare(Coal,.083f*Heat,Alpha(Gold,Heat*.547f),49);
        }
        auto Find=[&](float Q)
        {
            return Ground(Foot-Run*(.13f+.171f*std::sin(Pi*Q)+.36f*Q*Q)
                         +Side*(.154f*std::sin(2.9f*Q+I)),.089f+Lift*(1.61f*Q-.742f*Q*Q));
        };
        V Prev=Find(0);
        for(int J=1;J<=4;++J)
        {
            const float F=J*.25f;
            V Next=Find(F);
            float Heat=Glow*(1-F*.7f);
            P.Fire.Strip(Prev,Next,.14f*(1.24f-F),.106f*(1-F),Alpha(Honey,.64f*Heat),Alpha(Ember,Heat),56+(I&3));
            if(I%2)P.Light.Strip(Prev,Next,.026f*(1-F),.009f,Alpha(Wheat,Heat),Alpha(Ember,.447f*Heat));
            Prev=Next;
        }
        V EmberAt=Prev-Run*(Phase*.64f)+Up*(Phase*(1-Phase)*1.06f);
        if(I%3==0)P.Fire.Flare(EmberAt,.138f*Glow,Alpha(Wheat,Glow),50,R*Pi);
        if(I==Count/2||I==Count/6||I==Count*5/6)
            Lights.Offer(Ground(Foot,.53f),Honey,(4.63f+.81f*Glow)*Weight,3.74f,Weight*1.16f);
    }
}
}
