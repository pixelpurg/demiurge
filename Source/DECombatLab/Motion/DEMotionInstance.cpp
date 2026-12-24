#include "Motion/DEMotionInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationAsset.h"
#include "BonePose.h"
#include "BoneContainer.h"
#include "ReferenceSkeleton.h"
#include "Motion/Drape.h"
#include "Motion/Tread.h"
#include "Motion/PackStride.h"
#include "Motion/PawSole.h"
#include "Motion/PawPrint.h"
#include "Motion/Support.h"
#include "Motion/AxeArm.h"
#include "Motion/AxeGuides.h"
#include "Motion/PlateClearance.h"

namespace DELayer
{
using Demi::V;
static FVector Cm(V P){return FVector(P.x*100.,P.y*100.,P.z*100.);}
static V Meters(const FVector& P){return V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};}

struct FLayout
{
    int32 Hip=-1,Chest=-1,Head=-1,Mantle=-1;
    int32 Arm[2][3]{{-1,-1,-1},{-1,-1,-1}};
    int32 Leg[2][3]{{-1,-1,-1},{-1,-1,-1}};
    int32 Drape[18]{};
    int32 Pads[4][5]{};
    DEGround::FPawSole Soles[4];
    int32 Nape=-1,Atlas=-1,Ears[2]{};
    TArray<int32> Parent;
    TArray<uint8> Masks;
    bool Humanoid=false,HasCloth=false,Pack=false;
    bool Inside(int32 Bone,int32 Ancestor)const
    {
        if(Ancestor<0)return false;
        while(Bone>=0)
        {
            if(Bone==Ancestor)return true;
            Bone=Parent[Bone];
        }
        return false;
    }
    void Fit(const FBoneContainer& Bones,int32 N)
    {
        Parent.SetNum(N);Masks.SetNum(N);
        TMap<FName,int32> ByName;
        for(int32 I=0;I<N;++I)
        {
            FCompactPoseBoneIndex Id(I);
            Parent[I]=Bones.GetParentBoneIndex(Id).GetInt();
            int32 MeshId=Bones.GetBoneIndicesArray()[I];
            ByName.Add(Bones.GetReferenceSkeleton().GetBoneName(MeshId),I);
        }
        auto Get=[&](const TCHAR* Name){
            const int32* Found=ByName.Find(FName(Name));return Found?*Found:INDEX_NONE;
        };
        Hip=Get(TEXT("Hips"));Chest=Get(TEXT("Cuirass"));Head=Get(TEXT("Helm"));Mantle=Get(TEXT("Mantle"));
        Humanoid=Hip>=0&&Chest>=0&&Head>=0&&Mantle>=0;
        for(int32 I=0;I<2;++I)
        {
            const FString End=I?TEXT("_R"):TEXT("_L");
            int32 K=0;
            for(auto* Part:{TEXT("Shoulder"),TEXT("Bracer"),TEXT("Gauntlet")})
            {
                int32 Id=Get(*(FString(Part)+End));Arm[I][K++]=Id;Humanoid&=Id>=0;
            }
            K=0;
            for(auto* Part:{TEXT("Thigh"),TEXT("Greave"),TEXT("Foot")})
            {
                int32 Id=Get(*(FString(Part)+End));Leg[I][K++]=Id;Humanoid&=Id>=0;
            }
        }
        Nape=Get(TEXT("neck_01"));Atlas=Get(TEXT("neck_03"));
        Pack=!Humanoid&&Nape>=0&&Atlas>=0;
        if(Pack)for(int32 I=0;I<2;++I)
        {
            const FString End=I?TEXT("_R"):TEXT("_L");
            Ears[I]=Get(*(FString(TEXT("ear_01"))+End));
            int32 K=0;
            for(auto* Part:{TEXT("scapula"),TEXT("upperarm"),TEXT("forearm"),TEXT("hand"),TEXT("fingers")})
            {
                int32 Id=Get(*(FString(Part)+End));Pads[I][K++]=Id;Pack&=Id>=0;
            }
            K=0;
            for(auto* Part:{TEXT("thigh"),TEXT("shin"),TEXT("foot"),TEXT("toes")})
            {
                int32 Id=Get(*(FString(Part)+End));Pads[I+2][K++]=Id;Pack&=Id>=0;
            }
        }
        if(Pack)for(int32 I=0;I<4;++I)
        {
            const int K=I<2?4:3;
            const auto& Ids=Bones.GetBoneIndicesArray();
            Soles[I].Fit(I,Bones.GetReferenceSkeleton(),Ids[Pads[I][K]],Ids[Pads[I][K-1]]);
        }
        const int32 Thorax=Pack?Get(TEXT("spine_01")):INDEX_NONE;
        const int32 Tail=Pack?Get(TEXT("tail_01")):INDEX_NONE;
        HasCloth=Humanoid;
        for(int32 I=0;I<18;++I)
        {
            Drape[I]=Get(*FString::Printf(TEXT("Drape_%c%d"),TEXT("LCR")[I/6],1+I%6));
            HasCloth&=Drape[I]>=0;
        }
        for(int32 I=0;I<N;++I)
        {
            bool Top=Inside(I,Chest),Hand=Inside(I,Arm[0][0])||Inside(I,Arm[1][0]);
            // A second take for a jump or charge supplies the legs. Its root and pelvic yaw
            // would also rotate the sword arm, even though the strike already carries the body.
            bool Legs=Inside(I,Leg[0][0])||Inside(I,Leg[1][0]);
            if(Pack)
            {
                // Let the jaw, hackles and spine answer a glancing hit without
                // interrupting four separate stance clocks beneath them.
                const bool Trunk=(Inside(I,Thorax)||Inside(I,Nape)||Inside(I,Tail))&&
                    !Inside(I,Pads[0][0])&&!Inside(I,Pads[1][0]);
                Masks[I]=uint8(1|(Trunk?2:0));
                continue;
            }
            Masks[I]=uint8(1|(Top?2:0)|(Legs?4:0)|(Hand?8:0)|(Inside(I,Head)?16:0)|((Top&&!Hand)?32:0));
        }
    }
};

// The guide contains desired wrist and elbow directions, not poses.
// Reconstruct the actual limb lengths for this frame of the blended rig.
using Demi::Haft::ArmClips;
struct FArmPair
{
    Demi::Haft::Guide Arm[2];
    float Counter=0,Turn=0;
    bool Found=false;

