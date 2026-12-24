#include "Practice/DEPracticeMode.h"
#include "Motion/RitualPose.h"
#include "Animation/AnimInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/MorphTarget.h"

namespace DEReview
{
#include "Practice/Crown.inl"
#include "Practice/Royal.inl"
}

// Runs from the HUD after the animation update. It reads real component transforms and animated bones.
// Disabled except in explicit measurements. No playback offsets or decisions are written here.
void DEPlay::FTrial::Inspect(ADEPracticeMode& Scene)
{
    using namespace Demi;
    const auto& B=*Scene.Battle;
    if(Drawn==Frame||Complete||Frame<=Lead||Scene.Reviewing()||B.tick<First)return;
    Drawn=Frame;
    const auto& Traveler=Scene.Models[Hero];
    if(B.finale.enabled)
    {
        const auto& Lord=Scene.Models[King];
        const auto& W=B.finale;
        const auto Blade=Traveler->Prop->GetComponentTransform();
        const auto Mask=Lord->Body->GetSocketTransform(TEXT("Helm"));
        const V Hilt=DEStudio::Meters(Blade.TransformPosition(FVector(25,0,0)));
        const V Tip=DEStudio::Meters(Blade.TransformPosition(FVector(177.8,0,0)));
        const V Jaw=DEStudio::Meters(Mask.GetLocation());
        const V Horn=DEStudio::Meters(Mask.TransformPosition(FVector(-14,0,32)));
        const V BladeSpan=Tip-Hilt;
        const float Part=Sat((Jaw-Hilt).dot(BladeSpan)/FMath::Max(.0001f,BladeSpan.sq()));
        if(EndingPose.IsEmpty())EndingPose=TEXT("tick,time,pose,press,done,edge_neck_m,edge_mark_m,hilt_x,hilt_y,hilt_z,tip_x,tip_y,tip_z,neck_x,neck_y,neck_z,horn_x,horn_y,horn_z,left_x,left_y,left_z,mark_x,mark_y,mark_z,hero_x,hero_y,hero_z,axe_x,axe_y,axe_z\n");
        const float Spot=Sat((W.wound()-Hilt).dot(BladeSpan)/FMath::Max(.0001f,BladeSpan.sq()));
        EndingPose+=FString::Printf(TEXT("%d,%.5f,%.5f,%d,%d,%.6f,%.6f"),B.tick,W.clock,W.poseTime(),int(W.chosen()),int(W.done),
            (Jaw-Hilt-BladeSpan*Part).len(),(W.wound()-Hilt-BladeSpan*Spot).len());
        for(V Point:{Hilt,Tip,Jaw,Horn,DEStudio::Meters(Traveler->Palm(false)),W.wound(),B.hero().at(),
                    DEStudio::Meters(Lord->Prop->GetComponentTransform().TransformPosition(FVector(92,0,0)))})
        {
            V D=Point-W.victim.pos;
            EndingPose+=FString::Printf(TEXT(",%.6f,%.6f,%.6f"),D.dot(W.face),D.dot(W.side),D.z);
        }
        EndingPose+=TEXT("\n");
    }
    if(auto* Instance=Traveler->Body->GetAnimInstance())
    {
        Traveler->Expression.sendControls([&](const char* Key,float Weight)
        {
            FName Name(*FString::Printf(TEXT("ctrl_expressions_%s"),UTF8_TO_TCHAR(Key)));
            float Current=Instance->GetCurveValue(Name);
            FacialError=FMath::Max(FacialError,FMath::Abs(Current-Weight));Peak=FMath::Max(Peak,Current);++Reads;
        });
    }
    for(const auto& F:B.bodies)
    {
        if(!F.live())continue;
        const auto& Model=Scene.Models[F.id];
        const auto& C=F.act;
        bool Anchored=C.stopTime>=0&&C.clock==C.stopTime&&F.hold>0;
        if(F.wolf())
        {
            const auto& Pose=Scene.Poses[F.id];
            const auto& T=F.root;
            Tracks+=FString::Printf(TEXT("%d,%d,%.5f,%.5f,%.5f,%.5f,%d,%.6f,%s,%d,%d"),B.tick,F.id,
                T.pos.x,T.pos.y,T.pos.z,T.dir.yaw(),Pose.Gait,Pose.Phase,UTF8_TO_TCHAR(Describe(C.action).key),
                int(!C.busy()&&F.stun<=0&&F.hurtAge>.436f),int(Anchored));
            for(const auto* Label:{TEXT("fingers_L"),TEXT("fingers_R"),TEXT("toes_L"),TEXT("toes_R")})
            {
                const V Paw=DEStudio::Meters(Model->Marker(Label));
                const auto Ground=B.map.project(Paw);
                Tracks+=FString::Printf(TEXT(",%.5f,%.5f,%.5f"),Paw.x,Paw.y,Paw.z-Ground.z);
            }
            double Upper=-1,Lower=-1;
            if(Anchored)
            {
                const auto& Move=B.book[C.action];
                auto Edge=Move.at(C.view(C.clock)).world(C.viewRoot(T,C.clock));
                Upper=10.*FVector::Distance(DEStudio::Cm(Edge.grip),Model->Marker(TEXT("Fang")));
                Lower=10.*FVector::Distance(DEStudio::Cm(Edge.end),Model->Marker(TEXT("Tusk")));
            }
            if(MeasurePads)
            {
                if(!Bound)
                {
                    const FReferenceSkeleton& Ref=Model->Body->GetSkeletalMeshAsset()->GetRefSkeleton();
                    const auto& Body=Model->Body;
                    const TCHAR* Tip[]={TEXT("fingers_L"),TEXT("fingers_R"),TEXT("toes_L"),TEXT("toes_R")};
                    const TCHAR* Mid[]={TEXT("hand_L"),TEXT("hand_R"),TEXT("foot_L"),TEXT("foot_R")};
                    for(int I=0;I<4;++I)
                    {
                        TipId[I]=Body->GetBoneIndex(Tip[I]);MidId[I]=Body->GetBoneIndex(Mid[I]);
                        if(TipId[I]<0||MidId[I]<0)return;
                        Soles[I].Fit(I,Ref,TipId[I],MidId[I]);
                    }
                    Bound=true;
                }
                for(int I=0;I<4;++I)
                {
                    auto Toe=Model->Body->GetBoneTransform(TipId[I]);
                    auto Middle=Model->Body->GetBoneTransform(MidId[I]);
                    V Contact{},Centroid{};float Low=999;
                    for(int32 J=0;J<DEGround::FPawSole::Contacts;++J)
                    {
                        V Point=DEStudio::Meters(Soles[I].Skin(J,Toe,Middle));
                        float H=Point.z-B.map.level(Point);
                        if(H<Low){Low=H;Contact=Point;}
                        Centroid+=Point;
                    }
                    Centroid=Centroid/DEGround::FPawSole::Contacts;
                    Pads+=FString::Printf(TEXT("%d,%d,%d,%d,%s,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.4f,%.4f,%.5f\n"),
                        B.tick,F.id,I,Pose.Gait,UTF8_TO_TCHAR(Describe(C.action).key),C.view(C.clock),F.hurtAge,Low,
                        Centroid.x,Centroid.y,Contact.x,Contact.y,Upper,Lower,F.pull);
                }
            }
            Tracks+=FString::Printf(TEXT(",%.5f,%.5f\n"),Upper,Lower);
            continue;
        }
        const double Primary=10.*FVector::Distance(Model->Palm(true),Model->GripWorld(true));
        Boots+=FString::Printf(TEXT("%d,%d,%.5f,%.5f,%.5f,%.5f,%.4f,%s,%d,%.4f,%.4f,%d"),
            B.tick,F.id,F.at().x,F.at().y,F.at().z,F.dir().yaw(),F.root.size,UTF8_TO_TCHAR(Describe(C.action).key),
            int(!C.busy()&&F.stun<=0&&F.hurtAge>.4f),F.hop,F.lift,int(Anchored));
        for(const auto* Label:{TEXT("Foot_L"),TEXT("Foot_R")})
        {
            auto Socket=Model->Body->GetSocketTransform(Label);
            for(float Offset:{-3.f,-20.9f,8.4f})
            {
                const V Sole=DEStudio::Meters(Socket.TransformPosition(FVector(0,Offset,-11.8)));
                Boots+=FString::Printf(TEXT(",%.5f,%.5f,%.5f"),Sole.x,Sole.y,Sole.z-B.map.level(Sole));
            }
        }
        Boots+=TEXT("\n");
        const double Rear=10.*FVector::Distance(Model->Palm(false),Model->GripWorld(false));
        const auto* Weapon=Model->Prop.Get();
#if WITH_EDITOR
        if(Tailor&&F.primary()&&Model->Pinions->IsVisible()&&Model->Pinions->GetSkeletalMeshAsset())
        {
            // Measure the equipped axe in wing-local space. The offline
            // check reads the exported triangles at these exact weights.
            const auto* Wings=Model->Pinions.Get();
            const FMatrix Local=Weapon->GetComponentTransform().ToMatrixWithScale()
                *Wings->GetComponentTransform().ToInverseMatrixWithScale();
            FString Row=FString::Printf(TEXT("%d %.7f %s"),B.tick,C.clock,
                C.busy()?UTF8_TO_TCHAR(Describe(C.action).key):TEXT("None"));
            for(int32 Col=0;Col<3;++Col)
                for(int32 Axis=0;Axis<4;++Axis)Row+=FString::Printf(TEXT(" %.8f"),Local.M[Axis][Col]);
            for(const auto& Morph:Wings->GetSkeletalMeshAsset()->GetMorphTargets())
                if(Morph)Row+=FString::Printf(TEXT(" %s=%.7f"),*Morph->GetName(),Wings->GetMorphTarget(Morph->GetFName()));
            const FMatrix Global=Wings->GetComponentTransform().ToMatrixWithScale();
            Row+=TEXT(" world");
            for(int32 Col=0;Col<3;++Col)
                for(int32 Axis=0;Axis<4;++Axis)Row+=FString::Printf(TEXT(" %.7f"),Global.M[Axis][Col]);
            Row+=FString::Printf(TEXT(" %.5f"),100*B.map.level(F.at()));
            UE_LOG(LogTemp,Display,TEXT("DMLAB flight %s"),*Row);
        }
#endif
        const double Endpoint=Weapon->GetStaticMesh()->GetBoundingBox().Max.X;
        const auto& Transform=Weapon->GetComponentTransform();
        const FVector Tip=Transform.TransformPosition(FVector(Endpoint,0.,0.));
        const double Axial=Weapon->GetRelativeScale3D().X;
        const FVector Marker=Transform.TransformPosition(FVector((F.traveler()?177.8:119.6)/Axial,0.,0.));
        double TipError=-1,MarkerError=-1;
        if(Anchored)
        {
            const auto& tr=B.book[C.action];
            const float T=C.view(C.clock);
            auto Expected=tr.at(T).world(C.viewRoot(F.root,C.clock)).end;
            Expected.z+=Grade(C.action,tr.time,T,C.grade);
            TipError=10.*FVector::Distance(DEStudio::Cm(Expected),Tip);
            MarkerError=10.*FVector::Distance(DEStudio::Cm(Expected),Marker);
        }
        // Extremes of the fitted skull mesh in Helm space, sampled in Blender.
        // Measure the rendered pose against the HUD without feeding the result
        // back into the camera or gameplay.
        float Top=-2,Overlap=0,Mask=-2,Centered=0,FaceOverlap=0;
        const auto& UI=Scene.Desk.Layout;
        const float PlateCenter=Scene.Threat.center(UI.CX);
        const auto& Screen=Scene.CameraRig.display;
        if(F.primary())
        {
            const FVector Tips[]={
                FVector(-22.34,-7.32,49.10),
                FVector(-28.34,25.31,60.33),
                FVector(-38.74,9.20,65.17),
                FVector(26.52,6.62,66.46),
                FVector(25.70,3.81,66.85),
                FVector(10.72,-12.44,52.98),
                FVector(22.73,-7.83,53.39),
                FVector(37.44,0.98,57.38),
                FVector(29.34,23.80,61.83),
                FVector(38.60,6.82,64.94),
                FVector(36.65,17.27,63.30)
            };
            auto Skull=Model->Body->GetSocketTransform(TEXT("Helm"));
            const auto Face=Screen.project(DEStudio::Meters(Skull.TransformPosition(FVector(0,-13,12))));
            Mask=Face.y;
            const bool Caption=F.stun>.01f||(C.busy()&&C.action!=Action::HartUnseal&&C.clock<B.book.time(C.action).shut&&
                 (!Ordinary(C.action)||C.action==Action::HartLowSweep||C.action==Action::HartStomp||C.action==Action::HartHartCharge));
            auto Margin=[&](float Offset)
            {
                const float Left=FMath::Abs(Offset);
                return (Caption&&Left<150)?152.f:Left<329?106.f:0.f;
            };
            auto Contact=[&](V UV,float Center)
            {
                const float Scale=Scene.Threat.scale(UI.CX);
                const float Dx=FMath::Abs(UI.CX*(1+UV.x)-Center);
                const float Base=(Caption&&Dx<150)?50.f+102.f*Scale:Dx<329.f*Scale?8.f+98.f*Scale:0.f;
                return Base>0?FMath::Max(0.f,Base-(1-UV.y)*UI.CY):0.f;
            };
            FaceOverlap=Contact(Face,PlateCenter);
            const FVector* Rack=Tips;
            int32 Samples=UE_ARRAY_COUNT(Tips);
            const FName Rig=Model->Body->GetSkeletalMeshAsset()->GetFName();
            if(Rig==TEXT("SK_WardenC")||Rig==TEXT("SK_WardenGiantC"))
            {
                Rack=F.giant?DEReview::WardenGiantCRack:DEReview::WardenCRack;
                Samples=F.giant?UE_ARRAY_COUNT(DEReview::WardenGiantCRack):UE_ARRAY_COUNT(DEReview::WardenCRack);
            }
            else if(!Model->Library->FieldDress)
            {
                Rack=F.giant?DEReview::AscendantRack:DEReview::SentryRack;
                Samples=F.giant?UE_ARRAY_COUNT(DEReview::AscendantRack):UE_ARRAY_COUNT(DEReview::SentryRack);
            }
            for(int32 J=0;J<Samples;++J)
            {
                auto UV=Screen.project(DEStudio::Meters(Skull.TransformPosition(Rack[J])));
                Top=FMath::Max(Top,UV.y);
                // Keep the original centered estimate as a separate regression metric.
                Centered=FMath::Max(Centered,Margin(UI.CX*UV.x)-(1-UV.y)*UI.CY);
                Overlap=FMath::Max(Overlap,Contact(UV,PlateCenter));
            }
        }
        const bool Sling=F.busy(Action::HeroStormHammer)||F.busy(Action::HeroChainHook)||F.busy(Action::HartFireFlask)||
            F.busy(Action::HartEchoCall)||F.busy(Action::HartFireFront);
        const double Support=Sling?10.*FVector::Distance(Model->Palm(false),DEStudio::Cm(F.motion().pose(B.book,1).offhand)):-1.;
        double PostError=-1,SpikeHeight=-1;
        const bool Beam=C.action==Action::HartJudgement;
        if(F.giant&&((Beam&&C.clock>=Rule::Caution&&C.clock<=Rule::Caution+Rule::Circuit)||
           (C.action==Action::HartStormRift&&C.clock>=Rule::Strike&&C.clock<=Rule::Strike+.241f)))
        {
            // A check on the rendered mesh, independent of both wrist targets.
            const auto Coal=DEStudio::Meters(Transform.TransformPosition(FVector(100.*Ritual::Coal/Axial,0,0)));
            const auto Post=Beam?C.goal:F.at()+C.heading*Rule::WaveLead;
            PostError=1000.*Gap(Coal,Post);
            SpikeHeight=Marker.Z-100.*B.map.level(DEStudio::Meters(Marker));
        }
        Markers+=FString::Printf(TEXT("%d,%d,%s,%d,%.5f,%.5f,%.5f,%.5f,%.4f,%.5f,%.5f,%.5f,%d,%.6f,%.3f,%.6f,%.6f,%.3f,%.3f,%.3f,%.5f,%.4f,%.5f\n"),B.tick,F.id,
            UTF8_TO_TCHAR(Describe(C.action).key),int(Anchored),TipError,MarkerError,Primary,Rear,Model->Grasp.grip,Endpoint*Axial,
            Support,Sling?C.clock:-1.f,int(C.released),Top,Overlap,Mask,Screen.project(B.hero().at()).y,Centered,FaceOverlap,PlateCenter,PostError,SpikeHeight,C.clock);
    }
}
