#include "Practice/Trial.h"
#include "Practice/ViewportStream.h"
#include "Practice/DEPracticeMode.h"
#include "Engine/GameViewportClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "UnrealClient.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace DEPlay
{
static int ToTick(float Seconds){return FMath::Max(0,FMath::RoundToInt(Seconds*Demi::Pulse::Hz));}
bool FTrial::Parse()
{
    const auto* Cmd=FCommandLine::Get();
    KeyProbe=FParse::Param(Cmd,TEXT("DEKeys"))&&FParse::Param(Cmd,TEXT("Unattended"));
    if(KeyProbe||!FParse::Value(Cmd,TEXT("DEReview="),Pace))return true;
    LiveClock=FParse::Param(Cmd,TEXT("DERealtime"));
    Pace=LiveClock?30:FMath::Clamp(Pace,1,48);
    FParse::Value(Cmd,TEXT("DESeed="),Seed);
    FParse::Value(Cmd,TEXT("DEStyle="),Mode);
    FParse::Value(Cmd,TEXT("DEFinishAt="),FinishAt);
    FParse::Value(Cmd,TEXT("DEWait="),Lead);
    Mode=FMath::Clamp(Mode,0,7);
    Kinematic=FParse::Param(Cmd,TEXT("DEKinematic"));
    MeasureContact=!Kinematic&&FParse::Param(Cmd,TEXT("DEAssess"));
    MeasurePads=MeasureContact&&FParse::Param(Cmd,TEXT("DEPadSurvey"));
#if WITH_EDITOR
    ArmReport=MeasureContact&&FParse::Param(Cmd,TEXT("DEArmFit"));
    Tailor=MeasureContact&&FParse::Param(Cmd,TEXT("DETailor"));
    if(Tailor||ArmReport)Fitting=TEXT("tick,actor,move,bone,xx,yx,zx,tx,xy,yy,zy,ty,xz,yz,zz,tz\n");
#endif
    if(MeasurePads)Pads=TEXT("tick,id,paw,gait,move,phase,hurt,low,x,y,tx,ty,fang,tusk,pull\n");
    if(MeasureContact)Boots=TEXT("tick,actor,x,y,z,yaw,size,move,rest,hop,lift,lock,lx,ly,lh,ltx,lty,lth,lex,ley,leh,rx,ry,rh,rtx,rty,rth,rex,rey,reh\n");
    if(MeasureContact)Markers=TEXT("tick,actor,move,stop,mm_tip,mm_marker,mm_glove,mm_rear,grip_strength,prop_reach_cm,throw_socket_mm,throw_age_s,thrown,highest_ndc,bar_overlap_px,mask_ndc,player_feet_ndc,centered_overlap_px,mask_hud_px,plate_x,post_mm,spike_height_cm,cast_s\n");
    if(MeasureContact)Tracks=TEXT("tick,actor,x,y,z,yaw,gait,phase,move,rest,stop,flx,fly,flh,frx,fry,frh,hlx,hly,hlh,hrx,hry,hrh,mm_fang,mm_tusk\n");
    ShowMenu=FParse::Param(Cmd,TEXT("DEMenu"));
    Welcome=FParse::Param(Cmd,TEXT("DEWelcome"));
    ShowExchange=FParse::Param(Cmd,TEXT("DEExchange"));
    Lead=FMath::Clamp(Lead>0?Lead:Kinematic?2:24,1,300);
    Pilot.prepare(Demi::Rehearsal::Style(Mode));
    float Start=0,Duration=0,Interval=0;
    FParse::Value(Cmd,TEXT("DEFrom="),Start);
    FParse::Value(Cmd,TEXT("DEUntil="),Duration);
    FParse::Value(Cmd,TEXT("DECadence="),Interval);
    First=ToTick(Start);EndAt=ToTick(Duration);Stride=ToTick(Interval);
    if(First>240*120||EndAt>240*120||(EndAt&&EndAt<=First))return false;
    if(Stride&&(!EndAt||((EndAt-First)/Stride>1500)))return false;
    FString Batch=TEXT("Live"),Picks;
    FParse::Value(Cmd,TEXT("DEFolder="),Batch);
    for(TCHAR Ch:Batch)if(!FChar::IsAlnum(Ch)&&Ch!='-'&&Ch!='_')return false;
    if(Batch.Len()<1||Batch.Len()>48)return false;
    Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review")/Batch);
    if(!IFileManager::Get().MakeDirectory(*Folder,true))return false;
    if(!Kinematic)
    {
        if(FParse::Value(Cmd,TEXT("DEShots="),Picks))
        {
            TArray<FString> Shots;Picks.ParseIntoArray(Shots,TEXT("+"),true);
            for(const FString& Sample:Shots)Times.AddUnique(ToTick(FCString::Atof(*Sample)));
        }
        if(Stride>0)for(int I=First;I<=EndAt;I+=Stride)Times.AddUnique(I);
        Times.Sort();
#if WITH_EDITOR
        if(FParse::Param(Cmd,TEXT("DEPlayerView")))
        {
            float StartTime=0;
            if(!FParse::Param(Cmd,TEXT("Unattended"))||!FParse::Param(Cmd,TEXT("RenderOffscreen"))||
               !FParse::Value(Cmd,TEXT("DEPicture="),StartTime)||Pace!=2||LiveClock||Welcome||
               Times.Num()||ShowMenu||ShowExchange||EndAt<=ToTick(StartTime)||First>ToTick(StartTime))return false;
            // Optional editor-only shot list in absolute simulation ticks.
            // Inputs and contacts still run on every tick between shots.
            FString Sections;
            if(FParse::Value(Cmd,TEXT("DEWindows="),Sections))
            {
                TArray<FString> Entries;
                Sections.ParseIntoArray(Entries,TEXT("+"),false);
                if(Entries.IsEmpty()||Entries.Num()>64)return false;
                int Next=ToTick(StartTime);
                for(const auto& Part:Entries)
                {
                    FString L,R;
                    if(!Part.Split(TEXT("-"),&L,&R)||L.IsEmpty()||R.IsEmpty()||L.Len()>5||R.Len()>5)return false;
                    for(TCHAR Ch:L+R)if(!FChar::IsDigit(Ch))return false;
                    const int A=FCString::Atoi(*L),D=FCString::Atoi(*R);
                    if(A<Next||D<=A||D>EndAt||(A%2)||(D%2))return false;
                    for(int I=A;I<D;I+=2)Times.Add(I);
                    Next=D;
                }
                if(Next!=EndAt||Times[0]!=ToTick(StartTime))return false;
            }
            else for(int I=ToTick(StartTime);I<EndAt;I+=2)Times.Add(I);
            Recorder=MakeShared<FViewportStream>(Folder);
        }
#endif
    }
    Output=TEXT("tick,delta_ms,scene,life,warden,posture,cut,fx,foes,eye_x,eye_y,camera,hero_x,hero_y,hero_z,boss_x,boss_y,boss_z,game_ms,render_ms,gpu_ms,rhi_ms,draws,primitives,field_bodies,hero_detail,boss_detail\n");
    return true;
}
int FTrial::Steps(const Demi::Fight& Battle)
{
    ++Frame;
    if(Frame<=Lead||Complete||MenuFrame>=0)return 0;
    int Count=Battle.tick<First?FMath::Min(First-Battle.tick,48):Pace;
#if WITH_EDITOR
    // Settle the follow spring, cloth and temporal history for a full
    // second before resuming the 60 Hz viewport encoder.
    if(Recorder&&Measure<Times.Num()&&Battle.tick>=First&&Times[Measure]-Battle.tick>120)
        Count=FMath::Min(Times[Measure]-Battle.tick-120,36);
#endif
    if(Measure<Times.Num()&&Battle.tick<=Times[Measure])Count=FMath::Min(Count,Times[Measure]-Battle.tick);
    if(EndAt)Count=FMath::Min(Count,EndAt-Battle.tick);
    return FMath::Max(Count,0);
}
void FTrial::Review(ADEPracticeMode& M)
{
    if(Frame<Lead||Ready)return;
    double Now=FPlatformTime::Seconds();
    if(!Started)
    {
        Started=Checkpoint=Now;
        int32 W=0,Ht=0;M.Driver->GetViewportSize(W,Ht);
        auto Read=[](const TCHAR* Name)
        {
            auto* C=IConsoleManager::Get().FindConsoleVariable(Name);
            return C?C->GetFloat():-1.f;
        };
        UE_LOG(LogTemp,Display,TEXT("DMLAB viewport %d x %d, zoom %d, profile %d, scale %.2f, AA %.0f, cascades %.0f, shadow %.0f"),
            W,Ht,M.Desk.Wheel,M.Desk.Quality,Read(TEXT("r.ScreenPercentage")),Read(TEXT("r.AntiAliasingMethod")),
            Read(TEXT("r.Shadow.CSM.MaxCascades")),Read(TEXT("r.Shadow.MaxCSMResolution")));
    }
    const auto& B=*M.Battle;
    const auto& H=B.hero();const auto& K=B.king();
    const float Dt=float(Now-Checkpoint);
    Checkpoint=Now;
    if(!Kinematic&&!Queued.IsEmpty()&&!FScreenshotRequest::IsScreenshotRequested())
    {
        bool Valid=false;
#if WITH_EDITOR
        if(Recorder)Valid=Recorder->Good(Written+1);
        else
#endif
        Valid=IFileManager::Get().FileSize(*Queued)>=6000;
        if(!Valid)
        {
            UE_LOG(LogTemp,Error,TEXT("DMLAB FAIL screenshot %s"),*Queued);
            Ready=true;FPlatformMisc::RequestExitWithStatus(false,11);return;
        }
        Queued.Reset();Written++;
    }
    const auto& Lens=M.CameraRig.display;
    if(!H.at().valid()||!Lens.focus.valid()||!K.at().valid())
    {
        Ready=true;UE_LOG(LogTemp,Error,TEXT("DMLAB FAIL invalid motion at tick %d"),B.tick);
        FPlatformMisc::RequestExitWithStatus(false,12);return;
    }
    if(!Complete&&B.tick>=First&&Frame>Lead)
    {
#if WITH_EDITOR
        // Optional tailoring sample. Copy compact bind-to-current transforms after
        // evaluation. Never suspend the GPU skin cache or bake a mesh each tick.
        if(ArmReport||(Tailor&&Frame%4==0))
        {
            for(int32 Id:{int32(Demi::Hero),int32(Demi::King)})
            {
                if(!B.bodies[Id].live()||(ArmReport&&Id==Demi::Hero))continue;
                const auto* Body=M.Models[Id]->Body.Get();
                const auto* Asset=Body->GetSkeletalMeshAsset();
                const auto& Finals=Body->GetComponentSpaceTransforms();
                if(!Asset||Asset->GetRefBasesInvMatrix().Num()!=Finals.Num())continue;
                const auto& Base=Asset->GetRefBasesInvMatrix();
                for(int Index=0;Index<Base.Num();++Index)
                {
                    const FString Bone=Body->GetBoneName(Index).ToString();
                    if(ArmReport&&Bone!=TEXT("Cuirass")&&Bone!=TEXT("Helm")&&!Bone.StartsWith(TEXT("Shoulder_"))&&
                       !Bone.StartsWith(TEXT("Bracer_"))&&!Bone.StartsWith(TEXT("Gauntlet_")))continue;
                    const FMatrix44f R=Base[Index]*FMatrix44f(Finals[Index].ToMatrixWithScale());
                    Fitting+=FString::Printf(TEXT("%d,%d,%s,%s"),B.tick,Id,
                        UTF8_TO_TCHAR(Demi::Describe(B.bodies[Id].act.action).key),*Bone);
                    for(int32 Col=0;Col<3;++Col)Fitting+=FString::Printf(TEXT(",%.7f,%.7f,%.7f,%.6f"),
                        R.M[0][Col],R.M[1][Col],R.M[2][Col],R.M[3][Col]);
                    Fitting+=TEXT("\n");
                }
            }
        }
#endif
        if(B.tick>=First+Pace*3&&Dt>0)Timing.Add(Dt*1.e3f);
        int Bodies=0;
        for(int I=0;I<Demi::Actors;++I)
            Bodies+=B.bodies[I].live()&&M.Models[I]->Body->GetPredictedLODLevel()>0;
        Output+=FString::Printf(TEXT("%d,%.4f,%d,%d,%d,%s,%s,%d,%d,%.3f,%.3f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,%d,%d\n"),
            B.tick,Dt*1000,int(B.scene),H.life,K.life,UTF8_TO_TCHAR(Demi::Describe(K.act.action).key),
            UTF8_TO_TCHAR(Demi::Describe(H.act.action).key),M.Paint.Faces,B.living(1,Demi::Actors),
            Lens.focus.x,Lens.focus.y,Lens.width,H.at().x,H.at().y,H.at().z,K.at().x,K.at().y,K.at().z,
            FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
            GDynamicRHI&&!Kinematic?FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()):0.,FPlatformTime::ToMilliseconds(GRHIThreadTime),
            GNumDrawCallsRHI[0],GNumPrimitivesDrawnRHI[0],Bodies,
            M.Models[Demi::Hero]->Body->GetPredictedLODLevel(),M.Models[Demi::King]->Body->GetPredictedLODLevel());
    }
    auto Capture=[&](FString Name)
    {
        Queued=Folder/(Name+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(Queued,false,false,false);
    };
    if(!Kinematic&&Queued.IsEmpty()&&Measure<Times.Num()&&B.tick>=Times[Measure])
    {
        Capture(FString::Printf(TEXT("Practice-%06d"),B.tick));
        ++Measure;
        return;
    }
    if(!Complete&&((EndAt&&B.tick>=EndAt)||(!EndAt&&((B.outcome()&&B.phase>=6.5f)||B.clock>=211.f))))
    {
        Complete=true;
        Success=EndAt?B.tick==EndAt:B.outcome();
    }
    if(!Complete||!Queued.IsEmpty())return;
    if(ShowMenu&&!Kinematic)
    {
        ++MenuFrame;
        if(MenuFrame==0)M.Pause(true,false);
        if(MenuFrame==4)Capture(TEXT("Options"));
        if(MenuFrame==6)M.Pause(false,true);
        if(MenuFrame==9)Capture(TEXT("Atlas"));
        if(MenuFrame<11)return;
        M.Pause(false,false);
    }
    static constexpr int Beats[]={412,401,388,231,227,220,204,44,21,8,0};
    const bool Acting=ShowExchange&&FParse::Param(FCommandLine::Get(),TEXT("DEExpressions"));
    const int Length=Acting?UE_ARRAY_COUNT(Beats)*12:0;
    if(ShowExchange&&!Kinematic&&ExchangeFrame<95+Length)
    {
        ++ExchangeFrame;
        if(ExchangeFrame==0)
        {
            // Open the same inspection the player sees. Snapshot an exact event, then close it.
            if(!M.Watch(M.History.begin())){Success=false;ExchangeFrame=95;}
            return;
        }
        // "End" parks on the deciding contact of a completed encounter.
        // A live round has no deciding hit yet. Independently compare it
        // to the frozen simulation, including its exact end-of-input tick.
        const bool Closed=M.Result&&M.Result->outcome();
        const int Anchor=Closed?M.History.contact():M.Result?M.Result->tick:-1;
        if(ExchangeFrame==9)
        {
            if(Anchor<M.History.begin()||Anchor>M.History.end()||
               (Closed&&Anchor<=0)||(!Closed&&Anchor!=M.History.end()))Success=false;
            UE_LOG(LogTemp,Display,TEXT("DMLAB exchange %s target %d contact %d last %d"),
                  Closed?TEXT("finished"):TEXT("live"),Anchor,M.History.contact(),M.History.end());
            if(!M.ReviewKey(EKeys::End))Success=false;
            return;
        }
        if(ExchangeFrame==17)
        {
            if(!M.Reviewing()||M.Battle->tick!=Anchor)Success=false;
            Capture(TEXT("Exchange"));return;
        }
        if(ExchangeFrame==20)M.ReviewKey(EKeys::Tab);
        if(ExchangeFrame==32){Capture(TEXT("Crossing"));return;}
        if(ExchangeFrame==35)
        {
            M.ReviewKey(EKeys::Tab);
            M.ReviewKey(EKeys::MouseScrollUp);
            M.ReviewKey(EKeys::MouseScrollUp);
        }
        if(Acting&&ExchangeFrame==39){Capture(TEXT("FirstLook"));return;}
        if(ExchangeFrame==59){Capture(TEXT("Study"));return;}
        if(ExchangeFrame==63)M.ReviewKey(EKeys::H);
        if(ExchangeFrame==74)
        {
            if(!M.Viewer.Clean||M.Viewer.Angle!=2||M.Battle->tick!=Anchor)Success=false;
            Capture(TEXT("Detail"));return;
        }
        if(Acting&&ExchangeFrame>=75&&ExchangeFrame<75+Length)
        {
            // Inspect real performance samples at and around contact via the same
            // review camera and recorded pose interpolation the player controls.
            const int Sample=(ExchangeFrame-75)/12,Step=(ExchangeFrame-75)%12;
            const int At=FMath::Max(M.History.begin(),Anchor-Beats[Sample]);
            if(Step==0&&!M.Seek(At))Success=false;
            if(Step==3){M.ChangeAngle(2);M.Viewer.Zoom=-2;M.Viewer.NeedCut=true;}
            if(Step==11)
            {
                if(M.Battle->tick!=At)Success=false;
                Capture(FString::Printf(TEXT("Look-%03d"),Beats[Sample]));
            }
            return;
        }
        const int Ending=ExchangeFrame-Length;
        if(Ending==77){M.ReviewKey(EKeys::H);M.ReviewKey(EKeys::Tab);}
        if(M.Result&&M.Result->scene==Demi::Stage::Lost)
        {
            if(Ending==78)M.TryMoment();
            if(Ending==81)
            {
                if(!M.Rehearsing()||!M.Viewer.Waiting)Success=false;
                Capture(TEXT("Rehearsal"));return;
            }
            if(Ending==82)M.ReturnToTape();
        }
        if(Ending==82)M.ReviewKey(EKeys::Home);
        if(Ending==88)M.ReviewKey(EKeys::SpaceBar);
        if(Ending==94)
        {
            if(M.Battle->tick<=M.History.begin())Success=false;
            M.ReviewKey(EKeys::Escape);
            if(M.Reviewing()||M.Viewer.Angle!=0)Success=false;
        }
        return;
    }
    if(++Tail<3)return;
    Ready=true;
    Timing.Sort();
    auto Point=[&](float Frac){return Timing.IsEmpty()?0.f:Timing[int((Timing.Num()-1)*Frac)];};
    FString Summary=FString::Printf(TEXT("seed=%d tick=%d scene=%d health=%d warden=%d events=%d frames=%d photos=%d median_ms=%.3f p95_ms=%.3f realtime=%.3f audio=%llu\n"),
        Seed,B.tick,int(B.scene),H.life,K.life,Record.samples,Frame-Lead,Written,Point(.5f),Point(.95f),Now-Started,M.Mixer->Rendered());
    Success=Success&&Measure==Times.Num()&&Record.samples>0;
#if WITH_EDITOR
    if(Recorder)
    {
        Success&=Recorder->Close()&&Recorder->Good(Times.Num());
        Recorder.Reset();
    }
#endif
    if(MeasureContact)
    {
        UE_LOG(LogTemp,Display,TEXT("DMLAB facial curves read %d peak %.7f max difference %.7f"),Reads,Peak,FacialError);
        Success&=FFileHelper::SaveStringToFile(Markers,*(Folder/TEXT("Markers.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        if(!EndingPose.IsEmpty())
            Success&=FFileHelper::SaveStringToFile(EndingPose,*(Folder/TEXT("Closure.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
#if WITH_EDITOR
        if(Tailor||ArmReport)Success&=FFileHelper::SaveStringToFile(Fitting,*(Folder/TEXT("Fitting.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
#endif
        if(MeasurePads)Success&=FFileHelper::SaveStringToFile(Pads,*(Folder/TEXT("Pads.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        Success&=FFileHelper::SaveStringToFile(Tracks,*(Folder/TEXT("Tracks.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        Success&=FFileHelper::SaveStringToFile(Boots,*(Folder/TEXT("Boots.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    Success&=FFileHelper::SaveStringToFile(Summary,*(Folder/TEXT("Results.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    Success&=FFileHelper::SaveStringToFile(Output,*(Folder/TEXT("Frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    Success&=FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Record.data.c_str()),*(Folder/TEXT("Events.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    if(Success){UE_LOG(LogTemp,Display,TEXT("DMLAB PASS Practice %s"),*Summary);FPlatformMisc::RequestExit(false);}
    else{UE_LOG(LogTemp,Error,TEXT("DMLAB FAIL Practice %s"),*Summary);FPlatformMisc::RequestExitWithStatus(false,13);}
}
}