    void blend(const FArmPair& Source,float Share)
    {
        if(!Source.Found)return;
        if(!Found||Share>=.99999f){*this=Source;return;}
        Counter=Demi::Mix(Counter,Source.Counter,Share);
        Turn=Demi::Mix(Turn,Source.Turn,Share);
        for(int32 I=0;I<2;++I)
        {
            Arm[I].down=Mix(Arm[I].down,Source.Arm[I].down,Share);
            Arm[I].pole=Mix(Arm[I].pole,Source.Arm[I].pole,Share);
            Arm[I].forward=Demi::Mix(Arm[I].forward,Source.Arm[I].forward,Share);
            Arm[I].lower=Demi::Mix(Arm[I].lower,Source.Arm[I].lower,Share);
        }
    }
    static FArmPair Sample(const FDEMotionPacket& Packet)
    {
        static const TMap<FName,int32> Lookup=[](){
            TMap<FName,int32> Bank;
            for(int32 I=0;I<int32(UE_ARRAY_COUNT(ArmClips));++I)Bank.Add(FName(UTF8_TO_TCHAR(ArmClips[I].Sequence)),I);
            return Bank;
        }();
        FArmPair Pair;
        for(int32 I=0;I<Packet.Count;++I)
        {
            const auto& Layer=Packet.Layers[I];
            if(!Layer.Clip||Layer.Mask==EDEArticulation::Lower||Layer.Mask==EDEArticulation::Face||
                Layer.Mask==EDEArticulation::Shoulders)continue;
            const int32* Id=Lookup.Find(Layer.Clip->GetFName());
            if(!Id)continue;
            const Demi::Haft::ArmSample Read(ArmClips[*Id],Layer.Phase);
            FArmPair Pose;
            Pose.Counter=Read.read(12)*18.f;
            Pose.Turn=Read.read(13)*.54f;
            Pose.Found=true;
            for(int32 Side=0;Side<2;++Side)Pose.Arm[Side]={Read.vec(Side*6),Read.vec(Side*6+3),
                Read.read(17+Side*2)*6.f,Read.read(18+Side*2)*6.f};
            Pair.blend(Pose,Layer.Weight);
        }
        return Pair;
    }
};

