#include "Practice/Herald.h"
using namespace Demi;

DEPlay::FPane ADEPracticeMode::Rail()const
{
    auto& L=Desk.Layout;
    return DEPanel::At(L.CX,L.H-93.f,FMath::Min(922.f,L.W-148.f),32);
}
bool ADEPracticeMode::Watch(int Tick)
{
    if(Reviewing()||!History.available())return false;
    Viewer={};
    Viewer.LocalWheel=Desk.Wheel;
    for(int I=0;I<Actors;++I)Viewer.LivePoses[I]=Poses[I];
    Viewer.LiveParticles=Paint.After;
    Viewer.LiveEarth=Paint.Earth;
    Viewer.OriginalCamera=CameraRig;
    Viewer.LiveFace=Models[Hero]->Expression;
    Viewer.Wound=Tint;Viewer.Healing=Shade;
    if(const auto* Moment=History.at(History.reference()))
    {
        const auto& Hit=Moment->impact;
        int Other=Hit.from==Hero?Hit.to:Hit.from;
        Viewer.Rival=Other>0&&Other<Actors?Other:King;
    }
    else
    {
        float Best=1.e6f;
        for(int I=1;I<Actors;++I)if(Battle->bodies[I].live()&&Battle->gap(I)<Best)
        {
            Viewer.Rival=I;
            Best=Battle->gap(I);
        }
    }
    Result=MoveTemp(Battle);
    Battle=MakeUnique<Fight>(Files.edges,Files.clearing);
    Released();Heart.clear();Playback=.5f;Holding=!Result->outcome();
    if(Battle->valid&&Seek(Tick))return true;
    LeaveReview();
    return false;
}
bool ADEPracticeMode::Seek(int Tick)
{
    if(!Reviewing())return false;
    Tick=FMath::Clamp(Tick,History.begin(),History.end());
    // Reconstruct short-lived sparks and tell markers from real events, without replaying music or applying input.
    int StartTick=FMath::Max(0,Tick-Demi::Exchange::Lead);
    if(!History.seek(*Battle,StartTick))return false;
    Paint.Reset();ReviewPulse.clear();
    // Reconstruct locomotion and grip handoffs even when seeking backwards to a killing stroke.
    for(auto& Pose:Poses)Pose.Stamp=-1;
    int Last=StartTick;
    auto Warm=[&]()
    {
        float Delta=(Battle->tick-Last)*Pulse::Step;
        for(int I=0;I<Actors;++I)Poses[I].Apply(*Battle,I,Files,CastList,nullptr,Delta);
        Last=Battle->tick;
    };
    Warm();
    while(Battle->tick<Tick)
    {
        Battle->clearEvents();
        if(!History.advance(*Battle))return false;
        for(const Notice& N:Battle->events)Paint.Receive(*Battle,N);
        if(Battle->tick<Tick&&(Tick-Battle->tick)%2==1)Warm();
    }
    Battle->clearEvents();
    Paint.Earth.Reset();
    for(const auto& Mark:Viewer.LiveEarth)
        if(Mark.Born<=Battle->clock)Paint.Earth.Add(Mark);
    Cursor=Battle->keys.held.aim;
    Tint=Shade=0;CameraRig={};Look(0,true);
    return true;
}
void ADEPracticeMode::LeaveReview()
{
    if(!Reviewing())return;
    ChangeAngle(0);
    Battle=MoveTemp(Result);
    Paint.After=MoveTemp(Viewer.LiveParticles);
    Paint.Earth=MoveTemp(Viewer.LiveEarth);
    ReviewPulse.clear();Released();Heart.clear();
    Holding=false;Tint=Viewer.Wound;Shade=Viewer.Healing;Cursor=Prior;
    for(int I=0;I<Actors;++I)Poses[I]=Viewer.LivePoses[I];
    CameraRig=Viewer.OriginalCamera;
    Models[Hero]->Expression=Viewer.LiveFace;
    Viewer.Attempt=-1;
    if(!Battle->outcome()){Battle->pause();History.pause();}
    Look(0,false);
}
// A drill is strictly a scratch copy made after a loss. Preserve the original
// outcome, the player's exact health, the boss, hazards, pending cooldowns and RNG.
void ADEPracticeMode::TryMoment()
{
    if(!Reviewing()||Result->scene!=Stage::Lost||!History.ready())return;
    int Tick=Rehearsing()?Viewer.Attempt:Battle->tick;
    if(Tick>=History.contact())Tick=FMath::Max(History.begin(),History.contact()-3*Pulse::Hz);
    ChangeAngle(0);Viewer.Clean=false;
    if(!Seek(Tick)||Battle->outcome()){LeaveReview();return;}
    Released();ReviewPulse.clear();Heart.clear();
    Battle->pause();
    Viewer.Attempt=Tick;Viewer.Waiting=true;Viewer.Complete=false;
    Holding=true;
    Prior=Cursor;
}
void ADEPracticeMode::ReturnToTape()
{
    if(!Rehearsing())return;
    int From=Viewer.Attempt;
    Viewer.Attempt=-1;Viewer.Waiting=Viewer.Complete=false;
    Released();ReviewPulse.clear();Heart.clear();
    if(!Seek(From)){LeaveReview();return;}
    Holding=true;
}
void ADEPracticeMode::Rehearse(float Delta)
{
    const int Before=Battle->tick;
    if(!Viewer.Waiting&&!Viewer.Complete)
    {
        Actions();Battle->feed(Keys);Keys.count=0;
        Heart.walk(Delta,[&](float)
        {
            if(Viewer.Complete)return;
            Battle->step();
            Viewer.Complete=Battle->outcome()||Battle->tick>=History.contact()+Pulse::Hz;
        });
    }
    float Dt=(Battle->tick-Before)*Pulse::Step;
    Events();
    Tint*=std::exp(-Dt*5.6f);Shade*=std::exp(-Dt*4.3f);
    Animate(Dt,false);
}
bool ADEPracticeMode::ReviewKey(FKey KeyName)
{
    if(!Reviewing())return false;
    if(KeyName==EKeys::Enter){TryMoment();return true;}
    if(KeyName==EKeys::Escape||KeyName==EKeys::F2||KeyName==EKeys::RightMouseButton){LeaveReview();return true;}
    if(KeyName==EKeys::R||KeyName==EKeys::F6){LeaveReview();Start(KeyName==EKeys::R);return true;}
    if(KeyName==EKeys::SpaceBar)
    {
        if(Battle->tick>=History.end()){Seek(History.begin());Holding=false;}
        else Holding=!Holding;
    }
    if(KeyName==EKeys::Up)Playback=FMath::Min(1.f,Playback*2);
    if(KeyName==EKeys::Down)Playback=FMath::Max(.25f,Playback*.5f);
    if(KeyName==EKeys::Tab){ChangeAngle((Viewer.Angle+1)%3);return true;}
    if(KeyName==EKeys::H){Viewer.Clean=!Viewer.Clean;return true;}
    int Wheel=KeyName==EKeys::MouseScrollUp?-1:KeyName==EKeys::MouseScrollDown?1:0;
    if(Wheel)
    {
        if(Viewer.Angle)Viewer.Zoom=FMath::Clamp(Viewer.Zoom+Wheel,-3,3);
        else {Viewer.Reframe=true;Viewer.LocalWheel=FMath::Clamp(Viewer.LocalWheel+Wheel,-1,1);}
    }
    if(KeyName==EKeys::Home||KeyName==EKeys::End)
    {
        Seek(KeyName==EKeys::Home?History.begin():History.reference());Holding=true;
    }
    if(KeyName==EKeys::Left||KeyName==EKeys::Right)
    {
        int Inc=KeyName==EKeys::Left?-1:1;
        bool Edge=Held.Contains(EKeys::LeftShift)||Held.Contains(EKeys::RightShift);
        Seek(Edge?History.skip(Battle->tick,Inc):Battle->tick+Inc);
        Holding=true;
    }
    if(KeyName==EKeys::LeftMouseButton&&!Viewer.Clean&&Desk.Layout.Over(Rail()))
    {
        auto Bar=Rail();
        float Choice=Sat((Desk.Layout.X-Bar.X)/Bar.W);
        Seek(FMath::RoundToInt(History.begin()+Choice*(History.end()-History.begin())));
        Holding=true;
    }
    return true;
}
void ADEPracticeMode::ReviewStep(float Seconds)
{
    if(!Reviewing())return;
    if(Rehearsing()){Rehearse(Seconds);return;}
    Viewer.Clock=Clamp(Seconds,0,.07f);
    if(Viewer.Angle)
    {
        auto Axis=[&](FKey A,FKey B){return float(int(Held.Contains(A))-int(Held.Contains(B)));};
        Viewer.Yaw+=Axis(EKeys::D,EKeys::A)*Viewer.Clock*89.f;
        Viewer.Pitch=Clamp(Viewer.Pitch+Axis(EKeys::W,EKeys::S)*Viewer.Clock*41.f,11.f,76.f);
    }
    int Tick=Battle->tick;
    if(!Holding)ReviewPulse.walk(Seconds*Playback,[&](float){
        if(Battle->tick<History.end())History.advance(*Battle);
        if(Battle->tick>=History.end())Holding=true;
    });
    Cursor=Battle->keys.held.aim;
    const float Dt=(Battle->tick-Tick)*Pulse::Step;
    Events();
    Tint*=std::exp(-Dt*5.6f);Shade*=std::exp(-Dt*4.3f);
    Animate(Dt,false);
}

