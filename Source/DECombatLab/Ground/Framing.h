#pragma once
#include "Ground/Lens.h"
#include "Simulation/Fight.h"
#include "Motion/Force.h"
namespace Demi
{
// The finish is opt-in. Blend from the player's actual lens, and leave
// its spring and wheel setting in place for the return. Keep both faces
// in profile even when the initial lethal hit came from behind the boss.
inline void FrameLastWord(Lens& view,const Fight& round,bool shake)
{
    const auto& word=round.finale;
    if(!word.running())return;
    const float t=word.action(),u=word.poseTime();
    const float prepare=Ease(.018f,.602f,word.clock)*(word.chosen()?1.f:1-Ease(0,.846f,word.released()));
    const float focus=Mix(.354f*prepare,1.f,Ease(0,.873f,t))*(1-Ease(1.919f,LastWord::Return,u));
    if(focus<=0)return;
    const float tension=Ease(.731f,1.36f,t)*(1-Ease(1.504f,1.93f,t));
    const float shock=Ease(1.356f,1.393f,t)*(1-Ease(1.405f,1.656f,t));
    const float yaw=Clamp((-word.side+word.face*.27f).yaw(),-1.41f,1.41f)*focus;
    const V forward=Face(yaw);
    const V target=Mix(round.hero().at()+Up*1.13f,word.wound(),.561f+.119f*tension)
        +Up*(.179f+.314f*tension);
    view.pitch=Mix(view.pitch,31.9f-5.9f*tension,focus);
    view.range=Mix(view.range,23.4f,focus);
    const float span=(std::max)(14.38f-1.784f*tension,Gap(round.hero().at(),word.wound())*1.81f)*(std::max)(1.f,view.aspect*9.f/16.f);
    view.width=Mix(view.width,span,focus);
    const float elev=view.pitch*(Pi/180.f);
    view.right=forward.right();
    view.front=forward*std::cos(elev)-Up*std::sin(elev);
    view.up=view.front.cross(view.right);
    view.focus=Mix(view.focus,target+Up*.152f,focus);
    if(shake)view.focus+=(-word.side*.117f-Up*.119f)*shock;
}
// Keep the actor's feet on the floor for the lower bound. Only the upper
// bound follows his jump. Evaluate from the same clock as the physical arc,
// so this works when scrubbing, interrupting, or playing at any render rate.
inline void FrameOpponent(ShotDirection& view,const Fighter& foe,float rise)
{
    view.height=2.13f*foe.root.size;
    view.weight=foe.live()?(foe.giant?1.f:.67f):0.f;
    if(!foe.live()||!foe.giant)return;
    view.reserve=1;
    const auto& cast=foe.act;
    const float t=cast.clock;
    const bool banner=foe.stun>.01f||(foe.busy()&&(!Ordinary(cast.action)||foe.busy(Action::HartLowSweep)||
        foe.busy(Action::HartStomp)||foe.busy(Action::HartHartCharge)));
    view.ceiling=banner?.662f:.748f;
    // Lead by the group delay of the damped pan. The margins cover differences
    // between the rigid rest bounds and the extended neck of the keyed pose.
    float top=2.37f*foe.root.size;
    if(foe.busy(Action::HartUnseal))
    {
        view.ceiling=.739f;
        top=Mix(Rule::SentrySize,Rule::KingSize,Ease(.05f,1.09f,rise+.32f))*Mix(2.55f,2.37f,Ease(1.03f,1.48f,rise));
    }
    else if(foe.busy(Action::HartNightfall))
    {
        top+=(std::max)(foe.lift,Rule::Flight(t+.235f));
    }
    else if(foe.busy(Action::HartStormRift)||foe.busy(Action::HartBeamLeap))
    {
        const float lead=Ramp(Rule::Spring,Rule::Plant,t+.205f);
        top+=(std::max)(foe.lift,Rule::Arch(lead,Rule::RetreatRise));
    }
    view.height=top;
}

// A full-sized flying Warden and the ground mark can be taller than the
// space between the skill tray and boss bar. Use the normal lens everywhere
// else. The wheel stays live and the framing never passes the middle detent
// unless the player has explicitly chosen the wide view.
inline void FrameDive(Lens& view,const ShotDirection& shot,const Fighter& foe)
{
    if(!foe.live()||!foe.busy(Action::HartNightfall))return;
    const float t=foe.act.clock;
    const float near=1.f-Ease(9.4f,16.f,Gap(shot.subject,shot.opponent));
    const float cover=Ease(.026f,.71f,t)*(1.f-Ease(2.51f,3.658f,t))*near;
    if(cover<.0001f)return;
    const float floor=Ease(2.124f,2.751f,t);
    const float standard=30.9f*(std::max)(1.f,view.aspect*9.f/16.f);
    view.width=Mix(view.width,(std::max)(view.width,standard),cover);
    view.range=Mix(view.range,56.f,cover);
    view.pitch=Mix(view.pitch,50.8f,cover);
    const float angle=view.pitch*(Pi/180.f);
    view.front={std::cos(angle),0,-std::sin(angle)};
    view.up=view.front.cross(view.right);
    const V target=foe.act.goal;
    const float groundLimit=Mix(-.455f,-.112f,floor);
    const float landingLimit=Mix(-.47f,-.205f,floor);
    const float height=view.panX(shot.subject,groundLimit);
    const float danger=view.panX(target,landingLimit);
    float pan=(std::min)(height,danger);
    pan=Clamp(pan,view.panX(shot.subject+Up*2,.565f),view.panX(shot.subject,-.491f));
    // Blend by clip phase. Do not accumulate a frame-rate dependent zoom
    // or reuse this correction on the next frame of a replay.
    view.focus.x+=cover*pan;
}
}
