#pragma once
#include "Motion/Hands.h"
#include "Motion/Warning.h"
#include "Simulation/Fight.h"

// A two-handed overhead stroke with a stationary point of support. This layer
// belongs only to the two floor spells. It never edits a melee damage track.
namespace Demi::Ritual
{
constexpr float Coal=.9168f;
inline bool active(Action a){return a==Action::HartJudgement||a==Action::HartStormRift;}
struct Stroke
{
    Mount axe{};
    V heart{},point{},left{},right{};
    float mix=0,load=0,drive=0,ring=0,effort=0,brace=0;
    float lean=0,twist=0,pitch=0,bank=0,breath=0;
};
inline float lowerTime(float age)
{
    // Land on a staggered, grounded pair of feet. The extended hold works
    // around the hands and knees instead of walking past the planted blade.
    if(age<Rule::Caution)return Mix(1.202f,Rule::Strike,Ramp(.633f,Rule::Caution,age));
    const float time=age-Rule::Caution;
    if(time<.16f)return Rule::Strike+time;
    if(time<Rule::Circuit)return 1.89f+.043f*std::sin((time-.16f)*Tau*3.f/(Rule::Circuit-.16f));
    return Mix(1.89f,2.69f,Ease(Rule::Circuit,Rule::Circuit+1.218f,time));
}
inline Stroke sample(Action a,float time,Root root,V foot)
{
    const bool beam=a==Action::HartJudgement;
    const float strike=beam?Rule::Caution:Rule::Strike;
    const float t=time-strike;
    const float end=beam?Rule::Circuit:.243f;
    const float scale=beam?1.39f:1.f;
    const float u=t/scale,release=(t-end)/(beam?1.68f:1.f);
    const float show=Ease(beam?-1.09f:-.922f,beam?-.717f:-.63f,u);
    const float draw=Ease(beam?-.917f:-.687f,-.214f,u);
    const float haul=Ease(-.294f,-.147f,u);
    const float raw=Ramp(-.222f,0.f,u);
    // Accelerate through the arc. A short deceleration here leaves the
    // blade with speed at contact while the hips continue to compress.
    const float snap=raw*raw*(1.89f-.89f*raw);
    const float out=Ease(.013f,.473f,release);
    const float rebound=Ease(.019f,.21f,release);
    const float recover=Ease(.239f,.643f,release);
    const float hold=1-Ease(.443f,.689f,release);
    Stroke result;
    result.mix=show*hold;
    result.load=draw*(1-snap);
    result.drive=Ease(-.218f,-.066f,u)*(1-Ease(-.038f,.042f,t));
    result.ring=Ease(-.012f,0.f,t)*(1-Ease(.023f,.246f,t));
    result.effort=Ease(-.45f,-.217f,u)*(1-Ease(0,.317f,t));
    result.brace=Ease(-.124f,0.f,u)*(1-out);
    result.breath=std::sin(t*3.217f)*Ease(.06f,.397f,t)*(1-out);
    const float pump=std::sin(t*31.f)*result.ring;
    const float angle=Mix(4.f,75.f,draw)+13.9f*haul;
    const V ready=V{.233f,.731f,.185f}.unit();
    const float rad=angle*(Pi/180);
    const float rollOver=.208f+.272f*draw;
    V arch=V{std::cos(rad),rollOver,std::sin(rad)}.unit();
    const V high=Mix(ready,arch,draw).unit();
    const V axis=beam?V{.265f,.049f,-.962f}.unit():V{-.299f,.056f,-.953f}.unit();
    const V top=Mix(V{.676f,.064f,1.113f},V{.515f,.028f,1.773f},draw)+
                V{-.062f,-.027f,.083f}*haul;
    const V upAxis=V{high.x,0,high.z}.unit();
    const float plunge=std::atan2(upAxis.z,upAxis.x);
    const float pin=std::atan2(axis.z,axis.x);
    const float pitch=Mix(plunge,pin,snap)+rebound*.23f;
    V path=V{std::cos(pitch),0,std::sin(pitch)};
    const float side=Mix(high.y,axis.y,snap);
    V heading=path*std::sqrt(1.f-side*side)+V{0,side,0};
    // Survey the actual surface once in the same local frame used by the
    // skeletal actor. The spike bites shallowly into stone below the coal.
    const V local=YawBy(foot-root.pos,V{root.dir.x,-root.dir.y,0})/root.size;
    const V seated=local+Up*((1.196f-Coal)*(-axis.z)-.038f)-axis*Coal;
    const float slash=Ease(.23f,1.f,snap);
    V grip=Mix(top,seated,slash);
    grip+=V{.029f,beam?.051f:.008f,0}*(std::sin(Pi*draw)*(1-slash));
    // Catch the rebounding weight in front of the left rerebrace on
    // landing. Arrive back on the high arc before the descent.
    if(!beam)grip+=V{.063f,-.058f,.041f}*(Ease(.943f,1.084f,time)*(1-Ease(1.237f,1.35f,time)));
    grip+=V{.174f,.017f,.019f}*std::sin(Pi*snap);
    const V reset=V{.636f,.043f,1.146f};
    grip=Mix(grip,reset,out)+Up*(.107f*rebound*(1-out));
    heading=Mix(heading,V{.156f,.97f,.19f},recover).unit();
    auto& m=result.axe;
    m.center=grip;m.forward=heading;
    m.side=V{0,1,0}-heading*heading.y+V{-1,0,0}*(recover+.49f*(1-draw));
    m.align();
    // Release weight through the lower hand while keeping both palms
    // on the haft. The coal, blade and post never follow this pressure.
    m.slide=Mix(.184f,.108f,draw)+.076f*slash-.014f*pump+.008f*result.breath;
    m.axeSpan=Mix(.352f,.306f,draw)+.048f*slash+.006f*pump;
    m.grip=1;
    result.heart=root.point(grip+heading*Coal);
    result.point=root.point(m.tip(true));
    result.left=root.point(m.pommel(true));
    result.right=root.point(m.palm());
    result.lean=3.16f*result.load-5.8f*result.ring+1.9f*result.breath;
    result.pitch=-7.31f*result.load-6.7f*result.ring+10.2f*result.brace;
    result.twist=-14.6f*result.load+8.3f*result.brace+1.7f*result.breath;
    result.bank=3.13f*result.load-3.1f*result.brace;
    return result;
}
inline Stroke read(const Fight& fight,const Fighter& f)
{
    const auto& c=f.act;
    const V floor=c.action==Action::HartJudgement?c.goal:fight.map.project(f.at()+c.heading*Rule::WaveLead);
    return sample(c.action,c.clock,f.root,floor);
}
}
