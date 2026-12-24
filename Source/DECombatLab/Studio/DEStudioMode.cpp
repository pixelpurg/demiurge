#include "Studio/DEStudioMode.h"
#include "Motion/AxeHold.h"
#include "Studio/SurfaceCheck.h"
#include "Ground/DEElderGate.h"
#include "Studio/DELightPaint.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/Texture.h"
#include "Engine/Scene.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "Materials/Material.h"
#include "UObject/UObjectIterator.h"
#include "SceneInterface.h"
#include "MaterialShared.h"
#endif

namespace DEStudio
{
static constexpr FShot Tests[]={
    {"Traveler","Meridian_poise",0,1.05f,-25,13,3.94f,1.03f,0,1},
    {"Traveler-face","Meridian_poise",0,1.05f,16,6,1.04f,1.641f,.07f,0},
    {"Quick-cut","HeroCut",0,.182f,111,26,4.81f,1.16f,.54f},
    {"Traveler-run","Stride_N",0,.113f,165,39,3.79f,1.07f,0,.36f,-1,1},
    {"Traveler-cape","Meridian_poise",0,1.6f,183,15,3.8f,1.041f,.06f,1},
    {"Warden","Stag_poise",1,1.7f,34,13,4.86f,1.12f,.13f},
    {"Harrow","GuardReap",1,.423f,86,34,4.91f,1.1f,.56f},
    {"Greywatch","Watch",2,1.06f,46,14,4.35f,.78f,0},
    {"Greywatch-bite","WolfSnap",2,.356f,-49,16,3.34f,1.07f,.86f},
    {"Thorn","HartToll",1,.275f,-37,16,5.65f,1.28f,0,0,5},
    {"Wings","HartNightfall",1,1.765f,23,19,11.06f,1.4f,0,0,7},
    {"Low-sweep","HartLowSweep",1,.731f,96,13,4.62f,.93f,.24f,0,3},
    {"Twist","HeroBladestorm",0,3.415f,121,43,4.7f,1.07f},
    {"Fire-study","HeroCut",0,0,0,8,6.7f,1.04f},
};
}
ADEStudioMode::ADEStudioMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PrimaryActorTick.TickGroup=TG_PrePhysics;
    DefaultPawnClass=nullptr;
    HUDClass=nullptr;
}
void ADEStudioMode::BeginPlay()
{
    Super::BeginPlay();
    if(GEngine)GEngine->bEnableOnScreenDebugMessages=false;
    Running=Prepare()&&Next();
    if(!Running)
    {
        UE_LOG(LogTemp,Error,TEXT("DMLAB FAIL Studio setup"));
        FPlatformMisc::RequestExit(false);
    }
}
bool ADEStudioMode::Prepare()
{
    using namespace DEStudio;
    Silent=FParse::Param(FCommandLine::Get(),TEXT("DEKinematic"));
    Glade=FParse::Param(FCommandLine::Get(),TEXT("DEGlade"));
    Collision=FParse::Param(FCommandLine::Get(),TEXT("DEImpact"));
    FParse::Value(FCommandLine::Get(),TEXT("DEShot="),Chosen);
    Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Portraits"));
    if(!IFileManager::Get().MakeDirectory(*Folder,true))return false;
    if(!Files.Open())return false;
    FString Study;
    if(FParse::Value(FCommandLine::Get(),TEXT("DEStudy="),Study)&&
       (Glade||Collision||!Chosen.IsEmpty()||!LoadSheet(Study)))return false;
    if(Collision)
    {
        if(Glade)return false;
        const auto* Cut=Files.edges.find("HeroCut");
        if(!Cut)return false;
        auto Calc=[Cut](float T)
        {
            return Demi::Snapshot{Cut->at(T),{{2.58432f,0,.64624f},{2.4824f,0,1.66208f},.36512f},1};
        };
        if(!Demi::Sweep(Files.edges.profiles,*Cut,0,0,Cut->time.length,Calc,Measure))return false;
        ResponseRows=TEXT("offset_ms,clip_time_ms,helm_cm,chest_cm,shoulder_r_cm,shoulder_l_cm\n");
    }
    CastList=NewObject<UDELibrary>(this);
    if(!CastList->LoadCast())return false;
    auto* World=GetWorld();
    for(int I=0;I<3;++I)
    {
        auto* Model=World->SpawnActor<ADEPerformer>();
        if(!Model||!Model->Bind(CastList,EDEFigure(I),this))return false;
        if(!Silent&&I==0&&FParse::Param(FCommandLine::Get(),TEXT("DEStrands"))&&!Model->PortraitHair(true))return false;
        Model->Wake(false);Models.Add(Model);
    }
    for(auto& Test:Tests)
        if(!CastList->Clip(EDEFigure(Test.Kind),Test.Animation))return false;
    Lens=World->SpawnActor<ACameraActor>();
    auto* Viewer=World->GetFirstPlayerController();
    if(!Viewer||!Lens)return false;
    Viewer->bAutoManageActiveCameraTarget=false;
    Viewer->SetViewTarget(Lens);
    if(Glade)
    {
        Garden=World->SpawnActor<ADEElderGate>();
        if(!Garden||!Garden->Sow(Files.clearing))return false;
        for(const auto& Model:Models)Model->Wake(true);
        if(!Silent)
        {
            if(!Light.Create(World,false))return false;
            Light.Camera(Lens,false);
        }
    }
    else if(!Silent)
    {
        if(!Light.Create(World,true))return false;
        Light.Camera(Lens,true);
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Elder/Materials/M_Matter"));
        if(!Material)return false;
        auto* Backdrop=World->SpawnActor<AActor>();
        Ground=NewObject<UProceduralMeshComponent>(Backdrop);
        Backdrop->SetRootComponent(Ground);
        Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Ground->RegisterComponent();
        TArray<FVector> Vertices,Normals;
        TArray<FVector2D> UV;
        TArray<int32> Indices;
        TArray<FLinearColor> Colors;
        // A continuous cyclorama. The old flat normals along a steep
        // parabolic ramp made fans of hard shadows behind profile shots.
        constexpr int Steps=92,Turns=160;
        constexpr double Flat=863.,Bend=479.;
        Ground->SetCastShadow(false);
        Vertices.Emplace(0,0,-1.6);
        Normals.Add(FVector::UpVector);
        Colors.Emplace(.132f,.145f,.167f,1.f);
        UV.Emplace(0,0);
        for(int R=1;R<=Steps;++R)
        {
            const double Floor=FMath::Clamp(R/44.,0.,1.);
            const double Roll=FMath::Clamp((R-44.)/38.,0.,1.)*UE_DOUBLE_HALF_PI;
            const double Radius=Flat*Floor+Bend*FMath::Sin(Roll);
            const double Z=-1.6+Bend*(1-FMath::Cos(Roll))+FMath::Max(0,R-82)*84.;
            const float Weight=.143f*std::exp(-.000009f*float(Radius*Radius+Z*Z))+.024f;
            for(int C=0;C<Turns;++C)
            {
                const double A=C*(2*UE_DOUBLE_PI/Turns);
                const double X=FMath::Cos(A),Y=FMath::Sin(A);
                Vertices.Emplace(Radius*X,Radius*Y,Z);
                Normals.Emplace(-X*FMath::Sin(Roll),-Y*FMath::Sin(Roll),FMath::Cos(Roll));
                UV.Emplace(X*Radius,Y*Radius);
                Colors.Emplace(Weight*.862f,Weight*.941f,Weight*1.078f,1);
                const int I=1+(R-1)*Turns+C;
                const int J=1+(R-1)*Turns+((C+1)%Turns);
                if(R==1)Indices.Append({0,J,I});
                else Indices.Append({I-Turns,J-Turns,I,J-Turns,J,I});
            }
        }
        Ground->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,UV,Colors,TArray<FProcMeshTangent>(),false,false);
        Ground->SetMaterial(0,Material);
        Palette=World->SpawnActor<ADELightPaint>();
        if(!Palette||!Palette->Prepare())return false;
    }