struct FInertia
{
    FArmPair ArmOrigin{},ArmGuide{};
    uint32 ArmIndex=0;
    float ArmJoin=1;
    float PlateRoom=0;
    Demi::Fabric Cloth;
    Demi::Haft::Memory Wrists[2];
    Demi::FootPin Pins[2];
    Demi::Support Insoles[2];
    Demi::PadDrive::Paw Pads[4];
    float Loaded[4]{};
    Demi::PawPrint Marks[4];
    V Previous[2]{},Footfall[2]{};
    float LastLoad[2]{};
    bool BootReady[2]{};
    bool Placed=false;
};
// Work in actor-relative centimetres while solving chains. Convert back to bone-local transforms just once.
struct FBody
{
    const FLayout& B;
    const FDEMotionPacket& P;
    TArray<FTransform>& CS;
    FInertia& Dynamics;
    FVector Pos(int32 Id)const{return CS[Id].GetLocation();}
    void Apply(int32 Id,FQuat Swing,FVector Shift=FVector::ZeroVector)
    {
        if(Id<0)return;
        const FVector Pivot=Pos(Id);
        Swing.Normalize();
        for(int32 K=Id;K<CS.Num();++K)
        {
            if(!B.Inside(K,Id))continue;
            CS[K].SetLocation(Pivot+Shift+Swing.RotateVector(Pos(K)-Pivot));
            CS[K].SetRotation((Swing*CS[K].GetRotation()).GetNormalized());
        }
    }
    // The specified pole is a preference. Keep the bend plane of the authored pose through full extension.
    void TwoBone(const int32* Chain,FVector Goal,FVector Pole,FQuat Tip,float Alpha)
    {
        if(Alpha<=.0001f)return;
        int32 A=Chain[0],K=Chain[1],C=Chain[2];
        FVector Start=Pos(A),Middle=Pos(K),End=Pos(C);
        const double U=(Middle-Start).Size(),L=(End-Middle).Size();
        if(U<.01||L<.01)return;
        FVector Target=FMath::Lerp(End,Goal,double(Alpha));
        FVector Direction=Target-Start;
        double Length=Direction.Size();
        if(Length<.01)return;
        Direction/=Length;
        double Reach=FMath::Clamp(Length,FMath::Abs(U-L)+.02,U+L-.03);
        double Along=(U*U-L*L+Reach*Reach)/(2*Reach);
        FVector Bend=FVector::VectorPlaneProject(Middle-Start,Direction);
        FVector Guide=FVector::VectorPlaneProject(Pole,Direction).GetSafeNormal();
        if(Bend.SizeSquared()<.1)Bend=Guide;
        else Bend+=Guide*(1.65*Alpha);
        Bend.Normalize();
        FVector Hinge=Start+Direction*Along+Bend*FMath::Sqrt(FMath::Max(0.,U*U-Along*Along));
        FVector Effector=Start+Direction*Reach;
        FQuat Desired=FQuat::Slerp(CS[C].GetRotation(),Tip,Alpha).GetNormalized();
        Apply(A,FQuat::FindBetweenVectors(Middle-Start,Hinge-Start));
        Apply(K,FQuat::FindBetweenVectors(Pos(C)-Pos(K),Effector-Hinge));
        if(Length>Reach&&Length-Reach<1.63)CS[C].AddToTranslation(Target-Effector);
        CS[C].SetRotation(Desired);
    }
    // Roll a rigid sleeve around its own long axis. The elbow cup faces
    // away from the bend. The wrist can still turn inside the leather cuff.
    void Sleeve(int32 Bone,FVector Axle,FVector Face,float Side,double Alpha)
    {
        const FVector Shaft=Axle.GetSafeNormal();
        const FVector X=CS[Bone].GetRotation().GetAxisX()*Side;
        FVector From=FVector::VectorPlaneProject(X,Shaft);
        FVector Toward=FVector::VectorPlaneProject(Face,Shaft);
        const double Strength=Toward.Size();
        if(!From.Normalize()||!Toward.Normalize())return;
        const double Angle=FMath::Atan2(FVector::DotProduct(Shaft,FVector::CrossProduct(From,Toward)),FVector::DotProduct(From,Toward));
        const double Weight=Alpha*FMath::Min(Strength/.245,1.);
        CS[Bone].SetRotation((FQuat(Shaft,Angle*Weight)*CS[Bone].GetRotation()).GetNormalized());
    }
    float AxeArm(int32 I,FVector Contact,FVector Direction,double Amount)
    {
        const int32* C=B.Arm[I];
        const int32 Shoulder=C[0],Bracer=C[1],Hand=C[2];
        const FVector A=Pos(Shoulder),E=Pos(Bracer),W=Pos(Hand);
        const double Upper=(E-A).Size(),Lower=(W-E).Size();
        if(Upper<1.||Lower<1.)return 0.f;
        auto Raw=[](FVector Pnt){return V{float(Pnt.X),float(Pnt.Y),float(Pnt.Z)};};
        auto Vec=[](V Pnt){return FVector(Pnt.x,Pnt.y,Pnt.z);};
        const float Sign=I?1.f:-1.f;
        const FQuat Torso=CS[B.Chest].GetRotation();
        const FVector Outer=Torso.GetAxisX()*Sign;
        auto& Prev=Dynamics.Wrists[I];
        Demi::Haft::Link Link{Raw(A),Raw(E),Raw(Direction),Raw(Contact),Raw(Outer),Raw(-Torso.GetAxisY()),
            Raw(FVector::UpVector),float(Upper),float(Lower),Sign};
        const V Plate=Raw(Pos(B.Chest));
        auto Fit=Dynamics.ArmGuide.Found?
            Demi::Haft::follow(Link,Dynamics.ArmGuide.Arm[I],Prev,P.Delta,Raw(Torso.GetAxisZ())):
            Demi::Haft::solve(Link,Prev,P.Delta,P.Shaft.Driven>0?&Plate:nullptr);
        Prev={Fit.down,Fit.pole,Link.shaft,Fit.axis,true};
        // Keep the original guide for the next frame. Relief is solved
        // only from the current pose, so it cannot accumulate as drift.
        float Depth=0;
        if(P.King)
        {
            const auto& Haft=P.Shaft;
            const V Rear=Raw(Cm(Haft.Center))-Link.shaft*(100.f*Haft.Gap);
            if(Haft.Settle>0.f&&I==1)Demi::Haft::unwind(Link,Fit);
            Demi::Haft::foldAroundPlate(Link,Fit,Rear,Demi::Sat(Haft.Alpha*Haft.Support));
            Depth=Demi::Haft::breastplate(Link,Fit,Raw(Pos(B.Chest)),Raw(Torso.GetAxisZ()));
        }
        const FVector Knuckles=Vec(Fit.down);
        const FVector Back=FVector::CrossProduct(Direction,Knuckles).GetSafeNormal();
        const FQuat Palm=FRotationMatrix::MakeFromXY(Back,-Direction).ToQuat();
        // Ease the same complete solution into the source take as the
        // supporting fingers close. Both link lengths remain independent.
        FVector NewBase=A+Vec(Fit.slide)*Amount;
        FVector Joint=Vec(Fit.bend),Wrist=Vec(Fit.tip);
        if(Amount<.99999)
        {
            const FVector Raised=FMath::Lerp(E-A,Joint-(A+Vec(Fit.slide)),Amount);
            const FVector Twist=FMath::Lerp(W-E,Wrist-Joint,Amount);
            Joint=NewBase+Raised.GetSafeNormal()*Upper;
            Wrist=Joint+Twist.GetSafeNormal()*Lower;
        }
        Apply(Shoulder,FQuat::FindBetweenVectors(E-A,Joint-NewBase),NewBase-A);
        Apply(Bracer,FQuat::FindBetweenVectors(Pos(Hand)-Pos(Bracer),Wrist-Joint));
        const FVector UpperAxis=(Joint-NewBase).GetSafeNormal();
        const FVector LowerAxis=(Wrist-Joint).GetSafeNormal();
        // Turn the pauldron, upper sleeve and elbow face independently
        // of axe roll. No twist is passed to the weapon or the fingers.
        Sleeve(Shoulder,UpperAxis,Outer-.29*LowerAxis,Sign,Amount);
        Sleeve(Bracer,LowerAxis,.79*Outer+.816*UpperAxis+.11*Back*Sign,Sign,Amount);
        CS[Hand].SetRotation(FQuat::Slerp(CS[Hand].GetRotation(),Palm,Amount).GetNormalized());
        return Depth*float(Amount);
    }
    void Gloves()
    {
        const FDEShaft& S=P.Shaft;
        if(!P.King||!S.Axe||S.Alpha<.0001f)Dynamics.PlateRoom=0.f;
        if(S.Alpha<.0001f){Dynamics.Wrists[0]={};Dynamics.Wrists[1]={};return;}
        if(S.Axe)
        {
            if(Dynamics.ArmIndex!=P.Take)
            {
                Dynamics.ArmIndex=P.Take;
                Dynamics.ArmOrigin=Dynamics.ArmGuide;
                Dynamics.ArmJoin=0;
            }
            Dynamics.ArmJoin+=P.Delta;
            // Two-hand plants and their linked recoveries have continuous
            // contacts outside the baked release guide. Follow the actual
            // sockets from the last solved arm, preserving twist history.
            const auto Next=S.Driven>.001f?FArmPair{}:FArmPair::Sample(P);
            const float Window=FMath::Max(P.Fade,S.Settle);
            const float Join=Window>.0001f?Demi::Ease(0,Window,Dynamics.ArmJoin):1.f;
            if(S.Driven>.001f||Join>.99999f||!Dynamics.ArmOrigin.Found)Dynamics.ArmGuide=Next;
            else
            {
                Dynamics.ArmGuide=Dynamics.ArmOrigin;
                Dynamics.ArmGuide.blend(Next,Join);
                if(S.Settle>0.f&&Next.Found)
                {
                    // After an abrupt interruption, roll the knuckles over the
                    // haft on the journey back. Opposing rolls can cancel
                    // under linear interpolation and invert a loaded wrist.
                    for(int32 I=0;I<2;++I)
                    {
                        const auto A=Dynamics.ArmOrigin.Arm[I].down;
                        const auto Z=Next.Arm[I].down;
                        const float Opposed=Demi::Ease(.18f,.9f,-A.dot(Z));
                        const float Arc=4.f*Join*(1.f-Join)*Opposed;
                        Dynamics.ArmGuide.Arm[I].down+=Demi::Up*(Arc*.905f);
                    }
                }
            }
            // Turn the ribcage away from the returning fists. The active
            // blade track, root and timing stay independent of this lean.
            const auto& Guide=Dynamics.ArmGuide;
            if(Guide.Found&&(FMath::Abs(Guide.Counter)>.0001f||FMath::Abs(Guide.Turn)>.0001f))
            {
                const FQuat Spine=CS[B.Chest].GetRotation();
                FQuat Tilt(Spine.GetAxisX(),-.0183*Guide.Counter);
                FQuat Turn(Spine.GetAxisZ(),Guide.Turn);
                Apply(B.Chest,Turn*Tilt,Spine.GetAxisY()*(.292*Guide.Counter));
            }
        }
        // Each glove has a calibrated thumb twist with its own socket.
        FVector NewDir=Cm(S.Direction).GetSafeNormal();
        if(NewDir.IsNearlyZero())return;
        const FVector Side=FVector::VectorPlaneProject(Cm(S.Side),NewDir).GetSafeNormal();
        if(Side.IsNearlyZero())return;
        const double Bevel=S.Axe?0.:UE_PI/12.;
        FVector Goals[2],Socket[2],Offset[2];
        FQuat Palm[2];
        double Weights[2]={S.Alpha*S.Support,S.Alpha};
        for(int32 I=0;I<2;++I)
        {
            Offset[I]=I?S.FrontPad:S.RearPad;
            Socket[I]=Cm(S.Center)-(I?FVector::ZeroVector:NewDir*(100.*S.Gap));
            const double Twist=S.Roll+(I?0.:(S.Axe?83.:120.)*UE_PI/180.);
            const FVector Thumb=FQuat(NewDir,Twist).RotateVector(Side);
            const FVector PalmAxis=-NewDir*FMath::Cos(Bevel)-FVector::CrossProduct(NewDir,Thumb)*FMath::Sin(Bevel);
            Palm[I]=FRotationMatrix::MakeFromXY(Thumb,PalmAxis).ToQuat();
            Goals[I]=Socket[I]-Palm[I].RotateVector(Offset[I]);
        }
        // Body recoil can move an outstretched giant hand tens of centimetres.
        // Keep the wrist rotation from the performance. Offset its palm pad back
        // onto the independently sampled throw rather than pinning the torso.
        if(S.Carry>.0001f)
        {
            const double Pin=S.Carry*(1.-S.Support);
            const double Influence=Weights[0]+Pin;
            if(Influence>.0001)
            {
                const double Weight=Pin/Influence;
                Socket[0]=FMath::Lerp(Socket[0],Cm(S.FreePalm),Weight);
                Palm[0]=FQuat::Slerp(Palm[0],CS[B.Arm[0][2]].GetRotation(),Weight).GetNormalized();
                Goals[0]=Socket[0]-Palm[0].RotateVector(Offset[0]);
                Weights[0]=FMath::Min(1.,Influence);
            }
        }
        // The workshop rig has no separate clavicle link. Bring the breastplate into a long
        // reach, then protract each shoulder under its pauldron before solving the elbow.
        auto Extension=[&](int I)
        {
            const int32* C=B.Arm[I];
            FVector Goal=FMath::Lerp(Pos(C[2]),Goals[I],Weights[I]);
            double Span=FVector::Dist(Pos(C[0]),Pos(C[1]))+FVector::Dist(Pos(C[1]),Pos(C[2]))-.15;
            FVector Axis=Goal-Pos(C[0]);
            return Axis-Axis.GetClampedToMaxSize(Span);
        };
        FVector Reach[2]={Extension(0),Extension(1)};
        FVector Lead=Reach[0].SizeSquared()>Reach[1].SizeSquared()?Reach[0]:Reach[1];
        FVector ExtensionOfSpine=(Lead-Lead.GetClampedToMaxSize(2.6)).GetClampedToMaxSize(6.2);
        if(!(S.Axe&&Dynamics.ArmGuide.Found&&S.Carry<.0001f)&&!ExtensionOfSpine.IsNearlyZero())
        {
            FVector Spine=Pos(B.Chest)-Pos(B.Hip);
            FQuat Tilt=FQuat::FindBetweenVectors(Spine,Spine+ExtensionOfSpine*.32);
            Apply(B.Chest,Tilt,ExtensionOfSpine*.83);
        }
        float Demand=0;
        for(int32 I=0;I<2;++I)
        {
            const int32* C=B.Arm[I];
            if(S.Axe&&(I==1||S.Carry<.0001f))
            {
                if(Weights[I]>.0001)Demand=FMath::Max(Demand,AxeArm(I,Socket[I],NewDir,Weights[I]));
                else Dynamics.Wrists[I]={};
                continue;
            }
            Dynamics.Wrists[I]={};
            FVector Extra=Extension(I);
            Apply(C[0],FQuat::Identity,Extra.GetClampedToMaxSize(5.7));
            if(Weights[I]>.998&&Extra.SizeSquared()>5.7*5.7)
            {
                FVector OffsetNow=Socket[I]-Goals[I];
                FVector ToGrip=Socket[I]-Pos(C[0]);
                FQuat Relax=FQuat::FindBetweenVectors(OffsetNow,ToGrip);
                double Arc=FMath::Min(.5,(Extra.Size()-5.7)*.128);
                Palm[I]=(FQuat::Slerp(FQuat::Identity,Relax,FMath::Min(1.,Arc/FMath::Max(1.e-5,Relax.GetAngle())))*Palm[I]).GetNormalized();
                Goals[I]=Socket[I]-Palm[I].RotateVector(Offset[I]);
            }
            TwoBone(C,Goals[I],FVector(-.28,I?.6:-.6,-.8),Palm[I],Weights[I]);
        }
        if(P.King&&S.Axe)
        {
            float& Room=Dynamics.PlateRoom;
            Room=Demi::Haft::recoilRoom(Demand,Room,FMath::Max(0.f,P.Delta));
            if(Room>.002f)
            {
                // Preserve the complete arm and hand solutions. Only the
                // spine and its unpinned children follow the breastplate.
                const FVector Back=CS[B.Chest].GetRotation().GetAxisY()*Room;
                Apply(B.Chest,FQuat::Identity,Back);
                for(int32 I=0;I<2;++I)Apply(B.Arm[I][0],FQuat::Identity,-Back);
            }
        }
    }
    void Boots()
    {
        const auto& Root=P.Root;
        const auto Look=Root.dir;
        if(!P.Bedding.valid)for(auto& Insole:Dynamics.Insoles)Insole={};
        V Contacts[2]{};
        float Loaded[2]{};
        if(P.Bedding.valid)
        {
            for(int I=0;I<2;++I)
            {
                // Use the measured lower edge of the shoe. A turn around the ball
                // can lift the middle of the boot while the toe stays on the ground.
                const auto& T=CS[B.Leg[I][2]];
                float Beta=float(T.TransformVectorNoScale(FVector(0,-1,0)).Z);
                float Roll=Beta>0?-11.4f*Demi::Ease(.01f,.135f,Beta):17.9f*Demi::Ease(.01f,.104f,-Beta);
                Contacts[I]=Meters(T.TransformPosition(FVector(0,-3-Roll,-11.8)));
            }
            int SupportLeg=Contacts[0].z<=Contacts[1].z?0:1;
            float Flow=P.Displacement.flat().len()/FMath::Max(.001f,P.Delta);
            float Weight=1-Demi::Ease(.042f,.135f,Contacts[SupportLeg].z);
            if(P.TrackBoots)Weight*=1-Demi::Ease(1.74f,4.6f,Flow)*.62f;
            Loaded[SupportLeg]=Weight;
        }
        for(int I=0;I<2;++I)
        {
            int Foot=B.Leg[I][2];
            V Ankle=Meters(Pos(Foot));
            V Sole=Meters(CS[Foot].TransformPosition(FVector(0,-3,-11.8)));
            if(P.Bedding.valid)
            {
                const auto& Bed=P.Bedding;
                // The entire tread must clear the bank, including the two ends
                // when the centre of a giant boot is already on its downhill side.
                auto Clear=[&](FVector Goal,const FQuat& Q)
                {
                    float Raise=0;
                    for(double Offset:{-20.9,-3.,8.4})
                    {
                        V Tip=Meters(Goal+Q.RotateVector(FVector(0,Offset,-11.8)));
                        float Floor=Bed.at(Tip,P.Slope);
                        if(P.Airborne)Floor=Demi::Mix(Floor,Demi::Clamp(Floor,-.036f,.072f),
                            Demi::Ease(.01f,.27f,-P.GroundLevel));
                        Raise=FMath::Max(Raise,Floor-Tip.z);
                    }
                    Goal.Z+=100.*FMath::Min(Raise,.346f);
                    return Goal;
                };
                // Limit a discontinuity between the running take, the athlete's
                // jump takeoff and a steered swing in world space. Ordinary toe roll
                // and the air arc come from the authored pose. Never move the root.
                auto Transition=[&](FVector Goal,const FQuat& Spin)
                {
                    if(!P.CarryStride||!Dynamics.BootReady[I]||P.Delta<.00001f||P.Delta>.055f)return Goal;
                    const FVector Center=Spin.RotateVector(FVector(0,-3,-11.8));
                    V Target=Root.point(Meters(Goal+Center));
                    V Drift=Target-Dynamics.Footfall[I];
                    const float Speed=Drift.flat().len()/(P.Delta*Root.size);
                    const float Max=P.Airborne?10.7f:8.58f;
                    if(Speed>Max)
                    {
                        V Delta=Drift.flat()*(Max/Speed-1);
                        Goal+=Cm(Demi::YawBy(Delta,V{Look.x,-Look.y,0})/Root.size);
                    }
                    // When a late change of direction breaks a loaded plant, let
                    // the heel unload before translating the foot on the next step.
                    if(!P.Airborne&&Dynamics.LastLoad[I]<.012f&&Speed>.47f&&Speed<5.95f)
                    {
                        const V Middle=Meters(Goal+Center);
                        const float Here=Middle.z-Bed.at(Middle,P.Slope);
                        if(Here<.062f)
                        {
                            V Drag=Drift.flat()*(.33f/Speed-1);
                            float Grace=1-Demi::Ease(.013f,.056f,Here);
                            Goal+=Cm(Demi::YawBy(Drag,V{Look.x,-Look.y,0})*(Grace/Root.size));
                            Goal.Z+=Grace*FMath::Min(2.14f,P.Delta*121.f);
                        }
                    }
                    return Goal;
                };
                auto Remember=[&](){
                    const auto& Bone=CS[Foot];
                    V Center=Meters(Bone.TransformPosition(FVector(0,-3,-11.8)));
                    float Heel=Center.z-Bed.at(Center,P.Slope);
                    for(float Offset:{-20.9f,8.4f})
                    {
                        V Point=Meters(Bone.TransformPosition(FVector(0,Offset,-11.8)));
                        Heel=FMath::Min(Heel,Point.z-Bed.at(Point,P.Slope));
                    }
                    Dynamics.Footfall[I]=Root.point(Center);
                    Dynamics.LastLoad[I]=Heel;
                    Dynamics.BootReady[I]=true;
                };
                if(P.Airborne)
                {
                    // Crossing a cut with a landing can push the pelvis down.
                    // The ankles still clear the same low waves as the hurtbox.
                    Dynamics.Insoles[I]={};
                    auto Tip=CS[Foot].GetRotation();
                    FVector Target=Clear(Transition(Pos(Foot),Tip),Tip);
                    if(!Target.Equals(Pos(Foot),.01))
                        TwoBone(B.Leg[I],Target,FVector(1,I?.21:-.21,0),Tip,1);
                    Remember();
                    continue;
                }
                // Roll is a vertical constraint. Feeding a changing toe/heel sample
                // to the planar lock would translate the shoe as the pivot changes.
                float Bottom=Contacts[I].z;
                auto At=Dynamics.Insoles[I].plant({Sole,Bottom,P.TrackBoots,Loaded[I]},Root,Bed,P.Slope,P.Delta);
                const float Contact=1-Demi::Ease(.044f,.19f,Bottom);
                V X{.11f,0,0},Y{0,.11f,0};
                FVector Normal(Bed.at(At-X,P.Slope)-Bed.at(At+X,P.Slope),
                               Bed.at(At-Y,P.Slope)-Bed.at(At+Y,P.Slope),.22);
                Normal=FVector(Normal.X,Normal.Y,0).GetClampedToMaxSize(.092)+FVector(0,0,.22);
                FQuat Level=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(FVector::UpVector,Normal.GetSafeNormal()),.92*Contact);
                V Roll=Meters(Level.RotateVector(Cm(Contacts[I]-Sole)));
                float Differential=Demi::Clamp(Bed.at(At+Roll,P.Slope)-Bed.at(At,P.Slope),-.037f,.053f);
                At.z+=Differential*Contact-Roll.z;
                const auto Rotated=Level*CS[Foot].GetRotation();
                const FVector Goal=Clear(Transition(Cm(At)-Level.RotateVector(Cm(Sole-Ankle)),Rotated),Rotated);
                TwoBone(B.Leg[I],Goal,FVector(1,I?.21:-.21,0),Rotated,1.f);
                Remember();
                continue;
            }
            V Ground=Root.point(Sole);
            Ground.z=Root.pos.z+P.Slope.dot(Sole.flat())*Root.size;
            V Point=Root.point(Sole);
            float Height=Sole.z*Root.size;
            V Prev=Dynamics.Placed?Dynamics.Previous[I]:Point;
            auto& Pin=Dynamics.Pins[I];
            V Target=Point;Target.z+=Ground.z-Root.pos.z;
            if(P.Delta>0)
            {
                V Fix=Pin.update(Target,Prev,Height,Ground,P.Delta,P.TrackBoots&&!P.Airborne,Root.size);
                Target+=Fix;
                Dynamics.Previous[I]=Root.point(Sole)+Demi::Up*(Ground.z-Root.pos.z);
            }
            else Target+=Pin.offset*Pin.influence;
            if(P.Airborne)continue;
            V Corrected=Ankle+Demi::YawBy(Target-Point,V{Look.x,-Look.y,0})/Root.size;
            float Plant=Demi::Sat(1-Demi::Ramp(.01f,.22f,Sole.z));
            FVector Normal=FVector(-P.Slope.x,-P.Slope.y,1).GetSafeNormal();
            FQuat Adjust=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(FVector::UpVector,Normal),Plant*.87);
            TwoBone(B.Leg[I],Cm(Corrected),FVector(1,I?.21:-.21,0),Adjust*CS[Foot].GetRotation(),Plant);
        }
        Dynamics.Placed=true;
    }
    void Fabric()
    {
        if(!P.Cloth||!B.HasCloth)return;
        Demi::ClothPose Cloth;
        for(int I=0;I<18;++I)Cloth.target[I]=Meters(Pos(B.Drape[I]));
        Cloth.hip=Meters(Pos(B.Hip));
        for(int I=0;I<6;++I)Cloth.legs[I]=Meters(Pos(B.Leg[I/3][I%3]));
        V Back=(Meters(Pos(B.Mantle))-Meters(Pos(B.Chest)));
        V Along=(Meters(Pos(B.Arm[1][0]))-Meters(Pos(B.Arm[0][0]))).unit();
        V Rise=(Meters(Pos(B.Head))-Cloth.hip).unit();
        Cloth.back=Rise.cross(Along).unit();
        if(Cloth.back.dot(Back)<0)Cloth.back=-Cloth.back;
        const auto Hem=Cloth.target;
        if(P.King&&P.Shaft.Axe&&P.Shaft.Alpha<.999f)
        {
            // Let the trailing half of the abandoned mantle lose the
            // shoulders' horizontal pitch as weight goes onto the knees.
            // Each link retains the distance authored by the cloth rig.
            const float Shed=(1-P.Shaft.Alpha)*Demi::Ease(.224f,.524f,Cloth.hip.z-P.GroundLevel);
            for(int i=0;i<18;++i)
            {
                const int row=i%6;
                if(!row)continue;
                V axis=Hem[i]-Hem[i-1];
                const float length=axis.len();
                const V edge=axis.flat().unit();
                const float bend=(.34f+.89f*row*.2f);
                const V sag=edge*std::cos(bend)-Demi::Up*std::sin(bend);
                const float weight=Shed*Demi::Ease(0,2.61f,float(row))*Demi::Ease(-.921f,-.17f,axis.unit().z);
                const V aim=Demi::Mix(axis.unit(),sag,weight).unit();
                Cloth.target[i]=Cloth.target[i-1]+aim*length;
            }
        }
        auto& Solver=Dynamics.Cloth;
        Solver.update(Cloth,P.Delta,P.Displacement,P.Turn,P.King,P.GroundLevel,P.Wind);
        if(!Solver.valid)return;
        for(int I=0;I<18;++I)
        {
            int J=I%6==5?I-1:I+1;
            int Index=B.Drape[I];
            FQuat Delta=FQuat::FindBetweenVectors(Cm(Hem[J]-Hem[I]),Cm(Solver.current[J]-Solver.current[I]));
            double Gain=I%6==0?.24:.9;
            CS[Index].SetLocation(Cm(Solver.current[I]));
            CS[Index].SetRotation((FQuat::Slerp(FQuat::Identity,Delta,Gain)*CS[Index].GetRotation()).GetNormalized());
        }
    }
    void Pack()
    {
        if(P.PawGait<0||P.Airborne)
        {
            for(auto& Pad:Dynamics.Pads)Pad={};
            for(auto& Weight:Dynamics.Loaded)Weight=0;
            for(auto& Mark:Dynamics.Marks)Mark={};
            return;
        }
        constexpr float Scale=1.535f;
        // During a gait join one diagonal must take weight before the other
        // lifts. Find the support using the four actual soles together. Keep a
        // genuine suspension beat if the authored gait has left the ground.
        float Ground[4]{},Rank[4]{},Best=10.f;
        if(P.ReadSoles)
        {
            for(int LegId=0;LegId<4;++LegId)
            {
                const auto* Chain=B.Pads[LegId];
                const int K=LegId<2?4:3;
                const auto& Sole=B.Soles[LegId];
                float Low=10.f;
                for(int J=0;J<DEGround::FPawSole::Contacts;++J)
                {
                    FVector Pt=Sole.Skin(J,CS[Chain[K]],CS[Chain[K-1]]);
                    Low=FMath::Min(Low,float(Pt.Z)*(.01f*Scale));
                }
                const auto& Pad=Dynamics.Pads[LegId];
                Ground[LegId]=Low;
                const float Pressure=Pad.lock?.005f:0;
                Rank[LegId]=Low+.036f*Pad.flex-Pressure;
                Best=FMath::Min(Best,Rank[LegId]);
            }
        }
        for(int32 Leg=0;Leg<4;++Leg)
        {
            // The front scapula translates the reach. The rear hock folds behind
            // the knee. Keep the original bend of all four or five linked bones.
            const int32* Chain=B.Pads[Leg];
            const int N=Leg<2?5:4,Toe=Chain[N-1];
            const FQuat Before=CS[Toe].GetRotation();
            V Ends[5]{};
            for(int I=0;I<N;++I)Ends[I]=Meters(Pos(Chain[I]))*Scale;
            auto& Pad=Dynamics.Pads[Leg];
            const bool Attack=P.PawGait==4;
            const float Base=Leg<2?.061f:.052f;
            const auto& Sole=B.Soles[Leg];
            V Probe=Ends[N-1];
            float Lift=Probe.z-Base;
            if(P.ReadSoles)
            {
                // Toe pivots release a moving gait's lock even if one claw
                // remains down. Terrain clearance always uses the actual skin.
                Lift=Ground[Leg];
                if(Attack)Probe.z=Lift+Base;
                else Probe.z=Base+FMath::Max(Lift,.69f*Lift+.31f*(Probe.z-Base-.004f));
            }
            float Support=1-Demi::Ease(.025f,.158f,Lift);
            const float Draw=P.Haul.weight(Leg);
            const float Stance=P.ReadSoles?FMath::Max(P.Protraction,1.f-Demi::Ease(.012f,.11f,Lift)):P.Protraction;
            float Influence=(Attack?Support:Stance)*(1-Draw);
            V Target=Pad.place(Leg,Probe,P.PawArc,P.PawTurn,P.Root,P.Slope,P.Delta,Influence,
                Attack?0:P.PawGait,&P.Bedding);
            const float StepHeight=Target.z;
            Target.z+=Ends[N-1].z-Probe.z;
            if(P.ReadSoles)
            {
                const float Level=P.Bedding.at(Target,P.Slope);
                // A hit temporarily frees the foot horizontally. It must still
                // obey the ground, even on the first frame after a leap.
                const float Clearance=FMath::Max(0.f,Lift);
                const float Break=FMath::Max(0.f,Target.z-Ends[N-1].z-Level*Influence);
                float& Weight=Dynamics.Loaded[Leg];
                if(Attack||Draw>.001f)Weight=0;
                else
                {
                    const float Press=(1-Demi::Ease(.008f,.044f,Lift))*
                        (1-Demi::Ease(.001f,.013f,Rank[Leg]-Best));
                    Weight=Demi::Mix(Weight,Press,1-std::exp(-(Press>Weight?91.f:45.f)*P.Delta));
                }
                Target.z=Ends[N-1].z+Clearance*(1-.59f*Weight)-Lift+Level*(.62f+.38f*Support)+Break*(1-.86f*Weight);
                if(Lift>.05f&&Attack)Target.z=Ends[N-1].z+Level*Support;
            }
            if(Draw>0)Target=P.Haul.arrest(Leg,Target);
            const float Plant=P.ReadSoles?Support*(1-Draw):1.f-Demi::Ease(.078f,.176f,StepHeight);
            V Slope=P.Slope;
            if(P.ReadSoles&&Plant>.075f)
            {
                constexpr V DX{.104f,0,0},DY{0,.104f,0};
                auto Rate=[&](V D){return (P.Bedding.at(Target+D,Slope)-P.Bedding.at(Target-D,Slope))/.208f;};
                Slope={Rate(DX),Rate(DY),0};
                if(Slope.sq()>.16f)Slope=Slope.unit()*.4f;
            }
            const auto Grade=FQuat::FindBetweenVectors(FVector::UpVector,FVector(-Slope.x,-Slope.y,1));
            const FQuat Rotate=FQuat::Slerp(FQuat::Identity,Grade,Plant*(P.ReadSoles?1.f:Influence));
            auto Drive=[&](V Goal)
            {
                Demi::PadDrive::reach(Ends,N,Goal);
                for(int32 J=0;J<N-1;++J)
                {
                    const FVector Original=Pos(Chain[J+1])-Pos(Chain[J]);
                    const FVector Segment=Cm(Ends[J+1]-Ends[J]);
                    Apply(Chain[J],FQuat::FindBetweenVectors(Original,Segment));
                }
                Apply(Toe,(Rotate*Before)*CS[Toe].GetRotation().Inverse());
            };
            if((Target-Ends[N-1]).sq()>.0000003f||P.ReadSoles)Drive(Target);
            auto& Mark=Dynamics.Marks[Leg];
            if(!P.ReadSoles||Lift>.255f){Mark={};continue;}
            const bool Press=!Attack&&Draw<.05f;
            if(!Press)Mark={};
            // Test again after the wrist is bent. A claw on the high side of
            // a bank can be below grade even when the ankle is perfectly level.
            for(int Correction=0;Correction<=3;++Correction)
            {
                float Gap=.2f;
                V Centre{};
                for(int J=0;J<DEGround::FPawSole::Contacts;++J)
                {
                    const V Pt=Meters(Sole.Skin(J,CS[Toe],CS[Chain[N-2]]))*Scale;
                    Gap=FMath::Min(Gap,Pt.z-P.Bedding.at(Pt,P.Slope));
                    Centre+=Pt;
                }
                Centre*=1.f/DEGround::FPawSole::Contacts;
                V Landing=Ends[N-1];
                if(!Correction&&Press)
                {
                    const V Shift=Mark.pin(Centre,Gap,P.Root,P.Delta,Leg);
                    Landing+=Shift;
                    Landing.z+=P.Bedding.at(Centre+Shift,P.Slope)-P.Bedding.at(Centre,P.Slope);
                }
                if(Gap<-.0012f)Landing.z+=FMath::Min(.146f,.0006f-Gap);
                if(Correction==3||(Landing-Ends[N-1]).sq()<.00000017f)
                {
                    if(Press)
                    {
                        Mark.last=P.Root.point(Centre);
                        Mark.above=Gap;
                    }
                    break;
                }
                Drive(Landing);
            }
        }
        if(P.PawGait==4)return;
        // Watch the Traveler over the shoulder during the stalk. Attack animation
        // owns the entire neck again from commitment through the final fang pass.
        const float Pain=P.Response;
        const float Tug=P.Haul.weight(1);
        Apply(B.Nape,FRotator(2.64f*Pain+8.7f*Tug,.39f*P.AimYaw+P.Push.y*Pain*4.4f-Tug*P.Haul.toward.y*5.6f,2.26f*Pain).Quaternion());
        Apply(B.Atlas,FRotator(-1.6f*Pain,.61f*P.AimYaw+P.Push.y*Pain*5.1f,-4.62f*Pain).Quaternion());
        for(int I=0;I<2;++I)
        {
            const float Side=I?1.f:-1.f;
            const float Listen=std::sin(P.Elapsed*9.32f+I*1.93f);
            Apply(B.Ears[I],FRotator(-7.f*Pain,Side*(Pain*11.1f+Listen*2.15f),0).Quaternion());
        }
    }
    void Solve()
    {
        if(P.FloorRise!=0||P.WaistOffset!=0)Apply(B.Hip,FQuat::Identity,FVector(0,0,100.*(P.FloorRise+P.WaistOffset)));
        const FVector Push=Cm(P.Push).GetSafeNormal();
        auto Local=[&](double Weight){return Push*(P.Response*Weight);};
        FQuat Recoil=FQuat::Identity;
        if(FMath::Abs(Push.Z)<.999&&!Push.IsNearlyZero())
            Recoil=FQuat(FVector::CrossProduct(FVector::UpVector,Push).GetSafeNormal(),double(P.Response)*.083);
        Apply(B.Chest,FRotator(P.Lean,P.SpineYaw,P.Bank).Quaternion()*Recoil,Local(1.42));
        if(P.Shaft.Driven>0.f)
        {
            // During a two-hand plant the weight turns into the haft. Limit
            // residual yaw from the take before bending the two vambraces.
            const FVector Forward=-CS[B.Chest].GetRotation().GetAxisY();
            const FRotator Before=Forward.Rotation();
            auto Range=[](double Value,double Radius)
            {
                return Value/FMath::Sqrt(1.+Value*Value/(Radius*Radius));
            };
            const FRotator After(Range(Before.Pitch,14.3),Range(Before.Yaw,8.4),0.);
            const auto Correction=After.Quaternion()*Before.Quaternion().Inverse();
            Apply(B.Chest,FQuat::Slerp(FQuat::Identity,Correction,P.Shaft.Driven));
        }
        Apply(B.Head,FRotator(P.AimPitch,P.AimYaw,0).Quaternion()*FQuat::Slerp(FQuat::Identity,Recoil,.62),Local(1.77));
        Gloves();
        Boots();
        Fabric();
        if(P.King&&P.HelmFree>.0001f&&B.Head>=0)
        {
            // Solve the cloth against the neck before the trophy separates.
            const auto Turn=P.HelmRotation*CS[B.Head].GetRotation().Inverse();
            Apply(B.Head,FQuat::Slerp(FQuat::Identity,Turn,P.HelmFree),
                  (Cm(P.HelmAt)-Pos(B.Head))*P.HelmFree);
        }
    }
};

