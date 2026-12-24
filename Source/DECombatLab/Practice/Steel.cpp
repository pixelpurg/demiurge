#include "Practice/Illumination.h"
#include "Studio/DESignatures.h"

namespace DEPlay
{
// Sweep records the material point on the blade at contact and its motion relative
// to the target. A parry reverses the normal part of the spray. A cut keeps its tangent.
void FLightshow::ContactLight(const FResidue& Event)
{
    const Notice& N=Event.Info;
    const int Seed=Event.Hash;
    const float Age=Now-Event.Born;
    const float Heat=1-Ease(.011f,.153f,Age),Shock=1-Ease(0,.075f,Age);
    const bool Guard=N.what==Signal::Deflect;
    const bool Fur=N.to>=Hounds&&N.to<Guests;
    const bool Field=N.detail&Demi::Ground;
    const bool Electrical=N.move==Action::HartStormRift;
    const bool Heavy=N.detail&(Demi::Critical|Demi::Solid|Demi::Closing);
    const bool Chain=N.detail&Demi::Grab;
    const bool Light=N.detail&Demi::Glance;
    V At=Guard?Event.Socket:N.at;
    if(At.z<Land.level(At)+.19f)At=Ground(At,.298f);
    const auto Style=DEPaint::Stroke(Guard?Action::HeroBrace:N.move,N.pass);
    const bool Own=N.from==Hero&&!Field;
    const Tint Hue=Guard?Ice:Electrical?Moon:Own?Style.edge:N.to==Hero?Ember:Fur?Honey:Gold;
    const Tint Hot=Own||Guard?Style.hot:Wheat;
    if(Field)
    {
        const float Radius=Light?.25f:.54f;
        P.Fire.Flare(At,Radius,Alpha(Hue,.452f*Heat),49);
        if(!Light)Hail(At,Up+N.normal*.44f,Age,9+Quality,Seed,5.7f,Hue);
        if(N.move==Action::HartHartCharge||N.move==Action::HartJudgement)
            ForgedContact(Event,At,N.normal.unit(),N.normal.right().unit());
        Lights.Offer(At+Up*.26f,Hue,2.36f*Heat,1.52f,Heat);
        return;
    }
    V Normal=N.normal.sq()>.01f?N.normal.unit():Up;
    V Incoming=N.velocity.sq()>.01f?N.velocity.unit():Normal;
    if(!Guard&&N.move==Action::HeroCharge&&N.from==Hero&&N.number>0)
    {
        ShoulderBreak(Event,At,Incoming);
        return;
    }
    V Tangent=Incoming-Normal*Incoming.dot(Normal);
    V SweepDir=(Tangent*.82f+Incoming*.278f-Normal*(Guard?1.08f:.219f)).unit();
    V Across=SweepDir.cross(P.View.toEye).unit();
    if(Across.sq()<.01f)Across=P.View.right;
    if(!Guard&&N.move==Action::HeroExecutioner&&N.number>0)
    {
        Verdict(Event,At,Incoming,Across);
        return;
    }
    if(Guard)
    {
        OathGuard(Event,At,Incoming);
        ForgedContact(Event,At,Incoming,Across);
        return;
    }
    if(!Guard&&!Light&&N.move==Action::HeroBladestorm)
        Shear(Event,At,Incoming,Across);
    else if(!Light&&!Fur)
        ForgedContact(Event,At,Incoming,Across);
    const float Turn=std::atan2(Incoming.dot(P.View.up),Incoming.dot(P.View.right));
    const float Force=Sat(N.velocity.len()/37.f);
    const float Gain=(Heavy?1.32f:Chain?.77f:1.f)*(.82f+.26f*Force);
    // Keep the silhouette legible on the held contact frame. A very short streak
    // gives the metal a sharp leading edge without bleaching the whole contact.
    P.Fire.Flare(At,.363f*Gain,Alpha(Hue,.394f*Heat),48);
    P.Fire.Flare(At+P.View.toEye*.032f,.248f*Gain,Alpha(Hot,.658f*Heat),49);
    P.Fire.Flare(At+Incoming*(Age*.46f),.58f*Gain,Alpha(Hue,Shock*.63f),50,Turn,.447f);
    if(Heat>.01f)
    {
        const float Width=.014f*Gain*Heat;
        P.Light.Strip(At-Incoming*.24f*Gain,At,Width*.18f,Width,Alpha(Hue,0),Alpha(Hot,Heat));
        P.Light.Strip(At,At+Incoming*.43f*Gain,Width,Width*.08f,Alpha(Hot,Heat),Alpha(Hue,0));
        Lights.Offer(At+P.View.toEye*.239f-Normal*.142f,Hue,(Guard?4.6f:3.72f)*Gain*Heat,1.61f*Gain,3.98f*Heat);
    }
    const int Count=(Fur?12:Heavy?21:14)+2*Quality;
    for(int I=0;I<Count;I++)
    {
        const int Key=Seed+97*I;
        const float Delta=Random(Key,1);
        const float Life=.103f+.275f*Delta+(Fur?.058f:0);
        if(Age>Life)continue;
        const float FadeOut=1-Ease(.032f,Life,Age);
        const float Skew=2.f*Random(Key,2)-1;
        const float Lift=(.33f+.9f*Random(Key,3));
        const V Impulse=(SweepDir*(I%6?.97f:-.391f)+Across*(Skew*.842f)+Up*Lift-Normal*.242f).unit()
                        *((2.65f+Random(Key,4)*6.2f)*Gain*(Fur?.61f:1.f));
        const float Drag=Fur?5.8f:2.25f;
        const float Decay=std::exp(-Age*Drag);
        const V Drift=Impulse*Decay-Up*(Age*9.8f);
        V Part=At+Impulse*((1-Decay)/Drag)-Up*(Age*Age*4.9f);
        if(Part.z<Land.level(Part))continue;
        float Diameter=(.011f+.012f*Random(Key,5))*Gain*FadeOut;
        if(Fur&&I%4!=0)
        {
            // Guard hairs lift in the air. The small lower-value fragments separate
            // from their bright edges when the mantle or coat is backlit.
            V Strand=(Drift.unit()+Across*std::sin(39*Age+Delta*Tau)).unit();
            P.Silk.Strip(Part-Strand*(.057f*Gain),Part,Diameter*.19f,Diameter*.5f,
                         Alpha(Flint,.132f*FadeOut),Alpha(MixColor(Flint,Wheat,Delta),.84f*FadeOut));
        }
        else
        {
            V Tail=Part-Drift*(.013f+.020f*Delta);
            auto Tone=MixColor(Hue,Hot,Heat*.36f+Delta*.25f);
            P.Light.Strip(Tail,Part,.002f,Diameter,Alpha(Hue,.019f),Alpha(Tone,FadeOut));
            P.Fire.Flare(Part,Diameter*6,Alpha(Tone,.55f*FadeOut),49);
            if(Quality&&I%5==0)
            {
                V Axis=Face(Delta*Tau+Age*17.f)+Up*std::sin(61.f*Age+Skew);
                P.Steel.Facet(Part,Axis*(Diameter*1.81f),Across*Diameter,Diameter*.55f,MixColor(Flint,Gold,.34f));
            }
        }
    }
    if(Fur&&Age<.38f)
        P.Cloud.Flare(At+Incoming*(Age*.5f)+Up*(Age*.46f),.266f+Age*.44f,
                      Alpha(Tint(.35f,.24f,.16f),.48f*(1-Ease(.028f,.341f,Age))),32+int(Age*39),Turn);
}
}