#if WITH_EDITOR
    FAssetCompilingManager::Get().FinishAllCompilation();
    if(!Silent&&World->Scene)
    {
        if(!DEStudio::CheckSurfaces(World))return false;
        int32 Examined=0,Failed=0;
        for(TObjectIterator<UMaterial> It;It;++It)
        {
            if(!It->GetPathName().StartsWith(TEXT("/Game/Elder/Materials/")))continue;
            ++Examined;
            FMaterialResource* Mat=It->GetMaterialResource(World->Scene->GetShaderPlatform());
            if(!Mat||Mat->GetCompileErrors().Num()||!Mat->GetGameThreadShaderMap())
            {
                ++Failed;
                UE_LOG(LogTemp,Error,TEXT("DMLAB FAIL shader %s"),*It->GetName());
                if(Mat)for(const auto& Reason:Mat->GetCompileErrors())UE_LOG(LogTemp,Error,TEXT("DMLAB %s"),*Reason);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("DMLAB checked %d live material parents, %d missing or failed"),Examined,Failed);
        if(Failed||!Examined)return false;
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("DMLAB Studio assets loaded"));
    return true;
}
bool ADEStudioMode::LoadSheet(const FString& Label)
{
    if(Label.Len()<1||Label.Len()>41)return false;
    for(TCHAR Ch:Label)if(!FChar::IsAlnum(Ch)&&Ch!='-')return false;
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(Folder/(Label+TEXT(".csv"))))||
       Lines.IsEmpty()||Lines.Num()>320)return false;
    for(const FString& Line:Lines)
    {
        TArray<FString> C;
        if(Line.ParseIntoArray(C,TEXT(","),false)!=11)return false;
        for(TCHAR Ch:C[0])if(!FChar::IsAlnum(Ch)&&Ch!='-'&&Ch!='_')return false;
        const int Type=FCString::Atoi(*C[1]);
        if(Type<0||Type>2||Titles.Contains(C[0])||C[0].Len()<1)return false;
        const auto* Record=UDELibrary::Find(EDEFigure(Type),TCHAR_TO_UTF8(*C[2]));
        if(!Record)return false;
        DEStudio::FShot S{Record->name,Record->name,Type,FCString::Atof(*C[3]),
            FCString::Atof(*C[4]),FCString::Atof(*C[5]),FCString::Atof(*C[6]),FCString::Atof(*C[7]),
            FCString::Atof(*C[8]),FCString::Atof(*C[9]),FCString::Atof(*C[10])};
        if(S.Time<0||S.Time>Record->seconds+.0001f||S.Span<.32f||S.Span>19.f)return false;
        if(C[2].StartsWith(TEXT("Walk_")))S.Run=.31f;
        else if(C[2].StartsWith(TEXT("Stride_"))||C[2].StartsWith(TEXT("Traverse_")))S.Run=1;
        Score.Add(S);
        Titles.Add(C[0]);
    }
    Folder=Folder/Label;
    return IFileManager::Get().MakeDirectory(*Folder,true);
}
const DEStudio::FShot& ADEStudioMode::View()const
{
    return Score.IsEmpty()?DEStudio::Tests[Index]:Score[Index];
}
bool ADEStudioMode::Next()
{
    using namespace DEStudio;
    while(++Index<(Score.IsEmpty()?int(UE_ARRAY_COUNT(Tests)):Score.Num()))
    {
        if(Collision)
        {
            if(Index>10)
            {
                FFileHelper::SaveStringToFile(ResponseRows,*(Folder/TEXT("Impulse.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
                break;
            }
            Shot=Folder/FString::Printf(TEXT("Compression-%02d.png"),Index);
            Frame=Delay=0;Pending=false;
            Models[0]->Wake(true);Models[1]->Wake(true);
            FRotator Rot(-38,83,0);
            Lens->SetActorLocationAndRotation(FVector(142,0,119)-Rot.Vector()*930.,Rot);
            Lens->GetCameraComponent()->SetFieldOfView(30.2f);
            GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
            return true;
        }
        if(Glade)
        {
            if(Index>=4)break;
            const TCHAR* Scenes[]={TEXT("Forest"),TEXT("Ford"),TEXT("Fallen-crown"),TEXT("Wolves")};
            if(!Chosen.IsEmpty()&&!Chosen.Equals(Scenes[Index],ESearchCase::IgnoreCase))continue;
            Shot=Folder/(FString(Scenes[Index])+TEXT(".png"));
            Frame=Delay=0;Pending=false;return true;
        }
        const FShot& T=View();
        FString Name=Score.IsEmpty()?FString(UTF8_TO_TCHAR(T.Title)):Titles[Index];
        if(!Chosen.IsEmpty()&&!Chosen.Equals(Name,ESearchCase::IgnoreCase))continue;
        Shot=Folder/(Name+TEXT(".png"));
        for(int I=0;I<3;++I)Models[I]->Wake(I==T.Kind);
        FRotator Rot(-T.Down,T.Angle+180.,0);
        // Keep the camera in front of the curved rear wall on the widest
        // spread-wing views. Derive the same framing from this distance.
        double Distance=FMath::Clamp(T.Span*193.,210.,1030.);
        FVector Center(T.Forward*100,0,T.Height*100);
        Lens->SetActorLocationAndRotation(Center-Rot.Vector()*Distance,Rot);
        Lens->GetCameraComponent()->SetFieldOfView(float(2*FMath::RadiansToDegrees(FMath::Atan(50.*T.Span/Distance))));
        GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
        Frame=Delay=0;Pending=false;
        return true;
    }
    return false;
}
void ADEStudioMode::FramePose()
{
    using namespace DEStudio;
    if(Glade){Clearing();return;}
    if(Collision){ResponseFrame();return;}
    const FShot& T=View();
    if(Score.IsEmpty()&&Index==13&&Palette)
    {
        Models[0]->Wake(false);
        Palette->Begin(Lens->GetActorLocation(),Lens->GetActorRotation(),Frame/60.f);
        Palette->Palette(Frame/60.f);Palette->End();
        return;
    }
    EDEFigure Kind=EDEFigure(T.Kind);
    const auto* Entry=CastList->Find(Kind,T.Animation);
    const auto* Move=Files.edges.find(Entry->action);
    auto* Model=Models[T.Kind].Get();
    FDEPerformance Pose;
    Pose.Body.Delta=1.f/60;
    Pose.Body.Fade=0;Pose.Body.Take=uint32(Index+1);
    Pose.Body.King=T.Flight>=0||T.Flight==-2;
    Pose.Body.Add(CastList->Load(Entry),T.Time/Entry->seconds);
    Pose.Body.ArtistYaw=T.Kind==2?-90:90;
    Pose.FlightAge=T.Flight;
    Pose.Dive=Move&&Move->key=="HartNightfall"?T.Time:-1;
    Pose.Face.focused=true;Pose.Face.tension=.42f;Pose.Face.exertion=.31f;
    if(!Move||!Files.hands.sample(*Move,T.Time,Pose.Grip))
    {
        if(T.NearGuard>0||!Files.guard.sample(T.Kind==1,Entry->action[0]?Entry->action:Entry->name,T.Time/Entry->seconds,Pose.Grip))
            Pose.Grip=Demi::Hands::carry(T.Kind==1,T.Time,T.Time/Entry->seconds,T.Run,T.NearGuard,0);
        else if(T.Kind==1)Demi::Haft::rest(Pose.Grip,1.f);
        if(FCStringAnsi::Strstr(Entry->name,"Collapse")||FCStringAnsi::Strstr(Entry->name,"Yield"))
            Pose.GripAlpha=1-Demi::Ease(.061f,.29f,T.Time);
    }
    else if(T.Kind==1)Demi::Haft::stations(Pose.Grip,*Move,T.Time);
    Model->Perform(Pose);
    int32 CheckDetail=0;
    if(FParse::Value(FCommandLine::Get(),TEXT("DEStudyDetail="),CheckDetail)&&CheckDetail>=1&&CheckDetail<=Model->Body->GetNumLODs())
    {
        if(Model->Body->GetForcedLOD()!=CheckDetail)Model->Body->SetForcedLOD(CheckDetail);
        if(Frame==10)UE_LOG(LogTemp,Display,TEXT("DMLAB fitting %i requested LOD %i resolved LOD %i"),Index,CheckDetail-1,Model->Body->GetPredictedLODLevel());
    }
    if(Palette&&Frame==0&&Score.IsEmpty())
    {
        Palette->Begin(Lens->GetActorLocation(),Lens->GetActorRotation(),T.Time);
        if(Move&&Move->time.damage>0)
        {
            Demi::BladeWake Trail;
            for(int I=1;I<int(Demi::Action::Count);++I)if(Move->key==Demi::Describe(Demi::Action(I)).key)
            {
                float Before=FMath::Max(0.f,T.Time-.53f);
                Trail.record(Files.edges,*Move,Demi::Action(I),1,Before,T.Time,{}, {},T.Time-Before);
                Palette->Afterimage(Trail);
            }
        }
        Palette->End();
    }
}
void ADEStudioMode::Clearing()
{
    using namespace DEStudio;
    using Demi::Survey;
    V Place[]={Survey::Entry,{9.2f,10.48f,0},{9,-1.86f,0},{-3.05f,1.67f,0}};
    auto P=Files.clearing.project(Place[Index]);
    bool Giant=Index==2;
    auto E=Files.clearing.project(P+(Giant?V{2.35f,2.41f,0}:V{2.63f,2.58f,0}));
    auto Grey=Files.clearing.project(P+V{1.2f,-2.08f,0});
    auto Front=(E-P).flat().unit();
    Models[1]->Wake(Index!=3);
    Models[2]->Wake(Index==3||Index==0);
    for(int K=0;K<3;++K)
    {
        FDEPerformance Sample;
        const char* Title=K==0?"Meridian_poise":K==1?"Stag_poise":"Watch";
        EDEFigure Kind=EDEFigure(K);
        Sample.Body.Root={K==0?P:K==1?E:Grey,K==0?Front:K==1?-Front:(P-Grey).flat().unit(),K==1?(Giant?3.36f:1.12f):1.f};
        Sample.Body.Add(CastList->Clip(Kind,Title),.25f);
        if(K!=2)Sample.Body.Add(CastList->Clip(Kind,K?"HartReap":"HeroCut"),0,1,EDEArticulation::Arms);
        Sample.Body.King=Giant&&K==1;
        Sample.Body.Delta=1.f/60;
        Sample.Body.Take=Index+1;
        Sample.Grip=Demi::Hands::carry(K==1,1.22f,0,0,K==0?1.f:0.f,0);
        Sample.Face.focused=true;
        Models[K]->Perform(Sample);
    }
    auto Target=Cm(P+V{.51f,0,.925f});
    const double Span[]={25.338,30.9,30.9,9.6};
    FRotator Direction(-43.5,0,0);
    Lens->SetActorLocationAndRotation(Target-Direction.Vector()*4200.,Direction);
    Lens->GetCameraComponent()->SetFieldOfView(float(2*FMath::RadiansToDegrees(FMath::Atan(Span[Index]/84.))));
    GetWorld()->GetFirstPlayerController()->SetViewTarget(Lens);
    Garden->Sightline(P+Demi::Up,E+Demi::Up*(Giant?2.68f:1.f),Index!=3);
}
void ADEStudioMode::ResponseFrame()
{
    const auto* Cut=Files.edges.find("HeroCut");
    auto* Swing=CastList->Clip(EDEFigure::Traveler,"HeroCut");
    const float Offset=(Index-1)/60.f;
    float Time=Measure.at+(Offset<0?Offset:FMath::Max(0.f,Offset-Cut->time.stop));
    FDEPerformance Pose;
    Pose.Body.Add(Swing,Time/Cut->time.length);
    Pose.Body.Fade=0;Pose.Body.Delta=1.f/60;Pose.Body.Take=11;
    Pose.Face.strike=1.f;
    Files.hands.sample(*Cut,Time,Pose.Grip);
    Models[0]->Perform(Pose);
    FDEPerformance Victim;
    Victim.Body.Root={{2.6f,0,0},{-1,0,0},1.12f};
    Victim.Body.Fade=0;Victim.Body.Delta=1.f/60;Victim.Body.Take=22;
    Victim.Body.Add(CastList->Clip(EDEFigure::Warden,"Stag_poise"),.19f);
    Victim.Body.Add(CastList->Clip(EDEFigure::Warden,"HartReap"),0,1,EDEArticulation::Arms);
    Victim.Grip=Demi::Hands::carry(true,0,0,0,0,0);
    if(Index>=1)
    {
        Demi::Reaction Recoil;
        Recoil.confirm((-Measure.velocity).flat(),1);
        Recoil.advance(Offset);
        Victim.Body.Response=Recoil.compress();
        Victim.Body.Push=Recoil.incoming;
        Victim.Body.Add(CastList->Clip(EDEFigure::Warden,"Measure_FlinchLeft"),Demi::Sat(Offset/.345f),
            .64f*Demi::Ease(.028f,.101f,Offset),EDEArticulation::Shoulders);
    }
    Models[1]->Perform(Victim);
    if(Palette&&Frame==0&&Score.IsEmpty())
    {
        Palette->Begin(Lens->GetActorLocation(),Lens->GetActorRotation(),Time);
        Demi::BladeWake Trail;
        Trail.record(Files.edges,*Cut,Demi::Action::HeroCut,1,0,Time,{},{},Time);
        Palette->Afterimage(Trail);
        if(Offset>=0)
        {
            float Gain=1-Demi::Ease(.014f,.09f,Offset);
            auto At=Measure.point+Palette->View.toEye*.108f;
            Palette->Fire.Flare(At,.468f,FLinearColor(1,.817f,.526f,Gain),50,.36f);
            Palette->Fire.Flare(At,.495f,FLinearColor(.81f,.426f,.161f,Gain),53,-.68f);
        }
        Palette->End();
    }
}
void ADEStudioMode::MeasureResponse()
{
    float Offset=(Index-1)/60.f;
    auto* Cut=Files.edges.find("HeroCut");
    float T=Measure.at+(Offset<0?Offset:FMath::Max(0.f,Offset-Cut->time.stop));
    ResponseRows+=FString::Printf(TEXT("%.4f,%.4f"),Offset*1000,T*1000);
    int K=0;
    for(const FName Joint:{FName(TEXT("Helm")),FName(TEXT("Cuirass")),FName(TEXT("Shoulder_R")),FName(TEXT("Shoulder_L"))})
    {
        FVector Point=Models[1]->Marker(Joint);
        if(Index==0)Initial[K]=Point;
        ResponseRows+=FString::Printf(TEXT(",%.6f"),FVector::Distance(Initial[K],Point));
        ++K;
    }
    ResponseRows+=TEXT("\n");
}
void ADEStudioMode::Tick(float Seconds)
{
    using namespace DEStudio;
    Super::Tick(Seconds);
    if(!Running)return;
    const FShot& T=View();
    if(!Pending)
    {
        FramePose();
        if(++Frame<(Silent?6:Written?(Score.IsEmpty()?24:11):57))return;
        if(Collision)MeasureResponse();
        else if(Glade)Models[0]->LogFit(Shot);
        else Models[T.Kind]->LogFit(UTF8_TO_TCHAR(T.Title));
        if(!Silent)FScreenshotRequest::RequestScreenshot(Shot,false,false,false);
        Pending=true;
    }
    else
    {
        ++Delay;
        if(!Silent&&(FScreenshotRequest::IsScreenshotRequested()||IFileManager::Get().FileSize(*Shot)<5000))
        {
            if(Delay<180)return;
            UE_LOG(LogTemp,Error,TEXT("DMLAB FAIL image missing %s"),*Shot);
            Running=false;FPlatformMisc::RequestExit(false);return;
        }
        ++Written;
        if(!Next())
        {
            UE_LOG(LogTemp,Display,TEXT("DMLAB PASS Studio %d poses, images %d"),Written,Silent?0:Written);
            Running=false;FPlatformMisc::RequestExit(false);
        }
    }
}
