#include "Practice/DEPracticeMode.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"

// A file-local command-line test uses the real controller and the same hit tests as interactive play.
// Coordinates are normalized to the game viewport. No system input or real user preferences are changed.
bool ADEPracticeMode::CheckControls()
{
    using namespace Demi;
    if(!Quiet||!Trial.KeyProbe||!Live)return false;
    int32 Total=0,Errors=0;
    Desk.Testing=true;
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Desk.File()),true);
    auto Expect=[&](bool Good,const TCHAR* Caption)
    {
        ++Total;
        if(!Good)
        {
            Errors++;
            UE_LOG(LogTemp,Error,TEXT("DMLAB FAIL key path %s tick %d state %d idle %d note %d"),Caption,Battle->tick,
                   int(Battle->hero().act.action),Setup,int(Battle->commands.note));
        }
    };
    auto Frame=[&](int Count)
    {
        for(int I=0;I<Count;I++){Viewport(.01667f);PlayerStep(1.f/60);Look(1.f/60,false);}
    };
    auto Aim=[&](float U,float Y){Trial.TestX=U;Trial.TestY=Y;Viewport(0);};
    auto Cell=[&](const DEPlay::FPane& Box){Aim(Box.CX()/Desk.Layout.W,Box.CY()/Desk.Layout.H);};
    auto Send=[&](FKey Code,bool Pressed)
    {
        auto* View=GetWorld()->GetGameViewport();
        const FInputKeyEventArgs Args(View?View->Viewport:nullptr,FInputDeviceId::CreateFromInternalId(0),Code,
            Pressed?IE_Pressed:IE_Released,Pressed?1.f:0.f,false,FPlatformTime::Cycles64());
        Driver->InputKey(Args);
    };
    auto Tap=[&](FKey Code){Send(Code,true);Send(Code,false);};
    auto& B=*Battle;
    auto& H=B.hero();
    Frame(3);
    Expect(B.tick==0,TEXT("wait for first move"));
    for(int I=1;I<Desk.Count;I++)
        Expect(!Desk.Names[I].IsEmpty()&&Desk.Match(Desk.Bindings[I])==Skill(I),UTF8_TO_TCHAR(Card(Skill(I)).title));
    Tap(EKeys::Tab);Frame(1);
    Expect(B.targetable(B.commands.focus),TEXT("cycle visible target"));
    Tap(EKeys::Escape);
    int Before=B.tick;
    Frame(3);
    Expect(Desk.Menu&&B.tick==Before,TEXT("pause freezes player and danger"));
    Cell(Desk.Layout.Rows[int(Skill::Cut)]);
    Tap(EKeys::LeftMouseButton);
    Tap(EKeys::W);
    Expect(Desk.Rebind==Skill::Cut,TEXT("protect movement keys"));
    Tap(EKeys::One);
    Expect(Desk.Match(EKeys::One)==Skill::Cut&&Desk.Match(EKeys::E)==Skill::ReapingCircle,TEXT("swap without duplicates"));
    Cell(Desk.Layout.Quality[0]);Tap(EKeys::LeftMouseButton);
    Expect(Desk.Quality==0,TEXT("performance preset"));
    Cell(Desk.Layout.Music);Tap(EKeys::LeftMouseButton);
    Expect(!Desk.Music,TEXT("score toggle"));
    Cell(Desk.Layout.LeftMode);Tap(EKeys::LeftMouseButton);
    Cell(Desk.Layout.Impulse);Tap(EKeys::LeftMouseButton);
    Expect(Desk.MoveOnly&&!Desk.Shake,TEXT("movement and camera preferences"));
    Desk.Write();
    DEPlay::FDesk Reload;
    Reload.Testing=true;Reload.Read();
    Expect(!Reload.Music&&Reload.Quality==0&&Reload.Match(EKeys::One)==Skill::Cut,TEXT("isolated settings round trip"));
    Expect(Reload.MoveOnly&&!Reload.Shake,TEXT("steering and camera round trip"));
    Cell(Desk.Layout.LeftMode);Tap(EKeys::LeftMouseButton);
    Cell(Desk.Layout.Impulse);Tap(EKeys::LeftMouseButton);
    Cell(Desk.Layout.Actions[1]);Tap(EKeys::LeftMouseButton);
    Expect(Desk.Match(EKeys::E)==Skill::Cut&&Desk.Match(EKeys::One)==Skill::ReapingCircle,TEXT("restore keys"));
    Cell(Desk.Layout.Actions[3]);Tap(EKeys::LeftMouseButton);
    Expect(!Desk.Busy()&&B.scene==Stage::Study,TEXT("free practice"));
    Aim(.57f,.38f);
    const V StartPoint=H.at();
    Send(EKeys::W,true);Frame(11);Tap(EKeys::E);Frame(1);
    Expect(H.at().x>StartPoint.x+.14f&&H.busy(Action::HeroCut),TEXT("run and cut"));
    Tap(EKeys::SpaceBar);Frame(8);
    Expect(H.jumping()&&H.lift>.08f,TEXT("jump during swing"));
    Send(EKeys::W,false);Frame(73);
    Expect(!H.jumping()&&H.lift<=.003f,TEXT("grounding"));
    Tap(EKeys::One);Frame(2);
    Expect(H.busy(Action::HeroReapingCircle),TEXT("number one cleave"));
    Start(false);
    Aim(.61f,.51f);Send(EKeys::D,true);Frame(1);
    Tap(EKeys::Four);Frame(1);
    Expect(B.commands.placing&&Cursor.clear,TEXT("enter landing preview"));
    Tap(EKeys::Four);Frame(1);
    Expect(H.busy(Action::HeroHeroicLeap)&&B.commands.remaining(Skill::HeroicLeap)>11,TEXT("moving double-tap leap"));
    Send(EKeys::D,false);Frame(62);
    Expect(H.at().y>StartPoint.y+1,TEXT("leap follows cursor"));
    Start(false);Aim(.55f,.4f);
    Tap(EKeys::Four);Frame(1);Tap(EKeys::RightMouseButton);Frame(1);
    Expect(!B.commands.placing&&B.commands.remaining(Skill::HeroicLeap)==0,TEXT("cancel preview"));
    Tap(EKeys::Four);Frame(1);Tap(EKeys::LeftMouseButton);Frame(1);
    Expect(H.busy(Action::HeroHeroicLeap),TEXT("click leap confirmation"));
    Start(false);
    Tap(EKeys::V);Frame(8);
    Expect(H.storm(),TEXT("spin active"));
    Tap(EKeys::V);Frame(1);
    Expect(H.storm(),TEXT("first two seconds committed"));
    Frame(118);
    Expect(H.storm(),TEXT("early tap is not queued"));
    Tap(EKeys::V);Frame(1);
    Expect(!H.storm()&&B.commands.remaining(Skill::Bladestorm)>50,TEXT("spin cancel keeps cost"));
    Send(EKeys::Z,true);Frame(3);
    Expect(H.blocking(),TEXT("brace held"));
    Send(EKeys::Z,false);Frame(1);
    Expect(!H.blocking(),TEXT("brace released"));
    Cell(Desk.Layout.Slot[int(Skill::Crosscut)]);Tap(EKeys::LeftMouseButton);Frame(1);
    Expect(H.busy(Action::HeroCrosscut),TEXT("HUD activation"));
    Tap(EKeys::M);Frame(1);
    Expect(Desk.Atlas,TEXT("atlas opens"));
    Tap(EKeys::M);Aim(.48f,.48f);
    Desk.Wheel=-1;Tap(EKeys::MouseScrollDown);Tap(EKeys::MouseScrollDown);
    Expect(Desk.Wheel==1,TEXT("camera far"));
    Tap(EKeys::MouseScrollUp);Tap(EKeys::MouseScrollUp);
    Expect(Desk.Wheel==-1,TEXT("camera close"));
    Start(false);Aim(.6f,.48f);
    Tap(EKeys::LeftMouseButton);Frame(21);
    Expect(H.at().y>StartPoint.y+.28f,TEXT("terrain ray and click move"));
    Send(EKeys::A,true);
    Frame(2);
    Driver->FlushPressedKeys();
    Frame(24);
    Expect(H.velocity.flat().len()<.15f&&Keys.held.move.sq()==0,TEXT("lost focus releases movement"));
    Start(true);
    auto PointAtWolf=[&]()
    {
        const auto& Beast=B.bodies[FMath::Max(Hounds,B.closest(20))];
        const auto UV=CameraRig.display.project(Beast.at()+Up*.82f);
        Aim(.5f+.5f*UV.x,.5f-.5f*UV.y);
    };
    Desk.MoveOnly=true;
    PointAtWolf();
    Expect(Cursor.hover>=Hounds,TEXT("pick a live wolf by ray"));
    Send(EKeys::LeftMouseButton,true);Frame(5);
    Expect(B.commands.following<0&&!Desk.EnemyOrder&&B.cursorOrder,TEXT("move only on a hostile"));
    Tap(EKeys::E);Frame(1);
    Expect(Basic(H.act.action),TEXT("explicit attack in move only"));
    Send(EKeys::LeftMouseButton,false);
    Start(true);Desk.MoveOnly=false;PointAtWolf();
    const int FirstPick=Cursor.hover;
    Send(EKeys::LeftMouseButton,true);Frame(4);Send(EKeys::D,true);Frame(3);
    Expect(B.commands.following==FirstPick&&H.at().y>StartPoint.y,TEXT("keyboard and pursuit coexist"));
    Send(EKeys::D,false);Frame(8);
    Expect(B.commands.following==FirstPick,TEXT("resume original pursuit"));
    Send(EKeys::LeftMouseButton,false);
    Start(true);
    Aim(.54f,.53f);Send(EKeys::LeftMouseButton,true);Frame(1);
    PointAtWolf();Frame(14);
    Expect(B.commands.following<0&&!Desk.EnemyOrder,TEXT("terrain drag across wolf"));
    Send(EKeys::LeftMouseButton,false);
    Start(false);
    Tap(EKeys::R);
    Expect(B.scene==Stage::Pack&&H.life==300&&B.living(Hounds,Guests)==4,TEXT("fresh challenge"));
    Setup=0;
    for(int I=0;I<170;++I){History.live(B);B.clearEvents();}
    const int LiveTick=B.tick,LifeBefore=H.life,Wheel=Desk.Wheel;
    int SavedQuality=Desk.Quality;Desk.Quality=0;
    Tap(EKeys::F2);
    Expect(Reviewing()&&Holding&&Battle->tick==LiveTick,TEXT("freeze an active encounter for review"));
    if(Reviewing())
    {
        Tap(EKeys::Home);Tap(EKeys::Enter);
        Expect(!Rehearsing()&&Battle->tick==0,TEXT("live replay cannot rewind the fight"));
        Tap(EKeys::Tab);Tap(EKeys::MouseScrollDown);
        Expect(Viewer.Angle==1&&Viewer.Zoom==1&&Viewer.Rival>=Hounds,TEXT("orbit the attacking wolf"));
        Tap(EKeys::Tab);Tap(EKeys::H);Expect(Viewer.Angle==2&&Viewer.Clean,TEXT("solo camera and clean plate"));
        Tap(EKeys::Tab);Tap(EKeys::MouseScrollDown);Tap(EKeys::F2);
    }
    Expect(!Reviewing()&&B.tick==LiveTick&&H.life==LifeBefore&&Wheel==Desk.Wheel,TEXT("restore live health time and zoom"));
    Desk.Quality=SavedQuality;
    // Let the actual pack defeat an idle player, then step over the recorded contact in both directions.
    while(!B.outcome()&&B.tick<120*150){History.live(B);B.clearEvents();}
    for(int I=0;I<178;++I){History.live(B);B.clearEvents();}
    int ResultTime=B.tick,FinalHealth=H.life,LostAt=History.contact();
    Expect(History.ready()&&B.scene==Stage::Lost,TEXT("defeat recorded"));
    Tap(EKeys::F2);Expect(Reviewing()&&Battle->tick==History.begin(),TEXT("open last exchange"));
    if(Reviewing())
    {
        Tap(EKeys::End);Expect(Holding&&Battle->tick==LostAt,TEXT("seek to killing strike"));
        Tap(EKeys::Enter);
        Expect(Rehearsing()&&Viewer.Waiting&&Battle->tick==LostAt-3*Pulse::Hz,TEXT("open practice before a fatal blow"));
        if(Rehearsing())
        {
            const int First=Battle->tick,Stored=Battle->hero().life;
            const auto Source=Battle->hero().at();
            Send(EKeys::A,true);Rehearse(.066f);Send(EKeys::A,false);
            Expect(Battle->tick>First&&Gap(Battle->hero().at(),Source)>.001f,TEXT("move in alternate attempt"));
            for(int I=0;I<120&&!Viewer.Complete;++I)Rehearse(1.f/24);
            Expect(Viewer.Complete&&B.tick==ResultTime&&History.contact()==LostAt,TEXT("drill ends without touching original outcome"));
            Tap(EKeys::Enter);
            Expect(Battle->tick==First&&Battle->hero().life==Stored&&Viewer.Waiting,TEXT("repeat identical starting health"));
            // On this take a deliberate heal, brace and sidestep should survive the old killing blow.
            Tap(EKeys::X);Rehearse(.0334f);
            const int AfterHeal=Battle->hero().life;
            Expect(AfterHeal>Stored&&Battle->commands.remaining(Skill::LastStand)>24,TEXT("use a live skill on the alternate timeline"));
            Send(EKeys::D,true);Send(EKeys::Z,true);
            for(int I=0;I<135&&!Viewer.Complete;++I)Rehearse(1.f/30);
            Send(EKeys::Z,false);Send(EKeys::D,false);
            Expect(Viewer.Complete&&Battle->hero().live()&&Battle->tick>LostAt&&B.scene==Stage::Lost&&
                H.life==FinalHealth,TEXT("outlive the fatal contact without overwriting the result"));
            Tap(EKeys::Enter);
            Expect(Battle->hero().life==Stored&&Battle->commands.remaining(Skill::LastStand)==0,
                TEXT("practice restores original ability cost and health on restart"));
            Tap(EKeys::Escape);
        }
        Expect(Reviewing()&&!Rehearsing()&&Holding,TEXT("return to the frozen tape"));
        Tap(EKeys::End);
        Tap(EKeys::Left);Expect(Battle->tick==LostAt-1&&Battle->hero().live(),TEXT("sub-frame before defeat"));
        Tap(EKeys::Right);Expect(!Battle->hero().live(),TEXT("sub-frame of defeat"));
        Tap(EKeys::Home);Tap(EKeys::Down);Tap(EKeys::SpaceBar);
        Expect(!Holding&&Playback==.25f,TEXT("quarter speed restart"));
        Cell(Rail());Tap(EKeys::LeftMouseButton);Expect(Holding&&Battle->tick>History.begin()&&Battle->tick<LostAt,TEXT("click replay rail"));
        Tap(EKeys::Escape);
    }
    Expect(!Reviewing()&&B.tick==ResultTime&&H.life==FinalHealth,TEXT("return to original result"));
    Tap(EKeys::F2);Tap(EKeys::R);
    Expect(!Reviewing()&&B.tick==0&&H.life==300&&!History.ready(),TEXT("retry clears replay"));
    UE_LOG(LogTemp,Display,TEXT("DMLAB controls %d checks, %d failures"),Total,Errors);
    return Errors==0;
}
