#pragma once
#include "EdgeTracks.h"

namespace Demi
{
// Axes of both capsules can move. The contact normal points from the weapon to the receiver.
struct Body
{
    V low,high;
    float radius=.326f;
    V center() const {return (low+high)*.5f;}
};
struct Contact
{
    float at=0;
    V point{},normal{},velocity{};
    int rail=-1,segment=-1;
    float along=0;
    float gap=1.e6f;
};
inline float Nearest(V a,V b,const Body& body,V& point,V& toward,float& fraction)
{
    V u=b-a,v=body.high-body.low,r=a-body.low;
    float aa=u.sq(),bb=v.sq(),ab=u.dot(v),ca=r.dot(u),cb=r.dot(v);
    float det=aa*bb-ab*ab;
    float s=det>1.e-10f ? Sat((ab*cb-ca*bb)/det) : 0;
    float t=bb>1.e-10f ? Sat((cb+s*ab)/bb) : 0;
    if(aa>1.e-10f) s=Sat((t*ab-ca)/aa);
    fraction=s;
    point=a+u*s;toward=body.low+v*t-point;
    return toward.sq();
}
inline bool Segment(V a,V b,const Body& body,float band,int rail,int segment,Contact& contact)
{
    V p,toward;float fraction;
    float d2=Nearest(a,b,body,p,toward,fraction);
    float reach=body.radius+band;
    if(d2>reach*reach) return false;
    contact.point=p;contact.normal=toward.unit();contact.rail=rail;contact.segment=segment;
    contact.along=fraction;contact.gap=std::sqrt(d2)-reach;
    return true;
}
inline bool Overlaps(const Curves& curves,Shape shape,const Frame& f,const Body& target,float size,Contact& contact)
{
    if(shape==Shape::Jaw) return Segment(f.grip,f.end,target,.085f*size,9,0,contact);
    if(shape==Shape::Other) return false;
    const bool blade=shape==Shape::Greatsword;
    const V axis=(f.end-f.grip)/(blade ? curves.sword.back().reach:1.196f);
    const V side=f.lateral;
    auto section=[&](const Profile& profile,float halfWidth,int index){
        V a=f.grip+axis*profile[0].reach;
        V b=side*profile[0].width;
        for(size_t i=1;i<profile.size();++i)
        {
            V c=f.grip+axis*profile[i].reach;
            V d=side*profile[i].width;
            if(Segment(a+b,c+d,target,halfWidth,index,int(i-1),contact)||
               Segment(a-b,c-d,target,halfWidth,index+1,int(i-1),contact))return true;
            a=c;b=d;
        }
        return false;
    };
    if(blade) return section(curves.sword,0,0);
    if(shape==Shape::Twin)
    {
        const V m=f.grip+axis*.894f;
        float limit=.555f*size+target.radius+(target.high-target.low).len()*.5f;
        if((m-target.center()).sq()>limit*limit)return false;
        return section(curves.outer,.014f*size,0)||section(curves.upper,.014f*size,2)||section(curves.beard,.014f*size,4)
            || Segment(f.grip+axis*.746f,f.grip+axis*1.157f,target,.064f*size,6,0,contact)
            || Segment(m-side*.4f,m+side*.4f,target,.043f*size,7,0,contact);
    }
    auto at=[&](float lateral,float dist){return f.grip+axis*dist+side*lateral;};
    V m=at(-.307f,.98f);
    return Segment(at(-.26f,.725f),m,target,.049f*size,0,0,contact)
        || Segment(m,at(-.228f,1.188f),target,.049f*size,0,1,contact)
        || Segment(at(.086f,1.032f),at(.254f,1.207f),target,.041f*size,1,0,contact)
        || Segment(at(-.167f,.937f),at(-.053f,1.102f),target,.106f*size,2,0,contact)
        || Segment(at(0,.772f),at(0,1.168f),target,.067f*size,3,0,contact);
}
// Keep the same material point when deriving strike velocity, even on a rotating blade.
inline V SurfaceCounterpart(const Frame& a,const Frame& b,V impact)
{
    const V edge=a.end-a.grip, delta=impact-a.grip;
    const float s=delta.dot(edge)/(std::max)(1.e-10f,edge.sq());
    const float u=delta.dot(a.lateral)/(std::max)(1.e-10f,a.lateral.sq());
    return b.grip+(b.end-b.grip)*s+b.lateral*u;
}
struct Snapshot {Frame frame; Body body;float scale=1;};
// Split at authoritative pass edges. Internal knots are phase locked to the move, independent of rendering.
template<class Sampler> bool Sweep(const Curves& curves,const Track& move,size_t pass,float from,float to,
                                   const Sampler& take,Contact& out)
{
    if(pass>=move.passes.size()||from>to)return false;
    const Pass& active=move.passes[pass];
    const float first=(std::max)(from,active.start),last=(std::min)(to,active.end);
    if(last<first)return false;
    float t=first,prev=t;
    int step=int(std::floor(t*720.f))+1;
    for(;;)
    {
        Snapshot sample=take(t);
        if(Overlaps(curves,move.shape,sample.frame,sample.body,sample.scale,out))
        {
            float lo=prev,hi=t;
            for(int i=0;i<8 && hi-lo>.000006f;++i)
            {
                float mid=(lo+hi)*.5f;
                Snapshot test=take(mid);Contact result;
                if(Overlaps(curves,move.shape,test.frame,test.body,test.scale,result))
                {
                    hi=mid;out=result;sample=test;
                }
                else lo=mid;
            }
            out.at=hi;
            // On the first substep the contact can already be touching. Clamp the
            // *sampling interval*, not just the poses, and use the available right
            // derivative. Contact time and the two witnesses stay untouched.
            constexpr float span=1.f/720.f;
            const float t0=(std::max)(from,hi-span);
            const float t1=t0==from?(std::min)(to,from+span):hi;
            if(t1>t0+1.e-6f)
            {
                const Snapshot was=hi==t0?sample:take(t0);
                const Snapshot now=hi==t1?sample:take(t1);
                const V old=hi==t0?out.point:SurfaceCounterpart(sample.frame,was.frame,out.point);
                const V next=hi==t1?out.point:SurfaceCounterpart(sample.frame,now.frame,out.point);
                out.velocity=((next-old)-(now.body.center()-was.body.center()))/(t1-t0);
            }
            else out.velocity={};
            return true;
        }
        if(t>=last)break;
        prev=t;t=(std::min)(last,float(step++)/720.f);
    }
    return false;
}
}
