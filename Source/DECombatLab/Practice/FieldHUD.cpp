#include "Practice/Herald.h"
#include "Ground/Readout.h"
namespace DEPanel
{
void FHerald::Surface()
{
    if(M.Reviewing()&&M.Viewer.Clean)return;
    if(M.Tint>.01f||M.Shade>.01f||H.life<71)
    {
        float Wound=H.live()?(1-Ease(0,72,float(H.life)))*(.327f+.076f*std::sin(B.clock*5.3f)):0;
        float A=FMath::Max(M.Tint*.52f,Wound);
        const Ink Cast=M.Shade>A?Ink(.057f,.69f,.574f):Ink(.695f,.017f,.012f);
        A=FMath::Max(A,M.Shade*.39f);
        for(int I=0;I<9;I++)
        {
            float R=I*15.f;
            Ink Edge=Fade(Cast,A*.18f*(1-Ease(0,9,float(I))));
            Color({0,0,R,L.H},Edge);Color({L.W-R,0,R,L.H},Edge);
            Color({0,0,L.W,R*.56f},Edge);Color({0,L.H-R*.56f,L.W,R*.56f},Edge);
        }
    }
    if(M.Rehearsing())
    {
        Enemies();
        if(H.live()){Ribbon();Status();}
        const bool Done=M.Viewer.Complete;
        if(Done||M.Viewer.Waiting)
        {
            FString Message=M.Viewer.Waiting?TEXT("Move, jump or use a skill to try again"):
                H.live()?FString::Printf(TEXT("Survived the exchange   ·   %d HP"),H.life):TEXT("The blow found you");
            const float Y=L.H-254;
            Plate(Trim::Plaque,At(L.CX,Y,638,61));
            Middle(Message,Y,25,Sun,569,false);
            Middle(TEXT("Practice only     ·     Enter  Retry      Esc  Replay      R  New fight"),Y+53,20,Parchment);
        }
        else
        {
            float Remaining=(M.History.contact()+Pulse::Hz-B.tick)*Pulse::Step;
            Plate(Trim::Plaque,At(184,64,259,52));
            Words(FString::Printf(TEXT("Practice     %.1f s"),Remaining),184,63,22,Sun);
        }
        return;
    }
    if(M.Reviewing())
    {
        if(!M.Viewer.Angle)Enemies();
        Lesson();
        return;
    }
    if(!D.Busy())
    {
        if(B.finale.running())
        {
            End();
            return;
        }
        Enemies();
        Compass(false);
        if(H.live())
        {
            Ribbon();Status();
            if(D.Hover!=Skill::None&&D.Delay>.24f)Tooltip(D.Hover);
        }
        if(B.outcome())End();
        if(D.Toast>0)
        {
            float A=Ease(0,.27f,D.Toast);
            Plate(Trim::Plaque,At(207,53,290,46),Fade(White,A));
            Words(D.Message,207,53,22,Fade(Sun,A));
        }
    }
    else if(D.Atlas)Compass(true);
    else Settings();
    if(D.DisplayStats)
    {
        const FString Rate=FString::Printf(TEXT("%.0f fps"),M.RealFPS);
        Color({11,10,85,29},Fade(Black,.64f));Words(Rate,53,23,17,Silver);
    }
}
void FHerald::Enemies()
{
    int Id=B.commands.focus;
    if(!D.Over()&&B.targetable(M.Cursor.hover))Id=M.Cursor.hover;
    const auto& Lens=M.CameraRig.display;
    Clarity Labels(Lens,L.CX,L.CY,H.at());
    for(int I=Hounds;I<Actors;I++)
    {
        const auto& F=B.bodies[I];
        if(!F.live())continue;
        bool Mark=Id==I;
        const auto Label=Labels.above(F.at(),F.dir(),F.wolf(),Mark,F.stun>.01f);
        if(!Label.visible)continue;
        const float X=Label.mark.x,Y=Label.mark.y,W=Label.width,A=Label.alpha;
        if(F.stun>.01f)
            Words(FString::Printf(TEXT("Stunned   %.1f"),F.stun),X,Y-19,16,Fade(Sun,A));
        FPane Base=At(X,Y,W,Mark?8.f:6.f);
        Color(Base.In(-2),Fade(Black,.82f*A));
        if(Mark)Color(Base.In(-1),Fade(Gold,A));
        Color(Base,Ink(.042f,.007f,.004f,A));
        auto Fill=Base.In(.8f);
        Fill.W*=float(F.life)/F.maximum;Plate(Trim::Garnet,Fill,Fade(White,A));
        if(Mark)Plate(Trim::Pointer,At(X+W*.5f+10,Y,14,14),Fade(Sun,A),-90);
    }
    if(K.exists&&(K.live()||B.scene==Stage::Lost))
    {
        const float Center=M.Threat.center(L.CX);
        const float Card=M.Threat.scale(L.CX);
        auto Caption=[&](const FString& Line,float Y,float Height,Ink Tint,bool Title=true)
        {
            Words(Line,Center,Y,Height,Tint,Title,true);
        };
        FPane Face=At(Center,8+51*Card,656*Card,102*Card);
        Plate(Trim::Adversary,Face);
        const float Ratio=float(K.life)/K.maximum;
        FPane Red=At(Center,Face.Y+.72f*Face.H,Face.W*.732f,Face.H*.244f);
        Red.W*=Ratio;Plate(Trim::Garnet,Red);
        if(K.giant)
        {
            for(float Mark:{.35f,.70f})
            {
                float X=Face.X+Face.W*(.134f+Mark*.732f);
                Color({X,Red.Y,1.65f,Red.H},Fade(Gold,.76f));
            }
        }
        Caption(K.busy(Action::HartUnseal)?TEXT("The Second Oath"):K.wings?TEXT("Briar Warden   ·   Winged"):K.giant?TEXT("Briar Warden   II"):TEXT("Briar Warden"),Face.Y+40*Card,29*Card,Sun);
        Caption(FString::Printf(TEXT("%d   /   %d"),K.life,K.maximum),Face.Y+73*Card,17*Card,White,false);
        if(K.stun>.01f)
        {
            Caption(FString::Printf(TEXT("Stunned   %.1f"),K.stun),29+102*Card,22,Sun);
        }
        else if(K.busy()&&!K.busy(Action::HartUnseal))
        {
            const auto A=K.act.action;
            const auto& T=B.book.time(A);
            bool Special=!Ordinary(A)||A==Action::HartLowSweep||A==Action::HartStomp||A==Action::HartHartCharge;
            if(Special&&K.act.clock<T.shut)
            {
                const bool Open=K.act.clock>=T.open;
                const float Phase=Open?1-Ramp(T.open,T.shut,K.act.clock):Ramp(0,T.open,K.act.clock);
                Plate(Trim::Plaque,At(Center,28+102*Card,294,41));
                Caption(UTF8_TO_TCHAR(Describe(A).title),27+102*Card,22,B.interruptible(K)?Sun:Parchment);
                Plate(Open?Trim::Garnet:Trim::Amber,{Center-118,46+102*Card,236*Phase,4});
            }
        }
    }
    if(B.scene==Stage::Silence)
    {
        float A=Ease(.02f,.37f,B.phase)*(1-Ease(1.2f,1.6f,B.phase));
        Middle(TEXT("The Warden approaches"),153,36,Fade(Sun,A));
    }
    if(B.scene==Stage::Pack&&!M.Setup&&B.phase<2.72f)
    {
        float A=Ease(.14f,.49f,B.phase)*(1-Ease(1.8f,2.66f,B.phase));
        Middle(TEXT("The Greywatch"),81,33,Fade(Sun,A));
    }
}
void FHerald::Ribbon()
{
    for(int I=1;I<FDesk::Count;I++)
    {
        auto S=Skill(I);
        const bool Hold=H.busy()&&Slot(H.act.action)==S;
        bool Queued=B.commands.pending.skill==S;
        bool Over=D.Hover==S;
        bool Armed=Hold||Queued||(B.commands.placing&&S==Skill::HeroicLeap)||(S==Skill::BattleFrenzy&&B.fever>0);
        float TimeLeft=B.commands.remaining(S);
        const bool Cold=TimeLeft>.025f&&!Hold;
        auto SlotBox=L.Slot[I];
        auto R=At(SlotBox.CX(),SlotBox.Y+36-(Hold?3.f:0),74,74);
        Color(R.In(5),Black);
        Stamp(HUD.Emblems[I],R.In(4),Cold?Ink(.65f,.65f,.71f):White);
        if(Cold)
        {
            // Sweep clockwise from twelve without covering the key label.
            Arc(HUD.Temper,R.In(3),{.5f,.522f,0,0},B.commands.fraction(S),Fade(Ink(.10f,.117f,.12f),.83f));
            Words(Time(TimeLeft),R.CX(),R.CY()-1,27,White,true);
        }
        Plate(Armed||Over?Trim::SocketLit:Trim::Socket,R,Cold&&!Over?Ink(.57f,.61f,.73f):Queued?Blue:White);
        Plate(Trim::Key,At(R.CX(),SlotBox.Y+71,42,26));
        Words(D.Names[I],R.CX(),SlotBox.Y+70,18,Over||Armed?Blue:Sun);
    }
    auto R=L.Lower;
    Plate(Trim::Vital,R);
    auto Fill=At(R.CX(),R.CY(),R.W*.876f,R.H*.56f);
    Fill.W*=float(H.life)/H.maximum;
    Plate(Trim::Garnet,Fill);
    Middle(FString::Printf(TEXT("%d   /   %d"),H.life,H.maximum),R.CY()-1,20,Parchment,0,false);
    auto Add=[&](int Cell,Skill S,float Left,const FString& Caption,Ink InkColor)
    {
        float X=Cell==0?R.X-122:R.X+R.W+122;
        Plate(Trim::Plaque,At(X,R.CY(),231,40));
        if(S!=Skill::None)Stamp(HUD.Emblems[int(S)],At(X-81,R.CY(),28,28));
        Words(FString::Printf(TEXT("%s   %.1f"),*Caption,Left),X+(S==Skill::None?0:15),R.CY()-1,19,InkColor,false,true,176);
    };
    if(H.blocking())Words(TEXT("Braced"),R.X-83,R.CY(),20,Blue,true);
    if(H.storm())Add(1,Skill::Bladestorm,FMath::Max(0.f,10-H.act.clock),TEXT("Bladestorm"),Sun);
    else if(B.fever>0)Add(1,Skill::BattleFrenzy,B.fever,TEXT("Frenzy"),Sun);
}
void FHerald::Status()
{
    if(M.Setup)
    {
        float A=Ease(.12f,.63f,M.Splash);
        Plate(Trim::Plaque,At(L.CX,70,623,71),Fade(White,A));
        Middle(TEXT("Move or attack to begin"),70,30,Fade(Sun,A));
        Middle(TEXT("W A S D   /   Click to move       Space   Jump       Esc   Settings"),133,22,Fade(Parchment,A),0,false);
        return;
    }
    float Y=L.H-190;
    if(B.commands.placing)
    {
        auto Valid=M.Cursor.clear?B.landing(M.Cursor.point):Denied::Invalid;
        const FString HowTo=D.Names[int(Skill::HeroicLeap)]+TEXT("   or   Left click     ·     Right click cancels");
        const FString Message=Valid==Denied::Free?HowTo:UTF8_TO_TCHAR(Explain(Valid));
        Plate(Trim::Plaque,At(L.CX,Y,456,41));
        Middle(Message,Y,20,Valid==Denied::Free?Blue:Danger,399,false);
    }
    else if(H.stun>.01f)Middle(FString::Printf(TEXT("Stunned    %.1f"),H.stun),Y,23,Sun);
    else if(B.commands.explainTime>0)
    {
        float Opacity=Ease(0,.14f,B.commands.explainTime);
        Middle(UTF8_TO_TCHAR(Explain(B.commands.note)),Y,21,Fade(Parchment,Opacity),0,false);
    }
    if(B.scene==Stage::Study)
    {
        Plate(Trim::Plaque,{29,30,325,51});
        Words(TEXT("R   ·   Challenge the Warden"),191,55,22,Sun);
    }
}
void FHerald::End()
{
    if(B.finale.running())
    {
        const auto& Last=B.finale;
        if(!Last.offering())return;
        const FPane Box=L.Finisher();
        const float T=Last.clock-LastWord::Ready;
        const float Light=Ease(0,.113f,T);
        const float Pulse=.5f+.5f*std::sin(T*5.32f);
        Plate(Trim::Button,Box,Fade(L.Over(Box)?Gold:White,Light));
        const FString Key=D.Names[int(Skill::Executioner)];
        const float Mid=Box.CY()-4;
        Plate(Trim::Key,At(Box.X+73,Mid,72,39),Fade(Sun,Light));
        Words(Key,Box.X+73,Mid,23,Fade(White,Light),false,true,58);
        Words(TEXT("Finish the Warden"),Box.CX()+36,Mid,25,Fade(Sun,Light),true,true,221);
        const FPane Line={Box.X+38,Box.Y+Box.H-19,Box.W-76,4};
        Color(Line,Fade(Black,Light));
        const float Len=Line.W*Last.progress();
        Plate(Trim::Garnet,{Line.X,Line.Y,Len,Line.H},Fade(White,Light));
        Plate(Trim::Star,At(Line.X+Len,Line.CY(),18+3*Pulse,18+3*Pulse),Fade(Gold,Light),T*67);
        return;
    }
    float Since=B.phase;
    float A=Ease(.39f,1.1f,Since);
    bool Won=B.scene==Stage::Won;
    if(!Won)
    {
        Middle(B.scene==Stage::Draw?TEXT("Last exchange"):TEXT("You fell"),L.H-171,39,Fade(Sun,A));
    }
    else
    {
        float Shine=Ease(.255f,1.06f,Since)*(1-Ease(4.1f,5.81f,Since));
        if(Shine>.004f)
        {
            Plate(Trim::Star,At(L.CX,115,144,144),Fade(White,Shine),Since*5.3f);
            Middle(TEXT("Level up"),214,52,Fade(Sun,Shine));
            Middle(TEXT("Briar Warden defeated"),265,24,Fade(Parchment,Shine));
        }
        A=Ease(5.f,6.2f,Since);
    }
    if(A>0)
    {
        const float Y=Won?74:L.H-105;
        Plate(Trim::Plaque,At(L.CX,Y,681,56),Fade(White,A));
        Middle(TEXT("R    Fight again        F2    Last exchange        F6    Free practice"),Y,23,Fade(Parchment,A),621,false);
    }
}
void FHerald::Tooltip(Skill Which)
{
    const auto R=L.Slot[int(Which)];
    FPane Box=At(Clamp(R.CX(),222,L.W-222),L.H-297,427,185);
    Frame(Box);
    const auto& Info=Card(Which);
    Stamp(HUD.Emblems[int(Which)],{Box.X+20,Box.Y+19,46,46});
    Words(UTF8_TO_TCHAR(Info.title),Box.X+82,Box.Y+39,25,Sun,true,false,312);
    Copy(UTF8_TO_TCHAR(Info.detail),{Box.X+22,Box.Y+78,389,63},20,Parchment);
    float Cd=B.book.cooldown(Which);
    FString Hint=Cd>0?FString::Printf(TEXT("%.0f s cooldown"),Cd):TEXT("No cooldown");
    Words(Hint,Box.X+23,Box.Y+157,18,Blue,false,false);
    Words(TEXT("Right click to rebind"),Box.X+309,Box.Y+157,17,Silver);
}
}
