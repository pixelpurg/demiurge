#include "Practice/Illumination.h"
#include "Motion/ClosingStroke.h"

namespace DEPlay
{
namespace
{
// All samples are functions of the fatal contact, clock and seed. A replay
// seek or frame hitch never advances the spray twice or loses a landing.
struct FLiquid
{
    FLightshow& Fx;
    DEPaint::FSheet& Sheet;
    const DEPaint::FView& Eye;
    explicit FLiquid(FLightshow& Show):Fx(Show),Sheet(Show.P.Blood),Eye(Show.P.View){}
    static float Noise(int Seed,int Lane){return FLightshow::Random(Seed,Lane);}
    static Tint Dye(float K,float Fade=1.f){return Tint(K,K*.81f,K*.75f,Sat(Fade));}
    V Projected(V D)const
    {
        V A=D-Eye.toEye*D.dot(Eye.toEye);
        return A.sq()>.017f?A.unit():Eye.right;
    }

    // A sheet of liquid expands over the struck silhouette for just the
    // first few tenths. The second sequence starts at its left edge.
    void Film(V Point,V Axis,float Length,float Width,float Fraction,bool Jet,Tint Color)const
    {
        if(Fraction<0||Fraction>=1||Color.A<.005f)return;
        V Along=Projected(Axis);
        const V Across=Eye.toEye.cross(Along).unit();
        const float Phase=Jet?24.f+14.997f*Fraction:1.f+21.997f*Fraction;
        const int I=int(Phase);
        float Blend=Phase-I;
        const V Center=Point+Along*(Length*(Jet?.456f:.009f));
        const V R=Along*(.5f*Length),U=Across*(.5f*Width);
        // A residual alpha under the new frame keeps dense fluid opaque
        // on fractional samples without flashing at 30/60 Hz boundaries.
        Sheet.Brush(Center,R,U,Alpha(Color,1.f-Blend*Blend),I);
        if(Blend>.003f)Sheet.Brush(Center,R,U,Alpha(Color,Blend),I+1);
    }

    // Subdivide the large stain in world space. A flat camera card cuts
    // through the sloping verge and becomes a floating disc near the brook.
    void Stain(V Point,V Direction,float Length,float Width,int Tile,Tint Color,int N)const
    {
        if(Length<.019f||Width<.019f||Color.A<.009f)return;
        const V A=Direction.flat().unit()*Length;
        const V C=Direction.flat().unit().right()*Width;
        const V Origin=Point-A*.5f+C*.5f;
        V Last[7]{},Next[7]{};
        N=FMath::Clamp(N,1,6);
        const float Step=1.f/N;
        for(int J=0;J<=N;++J)
        {
            const float R=J*Step;
            for(int I=0;I<=N;++I)
            {
                const float U=I*Step;
                Next[I]=Fx.Ground(Origin+A*U-C*R,.029f);
                if(!I||!J)continue;
                const int Pos=Sheet.Used;
                Sheet.Quad(Last[I-1],Last[I],Next[I],Next[I-1],Color,Color,Color,Color,Tile);
                if(Sheet.Used==Pos)continue;
                Sheet.UV[Pos]=DEPaint::FSheet::Cell(Tile,U-Step,R-Step);
                Sheet.UV[Pos+1]=DEPaint::FSheet::Cell(Tile,U,R-Step);
                Sheet.UV[Pos+2]=DEPaint::FSheet::Cell(Tile,U,R);
                Sheet.UV[Pos+3]=DEPaint::FSheet::Cell(Tile,U-Step,R);
            }
            for(int I=0;I<=N;++I)Last[I]=Next[I];
        }
    }

