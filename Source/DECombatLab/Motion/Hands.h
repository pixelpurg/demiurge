#pragma once
#include "Motion/EdgeTracks.h"

namespace Demi
{
struct Wrist
{
    V side;
    float roll;
};
inline Wrist Mix(Wrist a,Wrist b,float t){return {Mix(a.side,b.side,t).unit(),Mix(a.roll,b.roll,t)};}
struct Mount
{
    V center{},forward{1,0,0},side{0,1,0};
    float slide=0,roll=0,grip=1,axeSpan=.224f;
    V palm()const{return center+forward*slide;}
    V pommel(bool axe)const{return palm()-forward*(axe?axeSpan:.191f);}
    V tip(bool axe)const{return center+forward*(axe?1.196f:1.778f);}
    void align(){forward=forward.unit();side=forward.cross(side).cross(forward).unit();if(side.sq()<.01f)side=forward.right().unit();}
};
class Hands
{
    struct Series{std::string key;std::vector<Wrist> basis;};
    std::vector<Series> data;
public:
    bool load(const void* bytes,size_t size)
    {
        const std::uint8_t* p=static_cast<const std::uint8_t*>(bytes);
        auto read=[&](void* to,size_t n){
            if(n>size)return false;
            std::memcpy(to,p,n);p+=n;size-=n;return true;
        };
        char magic[8];uint32_t count=0;
        if(!p||!read(magic,8)||std::memcmp(magic,"DEWRIST1",8)||!read(&count,4)||count!=39)return false;
        std::vector<Series> records;records.reserve(count);
        for(unsigned i=0;i<count;++i)
        {
            char key[28];uint32_t n=0;
            if(!read(key,28)||key[27]||!key[0]||!read(&n,4)||n<2||n>5000)return false;
            Series record;record.key=key;record.basis.resize(n);
            if(!read(record.basis.data(),n*sizeof(Wrist)))return false;
            for(auto& w:record.basis)if(!w.side.valid()||std::abs(w.side.sq()-1)>.001f||!std::isfinite(w.roll))return false;
            records.push_back(std::move(record));
        }
        if(size!=0)return false;
        data=std::move(records);
        return true;
    }
    bool sample(const Track& track,float time,Mount& m)const
    {
        const Series* source=nullptr;
        for(const auto& series:data)if(series.key==track.key){source=&series;break;}
        if(!source)return false;
        auto f=track.at(time);
        Wrist w=Sample(source->basis,time/track.time.length);
        bool sword=track.shape==Shape::Greatsword;
        m.center=f.grip;
        m.forward=(f.end-f.grip).unit();
        m.side=sword?f.lateral:w.side;
        if(!sword&&(track.shape==Shape::Axe||track.shape==Shape::Twin))
        {
            float a=Ease(track.time.open-.023f,track.time.open,time)*(1-Ease(track.time.shut,track.time.shut+.023f,time));
            m.side=Mix(w.side,f.lateral.unit(),a);
        }
        if(track.low&&time>track.time.shut+.005f)
        {
            const Pose raw=Sample(track.path,time/track.time.length);
            m.side=track.recover(m.side,raw.end-raw.grip,time);
        }
        m.align();
        m.slide=track.choke(time);m.axeSpan=.224f;
        m.roll=w.roll;m.grip=1;
        if(!track.offhand.empty()||track.key=="HartFireFlask"||track.key=="HartUnseal"||
           track.key=="HartJudgement"||track.key=="HartEchoCall"||track.key=="HartFireFront")
        {
            m.grip=1-Ease(0,.105f,time)*(1-Ease(track.time.length-.17f,track.time.length,time));
        }
        return true;
    }
    // Height is continuously adjusted as the point approaches another actor. Only non-striking poses use this.
    static Mount carry(bool axe,float seconds,float phase,float pace,float high,float vault,float lean=0)
    {
        // Shoulder rhythm follows the contact phase of the imported template steps.
        // A second harmonic comes from the two alternating footfalls. Grip and
        // blade are one frame, so their divergence never depends on frame rate.
        float phaseAngle=Tau*(phase-.134f);
        float stride=std::sin(phaseAngle-.58f)*pace;
        float load=std::cos(phaseAngle*2.f-.26f)*pace;
        float breath=std::sin(seconds*3.214f-.785f);
        float bearing=0,lift=0,roll=0,thumb=0;
        V p{};
        if(axe)
        {
            // Hold the center of the wrapped section between the shoulders.
            // Both elbows can hang below their fists in the ready stance.
            p={.614f-.018f*pace+.019f*stride,-.026f+.027f*pace+.018f*stride,
               1.205f-.064f*pace+.014f*breath+.024f*stride-.021f*load};
            bearing=85.f+4.8f*stride-2.f*high;lift=14.3f+4.f*stride+3.5f*pace+1.7f*breath;
            roll=5.f-.8f*breath-4.1f*stride;thumb=roll;
        }
        else
        {
            // Lead hand relaxed off the right hip during travel. Raise the point
            // outside an opponent's shoulder as the distance closes.
            V march{.457f-.037f*pace+.031f*stride,.074f+.063f*pace+.025f*stride,
                    1.222f-.078f*pace+.012f*breath+.027f*stride-.023f*load+.052f*vault};
            p=Mix(march,V{.303f+.023f*stride,.116f+.037f*stride,1.301f+.015f*breath-.035f*pace+.057f*vault},high);
            p+=V{-.156f,.258f,-.132f}*lean;
            bearing=Mix(37+12*pace+7*stride,74+6*stride,high);
            lift=Mix(32+1.8f*breath+4*pace+5.5f*stride+21*vault,65+2*breath+2*stride+4*vault,high)-31*lean;
            roll=Mix(17.f+5.f*stride,41.f+2.f*load,high);
            thumb=-67.f-4*stride+3*high;
        }
        Mount m;m.center=p;
        V axis=Face(bearing*(Pi/180));
        m.forward=axis*std::cos(lift*(Pi/180))+Up*std::sin(lift*(Pi/180));
        m.side=axis.right()*std::cos(roll*(Pi/180))+m.forward.cross(axis.right())*std::sin(roll*(Pi/180));
        if(axe){m.slide=.19f;m.axeSpan=.411f;m.center+=m.forward*(.5f*m.axeSpan-m.slide);}
        m.roll=(thumb-roll)*(Pi/180);
        return m;
    }
};
}
