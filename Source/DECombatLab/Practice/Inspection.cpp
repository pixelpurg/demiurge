#include "Practice/DEPracticeMode.h"
#include "Ground/DEElderGate.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Studio/DEPerformer.h"

using namespace Demi;

void ADEFieldEye::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime,OutResult);
    if(Gate>0)OutResult.PerspectiveNearClipPlane=Gate;
}

namespace
{
// Choose a side of the action once, on entry into the contact view. Use the
// animated limbs and the actual weapon sockets. Manual orbit always wins.
FRotator FindCrossing(const Fighter& H,const Fighter& K,const ADEPerformer& HeroActor,const ADEPerformer& Opponent)
{
    using DEStudio::Cm;
    const bool Beast=K.wolf();
    const double Scale=K.root.size;
    const V Axis=Toward(H.at(),K.at(),H.dir());
    const FVector Face=HeroActor.Marker(TEXT("Helm"))+FVector(0,0,9);
    const FVector Core=HeroActor.Marker(TEXT("Cuirass"));
    const FVector Hip=HeroActor.Marker(TEXT("Hips"));
    const FVector Hand=HeroActor.Palm(true);
    const FVector Sword=HeroActor.Prop->GetComponentTransform().TransformPosition(FVector(177.8,0,0));
    const FVector Chest=Opponent.Marker(Beast?TEXT("Breast"):TEXT("Cuirass"));
    const FVector Head=Opponent.Marker(Beast?TEXT("Fang"):TEXT("Helm"));
    const FVector Hips=Opponent.Marker(Beast?TEXT("Rump"):TEXT("Hips"));
    const FVector Loc=Cm(K.at());
    const FVector Ax=Beast?Chest:Opponent.Palm(true);
    const FVector Edge=Beast?Head:Opponent.Prop->GetComponentTransform().TransformPosition(FVector(119.6,0,0));
    const FVector Fore=Cm(K.dir())*.01;
    const FVector Side=Cm(K.dir().right())*.01;
    double Best=-1.e12;
    FRotator Result=FRotator::ZeroRotator;
    for(float Turn:{-1.f,1.f})for(float Yaw:{77.f,64.f,90.f,51.f,38.f,104.f})
    for(float Tilt:{27.f,35.f,22.f,42.f,50.f})
    {
        FRotator Lens(-Tilt,Axis.yaw()*180/Pi+Turn*Yaw,0);
        const FVector Ray=-Lens.Vector();
        auto Plane=[&](FVector D){return (D-Ray*D.Dot(Ray)).Size();};
        auto Separation=[&](FVector Point,FVector A,FVector B,double R)
        {
            FVector L1,L2;
            FMath::SegmentDistToSegmentSafe(Point,Point+Ray*1300.,A,B,L1,L2);
            return FMath::Clamp((R-FVector::Dist(L1,L2))/R,0.,1.);
        };
        double Value=52.-.29*std::abs(Tilt-28.f)-.114*std::abs(Yaw-73.f);
        Value+=4.3*Ray.Dot(Fore);
        Value+=.043*FMath::Min(165.,Plane(Sword-Hand));
        Value+=.018*FMath::Min(276.,Plane(Edge-Ax));
        Value+=.047*FMath::Min(264.,Plane(Chest-Core));
        for(const FVector& Site:{Face,Core,Hip,Hand})
        {
            double Penalty=Separation(Site,Chest,Hips,55.*Scale)+Separation(Site,Chest,Head,47.*Scale);
            if(!Beast)
            {
                Penalty+=Separation(Site,Hips,Loc+FVector(0,0,16*Scale),39.*Scale);
                Penalty+=Separation(Site,Ax,Edge,16.*Scale);
                Penalty+=Separation(Site,Edge-FVector(0,0,26*Scale),Edge+FVector(0,0,26*Scale),37.*Scale);
                for(double S:{-1.,1.})
                {
                    FVector Shoulder=Chest+Side*(25*Scale*S);
                    FVector Elbow=Opponent.Marker(S<0?TEXT("Bracer_L"):TEXT("Bracer_R"));
                    Penalty+=Separation(Site,Shoulder,Elbow,25.*Scale)+Separation(Site,Elbow,Ax,21.*Scale);
                    if(K.wings)
                    {
                        FVector Pin=Shoulder-Fore*(21*Scale);
                        Penalty+=Separation(Site,Pin,Pin+(Side*(95*S)-Fore*76+FVector(0,0,33))*Scale,39.*Scale);
                    }
                }
            }
            Value-=74.*Penalty*(Site.Equals(Face)?.98:.69);
        }
        if(Value>Best){Best=Value;Result=Lens;}
    }
    return Result;
}

// Pick a cheek with an unobstructed sight line. The camera never overrides a manual orbit.
FRotator FindCheek(const ADEPerformer& HeroActor,const Fighter& Subject)
{
    FVector Eyes=HeroActor.Body->GetSocketTransform(TEXT("Helm")).TransformPosition(FVector(0,-9.1,13.5));
    FVector Palm=HeroActor.Palm(true),Other=HeroActor.Palm(false);
    FVector Elbow=HeroActor.Marker(TEXT("Bracer_R")),Second=HeroActor.Marker(TEXT("Bracer_L"));
    const FVector End=HeroActor.Prop->GetComponentTransform().TransformPosition(FVector(177.8,0,0));
    const FVector Cross=Palm+(End-Palm)*.12;
    const FVector Bar=HeroActor.Prop->GetRightVector()*22.;
    double Best=-1.e6;
    FRotator View=FRotator::ZeroRotator;
    for(float Deviation:{26.f,-26.f,43.f,-43.f,57.f,-57.f,7.f,-7.f,69.f,-69.f})
        for(float Angle:{14.f,24.f,10.f,33.f})
        {
            FRotator Lens(-Angle,Subject.dir().yaw()*180/Pi+180+Deviation,0);
            double Score=100.-.51*FMath::Abs(Angle-16.f)-.318*FMath::Abs(FMath::Abs(Deviation)-26.f);
            auto Avoid=[&](FVector A,FVector B,double Thickness)
            {
                FVector L1,L2;
                FMath::SegmentDistToSegmentSafe(Eyes, Eyes-Lens.Vector()*250.,A,B,L1,L2);
                Score-=8.*FMath::Max(0.,Thickness-FVector::Distance(L1,L2));
            };
            Avoid(Elbow,Palm,21.5);Avoid(Second,Other,21.5);
            Avoid(Palm,Other,19.);Avoid(Cross,End,17.5);Avoid(Cross-Bar,Cross+Bar,12.);
            if(Score>Best){Best=Score;View=Lens;}
        }
    return View;
}
}

