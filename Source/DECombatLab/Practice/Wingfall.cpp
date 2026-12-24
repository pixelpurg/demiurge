#include "Practice/Illumination.h"

namespace DEPlay
{
// The circular edge stays at the real damage radius. The first fault
// follows the target, solidifies at lock and burns inward on the descent.
void FLightshow::FaultMark(V Center,float Clock)
{
    const float R=Rule::Crater;
    const float U=Ramp(Rule::Stay,Rule::Drop,Clock);
    const float Locked=Ease(Rule::Stay-.011f,Rule::Stay+.052f,Clock);
    const float Rise=Ease(0,.31f,Clock);
    const float Strobe=std::exp(-17.f*std::abs(Clock-Rule::Stay));
    const float Heat=(.48f+.26f*Locked+.26f*U)*Rise;
    const Tint Scorch(.089f,.014f,.008f);
    const Tint Edge=MixColor(Honey,Tint(1,.084f,.011f),Locked);
    const V Hub=Ground(Center,.057f);
    P.Mist.Brush(Hub,V{R*1.22f,0,0},V{0,R*1.22f,0},Alpha(Scorch,.92f*Rise),48);
    for(int I=0;I<60;I++)
    {
        const float Phase=float(I)/60.f;
        const V A=Face(Phase*Tau),D=Face((Phase+1.f/60)*Tau);
        const V Start=Ground(Center+A*R,.067f),End=Ground(Center+D*R,.067f);
        const V Inner=Ground(Center+A*(R-.29f),.057f),Next=Ground(Center+D*(R-.29f),.057f);
        const float EmberLife=.5f+.5f*std::sin(Phase*Tau*4-Clock*8);
        const float Glow=Rise*(.32f+.29f*EmberLife+.25f*Locked+.24f*Strobe);
        P.Silk.Quad(Hub,Start,End,Hub,Alpha(Scorch,.23f*Rise),Alpha(Scorch,.63f*Rise),Alpha(Scorch,.63f*Rise),Alpha(Scorch,.23f*Rise));
        P.Light.Quad(Inner,Start,End,Next,Alpha(Edge,0),Alpha(Edge,Glow*.49f),Alpha(Edge,Glow*.49f),Alpha(Edge,0));
        P.Light.Strip(Start,End,.016f+.009f*Strobe,.016f+.009f*Strobe,Alpha(Honey,Glow),Alpha(Honey,Glow));
        if(I%5==0)
        {
            const float In=.12f+.33f*U;
            V A0=Ground(Start-A*.21f,.073f);
            V Tip=Ground(Start-A*(.24f+In),.073f);
            P.Light.Quad(Tip,A0+A.right()*.102f,Start,A0-A.right()*.102f,
                Alpha(Edge,.12f),Alpha(Edge,0),Alpha(Wheat,.8f*Glow),Alpha(Edge,0));
        }
    }
    // Irregular seams and low, drifting cinders. The same radial seed is
    // reused for the crack pattern in the late landing frames.
    for(int I=0;I<11;++I)
    {
        const int Key=377+I*103;
        const V Out=Face((I+Random(Key)*.78f)*Tau/11.f);
        V Last=Hub;
        for(int J=1;J<=6;++J)
        {
            float Frac=J/6.f;
            float L=R*Frac*(.45f+.47f*Random(Key+1));
            V X=Ground(Center+Out*L+Out.right()*(.27f*(Random(Key,J+2)-.5f)),.079f);
            float Hot=Heat*Sat(1.5f+Ease(.18f,1.66f,Clock)*3.3f+1.6f*U-J+.15f);
            const float W=(1.29f-Frac)*(.019f+.032f*Random(Key,11));
            P.Silk.Strip(Last,X,2.6f*W,2.1f*W,Alpha(Scorch,.91f*Rise),Alpha(Scorch,.86f*Rise));
            P.Light.Strip(Last,X,W,W*.64f,Alpha(Ember,Hot),Alpha(Edge,Hot));
            P.Light.Strip(Last,X,W*.31f,W*.18f,Alpha(Wheat,Hot*.88f),Alpha(Honey,Hot*.85f));
            if(J==3||J==5)
            {
                const V Fork=Ground(X+(Out+Out.right()*(J==3?-.72f:1.f))*(.18f+.23f*Random(Key,J+11)),.074f);
                P.Light.Strip(X,Fork,W*.63f,.002f,Alpha(Honey,Hot*.82f),Alpha(Ember,.13f*Hot));
                float F=Cycle(Random(Key,J+36)+Clock*1.49f);
                V Dust=X+Out*(.077f*F)+Up*(F*F*(.288f+.42f*U));
                P.Fire.Flare(Dust,.064f+.084f*Strobe,Alpha(Honey,Hot*std::sin(F*Pi)),49);
            }
            Last=X;
        }
    }
    P.Fire.Flare(Hub,.54f+Strobe*.32f,Alpha(Ember,Heat*.66f),48);
    Lights.Offer(Hub+Up*.27f,Ember,Heat*3.1f+Strobe*2.f,2.07f,Heat+.38f);
}
// All travel and ageing here derives from the combat clock. The same record
// drives the game and the review cursor, including holds and backward scrubs.
void FLightshow::Downdraft(const Fighter& F)
{
    const float T=F.act.clock;
    const float Launch=Ramp(.344f,1.14f,T);
    const float Falling=Ramp(Rule::Drop-.55f,Rule::Drop,T);
    const float Lift=std::sin(Launch*Pi);
    const V Shaft=F.motion().pose(B.book,1).end;
    const V Heading=F.dir(),Side=Heading.right();
    const V Updraft=F.act.origin;
    if(Launch>0&&Launch<1)
    {
        // Two separate off-axis gusts from the stroke of the pinions.
        for(int I=0;I<20+Quality*3;I++)
        {
            const V Out=(Side*float(I%2?1:-1)+Heading*(Random(I,1)*2.4f-1.37f)).unit();
            const float A=Random(I,4);
            const V Spot=Ground(Updraft+Out*(.45f+1.5f*A+Launch*2.31f),.087f+.51f*Launch*A);
            const V Wind=Out*(.47f+.29f*A);
            P.Cloud.Flare(Spot,.52f+.53f*Launch,Alpha(Tint(.545f,.412f,.253f),.41f*Lift),32+int(Launch*15),A*Tau,.53f);
            const V Twist=Wind.right()*std::cos(T*18+I)+Up*std::sin(I+T*18);
            P.Steel.Facet(Spot+Twist*.145f,Wind*(.14f*Lift),Twist*(.033f*Lift),.009f,Tint(.184f,.134f,.016f));
        }
    }
    if(T>Rule::Stay)
    {
        float Focus=Ramp(Rule::Stay,Rule::Drop,T);
        Glisten(Shaft,.26f+.47f*Focus,.87f*Focus,Honey);
        Lights.Offer(Shaft,Ember,5.2f*Focus,2.31f,1.1f*Focus);
        if(Falling<=0)return;
        // Streaks flow behind the falling iron. Keep sight of the exit lane.
        for(int I=0;I<18;I++)
        {
            float Seed=Random(I,7);
            float Age=Cycle(Now*2.52f+Seed);
            V Dir=Face(I*2.39996f);
            V Start=Shaft+Dir*(.24f+Seed*.47f)+Up*(Age*1.18f);
            V End=Start+Up*(.5f+1.31f*Seed)+Dir*.234f;
            P.Light.Strip(Start,End,.017f,.002f,Alpha(Honey,(1-Age)*Falling*.81f),Alpha(Ember,0));
        }
    }
}

void FLightshow::Rupture(const FResidue& E)
{
    const float Age=Now-E.Born;
    const float Punch=1-Ease(.041f,.228f,Age);
    const float Heat=1-Ease(.136f,1.62f,Age);
    const float Cooling=1-Ease(.62f,E.Life,Age);
    const int Seed=E.Hash;
    const V At=Ground(E.Info.at,.063f);
    const float Reach=Rule::Crater;
    if(Punch>.001f)
    {
        Lights.Offer(At+Up*1.19f,Honey,18.33f*Punch,Reach*2.32f,4.45f*Punch);
        P.Fire.Flare(At+Up*.32f,2.98f,Alpha(Honey,.91f*Punch),48,.23f,.52f);
        P.Fire.Flare(At+Up*.36f,1.38f,Alpha(Wheat,Punch),50,0,.79f);
    }
    const V Axis=E.Info.normal.flat().unit();
    const V Bite=Ground(At+(Axis*.61f+Axis.right()*.03f)*E.Info.scale,.095f);
    Glisten(Bite+Up*.09f,.31f+Punch*.96f,Heat*.72f,Honey);
    Lights.Offer(Bite+Up*.28f,Ember,7.63f*Heat,2.23f,2.25f*Heat);
    if(Age<.363f)
    {
        // A fast, asymmetric compression wave with clear windows into
        // the impact. The expanding front is spent before the dust falls.
        const float Front=Ramp(0,.363f,Age);
        const float Size=Reach*(.566f+1.47f*std::sqrt(Front));
        for(int I=0;I<54;I++)
        {
            const float P0=Tau*I/54;
            float Q=.41f+.29f*std::sin(P0*5+2.7f)+.28f*std::sin(P0*3-.74f);
            if(Q<.29f)continue;
            float G=Q*(1-Front)*.21f;
            auto Bank=[&](float A,float Radius)
            {
                V X=At+Face(A)*(Radius+.19f*std::sin(A*5+Front*6)+.08f*std::sin(A*9+2.1f));
                return Ground(X,.24f+.67f*Front+.12f*std::sin(A*3+Front*5));
            };
            const float P1=P0+Tau/54.f;
            V X=Bank(P0,Size),Y=Bank(P1,Size);
            Tint Steam=MixColor(Tint(.391f,.276f,.184f),Honey,Punch);
            P.Light.Quad(Bank(P0,Size*.898f),Bank(P1,Size*.898f),Y,X,
                         Alpha(Steam,0),Alpha(Steam,0),Alpha(Steam,G),Alpha(Steam,G));
            P.Light.Strip(X,Y,.019f,.011f,Alpha(Honey,G),Alpha(Wheat,G*.71f));
        }
        P.Fire.Flare(Bite+Up*.41f,1.36f+Punch*1.01f,Alpha(Wheat,Punch),50,1.48f,.28f);
        // Catch the forward edge of the descending axe, even when the
        // giant's shoulders cover the centre from this compass direction.
        for(int I=0;I<21;I++)
        {
            int Hash=Seed+I*19;
            const float R=Random(Hash),Kick=Ease(0,.106f+.134f*R,Age);
            const V Out=Face((I+R)*Tau/21);
            const float D=Kick*(1.06f+1.44f*R);
            V A=Ground(Bite+Out*D*.51f,.11f);
            V B0=Ground(Bite+Out*D,.23f+(1.f-Front)*Kick*(.51f+1.75f*Random(Hash,4)));
            P.Light.Strip(A,B0,.047f,.006f,Alpha(Honey,Punch),Alpha(Wheat,(1-Front)*.87f));
            P.Fire.Flare(B0,.118f*Punch,Alpha(Ember,1-Front),49);
        }
        // Incandescent soil flicks up through the dark gaps, then the
        // loose material cools. This is shorter than the pressure front.
        for(int I=0;I<18;++I)
        {
            const int Key=Seed+I*373;
            const float Irregular=Random(Key,1);
            const V Dir=Face((float(I)+.61f*Random(Key))*Tau/18);
            float Local=Ramp(.048f*Irregular,.21f+.114f*Irregular,Age);
            if(Local<=0||Local>=1)continue;
            const float Lifted=std::sin(Pi*Local);
            const float Glow=Ease(0,.19f,Local)*(1-Ease(.29f,.98f,Local));
            const float D=1.f-std::exp(-5.6f*Local);
            const V Base=Ground(At+Dir*(1.15f+D*(.84f+.79f*Irregular)),.08f);
            const V Eject=(Up*(.62f+.86f*Irregular)+Dir*.84f)*Lifted;
            const V Spot=Base+Eject*.58f;
            const Tint HeatTint=MixColor(Honey,Ember,Local);
            P.Fire.Brush(Spot,Dir.right()*(.51f+.52f*Irregular),Eject,Alpha(HeatTint,.852f*Glow),32+int(Local*15));
            P.Fire.Flare(Base,.76f+Irregular*.44f,Alpha(Honey,.64f*Glow),48,0,.56f);
            if(I%3==2)P.Fire.Flare(Spot,.57f,Alpha(Wheat,.64f*Glow),49);
        }
    }
    const Tint Cinders(.894f,.072f,.003f);
    const Tint Rift(.133f,.026f,.011f);
    // A handful of longer splits join shorter hairline cracks. Their fronts
    // propagate once. No annulus lingers to suggest an enduring hazard.
    for(int I=0;I<15;I++)
    {
        const int Key=I<11?377+103*I:Seed+499*I;
        V Dir=I<11?Face((I+Random(Key)*.78f)*Tau/11.f):Face((I-11+.39f)*Tau/4.f);
        const float Distance=(.74f+.65f*Random(Key,1))*Reach;
        const float Power=(I%3?.74f:1.f);
        const V Side=Dir.right();
        V Prev=Ground(At+Dir*.09f);
        for(int J=1;J<=8;J++)
        {
            const float U=J*.125f;
            const float F=Sat(Age*7.72f+.27f-U);
            if(F<=0)break;
            V Next=Ground(At+Dir*(U*Distance)+Side*((Random(Key,J+18)-.5f)*(.15f+.25f*U)),.068f);
            float Wide=((1-U)*.114f+.041f)*Power;
            const float Bright=F*Heat*(.6f+.37f*Random(Key,J+74));
            P.Silk.Strip(Prev,Next,Wide*2.62f,Wide*1.58f,Alpha(Flint,Cooling*.96f),Alpha(Rift,Cooling*.91f));
            P.Light.Strip(Prev,Next,Wide*1.8f,Wide*.93f,Alpha(Cinders,Bright*.6f),Alpha(Ember,Bright*.52f));
            P.Light.Strip(Prev,Next,Wide*.62f,Wide*.46f,Alpha(Honey,Bright),Alpha(Gold,Bright));
            P.Light.Strip(Prev,Next,Wide*.25f,Wide*.19f,Alpha(Wheat,Bright),Alpha(Honey,Bright));
            if(J==2||J==4||J==6)P.Fire.Flare(Next,.515f*Power,Alpha(Ember,.71f*Bright),48);
            if(J==3||J==5||J==6)
            {
                V Fork=Ground(Next+(Side*(J==5?-.8f:.67f)+Dir)*(.13f+Random(Key,J+6)*.337f),.064f);
                P.Silk.Strip(Next,Fork,.044f,.003f,Alpha(Flint,.87f*Cooling),Alpha(Flint,.18f*Cooling));
                P.Light.Strip(Next,Fork,.022f,.003f,Alpha(Honey,Bright),Alpha(Ember,.063f*Heat));
            }
            Prev=Next;
        }
    }
    // Break the crust into irregular overlapping wedges. Both halves have
    // independent tilt and a charcoal undercut. They settle into the existing
    // terrain scar. They have no collision and never imply a second damage tick.
    const float Break=Ease(0,.102f,Age)*(1-Ease(.282f,1.74f,Age));
    if(Break>.001f)
    {
        for(int I=0;I<18;++I)
        {
            const int Key=Seed+I*43;
            const float Phi=Tau*(I+Random(Key)*.44f)/18;
            const V Out=Face(Phi),Side=Out.right();
            float Span=.19f+.27f*Random(Key,2);
            float Rise=Break*(.13f+.33f*Random(Key,1));
            V Base=Ground(At+Out*(Reach*(.61f+.42f*Random(Key,4))+.24f*Break),.013f);
            V A=Ground(Base-Out*.24f-Side*Span,.011f);
            V B0=Ground(Base-Out*.35f+Side*(Span*.66f),.015f);
            V C=Ground(Base+Out*(.21f+.35f*Random(Key,9))+Side*.21f,.012f);
            V D0=Ground(Base+Out*.29f-Side*.33f,.016f);
            V Lifted=A+Up*Rise,Bevel=B0+Up*(Rise*.72f);
            Tint Stone=MixColor(Tint(.046f,.034f,.023f),Tint(.23f,.153f,.095f),Random(Key,6));
            Tint Black(.043f,.017f,.006f);
            P.Steel.Quad(Lifted,Bevel,C,D0,Stone,Stone,Black,Stone);
            P.Steel.Quad(A,B0,Bevel,Lifted,Black,Black,Stone,Stone);
            P.Steel.Quad(A,Lifted,D0,D0,Black,Stone,Black,Black);
            P.Steel.Quad(B0,C,C,Bevel,Black,Black,Stone,Stone);
            P.Mist.Brush(Base,Side*(Span+.36f),Out*.89f,Alpha(Flint,.91f*Break),48);
            P.Light.Quad(A,B0,Bevel,Lifted,Alpha(Ember,Heat*Break),Alpha(Ember,.83f*Heat*Break),
                Alpha(Honey,.023f*Heat*Break),Alpha(Honey,.056f*Heat*Break));
        }
    }
    if(Age>1.47f)return;
    // Compressed air pushes a broken front of ochre dust out along the soil.
    for(int I=0;I<33+Quality*4;I++)
    {
        const int Key=Seed+I*29;
        const float Q=Random(Key,2);
        const float Part=Ramp(.064f*Q,.68f+.76f*Q,Age);
        if(Part>=1||Part<=0)continue;
        const float Opaque=Ease(0,.122f,Part)*(1-Ease(.17f,.961f,Part));
        const V Out=Face(Tau*(I*.61803399f+.105f*Random(Key)));
        float Range=.31f+(Reach*(.98f+.73f*Q))*(1.f-std::exp(-9.5f*Age));
        const V Center=Ground(At+Out*Range,.161f+(.781f+1.38f*Q)*Part);
        const Tint Dust=MixColor(Tint(.198f,.093f,.048f),Tint(.81f,.554f,.288f),Q*.81f+.24f*Punch);
        const float W=(.72f+.66f*Q+.79f*Part);
        P.Cloud.Flare(Center,W,Alpha(Dust,.87f*Opaque),32+int(Part*15.8f),Q*Tau+Part*.66f,.81f);
        if(I%3==0)
        {
            P.Fire.Flare(Center,.59f*W,Alpha(Ember,.61f*Punch),48);
            const V Under=Ground(Center,.059f);
            P.Mist.Brush(Under,Out*W,Out.right()*W,Alpha(Flint,.78f*Opaque),48);
        }
    }
    // Angular fragments have a ballistic arc, a single short hop, and a
    // shadow moving over the ground directly under each fragment.
    for(int I=0;I<32+Quality*8;I++)
    {
        const int Key=Seed+1231+I*67;
        const float Q=Random(Key,6);
        const V Dir=Face(Random(Key)*Tau);
        const float Travel=.37f+.62f*Random(Key,1);
        float T=(Age-.043f*Q)/Travel;
        if(T<0||T>1.28f)continue;
        const float Arc=T<1?4*T*(1-T):.081f*std::sin(Pi*(T-1)/.28f);
        V Source=I%3?At:Bite;
        V G=Ground(Source+Dir*(1.028f+(1.83f+2.01f*Q)*T*(1.76f-.76f*T)),.036f);
        float Size=(.094f+.314f*Q*Q)*(1-Ease(.93f,1.28f,T));
        V Pos=G+Up*(Size+Arc*(1.32f+2.064f*Random(Key,3)));
        float Spin=Q*Tau+T*(6+9*Q);
        V Wing=Dir*std::cos(Spin)+Up*std::sin(Spin);
        const V Long=Wing*Size;
        const V Cross=Dir.right()*(Size*.835f);
        const Tint Rock=MixColor(Tint(.046f,.032f,.021f),Tint(.241f,.17f,.109f),Q*.64f);
        P.Steel.Facet(Pos,Long,Cross,.76f*Size,Rock);
        P.Steel.Facet(Pos,-Long,Cross,.48f*Size,MixColor(Rock,Flint,.63f));
        if(Q>.63f)
        {
            V A=Pos+Long,B0=Pos+Cross;
            P.Light.Strip(A,B0,.023f*Heat,.006f,Alpha(Honey,Heat*.77f),Alpha(Ember,0));
            if(T<.67f)
            {
                V C=Pos-Long;
                V FacePoint=Pos+Wing.cross(Dir.right()).unit()*(.76f*Size);
                P.Light.Quad(A,B0,C,FacePoint,Alpha(Honey,.26f*Punch),Alpha(Ember,.69f*Punch),
                             Alpha(Ember,.034f*Punch),Alpha(Ember,0));
            }
            P.Fire.Flare(A,.18f*Heat,Alpha(Ember,Punch*.52f),48);
        }
        P.Mist.Brush(G,Dir*(Size*1.89f),Cross*1.76f,Alpha(Flint,.86f-.45f*Arc),48);
        if(I%3==1)
            P.Light.Strip(Pos+Long,Pos+Cross,.017f*Heat,.008f*Heat,Alpha(Ember,Heat),Alpha(Honey,Heat));
    }
    if(Age<.78f)Hail(At+Up*.28f,Up,Age,29+4*Quality,Seed,10.9f,Honey);
}
}
