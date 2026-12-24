// Motion features sampled on our actual leg rig. All blends share the same cyclic phase.
#pragma once
#include "Motion/EdgeTracks.h"
namespace Demi
{
inline float Cycle(float t){return t-std::floor(t);}
struct SolePose
{
    V right,left,pelvis;
    SolePose face(V dir)const{return {YawBy(right,dir),YawBy(left,dir),YawBy(pelvis,dir)};}
    float diff(const SolePose& p) const
    {
        return (p.right-right).sq()*(1+2*Ease(.105f,.23f,.24f-right.z))+
            (p.left-left).sq()*(1+2*Ease(.105f,.23f,.24f-left.z))+.55f*(p.pelvis-pelvis).sq();
    }
};
inline SolePose Mix(SolePose a,SolePose b,float t)
{
    return {Mix(a.right,b.right,t),Mix(a.left,b.left,t),Mix(a.pelvis,b.pelvis,t)};
}
struct Steps
{
    float distance=0,duration=0;
    SolePose soles[64]{};
    SolePose get(float phase)const
    {
        float p=Cycle(phase)*64;
        int i=int(p);
        return Mix(soles[i&63],soles[(i+1)&63],p-i);
    }
};
struct StrideBlend
{
    int family=0,a=0,b=1;
    float t=0,hz=0;
    const Steps* first=nullptr;
    const Steps* second=nullptr;
    SolePose at(float phase)const{return Mix(first->get(phase),second->get(phase),t);}
};
struct Tread
{
    std::vector<Steps> library;
    bool load(const void* buf,std::size_t n)
    {
        static_assert(sizeof(Steps)==2312);
        if(!buf||n!=12+sizeof(Steps)*24)return false;
        std::uint32_t header[3]{};
        std::memcpy(header,buf,12);
        if(std::memcmp(header,"STP1",4)||header[1]!=24||header[2]!=64)return false;
        std::vector<Steps> checked(24);
        std::memcpy(checked.data(),static_cast<const std::uint8_t*>(buf)+12,n-12);
        for(auto& k:checked)
        {
            if(!(k.distance>1&&k.distance<4&&k.duration>.4f&&k.duration<1.3f))return false;
            for(const auto& p:k.soles)if(!p.left.valid()||!p.right.valid()||!p.pelvis.valid())return false;
        }
        library=std::move(checked);return true;
    }
    // Normalise the chord between headings. Otherwise the feet slip at every half-sector.
    StrideBlend choose(int family,float relativeYaw,float speed,float size)const
    {
        float q=Cycle(relativeYaw/Tau)*8;
        int first=int(q);
        float theta=(q-first)*Pi*.25f;
        float t=std::sin(theta)/(std::sin(theta)+std::sin(Pi*.25f-theta));
        int i=first&7,j=(first+1)&7;
        const Steps& a=library[family*8+i];
        const Steps& b=library[family*8+j];
        float projected=a.distance*(1-t)*std::cos(theta)+b.distance*t*std::cos(Pi*.25f-theta);
        return {family,i,j,t,speed/(std::max)(.06f,projected*size),&a,&b};
    }
    // Short queries are made only at a gait or direction transition. Search displacement and future support.
    static float transition(const SolePose& last,const SolePose& predict,const StrideBlend& next,V forward,
                            float prior=-1)
    {
        float best=1.e10f,phase=0.f;
        for(int i=0;i<64;++i)
        {
            float trial=float(i)/64;
            SolePose current=next.at(trial).face(forward);
            SolePose future=next.at(trial+.047f*next.hz).face(forward);
            float cost=last.diff(current)+.32f*predict.diff(future);
            if(prior>=0)cost+=.112f*std::abs(std::remainder(trial-prior,1.f));
            if(cost<best){best=cost;phase=trial;}
        }
        return phase;
    }
};
struct FootPin
{
    bool pinned=false;
    V root{},offset{};
    float influence=0;
    // Anchor one foot in world space, release before the heel lift. Never pull a foot back during an airborne pose.
    V update(V point,V prev,float height,V ground,float dt,bool grounded,float size)
    {
        float velocity=(point-prev).flat().len()/(std::max)(.0001f,dt*size);
        if(!grounded||height>.035f*size||velocity>1.7f)
        {
            pinned=false;
            influence=(std::max)(0.f,influence-dt*16.f);
        }
        else if(!pinned&&height<.013f*size&&velocity<.72f){root=ground;pinned=true;}
        if(pinned)
        {
            influence=(std::min)(1.f,influence+dt*34.f);
            V correction=root-point;
            float reach=.092f*size;
            if(correction.sq()>reach*reach){correction=correction.unit()*reach;root=point+correction;}
            offset=correction;
        }
        if(!grounded)influence=0;
        return offset*influence;
    }
};
}
