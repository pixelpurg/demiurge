#include "Practice/Illumination.h"
#include "Studio/DESignatures.h"

namespace DEPlay
{
void FLightshow::SteelCharge()
{
    // At a hit the visual pose is seated at a sub-tick point until the
    // weapon unlocks. Sample that same point for both hot edges.
    const float T=H.act.view(H.act.clock);
    const auto F=B.book[H.act.action].at(T).world(H.act.viewRoot(H.root,H.act.clock));
    const V D=(F.end-F.grip).unit();
    if(H.storm())
    {
        const float Gain=Ease(.104f,.329f,T)*(1-Ease(9.55f,9.943f,T));
        if(Gain<.005f)return;
        const V Heel=H.at();
        // Lift individual leaves out of the slipstream. Dust stays below the
        // ankle. The tip lights the air on the opposite side of each pass.
        const V Rim=Ground(F.end,.32f);
        Lights.Offer(Rim,Gold,3.34f*Gain,1.84f,.88f*Gain);
        const float Colour=Ease(.31f,.78f,T)*(1-Ease(9.34f,9.8f,T));
        const Tint TipColour=MixColor(Honey,Ice,Colour*(.5f+.5f*std::sin(T*16.83f)));
        Glisten(F.end,.206f,.51f*Gain,TipColour);
        P.Light.Strip(Mix(F.grip,F.end,.28f),F.end,.009f,.027f,Alpha(TipColour,0),Alpha(Wheat,.56f*Gain));
        Lights.Offer(Heel+Up*.88f-D.flat()*1.03f,Ice,2.81f*Gain*Colour,2.06f,Gain*.82f*Colour);
        // Fine pale air below the blade. The lower, staggered arcs carry
        // loose dirt and follow the direction of the cutting edge.
        const auto& Track=H.wake;
        V Arm=F.end-Heel;
        if(Track.size()>3)
        {
            const float Roll=Track[Track.size()-1].roll;
            const float Sweep=Roll<0?-1.f:1.f;
            const float Heading=Arm.yaw();
            const int Count=Quality==0?12:22;
            for(int Band=0;Band<3;Band++)
            {
                const float Theta=Heading+Band*2.11f+Roll*.051f;
                float Radius=1.64f+.394f*Band+.131f*std::sin(2.4f*T+.79f*Band);
                auto Trail=[&](float U,float Width)
                {
                    const float A=Theta-U*1.88f*Sweep;
                    V G=Heel+Face(A)*(Radius+U*.48f+Width+.08f*std::sin(A*3.71f+Band));
                    return Ground(G,.08f+U*.30f+.076f*std::sin(A*2.41f+Roll*.17f));
                };
                for(int I=0;I<Count;I++)
                {
                    const float A=float(I)/Count,C=float(I+1)/Count;
                    const float G=Gain*(.68f+.31f*std::sin(Theta+A*6.5f))*(Band==1?.33f:.204f);
                    const Tint Air(.57f,.576f,.53f);
                    Tint Start=Alpha(Air,G*std::sin(A*Pi)),End=Alpha(Air,G*std::sin(C*Pi));
                    V Inner=Trail(A,0),Next=Trail(C,0);
                    P.Silk.Quad(Inner,Next,Trail(C,.48f),Trail(A,.48f),Start,End,Alpha(End,0),Alpha(Start,0));
                    P.Light.Strip(Inner,Next,.016f,.012f,Start,End);
                }
            }
        }
        for(int I=0;I<16+4*Quality;I++)
        {
            const float Seed=Random(61*I);
            const float Age=Cycle(Seed+T*(.81f+.35f*Random(I,4)));
            float Turn=I*2.39996f-Age*3.39f;
            float Range=.79f+1.33f*Random(I,2)+.87f*Age;
            const float Life=Gain*std::sin(Pi*Age);
            const V Radial=Face(Turn);
            const V GroundPoint=Ground(Heel+Radial*Range,.031f);
            const V Q=GroundPoint+Up*(Age*Age*(.47f+.47f*Seed));
            if(I%2==0)
            {
                // Flatten the plume into the local tangent of the wake.
                // Two speeds keep its turbulence independent of blade RPM.
                const float Reach=.84f+.57f*Age;
                const V Tangent=Radial.right()*Reach;
                const V Lift=(Up*.24f+Radial*.53f)*Reach;
                const Tint Chaff=MixColor(Tint(.295f,.24f,.176f),Tint(.807f,.741f,.602f),Seed);
                P.Cloud.Brush(Q-Up*(.29f*Age*Age),Tangent,Lift,Alpha(Chaff,.655f*Life),32+int(Age*15.97f));
                P.Cloud.Flare(GroundPoint,.65f+.39f*Age,Alpha(Chaff,.37f*Life),32+int(Age*15.97f),Turn,.51f);
            }
            const V Twist=Up*std::cos(Turn*7)+Radial*std::sin(Turn*7);
            P.Steel.Facet(Q,Radial.right()*(.079f*Life),Twist*(.029f*Life),.01f*Life,
                          MixColor(Tint(.075f,.124f,.017f),Tint(.567f,.239f,.025f),Seed));
        }
        return;
    }
    const auto& Beat=B.book.time(H.act.action);
    const float In=Ramp(.075f,Beat.open,T);
    const float Gain=Ease(.015f,.28f,T)*(1-Ease(Beat.shut,Beat.shut+.154f,T));
    if(Gain<=.001f)return;
    const V Hilt=Mix(F.grip,F.end,.21f);
    const V Hot=Mix(Hilt,F.end,In*In);
    V Edge=F.lateral.unit();
    if(Edge.sq()<.01f)Edge=D.cross(P.View.toEye).unit();
    const auto Dye=DEPaint::Stroke(H.act.action);
    const Tint Core=MixColor(Dye.edge,Dye.hot,In*.52f);
    // Heat builds down the fuller, runs out along both bevels, then sheds
    // from the tip. No starburst until real steel meets the target.
    for(int I:{-1,1})
    {
        V V0=Hilt+Edge*(I*.044f),V1=Hot+Edge*(I*.022f);
        P.Light.Strip(V0,V1,.013f,.021f,Alpha(Dye.edge,.75f*Gain),Alpha(Core,.96f*Gain));
    }
    const float Glint=std::pow(.5f+.5f*std::sin(17*T-5.05f),2.f);
    const float Cut=Ease(.304f,.408f,T)*(1.f-Ease(.51f,.625f,T));
    P.Fire.Flare(Hot,.319f+.21f*Glint,Alpha(Dye.edge,Gain*(.44f+.32f*Glint)),49);
    // An inward vein runs through the fuller as the point reaches the apex.
    const V Side0=Edge*.068f;
    const V Side1=Edge*(.094f+.057f*Glint);
    P.Silk.Quad(Hilt-Side0,Hilt+Side0,Hot+Side1,Hot-Side1,Alpha(Dye.base,Gain*.32f),
                Alpha(Dye.base,Gain*.32f),Alpha(Dye.base,Gain*.93f),Alpha(Dye.base,Gain*.93f));
    if(Cut>0)
    {
        P.Fire.Flare(Hot,.305f+.095f*Glint,Alpha(Dye.edge,.71f*Cut),48);
        P.Light.Strip(Mix(Hilt,Hot,.37f),Hot,.014f,.042f,Alpha(Dye.edge,0),Alpha(Dye.hot,Cut));
    }
    P.Fire.Flare(Hot,.48f,Alpha(Core,Glint*Gain*.57f),50,.25f,.16f);
    Lights.Offer(Hot,Dye.edge,(3.34f+6.31f*In)*Gain,2.59f,Gain*1.43f);
    for(int I=0;I<15;I++)
    {
        const float U=Cycle(T*2.52f+Random(I)),A=I*2.4f+U*2.17f;
        V Start=Mix(Hilt,Hot,Random(I,4))+(Edge*std::cos(A)+D.cross(Edge)*std::sin(A))*(.07f+.31f*U*U);
        V End=Start+D*(.04f+.18f*U)+Up*.04f;
        P.Light.Strip(Start,End,.011f,.003f,Alpha(Dye.hot,Gain*(1-U)),Alpha(Dye.edge,0));
    }
    const float Heel=Ramp(.406f,.792f,T);
    if(Heel>0&&Heel<1)
    {
        V Stance=Ground(H.at()+H.dir()*.48f+H.dir().right()*.19f);
        for(int I=0;I<6;I++)
        {
            V V0=Ground(Stance+Face(I*1.11f)*(.09f+.52f*Heel),.06f+.17f*Heel);
            P.Cloud.Flare(V0,.2f+.38f*Heel,Alpha(Tint(.491f,.321f,.18f),.59f*std::sin(Heel*Pi)),32+int(Heel*15),float(I));
        }
    }
}

void FLightshow::Shear(const FResidue& E,V At,V Motion,V Across)
{

    const float Age=Now-E.Born;
    const float Lifetime=.31f;
    if(Age>Lifetime)return;
    const float Hit=1-Ease(.009f,.061f,Age);
    const float Scale=.638f;
    const V View=P.View.toEye;
    // Metal fragments fan out on a plane normal to the cut. Keep a small
    // projected flare on the visible side when the axe occludes the bind.
    const V Flash=At+View*.21f;
    const float Turn=std::atan2(Across.dot(P.View.up),Across.dot(P.View.right));
    if(Hit>.002f)
    {
        P.Fire.Flare(Flash,1.01f*Scale,Alpha(Honey,.53f*Hit),48);
        P.Fire.Flare(Flash,.39f*Scale,Alpha(Tint::White,.97f*Hit),49);
        P.Fire.Flare(Flash,1.34f*Scale,Alpha(Wheat,.71f*Hit),50,Turn,.16f);
        P.Fire.Flare(Flash,.74f*Scale,Alpha(Wheat,.76f*Hit),50,Turn+1.43f,.16f);
        Lights.Offer(Flash,Gold,11.5f*Scale*Hit,Scale*2.65f,4.31f*Hit);
    }
    for(int I=0;I<11+3*Quality;I++)
    {
        const int Key=E.Hash+211*I;
        float R=Random(Key,2);
        float Time=Age-.012f*Random(Key);
        float Life=Lifetime*(.36f+.64f*R);
        if(Time<0||Time>=Life)continue;
        float Energy=1-Ease(.065f,Life,Time);
        float Flare=Random(Key,7);
        const V Ballistic=(Across*(I%3?1.f:-1.f)+Motion*(.63f-1.47f*Random(Key,3))+
                          Up*(Flare*1.23f-.51f)+View*(Random(Key,5)-.32f)).unit();
        const float Speed=Scale*(7.1f+15.f*Random(Key,1));
        float Travel=1-std::exp(-5.33f*Time);
        V Head=At+Ballistic*(Speed*Travel/5.33f+.067f)+Up*(Time*(1.8f-9.8f*Time));
        const V SpeedNow=Ballistic*(Speed*(1-Travel))+Up*(1.8f-19.6f*Time);
        float Floor=Land.level(Head);
        const bool Bounce=Head.z<Floor;
        if(Bounce)Head.z=Floor+.029f+.23f*(Floor-Head.z);
        V Tail=Head-SpeedNow*(.022f+.032f*Flare);
        if(Bounce){Tail.z=Head.z-.037f; Energy*=.47f;}
        const Tint Tone=MixColor(Ember,Wheat,Hit*.68f+Flare*.34f);
        const float Width=(.008f+.014f*Flare)*Scale*Energy;
        P.Light.Strip(Tail,Head,.001f,Width,Alpha(Honey,0),Alpha(Tone,Energy));
        P.Fire.Flare(Head,.038f+.04f*R,Alpha(Honey,.53f*Energy),49);
        if(I%6==0)
        {
            V Dir=(Motion*std::sin(Time*48+I)+Across*std::cos(Time*48+I)).unit();
            P.Steel.Facet(Head,Dir*(Width*3.f),View*(Width*1.1f),Width*.6f,Tint(.306f,.184f,.083f));
        }
    }
}
}