// The orbit is available during a paused exchange. It cannot change aim, timing or the
// player's chosen field of view. The regular follow rig resumes at exactly its previous stop.
namespace
{
bool WardenStudy()
{
    // A review-only portrait from the actual recorded boss pose. The
    // playable camera and the normal player replay keep their own setup.
    static const bool Inspect=FParse::Param(FCommandLine::Get(),TEXT("DEWardenStudy"))&&
        FParse::Param(FCommandLine::Get(),TEXT("DEAssess"))&&FParse::Param(FCommandLine::Get(),TEXT("DEExchange"));
    return Inspect;
}
}
void ADEPracticeMode::ChangeAngle(int Angle)
{
    const Fighter& H=Battle->hero();
    const Fighter& K=Battle->bodies[Viewer.Rival];
    // Solo study hides other performers from the reviewing camera only.
    const int Subject=WardenStudy()?King:Hero;
    for(int I=0;I<Models.Num();++I)
    {
        if(I==Subject)continue;
        if(Angle==2)Driver->HiddenActors.AddUnique(Models[I].Get());
        else if(Viewer.Angle==2)Driver->HiddenActors.Remove(Models[I].Get());
    }
    // Hair strands write an independent depth. An occlusion outline meant for the
    // fight would otherwise paint the far shoulder through the beard in solo view.
    const bool Outline=Angle!=2&&!FParse::Param(FCommandLine::Get(),TEXT("DENoSilhouette"));
    Models[Hero]->Body->SetRenderCustomDepth(Outline);
    Models[Hero]->Prop->SetRenderCustomDepth(Outline);
    Garden->DistantView(Angle!=0);
    Viewer.Angle=Angle;Viewer.Zoom=0;
    if(Viewer.Silk&&Angle!=2)
    {
        Models[Hero]->PortraitHair(false);
        Viewer.Silk=false;
    }
    if(Angle==0)
    {
        Viewer.NeedCut=true;
        CastChecked<ADEFieldEye>(Eye)->Gate=-1.f;
        Eye->GetCameraComponent()->PostProcessSettings.bOverride_DepthOfFieldFocalDistance=false;
        Eye->GetCameraComponent()->PostProcessSettings.bOverride_DepthOfFieldFstop=false;
        Eye->GetCameraComponent()->PostProcessSettings.bOverride_DepthOfFieldSensorWidth=false;
        CameraRig={};return;
    }
    Viewer.NeedCut=true;
    if(Angle==1)
    {
        FRotator Open=FindCrossing(H,K,*Models[Hero],*Models[Viewer.Rival]);
        Viewer.Yaw=float(Open.Yaw);Viewer.Pitch=float(-Open.Pitch);
    }
    else
    {
        FRotator Open=FindCheek(*Models[Hero],H);
        Viewer.Yaw=float(Open.Yaw);Viewer.Pitch=float(-Open.Pitch);
        Viewer.Silk=!WardenStudy()&&Desk.Quality>0&&Models[Hero]->PortraitHair(true);
    }
}
void ADEPracticeMode::ReviewView(float Delta,bool Reset)
{
    auto& Vw=Viewer;
    const bool Hard=Reset||Vw.NeedCut;
    const bool Close=Vw.Angle==2;
    const Fighter& H=Battle->hero();
    const Fighter& Rival=Battle->bodies[Vw.Rival];
    const float Distance=Gap(H.at(),Rival.at());
    const float Aspect=Desk.Layout.W/FMath::Max(1.f,Desk.Layout.H);
    const float Dt=FMath::Max(Delta,Vw.Clock);
    FRotator LookAt(-Vw.Pitch,Vw.Yaw,0);
    float Width=0;
    V Center;
    if(Close&&WardenStudy())
    {
        const auto& Foe=Battle->bodies[King];
        const auto Joint=Models[King]->Body->GetSocketTransform(TEXT("Helm"));
        const bool Tight=!Vw.Clean;
        const float Side=Tight?19.f:Vw.Zoom==-2?-22.f:25.f;
        const float Pitch=Tight?7.f:Vw.Zoom==-2?9.f:4.5f;
        LookAt=FRotator(-Pitch,FMath::RadiansToDegrees(Foe.dir().yaw())+180.f+Side,0);
        Center=DEStudio::Meters(Joint.TransformPosition(FVector(0.,-7.5,Tight?16.:Vw.Zoom==-2?-1.5:7.5)));
        Width=Foe.root.size*(Tight?1.84f:Vw.Zoom==-2?2.62f:2.06f);
    }
    else if(Close)
    {
        // Follow the animated neck and cheek instead of the origin under the boots.
        auto Neck=Models[Hero]->Body->GetSocketTransform(TEXT("Helm"));
        V Eyes=DEStudio::Meters(Neck.TransformPosition(FVector(0,-5.4,10.4)));
        V Chest=H.at()+Up*(1.38f-.89f*Ease(.052f,.651f,H.dead));
        if((Eyes-H.at()).len()>2.66f)Eyes=Chest;
        Center=Mix(Chest,Eyes,Sat(.31f-.29f*Vw.Zoom));
        Width=1.84f*FMath::Pow(.73f,float(-Vw.Zoom));
    }
    else
    {
        const float Scale=Rival.root.size;
        V Player=H.at()+Up*(.85f-.61f*Ease(.18f,.57f,H.dead));
        V Opponent=Rival.at()+Up*((Rival.wolf()?.59f:1.02f)*Scale);
        V Offset=Opponent-Player;
        Center=Player+Offset*(.474f*FMath::Min(1.f,12.f/FMath::Max(.01f,Distance)));
        Center.z+=FMath::Max(0.f,Scale-1.f)*.706f;
        Width=FMath::Max(6.25f,1.46f+Scale*4.43f+FMath::Min(14.f,Distance)*.817f);
        Width*=FMath::Pow(.826f,float(-Vw.Zoom));
    }
    Width*=FMath::Max(1.f,Aspect*9.f/16.f);
    if(!Vw.Clean)Center.z-=Width/Aspect*(Close?.049f:.072f);
    if(Hard)Vw.Target.snap(Center);
    V Focus=Vw.Target.follow(Center,Close?50.f:21.f,Dt);
    float Range=Width*(Close?1.21f:.965f);
    if(Hard)Vw.Distance=Range;
    else Vw.Distance=Mix(Vw.Distance,Range,1-std::exp(-16.f*Dt));
    Vw.NeedCut=false;
    FVector EyeAt=DEStudio::Cm(Focus)-LookAt.Vector()*(100.*Vw.Distance);
    // Keep branches between the field lens and its subjects out of the inspection.
    // The playable camera and the global near plane are untouched.
    float Margin=FMath::Max(4.7f,Rival.root.size*1.83f)+FMath::Min(7.f,Distance)*.47f;
    CastChecked<ADEFieldEye>(Eye)->Gate=Close?-1.f:100.f*FMath::Max(.12f,Vw.Distance-Margin);
    Eye->SetActorLocationAndRotation(EyeAt,LookAt);
    auto* Camera=Eye->GetCameraComponent();
    Camera->SetFieldOfView(Close?44.9034f:54.780f);
    auto& Post=Camera->PostProcessSettings;
    Post.bOverride_DepthOfFieldFocalDistance=true;Post.DepthOfFieldFocalDistance=FMath::Max(20.f,100*Vw.Distance-(Close?5.f:0.f));
    Post.bOverride_DepthOfFieldFstop=true;Post.DepthOfFieldFstop=Close?4.65f:7.1f;
    Post.bOverride_DepthOfFieldSensorWidth=true;Post.DepthOfFieldSensorWidth=36.f;
    if(Reset||Driver->GetViewTarget()!=Eye)Driver->SetViewTarget(Eye);
}
