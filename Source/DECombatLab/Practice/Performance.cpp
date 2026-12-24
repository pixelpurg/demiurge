#include "Practice/Performance.h"
#include "Motion/AxeHold.h"
#include "Motion/RitualPose.h"
#include "Motion/PackStride.h"
#include "Animation/AnimSequence.h"

namespace DEPlay
{
using namespace Demi;
#include "Motion/PawLink.inl"

static const char* HurtClip(const Fighter& F,bool Staggered)
{
    if(F.wolf())return Staggered?"Stagger":F.reflex==Action::WolfFlinchLeft?"FlinchLeft":"FlinchRight";
    if(F.traveler())return Staggered?"HeroStagger":F.reflex==Action::HeroFlinchLeft?"HeroFlinchLeft":"HeroFlinchRight";
    return Staggered?"Measure_Stagger":F.reflex==Action::HeroFlinchLeft?"Measure_FlinchLeft":"Measure_FlinchRight";
}
static V Local(V World,V Heading)
{
    return {World.dot(Heading),World.dot(Heading.right()),World.z};
}
static float StunPose(const Fighter& F,float Length)
{
    float Age=(std::max)(0.f,F.grace-F.stun);
    float In=(std::min)(F.grace*.42f,.159f),Out=(std::min)(F.grace*.28f,.173f);
    if(Age<In)return .34f*Ramp(0,In,Age);
    if(F.stun<Out)return 1-.27f*Ramp(0,Out,F.stun);
    return .34f+.39f*Ramp(In,F.grace-Out,Age)+.018f*std::sin(Age*9.1f/(std::max)(Length,.21f));
}

void FPlayerPose::Apply(const Fight& Battle,int Index,const LabData& Bank,UDELibrary* CastList,ADEPerformer* Actor,float Delta,const Demi::Expression* RecordedFace)
{
    const auto& F=Battle.bodies[Index];
    bool Active=F.exists&&(F.live()||F.visible>.005f||F.primary()||F.traveler());
    if(F.wolf())
    {
        const bool Torn=F.descent.mortal&&!F.live();
        if(Torn&&F.dead>=.134f)Active=false;
        if(Actor)Actor->BreakPelt(F.descent.contact,Active&&Torn?Ramp(.009f,.131f,F.dead):0.f);
    }
    if(Actor)Actor->Wake(Active);
    if(!Active)return;
    if(F.stamp!=Stamp)
    {
        *this=FPlayerPose{};
        Stamp=F.stamp;Last=F.root;Phase=.137f+.193f*float(Index%4);
    }
    const bool Through=!F.traveler()&&F.live()&&Battle.outcome()&&F.finalPose.busy()&&
        Battle.phase<.775f&&F.finalPose.clock+Battle.phase<Battle.book.time(F.finalPose.action).length+.062f;
    const auto& Act=Through?F.finalPose:F.act;
    const auto* Motion=Battle.book.get(Act.action);
    const bool HeroBody=F.traveler(),Axe=!(F.wolf()||HeroBody),Dead=!F.live();
    const EDEFigure Who=F.wolf()?EDEFigure::Greywatch:HeroBody?EDEFigure::Traveler:EDEFigure::Warden;
    auto seq=[&](const char* Key){return CastList->Clip(Who,Key);};
    auto duration=[&](const char* Key)
    {
        const auto* Record=UDELibrary::Find(Who,Key);return Record?Record->seconds:1.f;
    };
    FDEPerformance Pose;
    Pose.RecordedFace=RecordedFace;
    auto& P=Pose.Body;
    auto a=Act.action;
    const float Clock=Act.clock+(Through?(std::max)(0.f,Battle.phase-.062f):0);
    const float T=Act.view(Clock);
    const float Progress=Motion?Sat(T/Motion->time.length):0;
    P.CutToPose=Discontinuity;
    Delta=Clamp(Delta,0,.125f);
    const V Post=F.dir();
    V Travel=F.at()-Last.pos;
    V Velocity=Delta>0?Travel.flat()/Delta:F.travelled;
    if(Velocity.sq()>146.f)Velocity=Velocity.unit()*12.f;
    Smoothed=Mix(Smoothed,Velocity,1-std::exp(-Delta*25));
    Speed=Smoothed.len();
    P.Delta=Delta;P.Elapsed=Battle.clock;P.King=F.giant;P.Root=Act.viewRoot(F.root,Clock);P.ArtistYaw=F.wolf()?-90:90;
    P.Turn=AngleDelta(Last.dir.yaw(),Post.yaw());
    P.Displacement=Local(Travel,Post)/(std::max)(.55f,F.root.size);
    P.GroundLevel=-F.lift/F.root.size;
    V Normal=Battle.map.normal(F.at());
    P.Slope=Local(Normal.flat()*(-1.f/(std::max)(.43f,Normal.z)),Post);
    P.Airborne=F.lift>.015f;
    // A cut permits independent feet only once the horizontal motor has taken
    // ownership. Keep the two planted Crosscut strokes fully authored.
    const bool Striking=HeroBody&&Basic(a)&&Act.steering;
    P.CarryStride=Striking;
    P.TrackBoots=!Dead&&!F.wolf()&&F.hop>=Jump::Land&&(!Motion||F.blocking()||Striking);
    static const bool Insoles=!FParse::Param(FCommandLine::Get(),TEXT("DESimpleBoots"));
    if(Insoles&&!F.wolf()&&!Dead)
    {
        auto Support=P.Root;
        Support.pos.z-=F.lift;
        P.Bedding.profile(Battle.map,Support);
    }
    P.Take=uint32(F.stamp*100003+Act.id);
    P.Fade=!Placed?0:!Motion?.126f:Clamp(Motion->time.open*.49f,.037f,.127f);
    // The sentry starts his cut in the same guard as his idle. A long
    // blend fights the early hand change as he crosses the chest.
    if(a==Action::GuardReap)P.Fade=FMath::Min(P.Fade,.066f);
    float Air=Jump::weight(F.hop);
    bool Charging=F.busy(Action::HeroCharge);
    bool Mobile=!Motion||F.blocking();
    float Pacing=Sat(Speed/(F.giant?5.18f:HeroBody?5.4f:4.8f));
    Pose.Pace=Pacing;
    Pose.Rush=a==Action::HartHartCharge||Lunging(a);
    if(F.wings)Flight=(std::max)(0.f,Flight)+Delta;else Flight=-1;
    Pose.FlightAge=Flight;Pose.Dive=a==Action::HartNightfall?T:-1;
    P.Wind=(F.wings?1.44f:1.f)+(F.storm()?.78f:0.f)+Pacing*.27f;
    Reaction Kick{F.impulse,F.recoil,F.hurtAge};
    P.Response=Kick.compress();P.Push=Local(F.impulse,Post);
    const float Down=F.primary()?Battle.finale.collapse(F.dead):F.dead;
    float Fall=Dead?Ease(.47f,1.57f,Down):0;
    Pose.Fall=Fall;
    Pose.Ash=Dead&&F.giant?Ease(.19f,1.146f,F.dead):0;
    if(HeroBody&&Battle.finale.running())
    {
        Closing(Battle,Bank,CastList,Pose);
    }
    else if(Dead)
    {
        P.Take=uint32(10001001+F.stamp);
        P.Response=0;P.Fade=.071f;
        const char* Clip=F.wolf()?"Collapse":HeroBody?"HeroCollapse":"Measure_Collapse";
        const float DropTime=F.dropFrom>.054f?std::sqrt(F.dropFrom/10.368f):0;
        float GroundAge=FallSample(F.dead,Down,DropTime);
        if(F.descent.mortal)GroundAge=F.descent.life(F.dead)*F.descent.rate;
        const float Join=Ease(.035f,.158f+DropTime*.42f,F.dead);
        if(Join<1&&F.finalPose.busy())
        {
            const auto& Released=F.finalPose;
            const auto& Record=Battle.book[Released.action];
            P.Add(seq(Describe(Released.action).key),Released.view(Released.clock)/Record.time.length);
        }
        else if(Join<1&&HeroBody&&F.departHop<Jump::Land)
            P.Add(seq(Left?"Jump_left":"Jump_right"),F.departHop/Jump::End);
        else if(Join<1)P.Add(seq(HeroBody?"Meridian_poise":Axe?"Stag_poise":"Watch"),0);
        P.Add(seq(Clip),GroundAge/duration(Clip),Join);
        if(F.primary()&&F.giant)
        {
            if(Battle.finale.enabled)Uncrowned(Battle,Pose);
            else
            {
                if(!FallPath.marked)FallPath.choose(Battle.map,F.root,Battle.hero().at(),F.impulse);
                P.Root=FallPath.evaluate(F.root,GroundAge);
            }
        }
        if(F.descent.mortal)
        {
            const auto& D=F.descent;
            P.Root=D.pose(Battle.map,F.root,F.dead,F.dropFrom);
            const float Punch=Ease(0,.061f,F.dead)*(1-Ease(.063f,.431f,F.dead));
            const float Catch=Ease(D.fallAt-.071f,D.fallAt,F.dead)*(1-Ease(D.fallAt,D.fallAt+.166f,F.dead));
            P.Wind+=D.shock*(.85f*Punch+.52f*Catch);
            P.Push=Local(D.vector,P.Root.dir);
            P.Response=D.shock*Punch;
            P.Bank+=D.turn*Punch*18.6f;
            P.SpineYaw+=D.turn*16.2f*Punch;
            P.AimYaw+=D.turn*17.f*Punch;P.AimPitch-=Catch*13.1f;
            P.GroundLevel=-D.jump(F.dead,F.dropFrom)/F.root.size;
        }
        else if(DropTime>0&&F.dead<DropTime)
        {
            float Height=F.dropFrom*(1-F.dead*F.dead/(DropTime*DropTime));
            P.Root.pos.z+=Height;
            P.GroundLevel=-Height/F.root.size;
        }
        if(!F.traveler()&&!F.primary())P.Root.pos.z-=1.38f*(1-F.visible);
        if(!F.wolf())
        {
            Pose.GripAlpha=1-Ease(.06f,.325f,F.dead);
            Mount Goal=Hands::carry(Axe,F.age,0,0,0,0);
            Goal.center={.38f,.51f,.071f};Goal.forward=Face(.71f);
            Goal.side=Goal.forward.right();Goal.align();
            if(PreviousTake!=P.Take)
            {
                ReleasedRoot=Placed?Last:F.root;
                Start=Placed?Grasp:Hands::carry(Axe,F.age,0,0,HeroBody?1.f:0.f,0);
                if(!Placed&&F.finalPose.busy())
                    Bank.hands.sample(Battle.book[F.finalPose.action],F.finalPose.view(F.finalPose.clock),Start);
            }
            Pose.Grip=DEStudio::Interpolate(Start,Goal,Ease(.039f,.62f,F.dead));
            Pose.Grip.center.z+=.096f*std::sin(Pi*Ramp(.039f,.62f,F.dead));
            Pose.Face.death=Ease(.071f,.37f,F.dead);
            if(Axe)FallenAxe(Battle,F,Pose);
        }
    }
    else if(F.wolf())
    {
        static const bool Natural=!FParse::Param(FCommandLine::Get(),TEXT("DERegularGait"));
        static const bool SkinToTurf=!FParse::Param(FCommandLine::Get(),TEXT("DEFlatPaws"));
        P.ReadSoles=Natural&&SkinToTurf;
        if(P.ReadSoles&&!Motion)
        {
            Haul.advance(Delta,F.pull,Local(F.pullTo-F.at(),Post));
            P.Haul=Haul;
        }
        else Haul={};
        int Next=Speed<.14f?0:Speed<(Gait==1?2.36f:1.87f)?1:Speed<(Gait==3?4.66f:5.25f)?2:3;
        static constexpr const char* Flair[]={"Watch","Stalk","Trot","Canter"};
        if(!Motion)
        {
            const auto Arc=PadDrive::stride(Local(Smoothed,Post),Travel,P.Turn,Delta,Gait,Backing);
            if(Natural&&Delta>.00001f)Next=Arc.gait;
            if(Delta<=.00001f&&Gait>=0)Next=Gait;
            if(Haul.load>0&&Haul.left>-.036f)
            {
                // The chain carries the body. Its speed is not a stride length.
                Next=0;Smoothed={};Speed=0;Trailing=-1;
            }
            bool Link=Natural&&Next!=Gait&&Gait>0&&Next>0&&Protraction>.63f;
            if(Link)
            {
                Trailing=Gait;MatchClock=0;OldPhase=Phase;
                Phase=PawJoins[Gait-1][Next-1][int(Cycle(Phase)*64.f+.5f)&63]/64.f;
            }
            if(Next!=Gait&&(!Next||Gait<=0)){Phase=.215f*float(Index-Hounds);Trailing=-1;}
            Gait=Next;
            float Step=Next?(Natural?Arc.advance:Travel.flat().len()/PadDrive::Metres[Next]):Delta/duration(Flair[0]);
            Phase=Cycle(Phase+Step);
            if(Natural&&Delta>.00001f)
            {
                const float Follow=1.f-std::exp(-23.f*Delta);
                CrossStep=Mix(CrossStep,Next?Arc.axis:V{1,0,0},Follow);
                TurnStep=Mix(TurnStep,Next?Arc.bend:0.f,Follow);
                Backing=Arc.back;
                Protraction=Sat(Protraction+Delta*((F.stun>0||F.hurtAge<.23f)?-15.f:11.f));
            }
            if(Trailing>0)
            {
                // Advance the outgoing take too. Holding the last frame during a
                // transition would drag a planted hind paw as much as .6 metres.
                MatchClock+=Delta;
                float Alpha=Ease(0,.117f,MatchClock);
                OldPhase=Cycle(OldPhase+Clamp(Step*PadDrive::Metres[Gait]/PadDrive::Metres[Trailing],-Delta*3.02f,Delta*3.02f));
                P.Add(seq(Flair[Trailing]),OldPhase,1-Alpha);
                P.Add(seq(Flair[Gait]),Phase,Alpha);
                if(Alpha>=1)Trailing=-1;
            }
            else P.Add(seq(Flair[Gait]),Phase);
            P.Take+=uint32(Gait+1)*877u;P.Fade=.103f;
            if(Link||Trailing>0)P.Fade=0;
            if(Natural)
            {
                P.PawGait=Gait;P.PawArc=CrossStep;P.PawTurn=TurnStep;P.Protraction=Protraction;
                if(P.ReadSoles)P.Bedding.profile(Battle.map,P.Root,.395f);
                else P.Bedding.sample(Battle.map,F.root);
                auto Target=Toward(F.at(),Battle.hero().at(),Post);
                float Desired=Clamp(AngleDelta(Post.yaw(),Target.yaw())*47.f,-18.f,18.f);
                Head=Mix(Head,Desired,1-std::exp(-Delta*14.45f));
                P.AimYaw=Head*Protraction;
            }
            if(F.id==Hounds+3&&F.age<1.98f&&Battle.scene==Stage::Pack&&Speed<1.68f)
                P.Add(seq("Howl"),(F.age+.472f)/2.525f,.7f*(1-Ease(1.56f,1.98f,F.age)));
        }
        else
        {
            P.Add(seq(Describe(a).key),Progress);
            if(P.ReadSoles)
            {
                // Resolve local ground variation under the four supports. The
                // torso, takeoff and jaw remain owned entirely by the action.
                P.PawGait=4;P.Protraction=1;
                P.Bedding.profile(Battle.map,P.Root,.395f);
            }
            Protraction=0;CrossStep={1,0,0};TurnStep=0;Head=0;Backing=false;
            Trailing=-1;
        }
        if(F.stun>0){P.Take=uint32(F.stamp*100003+46008);P.Add(seq("Stagger"),StunPose(F,duration("Stagger")));}
        else if(F.hurtAge<.41f&&!Motion)
        {
            const char* Clip=HurtClip(F,false);
            const float Response=.78f*Ease(0,.055f,F.hurtAge)*(1-Ease(.149f,.397f,F.hurtAge));
            const float SpeedShare=P.ReadSoles?Ease(.38f,2.f,Speed):0.f;
            // A moving wolf absorbs the cut through the ribcage and muzzle.
            // Preserve the diagonal support pair underneath the recoil.
            const float Body=Response*(1-SpeedShare);
            P.Add(seq(Clip),F.hurtAge/duration(Clip),Body);
            if(SpeedShare>0)
                P.Add(seq(Clip),F.hurtAge/duration(Clip),(Response-Body)/(1-Body),EDEArticulation::Upper);
        }
    }
    else
    {
        V Goal=Post;
        int Enemy=HeroBody?(Battle.targetable(Battle.commands.focus)?Battle.commands.focus:Battle.closest(7)):0;
        if(Enemy>=0)Goal=Toward(F.at(),Battle.bodies[Enemy].at());
        if(HeroBody&&Battle.keys.held.aimed&&Battle.keys.held.aim.clear)
            Goal=Toward(F.at(),Battle.keys.held.aim.point,Post);
        float Relative=AngleDelta(Post.yaw(),Goal.yaw());
        float Focus=(!Motion||F.blocking())?1.f:.36f;
        float TargetYaw=Clamp(Relative*39.78f,-29.f,29.f)*Focus*(1-Ease(1.64f,2.73f,std::abs(Relative)));
        float TargetPitch=HeroBody?(Battle.king().giant&&Battle.king().live()?10.6f:-2.7f):F.giant?-13.1f:-4.2f;
        Head=Mix(Head,TargetYaw,1-std::exp(-Delta*13.5f));
        Pitch=Mix(Pitch,TargetPitch*Focus,1-std::exp(-Delta*8.91f));
        P.AimYaw=Head;P.AimPitch=Pitch;
        P.SpineYaw=Head*(Mobile?.28f:.048f);
        Pose.Face.focused=Battle.engaged();
        Pose.Face.yaw=Clamp(Relative*.91f,-1,1);
        Pose.Face.vertical=Pitch/21.f;Pose.Face.pain=Kick.ache();
        Pose.Face.exertion=Sat(Pacing*.72f+Air*.47f);
        Pose.Face.tension=F.blocking()?.76f:F.life<83?.69f:0;
        if(Motion)
        {
            const auto& Tim=Motion->time;
            Pose.Face.prepare=Ease(0,Tim.open,T)*(1-Ease(Tim.open,Tim.open+.12f,T));
            Pose.Face.strike=Ease(Tim.open-.043f,Tim.open+.021f,T)*(1-Ease(Tim.shut,Tim.shut+.195f,T));
            P.FloorRise=Grade(a,Tim,T,Act.grade)/F.root.size;
            if(!Motion->offhand.empty()&&(a==Action::HeroStormHammer||a==Action::HeroChainHook||a==Action::HeroLastStand||
                a==Action::HartFireFlask||a==Action::HartEchoCall||a==Action::HartFireFront))
            {
                // Transfer from the sword/axe grip as the off hand clears its pommel.
                // A hook remains under tension through the pull. The bottle, hammer and
                // magic give the elbow back to the source pose just past release.
                const float Reach=(a==Action::HeroChainHook||a==Action::HeroLastStand)?Tim.length-.173f:Tim.open+.046f;
                P.Shaft.Carry=Ease(.071f,.12f,T)*(1-Ease(Reach,Reach+.091f,T));
                P.Shaft.FreePalm=Motion->at(T).offhand;
            }
        }
        StrideDrive::Input Plan;
        Plan.facing=Post;Plan.velocity=Velocity;Plan.hero=HeroBody;Plan.dt=Delta;Plan.scale=F.root.size;
        Plan.constrained=HeroBody&&(F.blocking()||Striking);Plan.canTravel=(Mobile||Striking)&&!F.stun;Plan.ground=!P.Airborne;
        int OldGear=Feet.walk.family;
        bool WasTraveling=Feet.travel;
        auto Foot=Feet.advance(Bank.gait,Plan);
        if(Insoles&&P.TrackBoots&&WasTraveling&&(Foot.search||!Feet.travel||OldGear!=Feet.walk.family))
        {
            // Ask for leg-only inertia on a gear or braking transition.
            P.SettleLegs=true;
        }
        float Weight=Foot.influence;
        // Match the same phase, lead side and body-layer weights used in the
        // animation graph before applying high guard or solving the wrist.
        Mount Relaxed=Hands::carry(Axe,F.age,Foot.time,Pacing,0,0);
        auto Hold=[&](const char* Name,float PhaseTime,float W=1.f)
        {
            Mount PoseGrip;
            if(W>.0001f&&Bank.guard.sample(Axe,Name,PhaseTime,PoseGrip))
            {
                if(Axe)Haft::rest(PoseGrip,1.f);
                Relaxed=W>=.99999f?PoseGrip:DEStudio::Interpolate(Relaxed,PoseGrip,W);
            }
        };
        if(!Motion||F.blocking())
        {
            const char* Idle=HeroBody?"Meridian_poise":"Stag_poise";
            float Rest=Cycle((F.age+.39f*Index)/duration(Idle));
            P.Add(seq(Idle),Rest);
            Hold(Idle,Rest);
            if(Weight>.001f)
            {
                float W1=Weight*(1-Foot.mix)/(std::max)(.0001f,1-Weight*Foot.mix);
                P.Add(seq(Foot.first),Foot.time,W1);
                P.Add(seq(Foot.second),Foot.time,Foot.mix*Weight);
                Hold(Foot.first,Foot.time,W1);Hold(Foot.second,Foot.time,Foot.mix*Weight);
            }
            if(HeroBody&&Foot.accentWeight>0)
            {
                P.Add(seq(Foot.accent),Foot.accentTime,Foot.accentWeight);
                Hold(Foot.accent,Foot.accentTime,Foot.accentWeight);
            }
            if(F.echo()&&!Motion&&F.age<.648f)
            {
                // An echo inherits the Warden's rise in miniature. Let each body
                // catch its weight on the ground before taking up the axe.
                // Stuns, displacement, wounds and locomotion keep priority.
                const float Delay=.048f*float(Index-Guests);
                const float Stand=Ramp(Delay,.441f+Delay,F.age);
                const float Join=(1-Ease(.391f,1.f,Stand))*(1-Ease(.185f,1.28f,Speed))*
                    Ease(0,.217f,F.hurtAge)*(F.pull>.0f||F.stun>0?0.f:1.f);
                if(Join>.001f)
                {
                    const auto& Rise=Battle.book[Action::HartUnseal];
                    const float S=Mix(.363f,.819f,Ease(.0f,1.f,Stand));
                    Mount Held;
                    if(Bank.hands.sample(Rise,S,Held))
                    {
                        Haft::stations(Held,Rise,S);
                        P.Add(seq("HartUnseal"),S/Rise.time.length,Join);
                        Relaxed=DEStudio::Interpolate(Relaxed,Held,Join);
                    }
                }
            }
            P.Lean=-Foot.forwardLean;
            P.Bank=Foot.bank;
            // The new stride and guard clips already carry a two-handed weapon.
            // Keep their elbow plane and counter-rotation through each step.
            if(Motion)P.Add(seq("HeroBrace"),Progress,1,EDEArticulation::Upper);
        }
        else
        {
            P.Add(seq(Describe(a).key),Progress);
            if(a==Action::HartJudgement)
            {
                // Transfer to the staggered landing stance. Both boots
                // stay loaded through the full six seconds of the sweep.
                const float Join=Ease(.233f,.776f,T)*(1-Ease(8.501f,8.82f,T));
                P.Add(seq("HartStormRift"),Ritual::lowerTime(T)/duration("HartStormRift"),Join);
            }
            if(Striking&&Weight>.001f&&Air<.999f)
            {
                // Weight the two nearest directions without fading the cutting arm.
                float W1=Weight*(1-Foot.mix)/(std::max)(.0001f,1-Weight*Foot.mix);
                P.Add(seq(Foot.first),Foot.time,W1,EDEArticulation::Lower);
                P.Add(seq(Foot.second),Foot.time,Foot.mix*Weight,EDEArticulation::Lower);
            }
            if(Charging)
            {
                float u=Ease(.052f,.143f,T)*(1-Ease(.391f,.53f,T))*Ease(.44f,2.03f,Act.reach);
                P.Add(seq("Stride_N"),Cycle(Gap(F.at(),Act.origin)/4.21f+.162f),u,EDEArticulation::Lower);
            }
        }
        if(Air>.0001f&&HeroBody)
        {
            if(!InAir){Left=Foot.time<.5f;StillJump=Speed<.28f;}
            const char* JumpName=StillJump?"Jump_still":Left?"Jump_left":"Jump_right";
            if(!Motion)Hold(JumpName,F.hop/Jump::End,Air);
            P.Add(seq(JumpName),F.hop/Jump::End,Air,Motion?EDEArticulation::Lower:EDEArticulation::Full);
        }
        InAir=Air>.0001f;
        if(F.stun>0)
        {
            const char* Clip=HurtClip(F,true);
            P.Add(seq(Clip),StunPose(F,duration(Clip)));
            Hold(Clip,StunPose(F,duration(Clip)));
            P.Take=uint32(F.stamp*100003+46008);P.Fade=.055f;
        }
        else if(F.hurtAge<.352f&&!Motion)
        {
            const char* Clip=HurtClip(F,false);
            const float RecoilWeight=.55f*Ease(0,.041f,F.hurtAge)*(1-Ease(.125f,.332f,F.hurtAge));
            P.Add(seq(Clip),F.hurtAge/duration(Clip),RecoilWeight,EDEArticulation::Shoulders);
            Hold(Clip,F.hurtAge/duration(Clip),RecoilWeight);
        }
        float High=0;
        if(HeroBody)
        {
            for(int n=1;n<Actors;++n)if(Battle.targetable(n))
            {
                const auto& Opponent=Battle.bodies[n];
                float Extra=Opponent.giant?.75f:.016f;
                V Reach=(Opponent.at()-F.at()).flat();
                float Side=Reach.dot(Post.right());
                float Ahead=Reach.dot(Post);
                if(Ahead>-.3f&&Side>-.87f-Extra&&Side<1.77f+Extra)
                    High=(std::max)(High,1-Ease(2.63f+Extra,3.22f+Extra,Reach.len()));
            }
        }
        Safe=Placed?Mix(Safe,High,1-std::exp(-Delta*18.f)):High;
        Mount Grip;
        if(!Motion||!Bank.hands.sample(*Motion,T,Grip))
        {
            Grip=Relaxed;
            if(HeroBody&&Safe>.0001f)
            {
                // Do not drag the grounded guard backwards into a crouching
                // shoulder. Lift the point while leaving the jumping arms free.
                Mount HighGuard=Hands::carry(false,F.age,Foot.time,Pacing,1,Air);
                HighGuard.center=Mix(HighGuard.center,Relaxed.center,Air);
                Grip=DEStudio::Interpolate(Relaxed,HighGuard,Safe*(1-.46f*Air));
            }
        }
        else
        {
            if(Axe)Haft::stations(Grip,*Motion,T);
            Grip.center.z+=P.FloorRise;
            if(Axe&&F.giant&&Ritual::active(a))
            {
                const auto Plant=Ritual::read(Battle,F);
                const float Pressure=Plant.mix;
                const Mount Entry=a==Action::HartJudgement?Hands::carry(true,F.age,0,0,0,0):Grip;
                Grip=DEStudio::Interpolate(Entry,Plant.axe,Pressure);
                Haft::recover(Grip,Entry,Plant.axe,Pressure);
                P.Shaft.Driven=a==Action::HartJudgement?
                    Ease(.018f,.115f,T)*(1-Ease(8.55f,8.82f,T)):
                    Ease(.852f,1.014f,T)*(1-Ease(2.366f,2.598f,T));
                P.Lean+=Plant.lean*Pressure;
                P.SpineYaw+=Plant.twist*Pressure;
                P.Bank+=Plant.bank*Pressure;
                P.AimPitch+=Plant.pitch*Pressure;
                P.Wind+=.41f*Plant.drive+.79f*Plant.ring+.292f*Plant.brace;
                P.Response*=1-Pressure;
            }
        }
        if(!Placed)Start=Grasp=Grip;
        if(P.Take!=PreviousTake){Start=Grasp;GripTime=0;}
        GripTime+=Delta;
        // Only a cancelled axe receives extra follow-through. Recoil and stun
        // start on impact. Any new attack takes the normal route to its edge.
        if(Axe&&F.stun>0)
        {
            const float Sweep=(Start.pommel(true)-Grip.pommel(true)).len();
            P.Shaft.Settle=Mix(.121f,.214f,Ease(.144f,.626f,Sweep));
            P.Fade=P.Shaft.Settle;
        }
        const float ReturnWeight=Ease(0,P.Fade,GripTime);
        Pose.Grip=DEStudio::Interpolate(Start,Grip,ReturnWeight);
        if(P.Shaft.Settle>0)
        {
            Haft::recover(Pose.Grip,Start,Grip,ReturnWeight);
            if(F.giant)Haft::returnFromLowGuard(Pose.Grip,Start,Grip,ReturnWeight);
        }
    }
    if(Axe&&!Dead&&F.lastSource==Hero&&F.hurtAge<.39f&&F.lift<.04f&&
       (F.struckBy==Action::HeroExecutioner||F.struckBy==Action::HeroBladestorm))
    {
        // Pass the energy down the near shoulder, then let the head lag
        // the rebound. This also reads over a held stagger. The hand solver
        // still fits both gloves to the authored axe after the chest moves.
        const bool Crush=F.struckBy==Action::HeroExecutioner;
        const float Age=F.hurtAge;
        const float Side=F.dir().right().dot(F.impulse)>=0?1.f:-1.f;
        const float Press=Ease(0,.042f,Age)*(1-Ease(.097f,Crush?.249f:.164f,Age));
        const float Answer=Ease(.104f,.211f,Age)*(1-Ease(.225f,.383f,Age));
        const float Force=(Crush?1.f:.59f)*(F.giant?.52f:1.f)*F.recoil;
        const float W=Force*(Press-.27f*Answer);
        P.Lean-=W*(Crush?12.7f:4.3f);
        P.SpineYaw+=Side*W*(Crush?9.2f:12.7f);
        P.Bank+=Side*W*6.4f;
        P.AimPitch-=Force*6.8f*Ease(.015f,.093f,Age)*(1-Ease(.147f,.303f,Age));
        P.AimYaw+=W*Side*4.5f;
    }
    else if((Axe||HeroBody)&&!Dead&&F.hurtAge<.334f&&F.lift<.06f&&
            (Ordinary(F.struckBy)||F.struckBy==Action::HeroStormHammer||
             F.struckBy==Action::HeroCharge||F.struckBy==Action::HeroPummel||
             F.struckBy==Action::HartHartCharge)&&!F.wolf())
    {
        // The head follows the shoulder catch. Never displace the root, or
        // lever an attacking hand away from the collision track.
        const float Age=F.hurtAge;
        const bool Heavy=F.struckBy==Action::GuardToll||F.struckBy==Action::HartToll||
                         F.struckBy==Action::HeroStormHammer||F.struckBy==Action::HeroCharge;
        const float Depth=F.recoil*(Heavy?1.06f:.743f)*(F.giant?.47f:1.f);
        const float Side=Post.right().dot(F.impulse)>=0?1.f:-1.f;
        const float Press=Ease(0,.049f,Age)*(1-Ease(.063f,.186f,Age));
        const float Return=Ease(.097f,.189f,Age)*(1-Ease(.191f,.331f,Age));
        const float R=Depth*(Press-.277f*Return);
        const float Hold=F.busy()?.361f:1.f;
        P.Lean-=R*(Heavy?9.63f:5.6f)*Hold;
        P.Bank+=R*Side*5.83f*Hold;
        P.SpineYaw+=R*Side*8.7f*Hold;
        P.AimPitch-=Depth*6.8f*Ease(.014f,.077f,Age)*(1-Ease(.097f,.239f,Age));
        P.AimYaw+=Side*R*5.89f;
    }
    PreviousTake=P.Take;Grasp=Pose.Grip;Last=F.root;Placed=true;
    if(Actor){Actor->Perform(Pose);Discontinuity=false;}
}
}
