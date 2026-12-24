#include "Practice/Illumination.h"
#include "Motion/Tread.h"
#include "Studio/LightRig.h"
namespace DEPlay
{
// All phases come from field time, so seeking the last exchange also restores the moving air.
void FLightshow::Breeze()
{
    if(!Quality)return;
    const float Elapsed=Now;
    const bool Evening=DEStudio::FDaylight::Selected()==DEStudio::FDaylight::EHour::BlueHour;
    const float Gust=std::sin(Elapsed*.31f);
    for(int I=0;I<(Quality==2?158:105);++I)
    {
        const int Key=I+110270;
        float Phase=Tau*Random(Key);
        bool Leaf=I%5==0;
        float T=Elapsed*(.94f+Random(Key,1)*.78f)+Phase;
        float Radius=(Leaf?4.36f:2.21f)+14.25f*Random(Key,2);
        V Home=Face(Phase)*Radius;
        if(Gap(H.at(),Home)>23)continue;
        float Fall=Demi::Cycle(T*.094f+Random(Key,3));
        V At=Home+V{.81f*std::sin(T*.43f)+.305f*std::sin(T*1.31f),1.67f*std::cos(T*.37f)+.36f*Gust,0};
        if(Leaf)At+=V{-1.92f,-2.28f,0}*Fall;
        float Rise=Leaf?.075f+(1-Fall)*5.21f:1.03f+1.31f*Random(Key,4)+.47f*std::sin(T);
        At=Ground(At,Rise);
        float Clearance=Ease(2.17f,4.11f,Gap(H.at(),At));
        float Visibility=Clearance*Fade(At);
        if(Visibility<.02f)continue;
        if(Leaf)
        {
            float Span=(.039f+.049f*Random(Key,5))*Ease(0,.071f,Fall)*(1-Ease(.921f,1,Fall))*Visibility;
            if(Span<.005f)continue;
            float Roll=T*2.22f+Phase;
            V Side=Face(T*.87f);
            V Along=Side.right()*std::cos(Roll)+Up*std::sin(Roll);
            V Normal=Side.cross(Along);
            Tint Dye=MixColor(Tint(.147f,.211f,.034f),Tint(.596f,.281f,.033f),Random(Key,6));
            P.Steel.Facet(At,Along*Span,Side*(Span*.529f),Span*.163f,Dye);
            P.Steel.Facet(At+Normal*(Span*.064f),Along*(Span*.81f),Side*(Span*.125f),Span*.16f,Dye*1.31f);
        }
        else
        {
            float Flash=Ease(.093f,1.f,std::sin(T*.68f+Phase));
            if(Flash<.01f)continue;
            float Width=.013f+.017f*Random(Key,7);
            float Bright=Visibility*Flash*(.46f+.18f*Gust);
            if(Evening)
            {
                // Small broken flickers stay well away from the combatants.
                const float Distance=FMath::Min(Gap(At,H.at()),K.live()?Gap(At,K.at()):20.f);
                Bright*=Ease(3.6f,5.4f,Distance)*(.82f+.47f*std::sin(3.7f*T+Phase));
                P.Fire.Flare(At,Width*2.21f,Alpha(Tint(1,.883f,.33f),Bright*1.59f),49);
                P.Fire.Flare(At,Width*7.79f,Alpha(Tint(.469f,.791f,.178f),Bright*.214f),48);
            }
            else
            {
                P.Fire.Flare(At,Width,Alpha(Wheat,Bright),49);
                P.Fire.Flare(At,Width*2.21f,Alpha(Gold,Bright*.098f),48);
            }
        }
    }
}

void FLightshow::Wave(const Hazard& Z)
{
    float Weight=Fade(Z.at)*(1-Ease(Z.end-.33f,Z.end,Z.age));
    if(Weight<.007f)return;
    bool Wild=Z.kind==Risk::Fire;
    V Forward=Z.heading,Side=Forward.right(),Edge=Side*(Z.width*.5f);
    V Start=Ground(Z.at-Edge,.16f),End=Ground(Z.at+Edge,.16f);
    if(Z.warning())
    {
        float T=Z.progress();
        for(int I=-9;I<=9;I++)
        {
            V Origin=Ground(Z.at+Edge*(float(I)/9.f));
            float U=Cycle(T*2.4f+Random(I,0));
            V To=Origin+Up*(.046f+.352f*U);
            P.Fire.Flare(To,.139f+.286f*T,Alpha(Honey,(1-U)*.76f),48);
            if(I%3==0)
            {
                V Q=Ground(Origin+Forward*(.348f+T*2.4f),.113f);
                for(int J=-1;J<=1;J+=2)
                    P.Light.Strip(Q,Q-Forward*.32f+Side*(J*.139f),.034f,.014f,Alpha(Gold,.79f),Alpha(Honey,.18f));
            }
        }
        Road(Start,End,.036f,Alpha(Ember,.73f));
        return;
    }
    if(!Wild)
    {
        ForkedGround(Z,Weight);
        return;
    }
    const int N=36+6*Quality;
    V Left=Start;
    for(int I=0;I<N;I++)
    {
        float U=(I+.5f)/N;
        V Mid=Ground(Mix(Start,End,U),.112f);
        V Right=Ground(Mix(Start,End,float(I+1)/N),.123f);
        {
            // A moving roll of flame. Keep the near edge at the actual collision line. Curl away
            // from that edge and break into embers. The wake glows briefly without marking an AoE.
            const int Key=I+Z.id*53;
            const float FireTime=Z.age-Z.arm,Offset=Random(Key,1);
            const float Curl=.5f+.5f*std::sin(FireTime*11.81f+I*.531f+Offset);
            const float Heat=.43f*Random(Key,6)+.57f*Curl;
            const float Height=.241f+.18f*Heat+.048f*std::sin(U*13.4f+FireTime*6.1f);
            const int Frame=(int(FireTime*(22+8*Offset))+int(Random(Key,7)*32))&31;
            const V Front=Mid+Side*((Offset-.5f)*.134f)-Forward*(.068f*Heat);
            const V Drift=Ground(Front-Forward*(.31f+Heat*.591f));
            const float Wing=.219f+Random(Key,9)*.248f;
            P.Cloud.Brush(Front,Forward*.413f,Side*Wing,Alpha(Ash,Weight*.813f),49);
            P.Fire.Strip(Drift,Front,.111f,.235f,Alpha(Ember,0),Alpha(Ember,Weight*.273f),56+(I&3));
            // In profile the crest leans backwards. End on, keep the upward part from being
            // foreshortened to zero when the direction of travel lines up with the camera.
            const V Lean=Forward-P.View.up*Forward.dot(P.View.up);
            const V Rise=(P.View.up*.51f+Up*.49f)*Height-Lean*(.14f+.125f*Heat);
            const Tint Hot=MixColor(Tint(.471f,.027f,.015f),Tint(.999f,.478f,.061f),Heat);
            P.Mist.Brush(Front+Rise*.81f,P.View.right*Wing,Rise,Alpha(Hot,.971f*Weight),Frame);
            if(I%4==1)
            {
                const float T=Cycle(FireTime*1.86f+Offset);
                P.Cloud.Flare(Drift-Forward*T*.39f+Up*(.164f+.349f*T),.233f+.24f*T,
                    Alpha(Ash,Weight*.494f*(1-T)),32+int(T*15),Offset*Tau);
            }
            if(I%3==1)P.Fire.Flare(Front,.362f,Alpha(Ember,.196f*Weight),48);
            const float Phase=Cycle(FireTime*(1.87f+.77f*Offset)+Random(Key,5));
            const V Spark=Front-Forward*(.089f+1.247f*Phase)+Up*(.89f*Phase*(1.2f-Phase)+.127f);
            P.Light.Strip(Spark,Spark+Forward*(.062f+.085f*Offset),.012f,.002f,
                Alpha(Gold,Weight*(1-Phase)),Alpha(Ember,0));
        }
        {
            // Broken hot coals on a darker, unbroken rim keep the jump point readable.
            P.Silk.Line(Left,Right,.043f,Alpha(Ember,.765f*Weight));
            P.Light.Line(Left,Mix(Left,Right,.32f+.65f*Random(I,2)),.014f,Alpha(Honey,.385f*Weight));
        }
        if(I==N/2||I==3||I==N-4)Lights.Offer(Mid+Up*.431f,Honey,4.2f*Weight,2.57f,Weight*.49f);
        Left=Right;
    }
    CinderCurl(Z,Weight);
}
void FLightshow::Flask(V At,V Forward,float Turn,float Heat)
{
    // One prop before and after release. The same ceramic, bronze shoulder
    // bands and twisted wick tumble around the centre of the flask.
    const V Side=Forward.right().unit();
    const V Along=Up*std::cos(Turn)+Forward*std::sin(Turn);
    const V Roll=Forward*std::cos(Turn)-Up*std::sin(Turn);
    const Tint Clay(.267f,.043f,.015f),Copper(.894f,.381f,.094f),Dark(.04f,.017f,.012f);
    const Tint Fiber(.76f,.48f,.21f);
    struct Loop {float Height,Radius;Tint Shade;};
    const Loop Body[]={{-.241f,.008f,Dark},{-.227f,.124f,Dark},{-.18f,.169f,Clay},
        {-.137f,.186f,Copper},{-.115f,.193f,Copper},{-.103f,.188f,Dark},
        {-.062f,.21f,Clay},{.067f,.197f,Clay},{.084f,.209f,Copper},
        {.111f,.194f,Copper},{.143f,.152f,Dark},{.168f,.095f,Clay},
        {.212f,.062f,Dark},{.266f,.065f,Clay},{.27f,.084f,Copper},
        {.305f,.083f,Copper},{.31f,.052f,Dark},{.335f,.033f,Fiber}};
    constexpr int Size=sizeof(Body)/sizeof(Body[0]);
    const int N=Quality==0?9:14;
    auto Ray=[&](int I){float Angle=Tau*float(I)/N;return Side*std::cos(Angle)+Roll*std::sin(Angle);};
    for(int I=0;I<N;++I)
    {
        V A=Ray(I),D=Ray(I+1);
        for(int J=1;J<Size;++J)
        {
            const Loop& U=Body[J-1];const Loop& V1=Body[J];
            V Low=At+Along*U.Height,High=At+Along*V1.Height;
            const Tint Base=(J==7&&I%3==0)?Fiber:U.Shade;
            const Tint Tip=(J==7&&I%3==0)?Copper:V1.Shade;
            P.Steel.Quad(Low+A*U.Radius,Low+D*U.Radius,High+D*V1.Radius,High+A*V1.Radius,Base,Base,Tip,Tip);
        }
        if(I%3==0)
            P.Steel.Facet(At+Along*.089f+A*.199f,Along*.025f,(D-A)*.055f,.016f,Gold);
    }
    const V Neck=At+Along*.29f,Tip=At+Along*.454f+Side*.06f;
    P.Steel.Strip(Neck,Tip,.043f,.024f,Fiber,Dark);
    if(Heat<=.01f)return;
    const V Flame=Tip+Up*.082f;
    const float Flicker=Heat*(.9f+.09f*std::sin(Now*42));
    P.Fire.Flare(Flame,.344f*Flicker,Alpha(Honey,.94f),int(Now*23)&31,.18f,1.37f);
    P.Light.Flare(Tip,.124f,Alpha(Wheat,Heat),50,.21f);
    Glisten(Tip,.269f,.82f*Flicker,Honey);
    Lights.Offer(Flame,Honey,3.68f*Flicker,1.285f,.67f);
    for(int I=0;I<8;++I)
    {
        float U=Cycle(Now*4.3f+Random(I,9));
        const V EmberPos=Tip+Up*(.49f*U)+Side*((Random(I)-.5f)*.45f*U)-Forward*(.17f*U);
        P.Light.Strip(EmberPos,EmberPos-Up*.073f,.009f,.002f,Alpha(Wheat,Heat*(1-U)),Alpha(Ember,0));
    }
}
void FLightshow::Firepatch(const Hazard& Z)
{
    float Life=Z.end-Z.age;
    float T=Z.progress(),A=Ease(0,.33f,Life);
    if(Z.warning())
    {
        Mark(Z.target,Z.width,T,Ember);
        V At=Z.at;
        Flask(At,Z.heading,.39f+Z.age*11.4f,1);
        for(int I=1;I<12;I++)
        {
            float R=(I+Cycle(Now*21.7f))/12;
            float Q=Sat(T-.365f*R/Z.arm);
            V Tail=Mix(Z.origin,Z.target,Q)+Up*(Rule::Arch(Q,2.83f+.06f*Gap(Z.origin,Z.target))+.21f*R);
            P.Cloud.Flare(Tail,.106f+.243f*R,Alpha(Ash,.793f*(1-R)),32+int(14*R),I*.39f);
            if(I<6)P.Fire.Flare(Tail,.202f,Alpha(Ember,(1-R)*.57f),48);
        }
        return;
    }
    const float Time=Z.age-Z.arm,Level=Ease(-.04f,.14f,Time)*A;
    const int N=19+Quality*6;
    float Heat=1-Ease(0,.34f,Time);
    const V Drift={.361f+.126f*std::sin(Now*2.76f),.224f*std::cos(Now*1.49f),0};
    const float Reach=Z.width;
    // A dark bed, a continuous hot film and individual convecting tongues share the same contact circle.
    V Floor=Ground(Z.target,.049f);
    for(int I=0;I<19;++I)
    {
        const V Slant=Face(I*2.3999632f+Z.id*.192f);
        const float Sz=Reach*(.457f+.316f*Random(Z.id+I,8));
        const V Patch=Ground(Floor+Slant*Reach*(.076f+.692f*Random(Z.id+I,5)),.059f);
        P.Cloud.Brush(Patch,Slant*Sz,Slant.right()*Sz,Alpha(Tint(.028f,.013f,.012f),.96f*Level),48);
        P.Fire.Brush(Patch+Up*.016f,Slant*(Sz*.955f),Slant.right()*(Sz*1.05f),
            Alpha(Tint(.404f,.017f,.003f),(.121f+.059f*std::sin(6.2f*Now+I))*Level),49);
        if(Quality>0)
        {
            const float Swirl=Now*.737f+I*.957f;
            V Path=Face(Swirl+.091f*std::sin(Swirl*3.f));
            P.Mist.Brush(Patch+Up*.034f,Path*Sz*.825f,Path.right()*Sz*.447f,
                Alpha(Tint(.779f,.099f,.009f),(.34f+.17f*std::cos(Swirl*8.63f))*Level),56+(I&3));
        }
    }
    // The bottle breaks from its own momentum. Shards and droplets stop
    // inside the marked burn, leaving the perimeter readable.
    if(Time<.641f)
    {
        const V In=Z.heading.flat().unit();
        for(int I=0;I<14+Quality*6;I++)
        {
            const int Salt=I*59+Z.id*103;
            const float ShardLife=.23f+.389f*Random(Salt);
            float U=Ramp(.012f*Random(Salt,3),ShardLife,Time);
            if(U>=1.f)continue;
            const V Wind=Face(2.39996f*I+Z.id);
            const float HeatUp=(1-U)*Level;
            const float ReachNow=Reach*U*(2-U)*(.531f+.406f*Random(Salt,4));
            const V Drop=Ground(Z.target+(Wind+In*.16f).unit()*ReachNow,.053f+U*(1-U)*(1.441f+2.62f*Random(Salt,6)));
            const float Turn=U*17.f+I;
            if(I%3==0)
            {
                const V Shard=Wind*.113f*std::cos(Turn)+Up*.117f*std::sin(Turn);
                P.Steel.Facet(Drop,Shard,Wind.right()*.053f,.026f,Tint(.056f,.119f,.091f));
                P.Light.Strip(Drop,Drop+Shard,.012f,.004f,Alpha(Ice,HeatUp),Alpha(Wheat,0));
            }
            else
            {
                const V Tail=Drop-Wind*.113f-Up*(.159f*(1-2*U));
                P.Fire.Strip(Tail,Drop,.036f,HeatUp*.096f,Alpha(Ember,0),Alpha(Honey,HeatUp),59);
                P.Light.Line(Drop,Tail,.016f*HeatUp,Alpha(Gold,HeatUp));
            }
        }
    }
    Glisten(Ground(Z.target,.55f),1.65f,.77f*Heat,Gold);
    Lights.Offer(Ground(Z.target,.923f),Honey,(6.16f+Heat*7.1f+.59f*std::sin(Now*24.6f))*A,4.69f,2*A);
    for(int I=0;I<N;I++)
    {
        const float Furnace=Time*1.362f+I*1.374f;
        float Radius=std::sqrt((I+.45f)/N)*Z.width*(.711f+.217f*Random(I+Z.id,4)+.049f*std::cos(Furnace*3));
        auto Dir=Face(I*2.3999632f+Z.id+.427f*Random(I+Z.id,11)+.072f*std::sin(Furnace));
        V At=Ground(Z.target+Dir*Radius);
        const int Seed=I+Z.id;
        float AshTime=Cycle(Random(Seed,3)+Time*.84f);
        float Pulse=.5f+.5f*std::cos(Time*6.3f+Seed*1.71f);
        float Ht=(.286f+.531f*Random(Seed,8)+.643f*Heat)*(.595f+.405f*Pulse);
        float Power=Level*(.783f+.213f*Pulse);
        float Size=(.241f+.279f*Random(Seed,7))*(.771f+Pulse*.328f)+Ht*.137f;
        int Frame=(int(Time*(22+6*Random(Seed,13))+Random(Seed,4)*29)+I*5)&31;
        P.Fire.Brush(At,Dir*Size,Dir.right()*(Size*.847f),Alpha(Ember,Power*.127f),49);
        V Rise=(Up+Drift*.77f+Dir*(.058f+.167f*Pulse))*Ht;
        Tint Dye=MixColor(Tint(.51f,.057f,.017f),Tint(.965f,.592f,.164f),.71f*Random(Seed,11)+.286f*Pulse);
        P.Mist.Brush(At+Rise*.83f,P.View.right*Size,Rise,Alpha(Dye,Power),Frame);
        if(I%2==1)P.Cloud.Flare(At+Up*(Ht*.897f+1.42f*AshTime)+Drift*(2.741f*AshTime),.392f+.834f*AshTime,
            Alpha(Ash,.647f*(1-AshTime)*A),32+int(AshTime*15),I*1.17f);
        float Phase=Cycle(Random(Seed,0)+Time*1.61f);
        V Spark=At+Up*(.45f+Phase*1.09f)+Dir*(.31f*Phase);
        P.Light.Line(Spark,Spark+Up*.056f,.012f,Alpha(Wheat,Power*(1-Phase)));
    }
    // Oil runs through a few irregular seams, then cools to an ember.
    // A strip of broken reflections replaces evenly spaced radial lines.
    for(int I=0;I<(Quality?14:9);++I)
    {
        const int K0=Z.id*127+I*53;
        const float R=Reach*Ease(0,.115f+.084f*Random(K0,3),Time);
        const float Spin=(I%3==0?-1.f:1.f);
        const float EaseIn=.33f+.56f*Random(K0,2);
        const float Width=.013f+.024f*Random(K0,5);
        const float Burn=Cycle(Time*(.524f+.318f*Random(K0,9))+Random(K0,7));
        const float Hot=Level*(.35f+.53f*std::sin(Burn*Pi))*(.52f+.472f*Heat);
        const float Sweep=Spin*(.28f+.57f*Random(K0,12));
        const float Base=I*2.399963f+.327f*Random(K0,4);
        auto AlongOil=[&](float Q)
        {
            const float Flow=Q*Sweep+.047f*std::sin(Q*15.81f+K0);
            const float Depth=EaseIn+.066f*std::sin(Q*11.45f+K0*.256f)+.109f*Q*Q;
            return Ground(Floor+Face(Base+Flow)*R*FMath::Min(Depth,.973f),.068f);
        };
        V Start=AlongOil(0);
        for(int J=1;J<=7;J++)
        {
            const float Q=J/7.f;
            V Tip=AlongOil(Q);
            const float Taper=std::sin(Q*Pi);
            const float Light=Hot*Ease(.0f,.33f,Q)*(1-Ease(.59f,1.f,Q))*(.13f+.85f*Random(K0,J+19));
            P.Silk.Strip(Start,Tip,Width*2.63f,Width*(1+Taper),Alpha(Flint,Level*.39f),Alpha(Ash,Level*.56f));
            P.Fire.Strip(Start,Tip,Width*3.8f,Width*3.2f,Alpha(Ember,Light*.93f),Alpha(Honey,.47f*Light),58);
            P.Light.Strip(Start,Tip,Width*.62f,Width*.4f,Alpha(Ember,Light),Alpha(Wheat,.59f*Light));
            if(J==4&&Time<.49f)
            {
                const float Lift=Ramp(.017f,.316f+.17f*Random(K0,8),Time);
                const float Splash=Lift*(1-Lift)*(.97f+2.94f*Random(K0));
                const V Sundrop=Tip+Up*Splash;
                const V Tail=Sundrop-Face(Base)*.096f-Up*(.19f-.367f*Lift);
                P.Fire.Strip(Tail,Sundrop,.071f,.034f,Alpha(Ember,Level*.63f),Alpha(Honey,Level),58);
                P.Mist.Flare(Sundrop,.037f+.025f*Random(K0),Alpha(Wheat,(1-Lift)*Level),49);
            }
            Start=Tip;
        }
    }
    Halo(Z.target,Z.width,.016f,Alpha(Honey,Level*.337f));
}
void FLightshow::Thunder(V A,V To,float Width,int Key,float Weight)
{
    V Along=To-A,Side=Along.cross(P.View.toEye).unit(),Other=Side.cross(Along.unit());
    int N=FMath::Clamp(int(Along.len()*8),7,145);
    V From=A;
    int Salt=Key*727+int(Now*28);
    for(int I=1;I<=N;I++)
    {
        float T=float(I)/N;
        float Radius=Width*(I==N?0.f:3.1f);
        V Next=A+Along*T+(Side*(2*Random(Salt+I,2)-1)+Other*(2*Random(Salt+I,3)-1))*Radius;
        P.Light.Line(From,Next,Width,Alpha(Ice,Weight));
        P.Light.Line(From,Next,Width*.37f,Alpha(Moon,Weight));
        if(Random(Salt+I)>.844f)
        {
            auto Mid=Next+Side*Width*(14*Random(Salt+I,7)-7)+Along.unit()*(Width*4.5f)+Up*.093f;
            P.Light.Strip(Next,Mid,Width*.58f,.006f,Alpha(Ice,.73f*Weight),Alpha(Moon,.18f*Weight));
        }
        From=Next;
    }
}
}
