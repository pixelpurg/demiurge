#include "Practice/DEPracticeMode.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Kismet/KismetSystemLibrary.h"

using namespace Demi;

ADEFieldController::ADEFieldController()
{
    bAutoManageActiveCameraTarget=false;
    DefaultMouseCursor=EMouseCursor::Default;
}
bool ADEFieldController::InputKey(const FInputKeyEventArgs& Params)
{
    // Use the native pressed edge, including short taps
    // that end before the next simulation step. Enhanced Input still sees raw state.
    const bool Used=Super::InputKey(Params);
    if(Params.Event==IE_Axis||Params.Event==IE_Repeat||!GetWorld())return Used;
    auto* Field=GetWorld()->GetAuthGameMode<ADEPracticeMode>();
    return (Field&&Field->Key(Params.Key,Params.Event))||Used;
}
void ADEFieldController::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    if(GetWorld())if(auto* Field=GetWorld()->GetAuthGameMode<ADEPracticeMode>())Field->Released();
}
void ADEPracticeMode::Released()
{
    Keys.clear();Held.Reset();Desk.MouseSlot=Skill::None;Desk.EnemyOrder=Desk.GroundOrder=false;
    Desk.Rebind=Skill::None;
}
void ADEPracticeMode::Pause(bool Menu,bool Map)
{
    Released();Battle->pause();Heart.clear();History.pause();
    Desk.Menu=Menu;Desk.Atlas=Map;Desk.Toast=0;Desk.Delay=0;
}
void ADEPracticeMode::Viewport(float Delta)
{
    int32 W=0,H=0;
    Driver->GetViewportSize(W,H);if(W<=0||H<=0){W=1600;H=900;}
    float X=-1,Y=-1;
    bool Screen=!Trial.Active()&&Driver->GetMousePosition(X,Y)&&X>=0&&Y>=0&&X<W&&Y<H;
    if(Trial.KeyProbe)
    {
        X=Trial.TestX*W;Y=Trial.TestY*H;Screen=true;
    }
    if(!Screen)X=Y=-1;
    Desk.Layout.Measure(W,H,X,Y);
    Desk.Point(Delta);
    if(Trial.Active()||(Reviewing()&&!Rehearsing()))return;
    if(!Screen||Desk.Over()){Cursor=Prior;return;}
    const auto& Lens=CameraRig.display;
    V Ray=Lens.ray({2*X/W-1,1-2*Y/H,0});
    Pointing Pick;
    Pick.clear=Files.clearing.ray(Lens.eye(),Ray,Pick.point);
    Pick.hover=Battle->underRay(Lens.eye(),Ray);
    if(!Pick.clear)
    {
        const auto& H1=Battle->hero();
        const float Range=(H1.at().z-Lens.eye().z)/(std::min)(-.01f,Ray.z);
        Pick.point=Lens.eye()+Ray*Range;
    }
    Prior=Cursor=Pick;
}
void ADEPracticeMode::Actions()
{
    auto Has=[&](FKey Key){return Held.Contains(Key);};
    auto Pressed=[&](Skill Which){return Has(Desk.Bindings[int(Which)])||Desk.MouseSlot==Which;};
    Controls& Intent=Keys.held;
    Intent.move=V{float(int(Has(EKeys::W))-int(Has(EKeys::S))),float(int(Has(EKeys::D))-int(Has(EKeys::A))),0}.unit();
    Intent.aim=Cursor;
    Intent.walk=Has(EKeys::LeftShift)||Has(EKeys::RightShift);
    Intent.cut=Pressed(Skill::Cut);
    Intent.brace=Pressed(Skill::Brace);
    Intent.attack=Desk.EnemyOrder&&Has(EKeys::LeftMouseButton);
    Intent.ground=Desk.GroundOrder&&Has(EKeys::LeftMouseButton)&&!Desk.Over();
    Intent.aimed=Has(EKeys::RightMouseButton)&&!Desk.Over();
}
bool ADEPracticeMode::Choose(FKey Name)
{
    auto& L=Desk.Layout;
    bool Click=Name==EKeys::LeftMouseButton||Name==EKeys::RightMouseButton;
    if(Desk.Atlas)
    {
        if(Name==EKeys::Escape||Name==EKeys::M||Name==EKeys::RightMouseButton||(Click&&(L.Over(L.AtlasLeave)||!L.Over(L.Atlas))))Pause(false,false);
        return true;
    }
    auto Save=[&](){if(!Quiet)Desk.Write();};
    if(Desk.Rebind!=Skill::None)
    {
        if(Name==EKeys::Escape||Name==EKeys::RightMouseButton){Desk.Rebind=Skill::None;Desk.Toast=0;return true;}
        if(!Click)
        {
            if(Desk.Assign(Desk.Rebind,Name))Save();
            return true;
        }
    }
    if(Name==EKeys::Escape||(Click&&(L.Over(L.Close)||L.Over(L.Actions[0])))){Pause(false,false);return true;}
    if(!Click)return true;
    int Slot=L.Hit(L.Rows,DEPlay::FDesk::Count,1);
    if(Slot>0){Desk.Rebind=Skill(Slot);Desk.Toast=0;return true;}
    if(!L.Over(L.Menu)){Pause(false,false);return true;}
    const int Pick=L.Hit(L.Quality,3);
    if(Pick>=0){Desk.Quality=Pick;Preset();}
    else if(L.Over(L.Music))Desk.Music=!Desk.Music;
    else if(L.Over(L.Sounds))Desk.Sound=!Desk.Sound;
    else if(L.Over(L.LeftMode))Desk.MoveOnly=!Desk.MoveOnly;
    else if(L.Over(L.Impulse))Desk.Shake=!Desk.Shake;
    else if(L.Over(L.Actions[1])){Desk.Reset();Desk.Rebind=Skill::None;Desk.Tip(TEXT("Original bindings restored"));}
    else if(L.Over(L.Actions[2])){Start(true);return true;}
    else if(L.Over(L.Actions[3])){Start(false);return true;}
    else if(L.Over(L.Actions[4]))Desk.DisplayStats=!Desk.DisplayStats;
    else if(L.Over(L.Actions[5])){UKismetSystemLibrary::QuitGame(this,Driver,EQuitPreference::Quit,false);return true;}
    else return true;
    Save();
    return true;
}
bool ADEPracticeMode::Press(FKey Name)
{
    if(Reviewing()&&!Rehearsing())return ReviewKey(Name);
    if(Desk.Busy())return Choose(Name);
    if(Rehearsing())
    {
        if(Name==EKeys::F2||Name==EKeys::Escape){ReturnToTape();return true;}
        if(Name==EKeys::Enter){TryMoment();return true;}
        if(Name==EKeys::R){Start(true);return true;}
        if(Viewer.Complete||Name==EKeys::M||Name==EKeys::F6||((Name==EKeys::LeftMouseButton||Name==EKeys::RightMouseButton)&&Desk.Over()&&Desk.Hover==Skill::None))return true;
        if(Name==EKeys::RightMouseButton&&Desk.Hover!=Skill::None)return true;
        if(Name==EKeys::W||Name==EKeys::A||Name==EKeys::S||Name==EKeys::D||Name==EKeys::LeftMouseButton||
           Name==EKeys::SpaceBar||Desk.Match(Name)!=Skill::None)Viewer.Waiting=false;
    }
    if(Name==EKeys::F2&&History.available())
        return Watch(Battle->outcome()?History.begin():History.end());
    const bool Click=Name==EKeys::LeftMouseButton,Right=Name==EKeys::RightMouseButton;
    auto& L=Desk.Layout;
    auto Push=[&](Button Command,Skill KindOf=Skill::None,bool Panel=false)
    {
        Setup=0;
        auto Point=Cursor;
        if(Command==Button::Left&&Desk.MoveOnly&&!Battle->commands.placing)
        {
            if(!Point.clear&&Battle->targetable(Point.hover))
            {
                Point.point=Battle->bodies[Point.hover].at();Point.clear=true;
            }
            Point.hover=-1;
        }
        return Keys.add(Command,KindOf,Point,Panel);
    };
    if(Name==EKeys::Escape)
    {
        if(Battle->commands.placing)return Push(Button::Cancel);
        Pause(true,false);return true;
    }
    if(Name==EKeys::M){Pause(false,true);return true;}
    if(Battle->finale.offering()&&Click&&L.Over(L.Finisher()))return Push(Button::SkillKey,Skill::Executioner,true);
    if(Name==EKeys::F6){Start(Battle->freeRoam()&&Battle->scene==Stage::Study);return true;}
    if(Name==EKeys::R&&(Battle->outcome()||Battle->freeRoam())){Start(true);return true;}
    if(Name==EKeys::F9||Name==EKeys::F10)
    {
        if(Name==EKeys::F9){Desk.Music=!Desk.Music;Desk.Tip(Desk.Music?TEXT("Score on"):TEXT("Score off"));}
        else{Desk.Sound=!Desk.Sound;Desk.Tip(Desk.Sound?TEXT("Sound on"):TEXT("Sound off"));}
        if(!Quiet)Desk.Write();return true;
    }
    int Direction=Name==EKeys::MouseScrollUp?1:Name==EKeys::MouseScrollDown?-1:0;
    if(Click&&(L.Over(L.ZoomIn)||L.Over(L.ZoomOut)))Direction=L.Over(L.ZoomIn)?1:-1;
    if(Direction)
    {
        if(L.Over(L.ZoomIn)||L.Over(L.ZoomOut)||L.Over(L.Map))Desk.MapZoom=FMath::Clamp(Desk.MapZoom+Direction,0,2);
        else if(Rehearsing()){Viewer.LocalWheel=FMath::Clamp(Viewer.LocalWheel-Direction,-1,1);return true;}
        else Desk.Wheel=FMath::Clamp(Desk.Wheel-Direction,-1,1);
        if(!Quiet)Desk.Write();
        return true;
    }
    if(Click&&L.Over(L.Map)){Pause(false,true);return true;}
    if(Right&&Battle->commands.placing)return Push(Button::Cancel);
    if(Click||Right)
    {
        if(Desk.Hover!=Skill::None)
        {
            if(Right){Skill Row=Desk.Hover;Pause(true,false);Desk.Rebind=Row;return true;}
            Desk.MouseSlot=Desk.Hover;return Push(Button::SkillKey,Desk.Hover,true);
        }
        if(Desk.Over())return true;
        if(Right)return true;
        Desk.EnemyOrder=!Desk.MoveOnly&&Cursor.hover>0&&!Battle->commands.placing;
        Desk.GroundOrder=!Desk.EnemyOrder&&!Battle->commands.placing;
        return Push(Button::Left);
    }
    if(Name==EKeys::Enter&&Setup){Setup=0;return true;}
    if(Name==EKeys::W||Name==EKeys::A||Name==EKeys::S||Name==EKeys::D){Setup=0;return true;}
    if(Name==EKeys::SpaceBar)return Push(Button::JumpKey);
    if(Name==EKeys::Tab)return Push(Button::Cycle);
    const Skill Slot=Desk.Match(Name);
    if(Slot!=Skill::None)return Push(Button::SkillKey,Slot);
    return false;
}
bool ADEPracticeMode::Key(FKey ButtonName,EInputEvent Event)
{
    if(!Live||Trial.Active())return false;
    if(Event==IE_Released)
    {
        Held.Remove(ButtonName);
        if(ButtonName==EKeys::LeftMouseButton){Desk.MouseSlot=Skill::None;Desk.EnemyOrder=Desk.GroundOrder=false;}
        return false;
    }
    if(Event!=IE_Pressed&&Event!=IE_DoubleClick)return false;
    Viewport(0);
    const bool HadMenu=Desk.Busy();
    if(!HadMenu&&ButtonName!=EKeys::MouseScrollDown&&ButtonName!=EKeys::MouseScrollUp)Held.Add(ButtonName);
    return Press(ButtonName);
}
