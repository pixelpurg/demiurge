#pragma once
#include "Motion/Hands.h"
#include "Motion/LastWord.h"
#include "Simulation/Fight.h"

namespace Demi::ClosingStroke
{
// A hand path keyed in the attacker's frame. Between the high guard and
// the exit the steel rotates across the neck station, with a short arrest
// on the exact pass. Both the weapon component and scarlet wake use it.
inline float hookTime(float t){return Clamp(t*1.07f,0.f,1.227f);}
inline float cutTime(float t)
{
    if(t<1.201f)return .373f*Ramp(.643f,1.201f,t);
    if(t<LastWord::Contact)return Mix(.373f,.502f,Ramp(1.201f,LastWord::Contact,t));
    return Mix(.502f,1.296f,Ramp(LastWord::Contact,2.469f,t));
}
inline Mount shape(const LastWord& w,Root actor,float t)
{
    // Never mirror the grip when the player approaches from the far side.
    // The leading hand is always the right one.
    constexpr float sign=1.f;
    const float lift=Ease(.718f,1.082f,t),high=Ease(1.028f,1.219f,t);
    const float drop=Ramp(1.204f,LastWord::Contact,t);
    const float snap=drop*drop*(1.34f-.34f*drop);
    const float flip=Ramp(LastWord::Contact,1.576f,t);
    const float exit=flip*(1.778f-.778f*flip);
    const float down=Ease(1.527f,1.977f,t);
    const float rise=Ease(1.998f,2.378f,t);
    const V start{.485f,.215f*sign,1.284f},raised{.253f,.081f*sign,1.772f};
    const V grip{.591f,.068f*sign,1.382f};
    const V end{.444f,-.197f*sign,1.083f};
    Mount m;
    m.center=Mix(Mix(start,raised,lift),grip,snap);
    m.center+=V{.024f,.058f*sign,.064f}*(high*(1.f-snap));
    m.center=Mix(m.center,end,exit);
    m.center+=V{.033f,.045f*sign,-.198f}*down;
    m.center=Mix(m.center,V{.486f,.122f,1.104f},rise);
    const V target=YawBy(w.wound()-actor.pos,V{actor.dir.x,-actor.dir.y,0});
    const V through=(target-grip).unit();
    const float aim=through.yaw();
    const float elevation=std::asin(Clamp(through.z,-1.f,1.f));
    float yaw=Mix(sign*(.838f+1.418f*lift+.193f*high),aim,snap);
    float pitch=Mix(.612f+.219f*lift-.639f*high,elevation,snap);
    yaw=Mix(Mix(yaw,-1.216f*sign,exit),.49f,rise);
    pitch=Mix(Mix(pitch,-.476f,exit)+.21f*down,.41f,rise);
    const V axis=Face(yaw);
    m.forward=axis*std::cos(pitch)+Up*std::sin(pitch);
    const float roll=sign*(.517f-.138f*lift+.531f*exit);
    m.side=axis.right()*std::cos(roll)+m.forward.cross(axis.right())*std::sin(roll);
    m.roll=-1.14f-roll;
    return m;
}
inline Root hero(const Fight& b,float t)
{
    const auto& w=b.finale;
    V at=w.place(b.map,t)+Up*w.flight(t);
    return {at,Toward(at,w.victim.pos,w.face),b.hero().root.size};
}
inline V crown(const LastWord& w,float t)
{
    const float age=(std::max)(t-LastWord::Contact,0.f);
    const float u=Ramp(0,.916f,age),v=Ramp(.916f,1.217f,age);
    const V end=w.crown+Up*.575f;
    const V start=w.wound()+Up*.079f;
    V pos=Mix(start,end,u*(1.32f-.32f*u));
    pos+=Up*(u*(1.f-u)*6.897f+v*(1.f-v)*1.152f);
    pos+=w.face*((1.f-u)*u*1.447f)-w.side*(.433f*v);
    return pos;
}
}
