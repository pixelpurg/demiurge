#pragma once
#include "Motion/AxeArm.h"

namespace Demi::Haft
{
// The direction between two grip poses can briefly carry the knuckles
// beyond the forearm during a sudden stun. Let the fist roll on the
// shaft at the point of contact. Do not transfer that turn to the axe.
inline void unwind(const Link& l,Pose& p)
{
    const V fore=(p.tip-p.bend).unit();
    const V tangent=l.shaft.cross(p.down);
    const float off=fore.dot(tangent);
    const float weight=Ease(.26f,.77f,std::abs(off));
    const float alpha=Clamp((.40f-fore.dot(p.down))*1.08f,0.f,.67f)*weight;
    if(alpha<.001f)return;
    const float turn=off>0?alpha:-alpha;
    const V down=p.down*std::cos(turn)+tangent*std::sin(turn);
    const V wrist=l.point-down*9.8f-l.shaft*1.8f+l.shaft.cross(down)*(.6f*l.sign);
    const V shoulder=l.base+p.slide;
    const V reach=wrist-shoulder;
    const float length=reach.len();
    if(length<std::abs(l.upper-l.lower)+.15f||length>l.upper+l.lower-.1f)return;
    const V axis=reach/length;
    const V pole=plane(p.bend-shoulder,axis).unit();
    if(pole.sq()<.95f)return;
    const float along=(l.upper*l.upper-l.lower*l.lower+length*length)*.5f/length;
    const V elbow=shoulder+axis*along+pole*std::sqrt(positive(l.upper*l.upper-along*along));
    if((wrist-elbow).dot(down)<=(p.tip-p.bend).dot(p.down))return;
    p.down=down;
    p.tip=wrist;
    p.bend=elbow;
}
// The giant wears larger independent plates on the same internal skeleton.
// Work in unscaled rig centimetres. The two sockets and the weapon remain
// authoritative. The clavicle can retract and the elbow can orbit the wrist.
inline void foldAroundPlate(const Link& l,Pose& p,V rearPalm,float rearGrip)
{
    V start=l.base+p.slide;
    const V n=l.shaft;
    const V inner=p.tip+p.down*4.7f+n*1.8f-n.cross(p.down)*(l.sign*1.25f);
    const V fold=inner-start;
    const float gap=fold.len();
    if(gap<28.4f&&gap>.01f)
    {
        const V toward=fold/gap;
        const float tuck=Clamp(28.4f-gap,0.f,9.1f)*Ease(0.f,6.f,31.4f-gap);
        const V shoulder=start-toward*tuck;
        const V reach=p.tip-shoulder;
        const float d=reach.len();
        if(d>std::abs(l.upper-l.lower)+.15f&&d<l.upper+l.lower-.1f)
        {
            const V axis=reach/d;
            const V pole=plane(p.bend-shoulder+toward*(tuck*.33f),axis).unit();
            const float t=(l.upper*l.upper-l.lower*l.lower+d*d)*.5f/d;
            if(pole.sq()>.95f)
            {
                start=shoulder;
                p.bend=start+axis*t+pole*std::sqrt(positive(l.upper*l.upper-t*t));
                p.slide=start-l.base;
            }
        }
    }
    if(l.sign<0||rearGrip<=0)return;
    // On the return across the chest the lead vambrace can catch the
    // middle knuckles of the other hand. Swing it around its own wrist.
    const V lower=(p.tip-p.bend).unit();
    const V away=p.bend+lower*Clamp((rearPalm-p.bend).dot(lower),-1.5f,30.f)-rearPalm;
    const float span=away.len();
    if(span>=18.1f||span<.01f)return;
    const float pull=Clamp((18.1f-span)*1.84f,0.f,5.6f)*rearGrip;
    const V goal=p.bend+away*(pull/span);
    p.bend=p.tip+(goal-p.tip).unit()*l.lower;
    p.slide=p.bend+(start-p.bend).unit()*l.upper-l.base;
}

inline float breastplate(const Link& l,const Pose& p,V chest,V rise)
{
    // Smooth shells for the flared ribs, central boss, gorget, side
    // plates and lower rim. Dimensions come from profile_arms.py.
    // The chest draws back in its own frame. No change in root motion.
    float depth=0.f;
    auto probe=[&](V point,float r)
    {
        const V q=point-chest;
        const float u=std::abs(q.dot(l.out)),v=q.dot(l.front),h=q.dot(rise);
        if(u>37.f||v<2.f||v>41.f||h< -21.f||h>63.f)return;
        auto shell=[&](float x,float y,float z,float a,float b,float c)
        {
            x/=(a+r);y/=(b+r);z/=(c+r);
            const float sq=x*x+y*y+z*z;
            if(sq<1.f)depth=(std::max)(depth,(1.f-std::sqrt(sq))*(b+r)*Ease(2.f,15.f,v));
        };
        shell(u,v-2.f,h-Clamp(h,10.f,32.f),25.4f,20.33f,12.5f);
        shell(u,v-14.59f,h-24.2f,14.3f,14.2f,14.2f);
        shell(u,v-1.f,h-39.f,24.f,19.88f,10.7f);
        shell(u-15.6f,v-13.72f,h-36.1f,8.3f,7.8f,10.95f);
        shell(u-13.7f,v-11.7f,h-25.f,11.12f,9.55f,12.6f);
        shell(u,v-1.4f,h+1.3f,23.4f,16.44f,8.45f);
    };
    const V lower=p.tip-p.bend;
    const V upper=(p.bend-l.base-p.slide).unit();
    const V outside=l.out*.79f+upper*.816f+l.shaft.cross(p.down)*(.11f*l.sign);
    const V fan=plane(outside,lower.unit()).unit();
    probe(p.bend,10.12f);
    probe(p.bend+fan*8.76f,6.84f);
    probe(p.bend+lower*.27f,9.45f);
    probe(p.bend+lower*.55f,9.14f);
    probe(p.bend+lower*.81f,8.69f);
    probe(p.tip,8.43f);
    probe(l.point,8.5f);
    return depth;
}

inline float recoilRoom(float depth,float previous,float dt)
{
    const float demand=Clamp(depth*1.19f,0.f,6.14f);
    const float after=positive((previous+.8f)*std::exp(-12.f*dt)-.8f);
    return Clamp(demand*Ease(0.f,.85f,demand),after,previous+88.8f*dt);
}
}
