#include "Practice/Illumination.h"
#include "Motion/ClosingStroke.h"

namespace DEPlay
{
namespace
{
const Tint Claret(.116f,.002f,.005f),Wet(.312f,.006f,.012f),Wine(.033f,.001f,.004f);
const Tint Deep(.352f,.004f,.012f),Red(.996f,.034f,.015f),Hot(1,.546f,.196f);
}

void FLightshow::Spatter(V Point,V Direction,float Size,float FadeOut,int Seed)
{
    if(FadeOut<.013f||Size<.013f)return;
    const V D=Direction.flat().sq()>.05f?Direction.flat().unit():Face(Seed*.73f);
    const V S=D.right();
    const V Foot=Ground(Point,.031f);
    // Broken pools follow the heightfield. Edge islands have the same
    // drag direction as the blood that reached the surface.
    auto Patch=[&](V M,float Long,float Wide,float A,int Key)
    {
        const V Base=Ground(M,.034f);
        V R=Base+D*Long;
        const int Count=Quality?15:10;
        for(int I=1;I<=Count;++I)
        {
            float T=Tau*I/Count;
            float Scale=I==Count?1.f:.683f+.533f*Random(Key+I,8);
            V Edge=Ground(Base+(D*(Long*std::cos(T))+S*(Wide*std::sin(T)))*Scale,.035f);
            V Mid=Ground(Mix(R,Edge,.54f),.038f);
            P.Silk.Quad(Base,R,Mid,Edge,Alpha(Wine,.97f*A),Alpha(Claret,.74f*A),
                        Alpha(Wet,.807f*A),Alpha(Claret,.74f*A));
            R=Edge;
        }
    };
    Patch(Foot,.447f*Size,.283f*Size,FadeOut,Seed);
    Patch(Foot+S*(.191f*Size)-D*.157f*Size,.297f*Size,.168f*Size,.92f*FadeOut,Seed+83);
    for(int J=0;J<(Quality?32:16);++J)
    {
        const int Key=Seed+J*79;
        const float Across=Random(Key,2)-.5f;
        const float Dist=Random(Key,3);
        const float Span=(.03f+.083f*Random(Key,4))*(1-.55f*Dist)*Size;
        const V X=Ground(Foot+(D*(Dist*1.45f-.39f)+S*(Across*(.728f+.682f*Dist)))*Size,.046f);
        const V Tip=Ground(X+(D+S*Across)*Span,.048f);
        P.Silk.Strip(X,Tip,.41f*Span,.14f*Span,Alpha(Wine,.926f*FadeOut),Alpha(Wet,.796f*FadeOut));
        if(J%7==2)P.Cloud.Brush(X,D*(Span*1.31f),S*(Span*.893f),Alpha(Wet,.845f*FadeOut),49);
    }
}

void FLightshow::BloodFan(V Point,V Direction,float Age,int Seed,float Size,bool Sever)
{
    if(Age<0||Age>1.57f)return;
    const V D=Direction.unit(),Side=D.flat().sq()>.08f?D.right().unit():P.View.right;
    const float Arc=Sever?1.244f:.865f;
    const int Many=(Sever?55:17)+(Quality?12:0);
    for(int I=0;I<Many;++I)
    {
        const int Key=Seed+I*83;
        float R=Random(Key,0),Q=Random(Key,1);
        const bool RedMist=I%7==3;
        const float Time=Age-(Sever?.157f:.084f)*Q*Q;
        if(Time<0)continue;
        const float Life=(Sever?.81f:.41f)+.215f*R;
        if(Time>=Life)continue;
        float U=Time/Life;
        V F=(D*(.66f+.36f*Random(Key,3))+Side*(Arc*(Random(Key,4)-.5f)*1.62f)+
             Up*((Random(Key,7)-.27f)*(Sever?1.35f:.91f))).unit();
        const V V0=F*((1.97f+6.16f*R)*Size);
        const float Drag=std::exp(-4.1f*Time);
        V At=Point+V0*((1-Drag)/4.1f)-Up*(7.061f*Time*Time);
        V Speed=V0*Drag-Up*(14.122f*Time);
        float Above=At.z-Land.level(At);
        if(Above<0)continue;
        const float FadeOut=(1-Ease(.413f,1,U))*Ease(0,.092f,Above);
        const float Thick=(.008f+.035f*Q)*Size*FadeOut;
        const float Length=(.013f+.266f*R*R)*(1-.677f*U)*Size;
        const V Rear=At-Speed.unit()*Length;
        P.Silk.Strip(Rear,At,.13f*Thick,Thick,Alpha(Claret,.36f*FadeOut),Alpha(I%2?Wet:Wine,FadeOut));
        if(I%3==1&&Thick>.003f)
            P.Steel.Facet(At,Speed.unit()*Thick*1.57f,Side*Thick,.77f*Thick,Wet);
        if(RedMist&&U<.75f)
            P.Cloud.Flare(At,(.109f+.382f*U)*Size,Alpha(Claret,.716f*FadeOut),32+int(U*15),Q*Tau,.613f);
    }
    // A short torn sheet travels with the cut ahead of the finer spray.
    if(Age<.241f)
    {
        const float F=1-Ease(.048f,.241f,Age);
        for(int I=0;I<6;++I)
        {
            const float Sideways=(I-2.5f)*.216f;
            V Dir=(D+Side*Sideways+Up*(Random(Seed+I,6)-.344f)).unit();
            float Length=Size*(.41f+.63f*Random(Seed+I,5))*Ease(0,.156f,Age);
            V Start=Point+Dir*Length*(1-F);
            V End=Point+Dir*Length-Up*(Age*Age*5.4f);
            V Middle=Mix(Start,End,.57f)+Up*(.074f*Size);
            P.Silk.Strip(Start,Middle,.091f*F*Size,.045f*F*Size,Alpha(Wine,.82f*F),Alpha(Wet,.92f*F));
            P.Silk.Strip(Middle,End,.045f*F*Size,.003f,Alpha(Wet,.92f*F),Alpha(Claret,.74f*F));
        }
    }
}

void FLightshow::OnGround(const Fighter& F)
{
    if(F.wolf()){WolfBurst(F);return;}
    const auto& Fall=F.descent;
    const float T=F.dead,Strength=Fall.shock,Since=T-Fall.fallAt;
    const auto Rest=Fall.pose(Land,F.root,Fall.fallAt+.163f,F.dropFrom);
    const V GroundHit=Ground(Rest.pos+Rest.dir*.51f);
    if(T<1.042f)
    {
        if(Fall.cut)
        {
            const V Away=(Fall.vector+Fall.away*.696f).unit();
            BloodFan(Fall.contact,Away,T,Fall.signature,.818f+.44f*Strength,false);
        }
        else if(T<.231f)
        {
            // Blunt kills shed hot links.
            const float Force=1-Ease(.021f,.197f,T);
            for(int J=0;J<11+3*Quality;++J)
            {
                const int Key=Fall.signature+J*37;
                const V Dir=(Fall.away+Face(Random(Key,1)*Tau)*1.04f+Up*(Random(Key,7)-.21f)).unit();
                const V Out=Fall.contact+Dir*(T*(3.37f+4.17f*Random(Key,3)))-Up*(6.08f*T*T);
                const float Size=(.03f+.061f*Random(Key,2))*Force;
                P.Steel.Facet(Out,Dir*Size,Dir.right()*.46f*Size,.21f*Size,Wheat);
            }
        }
    }
    if(Since<0)return;
    if(Since<.606f)
    {
        Spray(GroundHit,Since,.55f,Fall.signature+243,Tint(.289f,.20f,.124f));
        if(F.echo()&&Since>.03f)Hail(GroundHit,Up,Since-.03f,7,Fall.signature+41,3.23f,Gold);
    }
    if(Fall.cut)
    {
        float Spread=Ease(.014f,.82f,Since);
        float Size=(Fall.force==LastForce::Crush?1.217f:1.f);
        Spatter(GroundHit,Fall.away,Size*(.62f+.38f*Spread),F.visible,Fall.signature);
    }
}

void FLightshow::ClosingBlow()
{
    const auto& W=B.finale;
    const float T=W.poseTime();
    const float Age=W.clock+(W.done?B.phase:0.f);
    const float Fallen=W.released()+(W.done?B.phase:0.f);
    if(Age>.314f&&Age<.976f)
        Spray(Ground(W.victim.pos),Age-.314f,.564f,907,Tint(.27f,.177f,.095f));
    if(Fallen>.305f&&Fallen<1.113f)
    {
        Spray(Ground(W.wound()),Fallen-.305f,.681f,990,Tint(.29f,.214f,.16f));
        Hail(Ground(W.wound()),Up,Fallen-.305f,18,874,4.4f,Wheat);
    }
    if(!W.chosen())return;
    if(T>1.236f&&T<1.806f)
    {
        // The red film is reconstructed on the exact blade, including the
        // impact hold. Rendering at a different rate cannot change its size.
        const float Cut=Ease(1.236f,1.316f,T)*(1-Ease(1.51f,1.806f,T));
        const int Count=Quality?29:18;
        V Outside{},Inside{},Filament{};
        for(int I=0;I<=Count;++I)
        {
            const float U=float(I)/Count;
            const float Then=FMath::Max(1.236f,T-.158f*U);
            const Root Actor=ClosingStroke::hero(B,Then);
            const auto Blade=ClosingStroke::shape(W,Actor,Then);
            const V Outer=Actor.point(Blade.tip(false));
            const V Inner=Actor.point(Blade.center+Blade.forward*(.369f+1.012f*U));
            const V Edge=Mix(Outer,Inner,.13f+.086f*std::sin(U*18.6f-T*24.3f));
            const float Hotness=Cut*(1-U*U);
            if(I==0)
            {
                // Carry the light to the physical edge and its cutting point.
                P.Light.Strip(Inner,Outer,.013f,.039f,Alpha(Red,.66f*Cut),Alpha(Hot,Cut));
                P.Fire.Strip(Inner,Outer,.093f,.108f,Alpha(Red,.45f*Cut),Alpha(Red,.61f*Cut),58);
                P.HiddenEdge.Strip(Inner,Outer,.018f,.035f,Alpha(Red,.317f*Cut),Alpha(Red,.861f*Cut));
                Glisten(Outer,.317f,.511f*Cut,Red);
            }
            else
            {
                P.Silk.Quad(Outside,Outer,Inner,Inside,Alpha(Deep,.931f*Hotness),Alpha(Wet,.867f*Hotness),
                    Alpha(Wine,.107f*Hotness),Alpha(Wine,.107f*Hotness));
                const V Tail=Mix(Inside,Outside,.568f+.066f*std::sin(17.3f*U));
                const V Slip=Mix(Inner,Outer,.568f+.066f*std::sin(17.3f*(U+1.f/Count)));
                P.Fire.Strip(Tail,Slip,.053f,.044f,Alpha(Red,.731f*Hotness),Alpha(Red,.341f*Hotness),58);
                P.Fire.Strip(Outside,Outer,.163f,.163f,Alpha(Red,.57f*Hotness),Alpha(Ember,.47f*Hotness),58);
                P.Light.Strip(Outside,Outer,.026f,.027f,Alpha(Hot,Hotness),Alpha(Red,Hotness));
                const float Hidden=Hotness*(1-Ease(.167f,.68f,U));
                P.HiddenEdge.Strip(Outside,Outer,.034f,.029f,Alpha(Red,.71f*Hidden),Alpha(Hot,.48f*Hidden));
                P.Light.Strip(Filament,Edge,.012f,.01f,Alpha(Red,Hotness),Alpha(Hot,.56f*Hotness));
            }
            Outside=Outer;Inside=Inner;Filament=Edge;
        }
    }
    if(T>.703f&&T<1.136f)
        Spray(Ground(W.stance),T-.703f,.415f,303,Tint(.37f,.224f,.118f));
    if(T>LastWord::Land&&T<LastWord::Land+.688f)
        Spray(Ground(W.ground),T-LastWord::Land,.591f,315,Tint(.367f,.276f,.17f));
    const float At=W.action()-LastWord::Contact+(W.done?B.phase:0.f);
    if(At<0)return;
    const V Strike=W.wound();
    const V Jet=(-W.face*.29f+W.side*.917f+Up*.219f).unit();
    if(At<.476f)
    {
        const float Burst=1-Ease(.023f,.115f,At);
        const V Rim=Strike+P.View.toEye*.537f;
        Glisten(Rim,.436f+.173f*Burst,Burst,Hot);
        Lights.Offer(Rim,Red,10.74f*Burst,3.04f,3.627f*Burst);
        P.Fire.Flare(Rim,1.129f*Burst,Alpha(Hot,.793f*Burst),51,-.42f,.136f);
        for(int J=0;J<(Quality?34:23);++J)
        {
            const float Time=At-.039f*Random(J,5);
            if(Time<0)continue;
            const float Fade=1-Ease(.046f,.189f+.23f*Random(J,7),Time);
            const float Angle=J*2.399963f;
            const V Dir=(P.View.right*std::cos(Angle)+P.View.up*(.617f*std::sin(Angle))+
                P.View.toEye*.394f+Jet*Random(J,4)).unit();
            const V Step=Dir*(5.86f+10.1f*Random(J,2));
            const V AtDrop=Rim+Step*((1-std::exp(-6.f*Time))/6.f)-Up*(6.54f*Time*Time);
            const V Tail=AtDrop-Step*(.038f*std::exp(-4.27f*Time));
            P.Light.Strip(Tail,AtDrop,.001f,.019f*Fade,Alpha(Red,0),Alpha(Hot,Fade));
            P.Fire.Flare(AtDrop,.074f*Fade,Alpha(Red,Fade),49);
        }
    }
    SeverSpray(At,Fallen);
    if(Fallen>.916f&&Fallen<1.427f)
        Spray(Ground(W.crown),Fallen-.916f,.493f,536,Tint(.337f,.174f,.109f));
}
}
