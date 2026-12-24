#pragma once
#include "Motion/EdgeTracks.h"

namespace Demi::Haft
{
// Centimetres, in the same armature space as the shoulders. The axe owns
// the two contact stations. An arm can rotate around a station, never
// steer the edge to make its pose easier.
struct Link
{
    V base,elbow,shaft,point,out,front,up;
    float upper,lower,sign;
};
struct Pose
{
    V bend{},tip{},down{},axis{},slide{},pole{};
    float cost=1.e20f;
};
struct Memory
{
    V down{},pole{},axis{},along{};
    bool set=false;
};
inline V plane(V x,V n){return x-n*x.dot(n);}
inline float positive(float x){return (std::max)(x,0.f);}
inline V transport(V x,V a,V b)
{
    V cross=a.cross(b);
    float weight=1.f+a.dot(b);
    return weight>.03125f?x+cross.cross(x)+cross.cross(cross.cross(x))/weight:plane(x,b);
}
inline Pose solve(Link l,const Memory& m,float elapsed,const V* chestCenter=nullptr)
{
    const V n=l.shaft;
    // A high jab points the haft along the forearm. Protract the
    // shoulder under the pauldron before asking the wrist to bend.
    const float axial=(l.point-l.base).dot(n)-1.8f;
    const V leading=n*((axial>0?6.35f:-4.14f)*Ease(25.1f,54.f,std::abs(axial)));
    l.base+=leading;
    const V aim=(l.point-l.base).unit();
    const V defaultPole=(l.out*1.137f-l.front*.138f-l.up*1.241f);
    const V original=plane((l.elbow-l.base)/l.upper,aim);
    const V low=(defaultPole+original*.386f).unit();
    const V radial=plane(aim,n);
    V a=radial.sq()>.001f?radial.unit():plane(-low,n).unit();
    if(a.sq()<.25f)a=plane(n.z*n.z<.64f?Up:V{1,0,0},n).unit();
    const float weight=m.set?Clamp(.016667f/(std::max)(elapsed,.004f),.19f,2.6f):0.f;
    const V previous=weight>0?transport(m.down,m.axis,n).unit():V{};
    Pose best;
    auto solveArm=[&](V down)
    {
        // -Z runs down the gauntlet, -Y through the thumb towards the
        // blade. Recompute the wrist from the hollow in the closed fist.
        const V dorsal=n.cross(down);
        const V wrist=l.point-down*9.8f-n*1.8f+dorsal*(.6f*l.sign);
        const V reach=wrist-l.base;
        const float length=reach.len();
        if(length<.01f)return;
        const V direction=reach/length;
        const float span=Clamp(length,std::abs(l.upper-l.lower)+.23f,l.upper+l.lower-.117f);
        const V extra=direction*(length-span);
        const float along=(l.upper*l.upper-l.lower*l.lower+span*span)/(2.f*span);
        const float radius=std::sqrt(positive(l.upper*l.upper-along*along));
        const float depth=radius/l.lower;
        const V keep=weight>0?transport(m.pole,m.along,direction).unit():V{};
        // Every possible elbow sits on a circle normal to the reach.
        // Prefer an outward, low pole and a straight wrist. Transport
        // the previous bend plane through long reaches and steep turns.
        V pole=plane(low*(.259f+.243f*(1.f-depth))-down*depth+keep*(weight*.107f),direction);
        if(pole.sq()<.00001f)pole=plane(l.out,direction);
        if(pole.sq()<.00001f)pole=plane(l.up,direction);
        pole=pole.unit();
        V upper=direction*along+pole*radius;
        // Keep the armored point of the elbow out of the corresponding
        // ribs. An elbow raised in front of the chest is allowed across.
        const float side=upper.dot(l.out);
        const float chest=upper.dot(l.front);
        const float room=(8.04f-.021f*chest*chest)*(1.f-.72f*Ease(29.f,51.f,std::abs(axial)));
        const float shortfall=positive(room-side);
        if(shortfall>.005f&&radius>.24f)
        {
            const V shove=l.out+l.front*(.032f*chest);
            const V away=plane(plane(shove,direction),pole);
            const float push=Clamp(shortfall/(radius*(.083f+away.sq())),0.f,1.23f);
            pole=(pole+away*push).unit();
            upper=direction*along+pole*radius;
        }
        const V hinge=l.base+extra+upper;
        const V fore=(wrist-hinge)/l.lower;
        const float wristAngle=1.f-Clamp(fore.dot(down),-1.f,1.f);
        const float forward=upper.dot(l.out)/l.upper;
        const float f=upper.dot(l.front);
        const float inward=positive(.195f-forward-.00068f*f*f);
        const float high=positive(upper.dot(l.up)/l.upper-.48f);
        const float folded=positive(-.568f-fore.dot(upper)/l.upper);
        const float penalty=positive(extra.len()-.6f);
        const float handShift=1.f-Clamp(down.dot(previous),-1.f,1.f);
        float score=wristAngle*(1.f+.63f*wristAngle)+.137f*(1.f-pole.dot(low))*depth+
            .346f*inward*inward+.163f*high*high+.524f*folded*folded+
            .022f*penalty*penalty+.058f*positive(penalty-4.5f)*positive(penalty-4.5f);
        score+=weight*(.197f*handShift+.157f*handShift*handShift+.117f*depth*(1.f-pole.dot(keep)));
        // A narrow two-handed strike can admit two valid bends. Prefer
        // the one that takes the flared shell outside the raised breastplate.
        if(chestCenter)
        {
            for(float u:{0.f,.39f,.74f})
            {
                const V delta=Mix(hinge,wrist,u)-*chestCenter;
                const float x=delta.dot(l.out),y=delta.dot(l.front);
                const float z=delta.dot(l.front.cross(l.out))*l.sign;
                const float top=positive(z-41.75f)+positive(7.f-z);
                const float r=std::sqrt(x*x+.891f*y*y+1.47f*top*top);
                const float intrusion=positive(37.7f-3.f*u-r);
                score+=intrusion*intrusion*.045f;
            }
        }
        if(score<best.cost)best={hinge,wrist,down,direction,extra,pole,score};
    };
    // Two angular dimensions reduce to one analytic elbow circle and
    // a short search over possible ways to roll each hand on the shaft.
    constexpr int Samples=20;
    V down=a;
    for(int i=0;i<Samples;++i)
    {
        solveArm(down);
        down=down*.9510565163f+n.cross(down)*.3090169944f;
    }
    if(weight>0&&previous.sq()>.98f)solveArm(previous);
    float step=.15838444f;
    for(int j=0;j<5;++j)
    {
        V d=best.down,side=n.cross(d)*step;
        solveArm((d+side).unit());
        solveArm((d-side).unit());
        step*=.5f;
    }
    best.slide+=leading;
    return best;
}
struct Guide {V down{},pole{};float forward=0,lower=0;};
inline V advance(V previous,V next,V reference,float step)
{
    if(step>=Pi||previous.sq()<.8f)return next;
    const float angle=std::atan2(reference.dot(previous.cross(next)),previous.dot(next));
    if(std::abs(angle)<=step)return next;
    const float c=Clamp(angle,-step,step);
    return previous*std::cos(c)+reference.cross(previous)*std::sin(c);
}
inline Pose follow(Link l,const Guide& guide,const Memory& last,float delta,V trunk)
{
    const V n=l.shaft;
    const V source=l.base;
    const float axial=(l.point-l.base).dot(n)-1.8f;
    V motion=n*((axial>0?6.35f:-4.14f)*Ease(25.1f,54.f,std::abs(axial)));
    motion+=l.front*guide.forward-trunk*guide.lower;
    l.base+=motion*((std::min)(1.f,8.42f/(std::max)(.01f,motion.len())));
    V down=plane(guide.down,n).unit();
    const float step=Clamp(31.f*delta,.055f,Pi);
    if(down.sq()<.4f)return solve(l,last,delta);
    if(last.set)down=advance(transport(last.down,last.axis,n).unit(),down,n,step);
    const V tip=l.point-down*9.8f-n*1.8f+n.cross(down)*(.6f*l.sign);
    const V span=tip-l.base;
    const V along=span.unit();
    if(along.sq()<.8f)return solve(l,last,delta);
    const float reach=Clamp(span.len(),15.75f,l.upper+l.lower-.117f);
    const V anchor=tip-along*reach;
    const float d=(l.upper*l.upper-l.lower*l.lower+reach*reach)/(2*reach);
    const float r=std::sqrt(positive(l.upper*l.upper-d*d));
    V pole=plane(guide.pole,along).unit();
    if(last.set)pole=advance(transport(last.pole,last.along,along).unit(),pole,along,step);
    if(pole.sq()<.5f)pole=plane(l.out-l.up,along).unit();
    const V end=anchor+along*d+pole*r;
    return {end,tip,down,along,anchor-source,pole,0.f};
}
}
