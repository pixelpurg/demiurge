#include "Practice/Illumination.h"
#include "Studio/DESignatures.h"

namespace DEPlay
{
// Build secondary motion from the same sampled edge as the primary trail.
// These marks never freeze a pose or award a hit.
void FLightshow::Flourish(const Fighter& F)
{
    const auto& Trace=F.wake;
    if(Trace.size()<3)return;
    const auto& Last=Trace[Trace.size()-1];
    const Action A=Last.move;
    const auto M=DEPaint::Stroke(A,Last.serial%32);
    const V Aim=F.dir(),Right=Aim.right();
    const bool Sweep=A==Action::HartLowSweep;
    const bool Wheel=A==Action::HartThornWheel;
    const bool Rising=A==Action::HartAntlerRise;
    const bool Short=Basic(A);
    const bool Arc=A==Action::HeroReapingCircle;
    const bool Bell=A==Action::GuardToll||A==Action::HartToll;
    const bool Stab=A==Action::HartIronBeak;
    const bool Dash=A==Action::HartRakingDash;
    const bool Twice=A==Action::HeroCrosscut||A==Action::HartTwinFang;
    const float Ratio=F.giant?1.61f:F.echo()?.69f:1.f;
    const float Heat=Last.fade();
    // Branching antler points break off upwards, the beak compresses
    // to a narrow spear of displaced air, and the bell folds down.
    if(Heat>.019f&&(Stab||Bell||Dash))
    {
        V Axis=Last.motion;
        if(Axis.sq()<.7f)Axis=Stab?Aim:-Up;
        const V Normal=(Axis.cross(P.View.toEye)).unit();
        const V At=Last.outer;
        const int N=Bell?3:2;
        for(int I=0;I<N;++I)
        {
            const float Q=float(I)/N;
            const float Offset=(I==0?1.f:-1.f)*(.76f+Q*.34f);
            const V Drift=(I==2?Last.wing:Normal)*Offset;
            V X=At;
            for(int J=1;J<=9;++J)
            {
                const float U=J/9.f;
                const float Value=Heat*(1-U);
                const float Curve=(Stab?.471f:.224f)*Ratio*std::sqrt(U);
                const V Y=At-Axis*(Ratio*U*(Stab?.847f:1.155f))+Drift*Curve;
                P.Light.Strip(X,Y,.019f*Ratio,.013f*Ratio,Alpha(M.edge,.841f*Value),Alpha(M.hot,Value));
                V Fin=Y-Drift*(.138f*U);
                P.Fire.Quad(X,Y,Fin,X-Drift*(.122f*U),Alpha(M.edge,.49f*Value),Alpha(M.edge,.4f*Value),
                            Alpha(M.edge,0),Alpha(M.edge,0),58,1-U,1-U+.091f);
                X=Y;
            }
        }
    }
    const int Tail=Quality?21:11;
    const int Every=Quality?3:5;
    for(int I=0;I<Tail;++I)
    {
        const int Id=Trace.size()-1-I*Every;
        if(Id<0)break;
        const auto& Q=Trace[Id];
        if(Q.serial!=Last.serial||Q.move!=A)break;
        const float FadeOut=Q.fade()*(1.f-float(I)/Tail);
        if(FadeOut<.015f)continue;
        const V Reach=(Q.outer-Q.inner).unit();
        const V Back=Q.motion;
        const float U=Sat(Q.age/Q.life);
        // Use the continuous travelled angle so a wisp stays with the same
        // strand of steel instead of generating a new noise field each frame.
        const float Turn=Q.roll*8.f+U*2.681f;
        const float Wave=std::sin(Turn);
        V End=Q.outer-Back*(U*.057f);
        if(Short||Twice)
        {
            const float Bright=Ease(.41f,.91f,Wave)*FadeOut;
            if(Bright<=.027f)continue;
            const V Drift=Reach*(.069f+.335f*U);
            const V Head=End+Drift+Back*U*.195f;
            P.Light.Strip(End+Drift*.71f,Head,.004f,.011f*Ratio,Alpha(M.edge,.083f*Bright),Alpha(M.hot,Bright));
            if(Twice)P.Fire.Flare(Head,.134f*Ratio,Alpha(M.edge,.462f*Bright),49);
            continue;
        }
        if(Rising||Wheel)
        {
            const V Root=Mix(Q.inner,End,Rising?.614f:.738f);
            const V TurnSide=Right*(Wave*.33f);
            const V Stem=Rising?Up*.47f+TurnSide*.44f:Reach*.361f-Back*.361f;
            const V Fork=Root+Stem*(.61f+.51f*U);
            if(Wave<.59f)continue;
            const float D=FadeOut*Ease(.59f,.87f,Wave);
            P.Silk.Strip(Root,Fork,D*.061f,.003f,Alpha(M.base,D),Alpha(M.edge,D*.412f));
            P.Light.Strip(Root,Fork,D*.026f,.003f,Alpha(M.edge,D),Alpha(M.hot,D));
            const V Bud=Mix(Root,Fork,.43f);
            P.Light.Strip(Bud,Bud+Stem*.43f-Back*.156f,D*.017f,.001f,Alpha(M.hot,D*.724f),Alpha(M.edge,0));
            continue;
        }
        if(Arc||Sweep||Bell||Dash||A==Action::HartReap||A==Action::GuardReap)
        {
            const V Lane=Back.flat().unit();
            const V Radial=Toward(F.at(),End,Reach.flat().unit());
            const V At=End+(Radial*.33f+Lane*.48f)*U;
            const float Fuel=1-Ease(.06f,Sweep?.983f:.548f,End.z-Land.level(End));
            if(Sweep||Arc)
            {
                // Jumpable cinders never climb above the crest. The turquoise
                // eddy of the player's heavy swing rolls down into the grass.
                const float Charge=FadeOut*(Sweep?.63f+.37f*Fuel:.29f+.71f*U);
                const V Coal=Ground(At,.072f+(.19f+.093f*Wave)*std::sin(Pi*U));
                const V Flow=Lane*(.237f+U*.155f);
                P.Fire.Brush(Coal,Flow,Up*.136f,Alpha(M.edge,.584f*Charge),int(U*31.9f));
                P.Light.Strip(Coal-Flow,Coal,.004f,.016f,Alpha(M.edge,0),Alpha(M.hot,Charge));
                if(Arc&&I%3==0)
                {
                    const V Leaf=Coal+Up*(.47f*U);
                    P.Steel.Facet(Leaf,Lane*(.065f*Charge),(Radial*Wave+Up)*(.05f*Charge),.01f,
                                  Tint(.274f,.318f,.103f));
                }
            }
            else if(Fuel>.073f)
            {
                V Low=Ground(At,.063f);
                P.Fire.Brush(Low,Lane*.336f,Radial*.108f,Alpha(M.edge,.52f*FadeOut*Fuel),49);
                P.Cloud.Flare(Low,.367f+.611f*U,Alpha(Flint,.41f*Fuel*FadeOut),32+int(U*15.9f),Turn,.64f);
            }
        }
    }
}

void FLightshow::OathGuard(const FResidue& E,V At,V TowardHit)
{
    const float T=Now-E.Born;
    if(T>=.332f)return;
    const V Facing=(-TowardHit.flat()).sq()>.01f?-TowardHit.flat().unit():H.dir();
    const float Lift=Ease(0,.128f,T);
    const float Force=1-Ease(.05f,.332f,T);
    const V Side=Facing.right();
    const V Start=At+P.View.toEye*.12f;
    // The crossed blade catches the impact. Six narrow facets break
    // toward the attacker and evaporate, leaving the back fully open.
    for(int I=-3;I<3;++I)
    {
        const float Ratio=(I+.5f)/3.f;
        const V Normal=YawBy(Facing,Ratio*.835f);
        const V Width=Normal.right()*(.145f*Lift);
        const float Top=(1-std::abs(Ratio)*.74f)*(.332f+.489f*Lift);
        V Base=Start+Side*(Ratio*Lift*.951f)+Normal*(.201f*Lift-.152f*Ratio*Ratio);
        const V High=Base+Up*Top,Low=Base-Up*(.74f*Top);
        P.Silk.Quad(Low,Base-Width,High,Base+Width,Alpha(Frost,0),Alpha(Ice,Force*.326f),Alpha(Frost,Force*.193f),Alpha(Moon,Force*.267f));
        P.Light.Strip(Base-Width,High,.014f,.003f,Alpha(Ice,Force*.361f),Alpha(Moon,Force));
        P.Light.Strip(High,Base+Width,.018f,.001f,Alpha(Moon,Force),Alpha(Ice,.21f*Force));
    }
    P.Fire.Flare(Start,.429f,Alpha(Ice,Force*.401f),48);
}

void FLightshow::UnderMantle()
{
    if(!K.live()||!K.giant||!H.live()||H.wake.size()<2)return;
    const V ToBoss=K.at()+Up*(.743f*K.root.size)-H.at()-Up*1.04f;
    const float Depth=ToBoss.dot(P.View.toEye);
    if(Depth<=-.15f||(ToBoss-P.View.toEye*Depth).sq()>15.2f)return;
    // The second material is zero on every visible fragment. The procedural
    // ribbon is derived from real sub-tick edge samples and remains in world
    // space. A narrow muted trace survives when the cloak is in front.
    for(int J=1;J<H.wake.size();J++)
    {
        const auto& A=H.wake[J-1];
        const auto& N=H.wake[J];
        if(!A.link(N)||(A.fade()+N.fade())<.044f)continue;
        const auto M=DEPaint::Stroke(N.move,N.serial%32);
        const bool Storm=N.move==Action::HeroBladestorm;
        const bool Small=Basic(N.move);
        const Tint Hue=Storm?MixColor(Ice,Gold,.5f+.5f*std::sin(N.roll*2.11f)):M.edge;
        const float Strength=Storm?.56f:Small?.61f:.897f;
        const float Width=Small?.035f:.051f;
        const float X=A.fade()*Strength,Y=N.fade()*Strength;
        V TipA=Mix(A.inner,A.outer,.932f);
        V TipB=Mix(N.inner,N.outer,.932f);
        V InnerA=Mix(A.inner,A.outer,Small?.771f:.631f);
        V InnerB=Mix(N.inner,N.outer,Small?.771f:.631f);
        P.HiddenEdge.Quad(InnerA,InnerB,TipB,TipA,Alpha(Hue,0),Alpha(Hue,0),Alpha(Hue,.395f*Y),Alpha(Hue,.395f*X));
        P.HiddenEdge.Strip(TipA,TipB,Width*X,Width*Y,Alpha(Hue,X),Alpha(Hue,Y));
    }
}
}