class FProxy final:public FAnimInstanceProxy
{
public:
    explicit FProxy(UAnimInstance* Parent):FAnimInstanceProxy(Parent){}
    FDEMotionPacket Packet;
    FLayout Bones;
    FInertia Dynamics;
    uint32 Prior=0;
    bool PriorCarried=false,LastCarry=false;
    TArray<FTransform> Lower;
    float Settle=1;
    float Join=1;
    TArray<FTransform> Last,Origin,Global;
    static void Sample(FPoseContext& Pose,const FDELayer& L)
    {
        Pose.ResetToRefPose();
        if(!L.Clip)return;
        const double Time=L.Phase*double(L.Clip->GetPlayLength());
        FAnimationPoseData Data(Pose);
        FAnimExtractContext Context(Time,false,FDeltaTimeRecord(),false);
        L.Clip->GetAnimationPose(Data,Context);
    }
    virtual bool Evaluate(FPoseContext& Output)override
    {
        Output.ResetToRefPose();
        if(!Packet.Count)return true;
        const int32 N=Output.Pose.GetNumBones();
        if(N<=0)return true;
        const FBoneContainer& Required=Output.Pose.GetBoneContainer();
        if(Bones.Parent.Num()!=N)
        {
            Bones.Fit(Required,N);Last.Reset();Origin.Reset();
            Global.SetNum(N);Dynamics=FInertia{};
        }
        Sample(Output,Packet.Layers[0]);
        for(int32 L=1;L<Packet.Count;++L)
        {
            const FDELayer& Layer=Packet.Layers[L];
            FPoseContext Source(Output);
            Sample(Source,Layer);
            if(Packet.CarryStride&&Layer.Mask==EDEArticulation::Lower&&Bones.Humanoid)
            {
                // The blade clip winds the pelvis before the cut. Transport the
                // leading thigh rotation from its authored chassis to this pelvis.
                // Applying local thigh angles directly rotates both planted shoes.
                for(int Side=0;Side<2;++Side)
                {
                    const int Thigh=Bones.Leg[Side][0];
                    FQuat Swing=FQuat::Identity,Step=FQuat::Identity;
                    for(int Bone=Bones.Parent[Thigh];Bone>=0;Bone=Bones.Parent[Bone])
                    {
                        const FCompactPoseBoneIndex Id(Bone);
                        Swing=Output.Pose[Id].GetRotation()*Swing;
                        Step=Source.Pose[Id].GetRotation()*Step;
                    }
                    auto& Limb=Source.Pose[FCompactPoseBoneIndex(Thigh)];
                    Limb.SetRotation((Swing.Inverse()*Step*Limb.GetRotation()).GetNormalized());
                }
            }
            for(int32 I=0;I<N;++I)
            {
                if(!(Bones.Masks[I]&(1<<static_cast<uint8>(Layer.Mask))))continue;
                const FCompactPoseBoneIndex Id(I);
                Output.Pose[Id].BlendWith(Source.Pose[Id],Layer.Weight);
            }
        }
        // Drive the rendered Traveler's authored shapes and publish a synchronous Facial Description
        // stream for the recording deck or a compatible RigLogic post-process.
        if(Packet.EmitFace)
            for(int I=0;I<FDEMotionPacket::FaceCount;++I)Output.Curve.Set(Packet.NameOfControl[I],Packet.Control[I]);
        if(Packet.CutToPose)
        {
            Origin.Reset();Lower.Reset();Last.Reset();Dynamics=FInertia{};Join=Settle=1;
        }
        if(Packet.Take!=Prior)
        {
            Prior=Packet.Take;Join=0;Origin=Last;PriorCarried=LastCarry;
        }
        LastCarry=Packet.CarryStride;Join+=Packet.Delta;
        if(Bones.Humanoid&&Packet.TrackBoots&&Packet.SettleLegs&&Last.Num()==N&&Settle>.055f)
        {
            Lower=Last;Settle=0;
        }
        Settle=Packet.TrackBoots?Settle+Packet.Delta:1;
        float LegFollow=Demi::Ease(0,.103f,Settle);
        const float Alpha=Origin.Num()==N&&Packet.Fade>.0001f?Demi::Ease(0,Packet.Fade,Join):1.f;
        Last.SetNumUninitialized(N);
        FTransform Mount(FRotator(0,Packet.ArtistYaw,0));
        for(int32 I=0;I<N;++I)
        {
            auto& T=Output.Pose[FCompactPoseBoneIndex(I)];
            // The lower body already has transition inertia and support locks.
            // Cross-fading it on every cut would stop the gait for several frames.
            if(Alpha<1&&!(Packet.CarryStride&&PriorCarried&&(Bones.Masks[I]&4)))T.BlendWith(Origin[I],1-Alpha);
            if(LegFollow<1&&Lower.Num()==N&&(Bones.Masks[I]&4))T.BlendWith(Lower[I],1-LegFollow);
            T.NormalizeRotation();
            Last[I]=T;
            const int32 Parent=Bones.Parent[I];
            Global[I]=T*(Parent<0?Mount:Global[Parent]);
        }
        if((Packet.Shape&&Bones.Humanoid)||Bones.Pack)
        {
            FBody Body{Bones,Packet,Global,Dynamics};
            if(Bones.Pack)Body.Pack();
            else Body.Solve();
            for(int32 I=0;I<N;++I)
            {
                int32 Parent=Bones.Parent[I];
                auto& Local=Output.Pose[FCompactPoseBoneIndex(I)];
                Local=Global[I].GetRelativeTransform(Parent<0?Mount:Global[Parent]);
                Local.NormalizeRotation();
            }
        }
        return true;
    }
};
}
FAnimInstanceProxy* UDEMotionInstance::CreateAnimInstanceProxy(){return new DELayer::FProxy(this);}
void UDEMotionInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy){delete static_cast<DELayer::FProxy*>(InProxy);}
void UDEMotionInstance::Submit(const FDEMotionPacket& Packet)
{
    GetProxyOnGameThread<DELayer::FProxy>().Packet=Packet;
}