namespace DEPanel
{
static FString Direction(const Notice& N)
{
    if(N.from==Hero)
    {
        if(N.to==King&&N.amount<=0)return TEXT("The final blow");
        if(N.detail&Critical)return TEXT("Critical hit");
        return N.to>=Hounds&&N.to<Guests?TEXT("Greywatch"):N.to==King?TEXT("Briar Warden"):TEXT("Echo");
    }
    if(N.detail&Blocked)return TEXT("Brace reduced this hit");
    switch(N.move)
    {
        case Action::HartFireFront:return TEXT("Jump the crest or run past its end");
        case Action::HartLowSweep:return TEXT("Jump as the blade reaches your boots");
        case Action::HartStormRift:return TEXT("Jump the front or sidestep the line");
        case Action::HartJudgement:return TEXT("Run with the beams near the Warden");
        case Action::HartNightfall:return TEXT("Leave the circle when his aim locks");
        case Action::HartHartCharge:return TEXT("Step across his charge");
        case Action::HartFireFlask:return TEXT("Move when the bottle leaves his hand");
        case Action::HartStomp:return TEXT("Step clear of his lead foot");
        case Action::HartToll:case Action::GuardToll:return TEXT("Sidestep the descending blade");
        case Action::WolfPounce:case Action::WolfSpring:case Action::WolfRushBite:
            return TEXT("Move across the wolf’s approach");
        case Action::HartThornWheel:return TEXT("Back out of reach during the spin");
        default:return (N.detail&Flank)?TEXT("Turn to face the attacker"):TEXT("Brace or step outside the swing");
    }
}
void FHerald::Lesson()
{
    const FPane R=M.Rail();
    const auto& Tape=M.History;
    const int Tick=B.tick;
    auto Place=[&](int T){return R.X+R.W*Sat(float(T-Tape.begin())/FMath::Max(1,Tape.end()-Tape.begin()));};
    Frame({R.X-34,R.Y-59,R.W+68,142},Fade(Midnight,.963f));
    FString Rate=M.Holding?TEXT("Paused"):M.Playback>.99f?TEXT("1x"):M.Playback>.49f?TEXT("0.5x"):TEXT("0.25x");
    Words(Rate,R.X,R.Y-22,22,Blue,true,false);
    float ToBlow=(Tick-Tape.reference())*Pulse::Step;
    Words(FString::Printf(TEXT("%+.3f s"),ToBlow),R.X+R.W-49,R.Y-22,19,Parchment);
    const auto* Hit=Tape.at(Tick);
    int Next=Tape.skip(Tick,1);
    if((!Hit||Tick-Hit->impact.tick>162)&&Next>Tick&&Next-Tick<165)
    {
        auto* Found=Tape.at(Next);
        if(Found&&Found->impact.tick==Next)Hit=Found;
    }
    if(Hit&&FMath::Abs(Tick-Hit->impact.tick)<=194)
    {
        const auto& N=Hit->impact;
        FString Move=UTF8_TO_TCHAR(Describe(N.move).title);
        FString Label=Move+FString::Printf(TEXT("   %d HP"),N.number);
        if(Tick<N.tick)Label+=FString::Printf(TEXT("   in %.2f s"),(N.tick-Tick)*Pulse::Step);
        Middle(Label+TEXT("     ·     ")+Direction(N),R.Y-22,21,Sun,R.W-239,false);
    }
    else Middle(TEXT("Last exchange"),R.Y-22,26,Sun);
    Color({R.X,R.CY()-2,R.W,4},Fade(Clay,.534f));
    Color({R.X,R.CY()-2,Place(Tick)-R.X,4},Blue);
    for(const auto& HitMark:Tape.hits())
    {
        if(HitMark.impact.tick<Tape.begin())continue;
        float Pos=Place(HitMark.impact.tick);
        Color(At(Pos,R.CY(),4,HitMark.impact.number>=50?24:15),HitMark.impact.from==Hero?Sun:Danger);
    }
    Plate(Trim::Star,At(Place(Tick),R.CY(),31,31));
    if(M.Result->scene==Stage::Lost)
    {
        Frame(At(R.CX(),R.Y-85,368,42),Fade(Midnight,.96f));
        Middle(Tick>=Tape.contact()?TEXT("Enter    Try the last three seconds"):TEXT("Enter    Practise from here"),R.Y-85,19,Sun);
    }
    if(M.Viewer.Angle)
    {
        const TCHAR* Name=M.Viewer.Angle==1?TEXT("Crossing"):TEXT("Traveler");
        Middle(FString(Name)+TEXT("      WASD  Orbit     Wheel  Zoom     Tab  Camera     H  Hide     Space  Play     Esc  Return"),
            R.Y+53,18,Silver,R.W,false);
    }
    else Middle(TEXT("Space  Play      Left / right  Step      Shift + arrow  Hit      Up / down  Speed      Tab  Camera      Esc  Return"),
           R.Y+53,18,Silver,R.W,false);
}
}
