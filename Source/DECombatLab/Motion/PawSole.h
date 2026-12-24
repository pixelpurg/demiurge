#pragma once
#include "CoreMinimal.h"
#include "ReferenceSkeleton.h"

namespace DEGround
{
// Twelve real vertices per paw capture the plantar support of the licensed
// rig. Distal is a blend weight, not an invented radius around the toe joint.
struct SolePoint
{
    float X,Y,Z,Distal;
};
#include "Motion/Soles.inl"

struct FPawSole
{
    struct FBind { FVector Toe,Middle; };
    static constexpr int32 Contacts=sizeof(SoleSamples[0])/sizeof(SolePoint);
    FBind Samples[Contacts];
    int32 Leg=0;
    static FTransform Bind(const FReferenceSkeleton& Ref,int32 Id)
    {
        auto Pose=Ref.GetRefBonePose()[Id];
        for(int32 Parent=Ref.GetParentIndex(Id);Parent>=0;Parent=Ref.GetParentIndex(Parent))
            Pose*=Ref.GetRefBonePose()[Parent];
        return Pose;
    }
    void Fit(int32 Id,const FReferenceSkeleton& Ref,int32 ToeIndex,int32 MiddleIndex)
    {
        Leg=Id;
        const FTransform Toe=Bind(Ref,ToeIndex),Middle=Bind(Ref,MiddleIndex);
        for(int32 J=0;J<Contacts;++J)
        {
            const auto& Pt=SoleSamples[Leg][J];
            FVector V(Pt.X,Pt.Y,Pt.Z);
            Samples[J]={Toe.InverseTransformPosition(V),Middle.InverseTransformPosition(V)};
        }
    }
    FVector Skin(int32 J,const FTransform& Toe,const FTransform& Middle)const
    {
        const auto& B=Samples[J];
        return FMath::Lerp(Middle.TransformPosition(B.Middle),Toe.TransformPosition(B.Toe),
            double(SoleSamples[Leg][J].Distal));
    }
};
}
