#include "Practice/Performance.h"
#include "Motion/ClosingStroke.h"
#include "Animation/AnimSequence.h"
namespace DEPlay
{
using namespace Demi;
void FPlayerPose::Closing(const Fight& b,const LabData& bank,UDELibrary* library,FDEPerformance& pose)
{
    const auto& w=b.finale;
    auto& p=pose.Body;
    const float t=w.poseTime();
    p.Take=uint32(20001001+b.hero().stamp);
    p.TrackBoots=false;p.Response=0;p.Fade=.148f;
    auto clip=[&](const char* key){return library->Clip(EDEFigure::Traveler,key);};
    const float idle=Cycle(b.hero().age*.367f);
    Mount ready=Hands::carry(false,b.hero().age,0,0,.738f,0);
    p.Add(clip("Meridian_poise"),idle);
    const auto& before=b.hero().finalPose;
    const float carry=1-Ease(.021f,.351f,w.clock);
    if(before.busy()&&carry>0)
    {
        const auto& m=b.book[before.action];
        const float time=FMath::Min(m.time.length,before.view(before.clock)+FMath::Max(0.f,w.clock-.053f));
        p.Add(clip(Describe(before.action).key),time/m.time.length,carry);
        Mount incoming;
        if(bank.hands.sample(m,time,incoming))ready=DEStudio::Interpolate(ready,incoming,carry);
    }
    const float hook=Ease(0,.136f,t)*(1-Ease(.613f,.862f,t));
    const float cut=Ease(.615f,.891f,t)*(1-Ease(2.209f,2.694f,t));
    const float vault=Ease(.566f,.809f,t)*(1-Ease(2.067f,2.346f,t));
    const float effort=Ease(.818f,1.217f,t)*(1-Ease(1.387f,1.691f,t));
    const float land=Ease(1.734f,LastWord::Land,t)*(1-Ease(2.036f,2.467f,t));
    const float tug=Ease(.286f,.476f,t)*(1-Ease(.612f,.836f,t));
    if(hook>0)
    {
        const auto& m=b.book[Action::HeroChainHook];
        const float clock=ClosingStroke::hookTime(t);
        p.Add(clip("HeroChainHook"),clock/m.time.length,hook);
        Mount target;
        if(bank.hands.sample(m,clock,target))
        {
            ready=DEStudio::Interpolate(ready,target,hook);
            p.Shaft.FreePalm=m.at(clock).offhand+Up*(.142f*tug);
            p.Shaft.Carry=hook*Ease(.073f,.16f,t);
        }
    }
    if(cut>0)
    {
        const auto& m=b.book[Action::HeroExecutioner];
        p.Add(clip("HeroExecutioner"),ClosingStroke::cutTime(t)/m.time.length,cut);
        auto path=ClosingStroke::shape(w,p.Root,t);
        Mount lifted;
        if(t<1.236f&&bank.hands.sample(m,ClosingStroke::cutTime(t),lifted))
        {
            // Use the calibrated grip through the change of hands. Let
            // the split-second closing arc take over after the hips rise.
            path=DEStudio::Interpolate(lifted,path,Ease(1.136f,1.236f,t));
        }
        ready=DEStudio::Interpolate(ready,path,cut);
    }
    if(vault>0)
    {
        const float air=t<LastWord::Haul?.14f*Ramp(.566f,LastWord::Haul,t):
            t<LastWord::Land?.14f+.653f*Ramp(LastWord::Haul,LastWord::Land,t):
            .793f+.207f*Ramp(LastWord::Land,2.283f,t);
        p.Add(clip("Jump_right"),air,vault,EDEArticulation::Lower);
    }
    const float back=Ease(.033f,.156f,t)*(1-Ease(.456f,.626f,t));
    p.Add(clip("Stride_S"),Ramp(.014f,.699f,t),back,EDEArticulation::Lower);
    pose.Grip=ready;
    if(p.Take!=PreviousTake){Start=Placed?Grasp:ready;GripTime=0;}
    GripTime+=p.Delta;
    pose.Grip=DEStudio::Interpolate(Start,ready,Ease(0,p.Fade,GripTime));
    const float turn=w.side.dot(w.face.right());
    p.Wind+=.51f*hook+1.17f*vault+.62f*land;
    p.Lean=5.73f*tug-8.3f*land;
    p.AimPitch=17.3f-23.7f*effort-15.7f*land;
    p.SpineYaw=turn*9.42f*tug-6.35f*effort;
    p.Bank=turn*(4.6f*tug+5.2f*land);
    p.WaistOffset=-.052f*tug-.061f*land;
    pose.Face.focused=true;
    pose.Face.prepare=FMath::Max(tug,effort);
    pose.Face.strike=Ease(1.16f,LastWord::Contact,t)*(1-Ease(1.384f,1.76f,t));
    pose.Face.exertion=Sat(.28f+.571f*effort+.41f*land+.38f*tug);
    pose.Face.tension=.631f;
}
void FPlayerPose::FallenAxe(const Fight& b,const Fighter& f,FDEPerformance& pose)
{
    const float t=f.dead;
    const float big=f.giant?1.f:0.f;
    const float free=Ease(.024f,.187f,t);
    const float scale=f.root.size;
    const float duration=.54f+.191f*big+FMath::Min(.308f,.079f*f.dropFrom);
    const float s=Ramp(.033f,duration,t),hop=Ramp(duration,duration+.183f,t);
    const float bounce=4.f*hop*(1-hop);
    const auto& m=Start;
    const float center=.782f;
    const auto from=ReleasedRoot.point(m.center+m.forward*center);
    const auto yaw=f.giant&&b.finale.enabled?-b.finale.face:f.root.dir;
    const V side=f.giant&&b.finale.enabled?b.finale.side:yaw.right();
    V to=f.descent.mortal?f.descent.drop:b.map.halt(f.at(),f.at()+side*(scale*.883f)-yaw*.716f);
    if(f.giant&&b.finale.enabled)
        to=b.map.halt(b.finale.victim.pos,b.finale.victim.pos+side*2.734f+yaw*.956f);
    const auto bearing=f.descent.mortal?YawBy(f.descent.wood,.69f):YawBy(yaw,.356f);
    const V ground=b.map.normal(to);
    V tangent=(bearing-ground*ground.dot(bearing)).unit();
    if(tangent.sq()<.5f)tangent=bearing;
    const FQuat start=DEStudio::Facing(ReleasedRoot.dir).Quaternion()*DEStudio::FrameRotation(m);
    const FQuat end=FRotationMatrix::MakeFromXZ(DEStudio::Cm(tangent),DEStudio::Cm(ground)).ToQuat();
    auto turn=FQuat::Slerp(start,end,s*(1.46f-.46f*s));
    const float spin=f.descent.mortal?f.descent.spin:.73f;
    const FQuat q=FQuat(FVector::UpVector,spin*(.197f*std::sin(Pi*s)+.041f*bounce))*turn;
    const V drift=to-bearing*((.164f+.281f*big)*(1-Ease(.781f,1.149f,t/duration)));
    V p=Mix(from,drift,s*(1.58f-.58f*s));
    p.z=Mix(from.z,drift.z,s*s)+.36f*std::sin(Pi*s)+.097f*scale*bounce;
    const V shaft=DEStudio::Meters(q.GetAxisX()*100.);
    const V blade=DEStudio::Meters(q.GetAxisY()*100.);
    float height=-100.f;
    const V bit=p+shaft*((.937f-center)*scale);
    for(V off:{bit-p,bit-p+blade*(.286f*scale),bit-p-blade*(.286f*scale),-shaft*((center+.429f)*scale)})
        height=FMath::Max(height,b.map.level(p+off)-off.z);
    p.z=FMath::Max(p.z,height+.074f*scale);
    p.z-=1.386f*(1-f.visible);
    const double axial=119.6/(f.giant?119.61778:120.96227);
    pose.Drop=true;
    pose.FallenWeapon=FTransform(q.GetNormalized(),DEStudio::Cm(p-shaft*(center*scale)),
        FVector(axial*scale,(f.giant?1.:1.28)*scale,scale));
    pose.Grip=m;
    pose.GripAlpha=1-free;
}
void FPlayerPose::Uncrowned(const Fight& b,FDEPerformance& pose)
{
    const auto& w=b.finale;
    auto& p=pose.Body;
    const float t=w.poseTime(),age=w.released();
    const float stain=w.weight();
    const float pull=Ease(LastWord::Catch,.817f,t)*(1-Ease(1.41f,1.644f,t));
    const float breath=std::sin(w.clock*5.174f)*(1-Ease(1.07f,1.284f,t));
    const float shudder=std::sin(w.clock*33.19f)*(1-Ease(.258f,.832f,w.clock));
    const float lean=stain*(.079f*breath+.062f*shudder+.48f*pull);
    p.Lean+=stain*6.1f-lean*16.f;
    p.AimPitch+=stain*28.9f-lean*11.1f;
    p.Bank+=stain*(1.19f*breath+2.66f*shudder+3.41f*pull);
    p.WaistOffset=-stain*.092f;
    pose.Fall=Ease(.124f,.937f,b.king().dead);
    if(age>=0)
    {
        // A second, heavier landing, with space for the player's recovery.
        if(!FallPath.marked)FallPath.choose(b.map,b.king().root,w.chosen()?w.exit:w.attacker.pos,w.face);
        p.Root=FallPath.evaluate(b.king().root,age);
        if(w.chosen())
        {
            const V goal=ClosingStroke::crown(w,t);
            p.HelmFree=Ease(0,.051f,age);
            p.HelmAt=YawBy(goal-p.Root.pos,V{p.Root.dir.x,-p.Root.dir.y,0})/p.Root.size;
            const float fly=Ramp(0,.916f,age),hop=Ramp(.916f,1.217f,age);
            const float rotate=fly*(1.23f-.23f*fly);
            const float yaw=(w.face.yaw()+Pi-p.Root.dir.yaw())*180.f/Pi;
            const FQuat spin=FRotator(0,yaw+153.f*rotate+19.f*hop,0).Quaternion()*
                FRotator(-23.f+409.f*rotate+12.f*hop,0,18.f*std::sin(Pi*hop)).Quaternion();
            p.HelmRotation=spin*FRotator(0,90,0).Quaternion();
        }
    }
}
}
