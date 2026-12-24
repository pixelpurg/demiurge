#include "Practice/Effects.h"
#include "Motion/Warning.h"
#include "Practice/Illumination.h"
#include "Practice/BriarEffects.h"
#include "Components/PointLightComponent.h"
#include "Studio/DEPerformer.h"

namespace DEPlay
{
void FLanterns::Attach(ADELightPaint* Support)
{
    for(auto& Lamp:Lamps)
    {
        Lamp=NewObject<UPointLightComponent>(Support);
        Lamp->SetupAttachment(Support->GetRootComponent());
        Lamp->SetCastShadows(false);
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->bUseInverseSquaredFalloff=false;
        Lamp->SetLightFalloffExponent(3.4f);
        Lamp->SetIntensity(0);
        Lamp->SetVisibility(false);
        Lamp->SetAffectTranslucentLighting(false);
        Lamp->RegisterComponent();
    }
}
void FLanterns::Offer(V At,FLinearColor TintOf,float Power,float Radius,float ScoreValue)
{
    if(Power<.013f||ScoreValue<=0)return;
    int Slot=0;
    for(int I=1;I<Limit;++I)if(Best[I].Value<Best[Slot].Value)Slot=I;
    if(Best[Slot].Value<ScoreValue)Best[Slot]={At,TintOf,Power,Radius,ScoreValue};
}
void FLanterns::Apply()
{
    for(int I=0;I<Limit;I++)
    {
        UPointLightComponent* Light=Lamps[I];
        const auto& M=Best[I];
        if(M.Value>0)
        {
            Light->SetWorldLocation(DEStudio::Cm(M.At));
            Light->SetLightColor(M.Tone);
            Light->SetAttenuationRadius(M.Radius*100);
            Light->SetIntensity(M.Lux);
        }
        Light->SetVisibility(M.Value>0);
        Best[I]={};
    }
}
void FEffects::Receive(const Fight& Battle,const Notice& N)
{
    float Span=0;
    switch(N.what)
    {
    case Signal::Cast:
        if(N.move!=Action::HeroCharge||N.from!=Hero)return;
        Span=.65f;
        break;
    case Signal::Contact:case Signal::Deflect:Span=(N.detail&Glance)?.24f:.73f;break;
    case Signal::Down:Span=1.18f;break;
    case Signal::Shift:Span=1.63f;break;
    case Signal::JumpOff:case Signal::Step:Span=.451f;break;
    case Signal::JumpLand:Span=N.move==Action::HeroHeroicLeap?1.24f:.65f;break;
    case Signal::Burst:Span=N.move==Action::HartNightfall?2.31f:.93f;break;
    case Signal::Armed:if(N.move==Action::HartFireFlask)Span=.87f;break;
    case Signal::Cure:Span=1.52f;break;
    case Signal::Arrival:if(N.from>=Guests)Span=1.18f;break;
    default:return;
    }
    if(After.Num()>=180)After.RemoveAtSwap(0,1,EAllowShrinking::No);
    // Freeze the guard or throwing hand at contact. The reaction belongs
    // to this bind even if the player immediately starts another cast.
    V Socket=N.at;
    if(N.what==Signal::Deflect&&N.to==Hero)
    {
        const Frame F=Battle.hero().motion().pose(Battle.book,1);
        const V Axis=F.end-F.grip;
        const float U=Clamp((N.at-F.grip).dot(Axis)/(std::max)(.00001f,Axis.sq()),.23f,.86f);
        Socket=F.grip+Axis*U;
    }
    else if(N.what==Signal::Contact&&N.move==Action::HeroStormHammer)
    {
        const auto& H=Battle.hero();
        Socket=H.busy(N.move)?H.motion().pose(Battle.book,1).offhand:H.at()+Up*1.3f;
    }
    After.Add({N,Battle.clock,Span,N.tick*31+(N.from+1)*177+N.pass,Socket});
    const bool Burn=N.what==Signal::Armed&&N.move==Action::HartFireFlask;
    const bool Leap=N.what==Signal::JumpLand&&N.move==Action::HeroHeroicLeap;
    const bool Blow=N.what==Signal::Burst&&
        (N.move==Action::HartStomp||N.move==Action::HartNightfall||N.move==Action::HartStormRift);
    if(Burn||Leap||Blow)
    {
        V Point=N.at;
        if(N.move==Action::HartStomp)Point+=N.normal*.73f+N.normal.right()*.49f;
        float Radius=Burn?Rule::Oil*1.26f:Leap?1.75f:N.move==Action::HartStomp?Rule::Heel*.738f:
            N.move==Action::HartNightfall?Rule::Crater*1.22f:1.57f;
        float Shade=Burn?.695f:Leap?.616f:.891f;
        // Keep the whole visible review interval. The F2 cursor can move in either
        // direction, and the training branch must never overwrite the live ground.
        while(Earth.Num()>0&&(Earth.Num()>=48||Earth[0].Born+Earth[0].Life+11.f<Battle.clock))
            Earth.RemoveAt(0,1,EAllowShrinking::No);
        Earth.Add({Battle.map.project(Point),Battle.clock,Burn?9.79f:Leap?3.64f:6.37f,
                   FMath::Fmod(float(N.tick)*31.65f,360.f),Radius,Shade,Burn});
    }
}
void FEffects::Draw(const Fight& Battle,ADELightPaint& Paint,Pointing Mouse,int Profile)
{
    FLightshow R(Battle,Paint,Lights,Profile);
    R.Breeze();
    R.Field(Mouse);
    R.UnderMantle();
    for(const Fighter& F:Battle.bodies)if(F.live())
    {
        Paint.Afterimage(F.wake,!F.traveler());
        if(F.busy()&&!F.wolf())R.WeaponCue(F);
        R.Breath(F);
        if(!F.traveler())R.Score(F);
    }
    for(const auto& Z:Battle.hazards)
    {
        if(Z.shot())R.Projectile(Z);
        if(Z.line())R.Wave(Z);
        if(Z.kind==Risk::Bottle)R.Firepatch(Z);
    }
    for(const auto& Body:Battle.bodies)
        if(Body.exists&&!Body.live()&&Body.descent.mortal)R.OnGround(Body);
    if(Battle.finale.enabled)
    {
        if(Battle.finale.running())R.LastChain(HookHand,Antler);
        R.ClosingBlow();
    }
    for(int I=After.Num()-1;I>=0;I--)
    {
        if(After[I].Born+After[I].Life<Battle.clock)After.RemoveAtSwap(I,1,EAllowShrinking::No);
        else R.Wake(After[I]);
    }
    if(Battle.scene==Stage::Won&&!Battle.finale.running())R.Coronation();
    Lights.Apply();
}
void FLightshow::Glisten(V Origin,float Radius,float Bright,Tint Tone)
{
    P.Fire.Flare(Origin,Radius,Alpha(Tone,.345f*Bright),48);
    P.Fire.Flare(Origin,Radius*.63f,Alpha(Tone,Bright),51,.12f);
    P.Fire.Flare(Origin,Radius*.385f,Alpha(Tint::White,Bright*.83f),49);
}
void FLightshow::Halo(V Center,float Radius,float Thickness,Tint Shade,float Begin,float Finish,int N)
{
    if(Shade.A<.004f||Finish<=Begin||Radius<=.015f)return;
    V Old=Face(Begin);
    V A=Ground(Center+Old*(Radius-Thickness)),B0=Ground(Center+Old*(Radius+Thickness));
    for(int I=1;I<=N;I++)
    {
        V Ahead=Face(Mix(Begin,Finish,float(I)/N));
        V C=Ground(Center+Ahead*(Radius-Thickness)),D=Ground(Center+Ahead*(Radius+Thickness));
        P.Light.Quad(A,C,D,B0,Shade,Shade,Shade,Shade);A=C;B0=D;
    }
}
void FLightshow::Mark(V Center,float Radius,float Amount,Tint Color,bool Warning)
{
    const float Beat=.74f+.22f*std::sin((Amount*3-Now*.14f)*Tau);
    const int Segments=Radius>1?48:24;
    const Tint Base=Warning?Tint(.287f,.015f,.003f,.433f):Alpha(Color,.16f);
    V From=Ground(Center),Old=Ground(Center+V{Radius,0,0});
    for(int I=1;I<=Segments;I++)
    {
        V At=Ground(Center+Face(Tau*I/Segments)*Radius);
        P.Silk.Quad(From,Old,At,From,Alpha(Base,.28f),Base,Base,Alpha(Base,.28f));
        Old=At;
    }
    Halo(Center,Radius,.036f,Alpha(Color,.9f*Beat),0,Tau,Segments);
    if(Amount>0&&Amount<1)Halo(Center,Radius*(1-Amount),.023f,Alpha(Color,.58f));
    if(Radius>.9f)for(int I=0;I<4;++I)
    {
        V Dir=Face(I*Pi*.5f);
        V A=Ground(Center+Dir*Radius,.095f),Side=Dir.right()*.173f;
        V B0=A+Dir*.168f,Tip=A-Dir*.13f;
        P.Light.Quad(B0,A+Side,Tip,A-Side,Color,Alpha(Color,.01f),Color,Alpha(Color,.01f));
    }
}
void FLightshow::Road(V A,V To,float Thickness,Tint Color)
{
    const int N=1+int(Gap(A,To)*1.85f);
    V Old=Ground(A);
    for(int I=1;I<=N;I++)
    {
        V Next=Ground(Mix(A,To,float(I)/N));
        P.Light.Line(Old,Next,Thickness,Color);Old=Next;
    }
}
void FLightshow::Hail(V Point,V Axis,float Time,int Count,int Key,float Force,Tint Tone)
{
    V Forward=Axis.unit(),Side=Forward.cross(P.View.toEye).unit();
    if(Side.sq()<.05f)Side=P.View.right;
    for(int I=0;I<Count;I++)
    {
        const int K0=Key+I;
        float Life=.097f+Random(K0,7)*.411f;
        if(Time>Life)continue;
        float R=Random(K0,4);
        V Dir=(Forward*(.47f+Random(K0,3)*.8f)+Side*(1.88f*Random(K0,1)-.94f)+
               Up*(1.72f*Random(K0,2)-.28f)+Face(R*Tau)*.62f).unit();
        float Speed=Force*(.35f+.87f*R);
        V Velocity=Dir*Speed;
        V Start=Point+Dir*.035f;
        V At=Start+Velocity*((1-std::exp(-Time*3.f))/3.f)-Up*(Time*Time*4.9f);
        if(At.z<Land.level(At))continue;
        const float Glow=1-Ease(Life*.18f,Life,Time);
        V Tail=At-(Velocity*std::exp(-Time*3.f)-Up*(Time*9.8f))*(.022f+.023f*R);
        const float Size=(.007f+.019f*Random(K0,5))*Glow;
        auto Hue=MixColor(Tone,Wheat,Random(K0,6)*.31f);
        P.Light.Strip(Tail,At,Size*.13f,Size,Alpha(Hue,.014f),Alpha(Hue,Glow));
        P.Fire.Flare(At,Size*(4.8f+6*R),Alpha(Hue,Glow*.857f),49);
    }
}
void FLightshow::Spray(V Point,float Time,float Delay,int Seed,Tint Tone)
{
    float Progress=Sat(Time/Delay);
    for(int I=0;I<5+Quality;I++)
    {
        V Dir=Face(Random(Seed+I)*Tau);
        V At=Ground(Point+Dir*(Progress*.83f+.29f)*Random(Seed+I,1),.106f+Progress*.449f);
        P.Cloud.Flare(At,.21f+Progress*.426f,Alpha(Tone,(1-Ease(.081f,.84f,Progress))*.65f),32+int(Progress*15),I*2.1f);
    }
}
void FLightshow::Wake(const FResidue& E)
{
    const Notice& N=E.Info;
    const float Age=Now-E.Born,T=Sat(Age/E.Life);
    const int S=E.Hash;
    V At=N.at;
    Rebound(E);
    switch(N.what)
    {
    case Signal::Cast:
        if(N.move==Action::HeroCharge)DriveOff(E);
        break;
    case Signal::Contact:case Signal::Deflect:
        ContactLight(E);
        break;
    case Signal::Cure:
        FBriarEffects{*this}.Mend(Age,S);
        break;
    case Signal::Arrival:
        if(N.from>=Guests)FBriarEffects{*this}.Thorns(At,N.number,Age);
        break;
    case Signal::Shift:
        FBriarEffects{*this}.Shed(K.at(),Age,S,N.number==2);
        break;
    case Signal::Armed:case Signal::Burst:
    {
        if(N.move==Action::HartNightfall&&N.what==Signal::Burst)
        {
            Rupture(E);
            break;
        }
        if(N.move==Action::HartStomp||N.move==Action::HartStormRift)
        {
            const bool Heel=N.move==Action::HartStomp;
            // One planted impact. Individual forks still get their moving front.
            if(!Heel&&N.what==Signal::Armed)break;
            if(Heel)At=Ground(At+N.normal*.73f+N.normal.right()*.49f);
            else At=Ground(At+N.normal*Rule::WaveLead);
            EarthBreak(At,Age,Heel?Rule::Heel:1.64f,S,Heel?Honey:Ice,Heel?.933f:.849f);
            if(!Heel)EarthCurrent(At,N.normal,Age,S);
            if(Age<.401f)Hail(At+Up*.16f,Up,Age,21,S,7.8f,Heel?Honey:Moon);
        }
        if(N.what==Signal::Armed)Hail(At+Up*.28f,Up,Age,34,S,7.f,Gold);
        break;
    }
    case Signal::Down:case Signal::Step:case Signal::JumpLand:case Signal::JumpOff:
    {
        if(N.what==Signal::Down&&N.from!=Hero)break;
        float Large=N.what==Signal::Step?.26f:N.what==Signal::Down?1.29f:.73f;
        Spray(At,Age,.52f,S,Alpha(Tint(.271f,.172f,.088f),Large*.6f));
        if(Large>.6f)Hail(At+Up*.26f,Up,Age,9,S,2.6f,Large>1?Honey:Wheat);
        break;
    }
    default:break;
    }
}
}