    // A narrow stream connects the physical crown to the older fluid for
    // the first part of its separation. Each section samples a different
    // range of the long torn-film texture, so joints don't read as dots.
    void Wake(const LastWord& W,float Age,int Stream)const
    {
        const float Start=.019f*Stream;
        const float T=Age-Start;
        const float Alpha0=Ease(0,.076f,T)*(1-Ease(.448f,.84f,T));
        if(Alpha0<.008f)return;
        const float Length=(std::min)(T,.25f+.053f*Stream);
        const int Parts=Fx.Quality?10:6;
        const float Width=(Stream==0?.243f:.148f)*(.65f+.35f*Alpha0);
        V Last{},Ribbon{};
        for(int J=0;J<=Parts;++J)
        {
            const float U=float(J)/Parts;
            const float Elapsed=U*Length;
            const float Release=Age-Elapsed;
            const V A=ClosingStroke::crown(W,LastWord::Contact+Release);
            const float Curl=std::sin(Release*14.2f+Stream*2.41f);
            const V Out=W.side*(.53f+.724f*Stream)+W.face*(1.24f*Curl-.6f);
            const V At=A+Eye.toEye*.193f-Up*.129f+Out*Elapsed-Up*(8.26f*Elapsed*Elapsed);
            if(J==0){Last=At;continue;}
            const V Edge=Eye.toEye.cross(At-Last).unit();
            const V Rail=Edge*(Width*(1.055f-.532f*U));
            if(J==1)Ribbon=Edge*Width;
            const Tint C0=Dye(1.32f,.98f*Alpha0);
            const Tint C1=Dye(.889f,.893f*Alpha0);
            Sheet.Quad(Last+Ribbon,At+Rail,At-Rail,Last-Ribbon,C0,C1,C1,C0,56+Stream,
                       .066f+.886f*(J-1)/Parts,.066f+.886f*U);
            Last=At;
            Ribbon=Rail;
        }
    }

