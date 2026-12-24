#include "Practice/Illumination.h"
#include "Studio/DESignatures.h"

namespace DEPlay
{
// A wake is only drawn from the space actually traversed by the body.
// Make up the trailing part from the launch socket, never from the aim point.
void FLightshow::RushWind(const Fighter& F,float Speed,bool Horns)
{
    if(Speed<.006f)return;
    const float Span=Gap(F.at(),F.act.origin);
    if(Span<.074f)return;
    const V Forward=Toward(F.act.origin,F.at(),F.dir());
    const V Side=Forward.right();
    const auto Pose=F.motion().pose(B.book,1);
    const V Chest=Horns?Pose.chest:Pose.shoulder;
    const V Feet=Ground(F.at());
    const float T=F.act.clock;
    const float Scale=Horns?1.62f:1.f;
    const float Distance=(std::min)(Span,Scale*3.3f);
    const Tint Key=Horns?Tint(1,.205f,.035f):Tint(1,.682f,.247f);
    for(int I=0;I<5;++I)
    {
        const float Sign=I%2?-1.f:1.f;
        float Out=Scale*(.071f+I*.047f);
        const V Start=Chest+Side*Sign*Out+Up*((I-1)*.078f)*Scale;
        V Before=Start;
        float Last=0;
        for(int J=1;J<=12;++J)
        {
            float U=J/12.f;
            float Curl=T*15.21f+I*2.613f-U*5.63f;
            float Turn=U*(.52f-.41f*U);
            V After=Start-Forward*(U*Distance*(.99f-.106f*I))+
                Side*(Out*U*Sign+Turn*std::cos(Curl)*Scale)+Up*(U*.176f+Turn*.619f*std::sin(Curl));
            float A=Speed*std::sin(U*Pi)*(.97f-I*.134f);
            P.Fire.Strip(Before,After,.079f*Scale,.076f*Scale,Alpha(Key,Last*.586f),Alpha(Key,A*.586f),58);
            P.Light.Strip(Before,After,Scale*(.007f+.018f*Last),Scale*(.007f+.018f*A),Alpha(Wheat,Last),Alpha(Key,A));
            Last=A;Before=After;
        }
    }
    for(int I=0;I<10+Quality*3;++I)
    {
        const int KeyId=F.act.id*273+I*67;
        float U=Cycle(Random(KeyId)+T*2.23f);
        float Sign=I%2?1.f:-1.f;
        float Age=std::sin(Pi*U)*Speed;
        float Wide=(.154f+.37f*Random(KeyId,4)+.44f*U)*Scale;
        V Dust=Ground(Feet-Forward*(U*Distance)+Side*(Sign*Wide),.08f+(1.063f*U*U+.073f)*Scale);
        P.Cloud.Flare(Dust,(.28f+.48f*U)*Scale,Alpha(Tint(.553f,.381f,.214f),Age*.64f),32+int(U*15),Sign*U*1.63f,.73f);
        V Chip=Dust+Up*(.38f*std::sin(U*Pi));
        P.Steel.Facet(Chip,Side*(.084f*Age),Forward*(.052f*Age),.046f*Age,Ash);
        if(I%3==0)P.Light.Strip(Chip,Chip-Forward*.36f,.016f,.001f,Alpha(Key,Age),Alpha(Ember,0));
    }
    for(float Sign:{-1.f,1.f})
    {
        V Last=Chest+Side*Sign*.132f*Scale;
        for(int J=1;J<=15;J++)
        {
            const float U=J/15.f;
            const float Wave=.065f*std::sin(12.72f*U-T*17.1f);
            const float A=Speed*(1-U)*Ease(0,.21f,U);
            const V Shell=Chest-Forward*(Distance*U)+Side*(Sign*Scale*(.13f+.72f*std::sqrt(U)+Wave))-Up*(Scale*U*.52f);
            const V FadeOut=Up*(Scale*U*.623f);
            P.Silk.Quad(Last,Shell,Shell-FadeOut,Last-FadeOut,Alpha(Flint,.39f*A),Alpha(Flint,.39f*A),Alpha(Flint,0),Alpha(Flint,0));
            P.Light.Strip(Last,Shell,.045f*Scale,.031f*Scale,Alpha(Key,A),Alpha(Horns?Ember:Wheat,A));
            P.Fire.Strip(Last,Shell,.125f*Scale,.153f*Scale,Alpha(Key,A*.47f),Alpha(Key,A*.33f),58);
            Last=Shell;
        }
    }
    Glisten(Chest,.361f*Scale,Speed*.85f,Key);
    Lights.Offer(Chest,Key,Speed*3.28f,1.84f*Scale,Speed*.83f);
}

void FLightshow::WeaponCue(const Fighter& F)
{
    const auto A=F.act.action;
    if(!Ordinary(A)||A==Action::HeroExecutioner||
       A==Action::HeroBladestorm)return;
    const bool Giant=F.giant;
    const auto& Track=B.book[A];
    float T=F.act.view(F.act.clock);
    float Hot=0,Move=0;
    for(const auto& Window:Track.passes)
    {
        const float Open=Window.start,Finish=Window.end;
        float Strength=Ease(Open-(Giant?.196f:.102f),Open,T)*(1-Ease(Finish-.026f,Finish+.079f,T));
        Hot=FMath::Max(Hot,Strength);
        Move=FMath::Max(Move,Strength*Ease(Open-.018f,Open+.041f,T));
    }
    if(Hot<=.002f)return;
    const auto Hand=F.motion().pose(B.book,1);
    const auto Style=DEPaint::Stroke(A,F.wake.size()&&F.wake[F.wake.size()-1].move==A?F.wake[F.wake.size()-1].serial%32:0);
    const Tint Heat=Style.edge;
    const V Tip=Hand.end;
    const bool Circle=A==Action::HeroReapingCircle||A==Action::HartThornWheel;
    const float Size=Giant?1.64f:Circle?1.27f:1.f;
    const V Poll=Mix(Hand.grip,Tip,F.traveler()?.411f:.838f);
    // Thin travelling bevel rather than a glow down the whole shaft.
    P.Light.Strip(Poll,Tip,.008f,.022f*Size,Alpha(Heat,0),Alpha(Style.hot,.796f*Hot));
    Glisten(Tip,.222f*Size,Hot*.742f,Heat);
    Lights.Offer(Tip,Heat,(1.59f+2.29f*Move)*Hot,1.88f*Size,.615f*Hot);
    if(!F.wake.size()||Move<.007f)return;
    const auto& Newest=F.wake[F.wake.size()-1];
    if(Newest.move!=A)return;
    Flourish(F);
    // Skips over grass and grit only when the sampled edge is close to
    // the ground. Never emit a contact flash for a missed player.
    const float Near=1-Ease(.12f,Giant?.81f:.47f,Tip.z-Land.level(Tip));
    if(Near<.01f&&!Circle)return;
    const int Count=Quality==0?5:10;
    for(int I=0;I<Count;I++)
    {
        const int Step=(F.wake.size()-1)-I*3;
        if(Step<0)break;
        const auto& Q=F.wake[Step];
        if(Q.move!=A||Q.serial!=Newest.serial)break;
        float FadeIn=Q.fade()*Move*(1-float(I)/Count);
        float Low=1-Ease(.11f,.702f,Q.outer.z-Land.level(Q.outer));
        if(Circle||Low>.026f)
        {
            const V Toe=Ground(Q.outer,.071f+Q.age*1.44f);
            if(!(I%3))P.Cloud.Flare(Toe,.41f+.29f*Size,Alpha(Tint(.579f,.432f,.277f),FadeIn*.47f),
                                   32+int(15.f*Sat(Q.age/Q.life)),Q.roll,.48f);
            if(Low>.02f)
            {
                V Fly=Toe+Q.motion.flat()*(Q.age*1.07f)+Up*(.277f*Random(I));
                P.Light.Strip(Fly,Fly-Q.motion.flat()*.237f,.016f,.002f,Alpha(Style.hot,Low*FadeIn),Alpha(Heat,0));
            }
        }
    }
}

void FLightshow::Techniques()
{
    const auto A=H.act.action;
    const float T=H.act.view(H.act.clock);
    if(A==Action::HeroCharge)Sunlance();
    if(A==Action::HeroHeroicLeap)
    {
        const float U=Ramp(0,B.book.time(A).open,T);
        if(U>.046f&&U<1&&H.lift>0)
        {
            Halo(H.act.goal,Rule::Nova,.019f,Alpha(Gold,.493f));
            const V End=H.motion().pose(B.book,1).end;
            const float Draw=Ease(.17f,.53f,U);
            Glisten(End,.318f+.194f*Draw,Draw*.83f,Moon);
            Lights.Offer(End,Ice,Draw*4.9f,2.38f,Draw*.861f);
            const float Span=(H.at()-H.act.origin).flat().len();
            const V Track=Toward(H.act.origin,H.at(),H.dir());
            const float Curl=Ease(.02f,.31f,U)*(1-Ease(.74f,1.f,U));
            // Readable in silhouette over water. The strands turn over at
            // the top of the arc and tear away before landing.
            for(float S:{-1.f,1.f})
            {
                V Tail=H.at()+Track.right()*S*.18f+Up*.168f;
                for(int J=1;J<=14;J++)
                {
                    const float AlongTrail=J/14.f,D=AlongTrail*FMath::Min(Span,2.72f);
                    V Q=H.at()-Track*D+Track.right()*S*(.18f+.52f*AlongTrail)+
                        Up*(.165f+AlongTrail*(U-.46f)*4.67f-.68f*AlongTrail*AlongTrail);
                    Q.z=FMath::Max(Q.z,Land.level(Q)+.033f);
                    P.Fire.Strip(Tail,Q,.116f,.087f,Alpha(Ice,Curl*(1-AlongTrail)*.64f),Alpha(Frost,Curl*(1-AlongTrail)*.53f),58);
                    P.Light.Strip(Tail,Q,.024f*(1-AlongTrail),.021f*(1-AlongTrail),Alpha(Moon,Curl*(1-AlongTrail)),Alpha(Ice,Curl*(1-AlongTrail)));
                    Tail=Q;
                }
            }
            for(int I=0;I<10;++I)
            {
                const float Life=Cycle(Random(I*19)+T*2.3f);
                const V Lag=H.dir()*(-Life*1.45f)+H.dir().right()*((Random(I,1)-.5f)*Life*1.17f);
                const V X=End+Lag+Up*(Life*(2.88f*U-1.57f));
                P.Light.Strip(X,X-Lag*.177f,.008f,.021f,Alpha(Ice,0),Alpha(Moon,Draw*(1-Life)));
            }
        }
    }
    if(A==Action::HeroBrace||A==Action::HeroPummel)
    {
        const auto Pose=H.motion().pose(B.book,1);
        if(A==Action::HeroBrace)
        {
            const float Shimmer=Cycle(T*.92f);
            const V Start=Mix(Pose.grip,Pose.end,.239f);
            const V At=Mix(Start,Pose.end,Shimmer);
            P.Light.Strip(Start,Pose.end,.012f,.016f,Alpha(Moon,.31f),Alpha(Ice,.44f));
            P.Fire.Flare(At,.171f,Alpha(Moon,.79f*std::sin(Pi*Shimmer)),50,.31f,.45f);
        }
        else
        {
            const float Press=Ease(.026f,.087f,T)*(1-Ease(.193f,.323f,T));
            P.Light.Strip(Pose.offhand-H.dir()*.368f,Pose.offhand,.004f,.034f,Alpha(Moon,0),Alpha(Wheat,.76f*Press));
            P.Fire.Flare(Pose.offhand,.274f,Alpha(Honey,.793f*Press),49);
            // Twist three bands around the fist during extension.
            const V Axis=H.dir(),Hand=Pose.offhand;
            for(int J=0;J<3;++J)
            {
                V Prev=Hand;
                for(int I=1;I<=9;++I)
                {
                    const float U=I/9.f,Angle=J*2.094395f+U*2.23f-T*18.f;
                    V X=Hand-Axis*(.617f*U)+(Up*std::sin(Angle)+Axis.right()*std::cos(Angle))*(.168f*U);
                    P.Light.Strip(Prev,X,.019f,.009f,Alpha(Wheat,Press*(1-U)),Alpha(Honey,Press*(1-U)));
                    Prev=X;
                }
            }
        }
    }
    if(B.fever<=0||B.finale.running())return;
    const float Age=Rule::BonusLeft-B.fever;
    const float Glow=Ease(0,.19f,Age)*Ease(0,.5f,B.fever);
    const float Buckle=Glow*(1-Ease(.29f,.824f,Age));
    const float Phase=Ramp(0,.72f,Age);
    const V Root=H.at();
    const V Axis=H.dir();
    const V Side=Axis.right();
    const float Power=Glow*(H.storm()?.23f:1.f);
    if(Buckle>.01f)
    {
        // Heat whips up the outside of the bracers. Keep the centre hollow
        // to preserve the stamped foot and the visible weapon in daylight.
        for(float S:{-1.f,1.f})
        {
            auto Path=[&](float D)
            {
                const float A0=Phase*5.29f-D*3.214f+.293f*S;
                const float Burn=std::sin(D*Pi);
                const V Out=(Side*std::cos(A0)+Axis*std::sin(A0))*S;
                return Root+Out*(.351f+.811f*D+.321f*Burn)+
                       Up*(.096f+(1-D)*2.089f*Ease(0,.586f,Phase)+.497f*Burn+.34f*Phase);
            };
            V L=Path(0);
            for(int I=1;I<=28;++I)
            {
                float D=I/28.f;
                V R=Path(D);
                float A0=std::sin(Pi*D)*Buckle;
                const V Normal=P.View.toEye.cross(R-L).unit();
                const Tint Inside=Alpha(Ember,.662f*A0),Outside=Alpha(Honey,.599f*A0);
                P.Fire.Quad(L+Normal*.111f,R+Normal*.141f,R-Normal*.141f,L-Normal*.111f,
                            Inside,Outside,Outside,Inside,58,1-D,1-D+1.f/28.f);
                P.Light.Strip(L,R,.028f,.031f,Alpha(Honey,A0),Alpha(Gold,A0));
                P.Light.Line(L+Up*.064f,R+Up*.064f,.01f,Alpha(Wheat,A0*.71f));
                if(I%3==1)
                {
                    const float Tilt=D*9.f+Phase*7.6f+S*2.2f;
                    const V Point=R+Up*((.15f+.31f*std::sin(Tilt))*A0+.26f)+Side*(.093f*std::sin(Tilt));
                    P.Fire.Strip(R,Point,.169f*A0,.024f,Alpha(Honey,.847f*A0),Alpha(Ember,0),56+(I&3));
                    P.Light.Strip(R,Point,.029f*A0,.002f,Alpha(Wheat,.858f*A0),Alpha(Ember,0));
                }
                L=R;
            }
        }
        // The first lift picks up leaves at the feet. Vary each launch
        // time so the moving silhouette reads even over the bright lane.
        for(int I=0;I<(Quality?23:12);++I)
        {
            const float Travel=Ramp(.016f+.231f*Random(I,13),.59f+Random(I,9)*.183f,Age);
            if(Travel<=0||Travel>=1)continue;
            const float Angle=I*2.39996f+Travel*(2.39f+Random(I,16)*.58f);
            const V Out=Face(Angle);
            const float Turbulence=.258f*std::sin(Travel*Pi*2.34f+I);
            const float Radius=(.813f+.673f*Random(I,15)+Turbulence)*(1-.581f*Travel);
            const V Leaf=Root+Out*Radius+Up*(.06f+Travel*(1.354f+1.33f*Random(I,7)));
            const V Drift=Out.right()*(.131f+Travel*.174f)+Up*(.157f+.084f*Travel);
            const float Heat=std::sin(Pi*Travel)*Buckle;
            if((I%3)==0)
            {
                P.Steel.Facet(Leaf,Drift*(Heat*.304f),Out*(Heat*.049f),.013f*Heat,Flint);
                P.Cloud.Flare(Leaf,.29f+.214f*Travel,Alpha(Ash,.597f*Heat),32+int(15*Travel),Angle);
            }
            else
            {
                P.Light.Strip(Leaf,Leaf-Drift,.024f,.005f,Alpha(Wheat,Heat),Alpha(Gold,0));
                P.Fire.Flare(Leaf,.115f,Alpha(Honey,Heat*.714f),49);
            }
        }
        // A crest rides up each hand, crossing into the shoulder as the chest opens.
        // Strands end on the wearer. They never reach into the attack lane.
        if(!H.storm())
        {
            const auto Pose=H.motion().pose(B.book,1);
            for(float S:{-1.f,1.f})
            {
                const V Hand=S<0?Pose.grip:Pose.offhand;
                const V Top=Pose.chest+Side*(S*.393f)+Up*.38f;
                const V Drift=Side*(.37f*S);
                const float Flame=std::sin(Phase*Pi)*Buckle;
                for(int J=0;J<4;J++)
                {
                    const float Q=J/4.f;
                    V Base=Mix(Hand,Top,Q);
                    V Tongue=Drift*(.286f+.274f*Q)+Up*(.36f+.184f*std::sin(Q*9.314f+27*Age));
                    P.Fire.Brush(Base+Tongue*.42f,P.View.right*.183f,Tongue*.659f,Alpha(Honey,Flame*.489f),(int(Age*29)+J*11)&31);
                }
                P.Fire.Flare(Hand,.297f,Alpha(Ember,Flame),49);
            }
        }
        if(Age>.183f)Spray(Root,Age-.183f,.51f,7913,Ash);
        for(int I=0;I<16;++I)
        {
            const float Fall=Ramp(.043f+.23f*Random(I+241),.57f+.25f*Random(I,63),Age);
            if(Fall<=0||Fall>=1)continue;
            const V Path=Face(2.39996f*I);
            const V X0=Root+Path*(.17f+(.48f+Random(I,4))*Fall)+Up*(.31f+Fall*(2.1f+1.1f*Random(I,7)));
            const float Flare=std::sin(Fall*Pi)*Buckle;
            P.Light.Strip(X0,X0-Up*.413f-Path*.137f,.025f,.003f,Alpha(Wheat,Flare),Alpha(Ember,0));
            P.Fire.Flare(X0,.173f,Alpha(Honey,Flare),49);
        }
        Lights.Offer(Root+Up*1.16f,Ember,9.6f*Buckle,3.3f,1.7f*Buckle);
    }
    for(int I=0;I<18;I++)
    {
        float U=Cycle(Now*1.26f+Random(I));
        V Radial=Face(Now*2.87f+I*2.397f);
        V X=Root+Radial*(.453f+.265f*U)+Up*(.359f+1.51f*U);
        P.Fire.Flare(X,.066f+.057f*Buckle,Alpha(I%3?Honey:Gold,Power*std::sin(Pi*U)),49);
        if(I%2)P.Light.Strip(X,X-Up*.11f-Radial*.04f,.011f,.002f,Alpha(Honey,Power*(1-U)),Alpha(Ember,0));
    }
    if(!H.storm()&&A!=Action::HeroExecutioner&&A!=Action::HeroLastStand)
    {
        const auto Pose=H.motion().pose(B.book,1.f);
        const float Pulse=.63f+.37f*std::sin(12.1f*Age);
        for(V Hand:{Pose.grip,Pose.offhand})
        {
            P.Fire.Flare(Hand,.235f,Alpha(Ember,Power*(.28f+.48f*Pulse)),49);
            for(int I=0;I<3;I++)
            {
                const float Q=Cycle(I*.3333f+Age*1.67f);
                const V EmberAt=Hand+Up*(Q*.44f)+Side*(.126f*std::sin(Age*11.f+I*2.17f));
                P.Fire.Brush(EmberAt,P.View.right*.135f,Up*.206f,Alpha(Honey,Power*.61f*(1-Q)),int(Q*31.f));
            }
        }
    }
    if(H.busy()&&!H.storm()&&A!=Action::HeroExecutioner)
    {
        const auto F=H.motion().pose(B.book,1);
        V End=Mix(F.end,F.grip,.06f);
        P.Light.Strip(Mix(F.grip,End,.234f),End,.009f,.011f,Alpha(Ember,Power*.64f),Alpha(Honey,Power*.38f));
    }
}
}
