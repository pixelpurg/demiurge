#include "Practice/DEPracticeMode.h"
#include "Ground/DEContactShade.h"
#include "Ground/Framing.h"
#include "Ground/DEElderGate.h"
#include "Studio/SurfaceCheck.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CoreDelegates.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/App.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

using namespace Demi;

ADEPracticeMode::ADEPracticeMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PrimaryActorTick.TickGroup=TG_PrePhysics;
    DefaultPawnClass=nullptr;
    PlayerControllerClass=ADEFieldController::StaticClass();
    HUDClass=ADEFieldHUD::StaticClass();
}
void ADEPracticeMode::BeginPlay()
{
    Super::BeginPlay();
    if(GEngine)GEngine->bEnableOnScreenDebugMessages=false;
    if(!Prepare())
    {
        UE_LOG(LogTemp,Error,TEXT("DMLAB FAIL could not initialise the clearing at step %d"),Setup);
        if(GetWorld()->WorldType!=EWorldType::PIE)FPlatformMisc::RequestExitWithStatus(false,10);
        return;
    }
    if(Trial.Active()&&!Trial.Kinematic&&!Trial.LiveClock)
    {
        FApp::SetUseFixedTimeStep(true);
        FApp::SetFixedDeltaTime(Trial.Pace/double(Pulse::Hz));
    }
    Quiet=Trial.Active()||FParse::Param(FCommandLine::Get(),TEXT("Unattended"));
    Desk.Reset();
    if(!Quiet)
    {
        Sleep=FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&ADEPracticeMode::FocusLoss);
        Desk.Read();
    }
    int32 Quality=Desk.Quality,Zoom=Desk.Wheel;
    FParse::Value(FCommandLine::Get(),TEXT("DEQuality="),Quality);
    FParse::Value(FCommandLine::Get(),TEXT("DEZoom="),Zoom);
    Desk.Quality=FMath::Clamp(Quality,0,2);
    Desk.Wheel=FMath::Clamp(Zoom,-1,1);
    Preset();
    FInputModeGameAndUI Input;
    Input.SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Driver->SetShowMouseCursor(!Quiet);
    Driver->SetInputMode(Input);
    Live=true;
    Start(!FParse::Param(FCommandLine::Get(),TEXT("DEExplore")));
    if(Trial.KeyProbe)
    {
        const bool OK=CheckControls();
        Live=false;
        if(OK)
        {
            UE_LOG(LogTemp,Display,TEXT("DMLAB PASS Practice controls"));
            FPlatformMisc::RequestExit(false);
        }
        else
        {
            UE_LOG(LogTemp,Error,TEXT("DMLAB FAIL Practice controls"));
            FPlatformMisc::RequestExitWithStatus(false,16);
        }
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("DMLAB PLAY live rig 107 active clips, %d actors, 13 skills, %d Hz. Study %d."),Models.Num(),Pulse::Hz,Trial.Pace);
}
bool ADEPracticeMode::Prepare()
{
    Setup=1;
    auto* World=GetWorld();
    Driver=Cast<ADEFieldController>(World->GetFirstPlayerController());
    if(!Driver||!Trial.Parse()||!Files.Open())return false;
    Battle=MakeUnique<Fight>(Files.edges,Files.clearing);
    if(!Battle->valid)return false;
    Setup=2;
    CastList=NewObject<UDELibrary>(this);
    if(!CastList->LoadCast())return false;
    // Keep the retired row in the editor catalog and the binary action IDs.
    // A live encounter has no reason to load that animation.
    for(const auto& Take:Catalog)
        if(std::strcmp(Take.action,"HartVenom")!=0&&!CastList->Load(&Take))return false;
    Setup=3;
    for(int I=0;I<Actors;I++)
    {
        const auto KindOf=I==Hero?EDEFigure::Traveler:I>=Hounds&&I<Guests?EDEFigure::Greywatch:EDEFigure::Warden;
        auto* Model=World->SpawnActor<ADEPerformer>();
        if(!Model||!Model->Bind(CastList,KindOf,this))return false;
        Model->Wake(false);
        Models.Add(Model);
    }
    Setup=4;
    Garden=World->SpawnActor<ADEElderGate>();
    if(!Garden||!Garden->Sow(Files.clearing))return false;
    if(!FParse::Param(FCommandLine::Get(),TEXT("DENoContact")))
    {
        auto* Shadows=World->SpawnActor<ADEContactShade>();
        if(!Shadows||!Shadows->Prepare(*this))return false;
    }
    if(!Light.Create(World,false))return false;
    Eye=World->SpawnActor<ADEFieldEye>();
    if(!Eye)return false;
    Light.Camera(Eye,false);
    if(!FParse::Param(FCommandLine::Get(),TEXT("DENoSilhouette")))
    {
        auto* Occlusion=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Elder/Materials/M_Firefly"));
        if(!Occlusion)return false;
        Models[Hero]->Body->SetRenderCustomDepth(true);
        Models[Hero]->Prop->SetRenderCustomDepth(true);
        Eye->GetCameraComponent()->AddOrUpdateBlendable(Occlusion);
    }
    Eye->GetCameraComponent()->bConstrainAspectRatio=false;
    Driver->bAutoManageActiveCameraTarget=false;
    Driver->SetViewTarget(Eye);
    Setup=5;
    Palette=World->SpawnActor<ADELightPaint>();
    if(!Palette||!Palette->Prepare())return false;
    Paint.Lights.Attach(Palette);
    auto* Hud=Cast<ADEFieldHUD>(Driver->GetHUD());
    if(!Hud||!Hud->Acquire())return false;
    Setup=6;
    Mixer=World->SpawnActor<ADEAmbience>();
    if(!Mixer||!Mixer->Open())return false;
#if WITH_EDITOR
    FAssetCompilingManager::Get().FinishAllCompilation();
    if(!DEStudio::CheckSurfaces(World))return false;
#endif
    return true;
}
void ADEPracticeMode::Start(bool Pack)
{
    LastImpulse=-1;
    if(!Live)return;
    if(Reviewing())LeaveReview();
    History.clear();
    ScreenTake.Clear();
    Desk.Menu=Desk.Atlas=false;
    Released();
    Heart={};
    Held.Reset();
    Paint.Reset();
    Score.Reset(Mixer);
    for(auto& Pose:Poses)Pose.Stamp=-1;
    Seed=Trial.Active()?unsigned(Trial.Seed):FPlatformTime::Cycles()|1u;
    Battle->begin(Seed,Pack);
    Frames=0;Setup=0;Shade=0;Busy=0;Splash=0;Tint=0;
    Prior=Cursor={Battle->hero().at()+Battle->hero().dir()*3.75f,-1,true};
    // Give a player returning from the desktop the first move. No attack on a loading screen.
    Setup=Pack&&(!Trial.Active()||Trial.Welcome)?1:0;
    Look(0,true);
    Viewport(0);
    Animate(0,true);
    LastTime=FPlatformTime::Seconds();
    UE_LOG(LogTemp,Display,TEXT("DMLAB PLAY %s seed %u"),Pack?TEXT("greywatch"):TEXT("free movement"),Seed);
}
void ADEPracticeMode::EndPlay(const EEndPlayReason::Type Cause)
{
    if(Sleep.IsValid())FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(Sleep);
    Live=false;
    Super::EndPlay(Cause);
}
void ADEPracticeMode::FocusLoss()
{
    if(Reviewing()){Holding=true;if(Rehearsing())ReturnToTape();return;}
    if(Live&&!Quiet&&!Desk.Busy()&&!Battle->outcome()&&!Setup)Pause(true,false);
}
void ADEPracticeMode::Preset()
{
    Garden->Profile(Desk.Quality);
    if(GetWorld()->WorldType==EWorldType::PIE)return;
    auto Tune=[&](const TCHAR* Var,int Fast,int Mid,int Rich)
    {
        if(auto* C=IConsoleManager::Get().FindConsoleVariable(Var))
            C->Set(Desk.Quality==2?Rich:Desk.Quality==1?Mid:Fast,ECVF_SetByGameOverride);
    };
    // Distant canopy motion is only a fraction of a pixel per frame. Keep
    // skinned motion vectors active. The richest mode also tracks wind per vertex.
    Tune(TEXT("r.Velocity.EnableVertexDeformation"),0,0,2);
    Tune(TEXT("r.TSR.History.UpdateQuality"),1,2,3);
    Tune(TEXT("r.TSR.RejectionAntiAliasingQuality"),1,1,2);
    Tune(TEXT("r.ShadowQuality"),3,4,5);
    Tune(TEXT("r.Shadow.MaxResolution"),1152,1536,2048);
    Tune(TEXT("r.Shadow.MaxCSMResolution"),1408,2048,2688);
    Tune(TEXT("r.Shadow.CSM.MaxCascades"),2,2,4);
    Tune(TEXT("r.AmbientOcclusionLevels"),1,2,2);
    Tune(TEXT("r.BloomQuality"),3,4,5);
    Tune(TEXT("r.SSR.Quality"),0,1,2);
    Tune(TEXT("r.ScreenPercentage"),81,94,100);
    Tune(TEXT("r.MaxAnisotropy"),4,8,16);
    Tune(TEXT("r.VolumetricFog"),0,1,1);
    Tune(TEXT("r.VolumetricFog.GridPixelSize"),16,12,8);
    Tune(TEXT("r.VolumetricFog.GridSizeZ"),32,64,96);
}
void ADEPracticeMode::Look(float Delta,bool Reset)
{
    if(Reviewing()&&Viewer.Angle){ReviewView(Delta,Reset);return;}
    const Fighter& H=Battle->hero();
    const Fighter& K=Battle->king();
    const auto& UI=Desk.Layout;
    ShotDirection S;
    S.subject=H.at()-Up*H.lift;
    S.travel=H.velocity.flat();
    S.opponent=K.at()-Up*K.lift;
    S.aspect=UI.W/UI.H;
    FrameOpponent(S,K,Battle->rites.clock);
    S.wheel=Reviewing()?Viewer.LocalWheel:Desk.Wheel;S.seconds=Delta;
    // In the opening beat the two rear wolves need room above the skill ribbon.
    // Let the same critically damped aim return to the player as they close.
    if(Battle->scene==Stage::Pack)S.watch=1.f-Ease(.21f,2.62f,Battle->phase);
    S.reset=Reset;S.still=Desk.Busy();
    Lens View=CameraRig.step(S);
    FrameDive(View,S,K);
    FrameLastWord(View,*Battle,Desk.Shake);
    CameraRig.display=View;
    DEPlay::FScreenTake::Frame Sample;
    if(Reviewing()&&!Rehearsing()&&!Viewer.Reframe&&ScreenTake.Read(Battle->tick,Sample)&&
       FMath::Abs(Sample.View.aspect-S.aspect)<.005f)CameraRig.display=View=Sample.View;
    const bool Retreat=(K.busy(Action::HartStormRift)||K.busy(Action::HartBeamLeap))&&K.act.clock<Rule::Plant;
    const V Brows=Up*(K.root.size*1.936f);
    const V Rise=K.act.goal+Brows+Up*(Rule::RetreatRise*.62f);
    Threat.frame(Delta,UI.CX,UI.CY,View.project(K.at()+Brows),View.project(Rise),
                 Retreat,K.giant&&K.live(),Reset);
    Eye->SetActorLocationAndRotation(DEStudio::Cm(View.eye()),FRotator(-View.pitch,View.front.yaw()*(180.f/Pi),0));
    Eye->GetCameraComponent()->SetFieldOfView(View.field());
    // Retain shadow colours in daylight and let a brief hot edge stand out
    // without changing the world lighting or grading the recorded video.
    float Arch=0,Turn=0,Drop=0;
    if(H.busy(Action::HeroExecutioner))
        Arch=Ease(.076f,.373f,H.act.clock)*(1-Ease(.493f,.827f,H.act.clock));
    if(H.storm())
        Turn=Ease(.024f,.429f,H.act.clock)*(1-Ease(9.47f,9.97f,H.act.clock));
    else if(H.wake.size()&&H.wake[H.wake.size()-1].move==Action::HeroBladestorm)
        Turn=.65f*(1-Ease(0,.227f,H.wake[H.wake.size()-1].age));
    if(K.busy(Action::HartNightfall))
        Drop=Ease(.14f,.97f,K.act.clock)*(1-Ease(2.545f,3.615f,K.act.clock));
    float Accent=0;
    if(K.busy(Action::HartJudgement))
        Accent=.564f*Ease(1.36f,1.68f,K.act.clock)*(1-Ease(7.37f,7.84f,K.act.clock));
    else if(K.busy(Action::HartStormRift))
        Accent=.391f*Ease(1.35f,1.743f,K.act.clock)*(1-Ease(1.812f,2.136f,K.act.clock));
    else if(K.busy(Action::HartUnseal))
        Accent=.461f*Ease(.118f,.539f,K.act.clock)*(1-Ease(.73f,1.422f,K.act.clock));
    if(Battle->finale.running()&&Battle->finale.chosen())
    {
        const float T=Battle->finale.action();
        Accent=.639f*Ease(.76f,1.32f,T)*(1-Ease(1.461f,1.98f,T));
    }
    const float Beam=FMath::Max(Accent,FMath::Max3(Arch*.72f,Turn*.62f,Drop));
    auto& Grade=Eye->GetCameraComponent()->PostProcessSettings;
    Grade.AutoExposureBias=Light.Exposure()-.413f*Beam;
    Grade.BloomIntensity=.318f-.139f*Beam;
    Grade.VignetteIntensity=.377f+.245f*Beam;
    Grade.ColorGainShadows=Light.Shade(Beam);
    Grade.ColorContrast=FVector4(1.,1.,1.,1.056+.052*Beam);
    if(Reset||Driver->GetViewTarget()!=Eye)Driver->SetViewTarget(Eye);
}
void ADEPracticeMode::Events()
{
    for(const auto& N:Battle->events)
    {
        Paint.Receive(*Battle,N);
        if(!Reviewing()||Rehearsing())
        {
            Score.Play(Mixer,*Battle,N);
            if(Trial.Active()&&!Reviewing())Trial.Record.record(N);
        }
        if(N.what==Signal::Contact||N.what==Signal::Deflect)
        {
            const bool Me=N.to==Hero;
            const bool Reply=(N.detail&Linked)!=0;
            const bool Heavy=N.move==Action::HeroExecutioner||N.move==Action::HeroHeroicLeap||
                N.move==Action::HeroReapingCircle||N.move==Action::HeroCharge;
            // A cleave can contact four wolves. One blow gets one accent.
            // A held spin and a light tap keep the world still.
            if(Desk.Shake&&N.move!=Action::HeroBladestorm&&N.take!=LastImpulse&&
                (Reply||Heavy||(Me&&(N.number>=30||bool(N.detail&Solid)))))
            {
                float Weight=Reply?.52f:Me?.56f:N.move==Action::HeroExecutioner?.79f:.48f;
                CameraRig.impulse(N.velocity.sq()>.1f?N.velocity:N.normal,Weight);
                LastImpulse=N.take;
            }
            if(Me)Tint=FMath::Max(Tint,Sat(N.number/45.f+.17f));
        }
        if(Desk.Shake&&N.what==Signal::Burst&&N.move==Action::HartNightfall)
            CameraRig.impulse(N.normal,.65f);
        if(N.what==Signal::Cure)Shade=1;
        if(Desk.Shake&&N.what==Signal::Victory)CameraRig.impulse({1,-.3f,0},.87f);
        if(N.what==Signal::Stage&&!Reviewing())UE_LOG(LogTemp,Display,TEXT("DMLAB stage %d at %.3f life %d"),N.number,N.amount,Battle->hero().life);
    }
    Battle->clearEvents();
}
void ADEPracticeMode::Animate(float Delta,bool Reset)
{
    Look(Delta,Reset);
    const auto& H=Battle->hero();const auto& K=Battle->king();
    bool Dual=Reviewing()&&Viewer.Angle==1;
    V Crown=K.at()+Up*(K.root.size*(Dual?1.62f:1.29f));
    Garden->Sightline(H.at(),Crown,(K.live()||Dual||Battle->finale.running())&&Battle->gap(King)<15,Reset?0:Delta,Battle->clock);
    DEPlay::FScreenTake::Frame Sample;
    bool HasFace=Reviewing()&&!Rehearsing()&&ScreenTake.Read(Battle->tick,Sample);
    static const bool SourceSkin=FParse::Param(FCommandLine::Get(),TEXT("DEFullBodies"));
    const auto& LensNow=CameraRig.display;
    const bool Inspection=Reviewing()&&Viewer.Angle>0;
    const int Distance=Reviewing()?Viewer.LocalWheel:Desk.Wheel;
    const bool AllowField=!Inspection&&!SourceSkin&&Desk.Quality<2;
    const float Pixels=Desk.Layout.H*Desk.Layout.S*.5f;
    for(int I=0;I<Actors;++I)
    {
        // Decide from screen coverage, not metres alone. The same body can occupy
        // 90 pixels on the far lens or most of a portrait in the replay deck.
        const auto& BodyState=Battle->bodies[I];
        auto* Skin=Models[I]->Body.Get();
        if(BodyState.exists&&Skin&&Skin->GetNumLODs()>1)
        {
            const V Bottom=BodyState.at();
            const float Height=BodyState.wolf()?1.26f:1.96f*BodyState.root.size;
            float Size=Pixels*FMath::Abs(LensNow.project(Bottom+Up*Height).y-LensNow.project(Bottom).y);
            const bool Echo=BodyState.echo();
            const bool Far=Distance>0||Echo||Desk.Quality==0;
            const bool Was=Skin->GetForcedLOD()==2;
            const float Limit=BodyState.giant?342.f:BodyState.wolf()?118.f:159.f;
            const int Requested=AllowField&&Far&&Size<Limit*(Was?1.126f:1.f)?2:1;
            if(Skin->GetForcedLOD()!=Requested)Skin->SetForcedLOD(Requested);
        }
        Poses[I].Apply(*Battle,I,Files,CastList,Models[I],Delta,I==Hero&&HasFace?&Sample.Face:nullptr);
    }
    if(K.exists)
    {
        const bool Visible=K.giant&&H.live()&&!Inspection&&(K.live()||
            (Battle->finale.running()&&Battle->finale.action()<.712f))&&Battle->gap(King)<10.f;
        const FVector Anchor=Visible?DEStudio::Cm(H.at()):FVector::ZeroVector;
        Models[King]->Body->SetCustomPrimitiveDataVector4(0,FVector4(Anchor,Visible?1.:0.));
    }
    if(Models[King]->Pinions->IsVisible())
    {
        static const bool KeepSolid=FParse::Param(FCommandLine::Get(),TEXT("DESolidWings"));
        const bool Inside=H.live()&&(!Reviewing()||!Viewer.Angle)&&!KeepSolid;
        static const FName Ward(TEXT("Ward"));
        Models[King]->Pinions->SetVectorParameterValueOnMaterials(Ward,Inside?DEStudio::Cm(H.at()):FVector(0,0,-100000));
    }
    if(!Reviewing()&&Battle->tick<=History.end())
        ScreenTake.Record(Battle->tick,Models[Hero]->Expression,CameraRig.display);
    Palette->Begin(Eye->GetActorLocation(),Eye->GetActorRotation(),Battle->clock);
    if(Battle->finale.running()&&Battle->finale.chosen())
    {
        Paint.HookHand=DEStudio::Meters(Models[Hero]->Palm(false));
        const auto Rack=Models[King]->Body->GetSocketTransform(TEXT("Helm"));
        Paint.Antler=DEStudio::Meters(Rack.TransformPosition(FVector(-14,0,32)));
    }
    if(Reviewing()&&Viewer.Angle==2)Paint.Lights.Apply();
    else Paint.Draw(*Battle,*Palette,Cursor,Desk.Quality);
    Paint.Faces=Palette->End();
    Score.Music=Desk.Music;
    Score.Effects=Desk.Sound;
    const bool Viewing=Reviewing()&&!Rehearsing();
    Score.Tick(Viewing?*Result:*Battle,Mixer,Delta,Desk.Busy()||Viewing);
}
void ADEPracticeMode::PlayerStep(float Seconds)
{
    if(Desk.Busy()||Setup||Reviewing())return;
    Actions();
    Battle->feed(Keys);
    Keys.count=0;
    Heart.walk(Seconds,[&](float){History.live(*Battle);});
}
void ADEPracticeMode::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if(!Live)return;
    double Now=FPlatformTime::Seconds();
    float Dt=float(Now-LastTime);LastTime=Now;
    ++Frames;
    if(Dt>.00001f&&Dt<1.f)RealFPS=FMath::Lerp(RealFPS,1.f/Dt,FMath::Min(.3f,Dt*4));
    float D=Clamp(Seconds,0,.13f);
    Splash+=D;
    Viewport(D);
    if(Reviewing())
    {
        ReviewStep(D);
        if(Trial.Active())Trial.Review(*this);
        return;
    }
    const int Old=Battle->tick;
    if(Trial.Active())
    {
        int Count=Trial.Steps(*Battle);
        if(Count>0&&Trial.Welcome)Setup=0;
        // Reuse the interactive accumulator for real-time traces. A scheduled photo may cut a frame short.
        if(Trial.LiveClock&&Count>0&&Old>=Trial.First)Count=FMath::Min(Count,Heart.walk(Seconds,[](float){}));
        for(int I=0;I<Count;I++)
        {
            FrameInput Control=Trial.Pilot.control(*Battle);
            if(Trial.FinishAt>=0&&Battle->finale.offering()&&Battle->finale.clock>=Trial.FinishAt)
            {
                // Send a single actual key edge through the bound skill path.
                Press(Desk.Bindings[int(Skill::Executioner)]);
                for(int J=0;J<Keys.count;++J)
                {
                    const auto& Edge=Keys.edge[J];
                    Control.add(Edge.key,Edge.skill,Edge.aim,Edge.keycap);
                }
                Keys.clear();Trial.FinishAt=-1;
            }
            Battle->feed(Control);
            Cursor=Control.held.aim;
            History.live(*Battle);
        }
    }
    else PlayerStep(Seconds);
    const float Advance=(Battle->tick-Old)*Pulse::Step;
    Events();
    Tint*=std::exp(-Advance*5.6f);Shade*=std::exp(-Advance*4.3f);
    Animate(Setup?D:FMath::Min(Advance,.17f),false);
    if(Trial.Active())Trial.Review(*this);
}