    // Horizontal drag is strong on small drops. Gravity takes the lower
    // streams first. Retrace the few heavy drops to place their marks on
    // the actual survey rather than a horizontal plane at the hit height.
    void JetDrop(V Origin,V Speed,float Age,int Key,float Radius,bool Heavy,bool Remain,float Fade)const
    {
        if(Age<0||Fade<.002f)return;
        const float Drag=Heavy?2.09f:3.66f;
        const float G=Heavy?8.37f:7.79f;
        auto Path=[&](float T){return Origin+Speed*((1-std::exp(-Drag*T))/Drag)-Up*(G*T*T);};
        const V At=Path((std::min)(Age,1.5f));
        if(At.z<=Fx.Land.level(At)||Age>=1.5f)
        {
            if(!Heavy)return;
            // Bracket the descending crossing with a stable clock.
            // A negative launch speed can otherwise select a root above ground.
            float Lo=0,Hi=1.5f;
            for(int I=0;I<9;++I)
            {
                const float Mid=(Hi+Lo)*.5f;
                const V X=Path(Mid);
                if(X.z>Fx.Land.level(X))Lo=Mid;else Hi=Mid;
            }
            const float T=Hi;
            const V End=Path(T);
            const float Since=Age-T;
            const V Flat=Speed.flat().unit();
            if(Remain)
            {
                float Reach=Radius*(3.81f+2.82f*Noise(Key,17))*(.517f+.483f*Ease(0,.139f,Since));
                Stain(End+Flat*Reach*.075f,Flat,Reach,Reach*.75f,40+(Key&7),Dye(.857f,Fade),1);
            }
            if(Since>0&&Since<.176f)
            {
                const float U=Since/.176f;
                Film(Fx.Ground(End,.066f),Flat,Radius*8.6f,Radius*4.36f,U,false,Dye(1.239f,Fade));
            }
            return;
        }
        const V Drift=Speed*std::exp(-Drag*Age)-Up*(2*G*Age);
        const V Along=Projected(Drift);
        const V Side=Eye.toEye.cross(Along);
        const float Wet=Noise(Key,5);
        const float Stretch=Radius*(1.23f+.092f*Drift.len());
        const V Tail=Path((std::max)(0.f,Age-(Heavy?.069f:.032f)));
        const float Gain=.72f+.86f*Wet;
        Sheet.Strip(Tail,At,Radius*.74f,Radius*1.33f,Dye(Gain,.367f*Fade),Dye(Gain,Fade),56+(Key&3));
        Sheet.Brush(At,Along*(Stretch*1.53f),Side*(Radius*1.448f),Dye(Gain,Fade),60+(Key&3));
        if(Heavy)
        {
            // A small wet glint rides the leading lip, away from the core.
            const V Tip=At+Eye.toEye*.019f+Eye.up*Radius*.31f;
            Fx.P.Cloud.Flare(Tip,.411f*Radius,Alpha(Tint(.697f,.213f,.13f),.83f*Fade),49,.3f,.51f);
            const V Lip=Along*Radius*.241f;
            Fx.P.Silk.Strip(Tip-Lip,Tip+Lip,.028f*Radius,.104f*Radius,
                Alpha(Tint(.498f,.083f,.057f),.577f*Fade),Alpha(Tint(.71f,.274f,.166f),.924f*Fade));
        }
    }
};
}

void FLightshow::WolfBurst(const Fighter& F)
{
    const auto& D=F.descent;
    const float Age=F.dead;
    const float FadeOut=F.visible*Fade(F.at());
    if(FadeOut<.014f)return;
    const V Body=F.root.pos+Up*(.691f*F.root.size+F.dropFrom);
    const V Start=Mix(Body,D.contact,.531f);
    const V Thrust=Mix(D.away,D.vector.flat(),D.force==LastForce::Slice?.613f:.253f);
    const V Along=Thrust.sq()>.01f?Thrust.unit():D.away;
    const V Side=Along.right();
    const int Seed=D.signature;
    const float Size=.83f+.236f*D.shock+.089f*D.variation;
    const bool Smash=D.force==LastForce::Crush,Launch=D.force==LastForce::Launch;
    const float Rise=Smash?.55f:Launch?1.16f:.97f;
    const float Air=F.dropFrom;
    FLiquid Fluid(*this);
    if(Age<.62f)
    {
        const V Sight=P.View.toEye;
        const V Flow=Along+Up*(.23f+.41f*D.vector.z);
        V Core=Start+Sight*(.392f-.26f*Ease(.034f,.18f,Age));
        Core+=Along*((1-std::exp(-6.43f*Age))*.507f*Size)+Up*(1.37f*Age-6.201f*Age*Age);
        const float Power=Ease(0,.032f,Age);
        // The hit arrives at the edge first, then the two shoulders break
        // open. Cover the fur at the handoff, without veiling a nearby wolf.
        Fluid.Film(Core,Flow,4.161f*Size,(Smash?2.98f:3.531f)*Size,Age/.468f,false,
                   FLiquid::Dye(1.215f,Power));
        Fluid.Film(D.contact+Sight*.329f+Along*.136f-Up*(4.15f*Age*Age),Flow,
            (Launch?3.65f:2.873f)*Size,2.381f*Size,(Age-.006f)/.464f,true,FLiquid::Dye(1.45f));
        const V Base=Body+Sight*.344f+Up*(Age*(1.203f-5.239f*Age));
        Fluid.Film(Base,-F.dir()+Up*.307f,2.916f*Size,2.215f*Size,(Age-.017f)/.326f,
                   false,FLiquid::Dye(.728f,.814f));
        for(float Sign:{-1.f,1.f})
        {
            const V Axis=F.dir()*Sign;
            const V Flank=Body+Axis*.62f+Sight*.586f+Up*(.143f-5.8f*Age*Age);
            Fluid.Film(Flank,Axis+Up*.16f,1.911f,1.469f,(Age-.011f)/.232f,
                false,FLiquid::Dye(.896f,.954f));
        }
        // Backlit mist separates the big leading drops from the fine spray.
        for(int J=0;J<(Quality?8:4);++J)
        {
            const int Key=Seed+J*13;
            const float U=Age/(.31f+.265f*Random(Key,4));
            if(U>=1)continue;
            const V Lobe=Face(Tau*Random(Key,2))+Up*(Random(Key,7)-.21f);
            const V At=Start+((Lobe+Along*.36f)*(1.213f*Ease(0,1.187f,U)))-Up*(4.43f*Age*Age);
            const float Dense=Power*(1-Ease(.147f,1,U));
            P.Cloud.Flare(At,(.39f+U*.757f)*Size,Alpha(Tint(.238f,.001f,.004f),Dense*.69f),
                          32+int(15*U),Random(Key,3)*Tau,.773f);
        }
    }
    if(Age<1.46f)
    {
        const int Many=Quality==2?103:Quality?76:48;
        for(int I=0;I<Many;++I)
        {
            const int Key=Seed+I*71;
            const bool Chunk=I<16;
            const float Radius=Size*(Chunk?.063f+.082f*Random(Key,1):.011f+.041f*Random(Key,1));
            const float Angle=I*2.39996f+Random(Key,2)*.824f;
            const V Radial=YawBy(Along,Angle);
            const V Jet=(Radial*(I%4==1?.443f:1.f)+Along*(Launch?.647f:.399f)).unit();
            const float R=Random(Key,4);
            const float Height=(Chunk?2.29f:2.4f)+Random(Key,9)*(Chunk?4.87f:6.81f);
            V Speed=Jet*((Chunk?4.51f+4.81f*R:2.16f+8.43f*R)*Size);
            Speed+=Up*((I%6==0?-1.f:1.f)*Height*Rise);
            const V Src=Mix(Body,D.contact,Random(Key,6))+Side*(.185f*(Random(Key,13)-.5f))
                +F.dir()*((Random(Key,19)-.5f)*.967f);
            Fluid.JetDrop(Src,Speed,Age-.061f*Random(Key,3),Key,Radius,Chunk,Chunk,FadeOut*(1-Ease(.963f,1.412f,Age)));
        }
    }
    const float Onset=.071f+Air*.176f;
    if(Age<Onset)return;
    const float Spill=Ease(Onset,Onset+.386f,Age);
    const float Blot=Ease(Onset,Onset+.094f,Age);
    const V Pool=Start+Along*(.246f+.11f*Spill);
    const float Wet=.896f-.36f*Ease(.69f,5.861f,Age);
    const float Drain=FadeOut*(1-.177f*Ease(2.31f,7.54f,Age));
    const float Extent=(1.24f+1.16f*Spill)*Size;
    Fluid.Stain(Pool,Along,Extent*(Launch?1.19f:1.f),Extent*(Smash?1.04f:.847f),40+(Seed&7),
                FLiquid::Dye(Wet*.96f,Drain*Blot),Quality?5:3);
    if(Age<Onset+.072f)return;
    // Keep the ground pass cheap after the airborne parcels have cleared.
    for(int I=0;I<(Quality?5:3);++I)
    {
        const int TrackSeed=Seed+I*103;
        const float Tail=Ease(Onset+.076f+Random(TrackSeed,1)*.28f,Onset+.511f,Age);
        if(Tail<.007f)continue;
        const float Yaw=I==0?.079f:(I&1?1.f:-1.f)*(.616f*I+.828f*(Random(TrackSeed,1)-.38f));
        V Axis=YawBy(Along,Yaw);
        const float Length=(I==0?3.372f:1.52f+Random(TrackSeed,7))*Size*(.715f+.285f*Tail);
        Fluid.Stain(Pool+Axis*Length*.295f,Axis,Length,Length*.602f,48+(TrackSeed&7),
            FLiquid::Dye(Wet*(.81f+.346f*Random(TrackSeed,13)),Tail*Drain*(I==0?1.f:.853f)),Quality?3:2);
    }
    if(Age<D.fallAt+.414f)
        Fluid.Film(Ground(Pool+D.travel*.631f,.174f),Side,2.21f,1.16f,
                   (Age-D.fallAt)/.28f,false,FLiquid::Dye(.935f));
}

void FLightshow::SeverSpray(float Age,float Released)
{
    const auto& W=B.finale;
    if(!W.chosen()||Age<0||Age>23.f)return;
    FLiquid Fluid(*this);
    const V Puncture=W.wound();
    const V Eye=P.View.toEye;
    // Throw the main fan clear of the descending blade, not into the
    // Traveler. A shorter counter-stream stays attached to the moving head.
    V Across=W.side;
    if(std::abs(Across.dot(P.View.right))<.3f)
        Across=(Across+W.face*(W.face.dot(P.View.right)<0?-.48f:.48f)).unit();
    const V Jet=(Across*.921f-W.face*.27f+Up*.773f).unit();
    if(Age<.813f)
    {
        const float Drop=Age*Age*1.92f;
        const V Source=Puncture+Eye*.28f+Up*(.036f-Drop);
        const float Heat=Ease(0,.044f,Age);
        Fluid.Film(Source,Jet,3.645f,2.267f,Age/.507f,true,FLiquid::Dye(1.428f,Heat));
        Fluid.Film(Source,-Across+Up*.441f,2.36f,1.603f,(Age-.026f)/.376f,true,FLiquid::Dye(.974f));
        Fluid.Film(Source+Jet*.46f,Jet,2.734f,2.06f,(Age-.016f)/.431f,false,FLiquid::Dye(1.183f,.964f));
        Fluid.Film(Source-Up*(.46f*Age),Jet+Up*.76f,2.586f,1.446f,(Age-.219f)/.451f,true,
                   FLiquid::Dye(1.219f,.941f));
    }
    if(Age<2.18f)
    {
        for(int I=0;I<(Quality==2?108:Quality?76:53);++I)
        {
            int TrackSeed=I*101+2399;
            const bool Lead=I<13;
            const bool Back=I%4==1;
            const float Start=I%5==4?.189f+.104f*Random(TrackSeed,2):.142f*Random(TrackSeed,3)*Random(TrackSeed,3);
            const float Radius=Lead?.063f+.039f*Random(TrackSeed,1):.013f+.035f*Random(TrackSeed,5);
            const V Axis=(Across*(Back?-.741f:1.f)+W.face*(Random(TrackSeed,1)-.647f)*1.15f).unit();
            const V Speed=Axis*(2.34f+Random(TrackSeed,4)*(Lead?5.82f:10.61f))+Up*(1.76f+8.967f*Random(TrackSeed,6));
            Fluid.JetDrop(Puncture+Eye*.223f,Speed,Age-Start,TrackSeed,Radius,Lead,true,1-Ease(1.412f,2.139f,Age));
        }
    }
    if(Released>=0&&Released<1.693f)
    {
        if(Released<.922f)
            for(int J=0;J<(Quality?3:2);++J)Fluid.Wake(W,Released,J);
        // Every parcel starts from the position of the crown at its own
        // birth time. A late frame cannot drag an old trail across the sky.
        const int Count=Quality?51:31;
        for(int I=0;I<Count;++I)
        {
            int TrackSeed=I*361+855;
            const float Birth=.764f*(I+Random(TrackSeed,1))/Count;
            float T=Released-Birth;
            if(T<0||T>.858f)continue;
            const V At=ClosingStroke::crown(W,LastWord::Contact+Birth);
            const V Drift=W.face*(Random(TrackSeed,2)-.711f)*3.51f+Across*(.38f+2.507f*Random(TrackSeed,3));
            const V Speed=Drift+Up*(Random(TrackSeed,7)*2.786f-2.179f);
            Fluid.JetDrop(At+Eye*.266f-Up*.151f,Speed,T,TrackSeed,.025f+.049f*Random(TrackSeed,2),false,false,1-Ease(.46f,.858f,T));
        }
        const V Head=ClosingStroke::crown(W,LastWord::Contact+Released);
        if(Released<.821f)
        {
            const V Bleed=Head-Up*.163f+Eye*.404f;
            Fluid.Film(Bleed,Across-Up*.793f,2.151f,1.346f,Released/.505f,true,FLiquid::Dye(1.256f));
            Fluid.Film(Bleed,-Up+W.face*.291f,1.692f,1.101f,(Released-.314f)/.461f,true,FLiquid::Dye(1.157f));
        }
        if(Released>.916f)
            Fluid.Film(Ground(W.crown,.354f),-Across+Up*.16f,2.149f,1.191f,
                       (Released-.916f)/.322f,false,FLiquid::Dye(.95f));
    }
    const float FadeOut=1-Ease(19.f,23.f,Age);
    if(Age>.497f)
    {
        const float U=Ease(.497f,1.268f,Age);
        Fluid.Stain(Puncture+Across*.626f,Across,3.973f,2.426f,52,FLiquid::Dye(.953f,FadeOut*U),5);
        Fluid.Stain(Puncture,Across,1.496f+U,1.11f+U,45,FLiquid::Dye(.766f,FadeOut*U),5);
    }
    if(Released>.919f)
    {
        const float U=Ease(.919f,1.479f,Released);
        Fluid.Stain(W.crown-Across*.233f,-Across,1.113f+U*.914f,1.459f,41,FLiquid::Dye(.789f,U*FadeOut),4);
    }
}
}
