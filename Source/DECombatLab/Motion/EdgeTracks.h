// Shared by the offline transport verifier and the UE module. Metres, seconds, X forward, Y right.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <array>
#include <utility>
#include <limits>
#include <type_traits>

namespace Demi
{
constexpr float Pi=3.14159265358979323846f;
constexpr float Tau=2*Pi;
inline float Clamp(float x,float low,float high){ return (std::min)(high,(std::max)(low,x)); }
inline float Sat(float x){ return Clamp(x,0,1); }
inline float Ramp(float lo,float hi,float x){return hi>lo ? Sat((x-lo)/(hi-lo)) : (x>=hi ? 1.f:0.f);}
inline float Ease(float lo,float hi,float x){float t=Ramp(lo,hi,x);return t*t*(3-2*t);}
inline float Mix(float a,float b,float f){return a+(b-a)*f;}

struct V
{
    float x=0,y=0,z=0;
    V operator+(V b) const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b) const{return {x-b.x,y-b.y,z-b.z};}
    V operator-() const{return {-x,-y,-z};}
    V operator*(float k) const{return {x*k,y*k,z*k};}
    V operator/(float k) const{return *this*(1.f/k);}
    V& operator+=(V b){return *this=*this+b;}
    V& operator-=(V b){return *this=*this-b;}
    V& operator*=(float k){return *this=*this*k;}
    float dot(V b) const{return x*b.x+y*b.y+z*b.z;}
    V cross(V b) const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    float sq() const{return dot(*this);}
    float len() const{return std::sqrt(sq());}
    V unit() const{float l=len();return l>1.e-6f ? *this/l : V{};}
    V flat() const{return {x,y,0};}
    V right() const{return {-y,x,0};}
    float yaw() const{return std::atan2(y,x);}
    bool valid() const{return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z);}
};
constexpr V Up{0,0,1};
inline V Face(float yaw){return {std::cos(yaw),std::sin(yaw),0};}
inline V Mix(V a,V b,float f){return a+(b-a)*f;}
inline V YawBy(V v,V front){return {v.x*front.x-v.y*front.y,v.x*front.y+v.y*front.x,v.z};}
inline V YawBy(V v,float radians){return YawBy(v,Face(radians));}
inline float AngleDelta(float from,float to){return std::remainder(to-from,Tau);}
struct Root
{
    V pos{},dir{1,0,0};
    float size=1;
    V point(V p)const{return pos+YawBy(p,dir)*size;}
};
struct Pass {float cue,start,end;};
struct Pose
{
    V grip,end,waist,chest;
};
struct Frame:Pose
{
    V lateral{},offhand{},shoulder{};
    Frame world(Root root) const
    {
        return {{root.point(grip),root.point(end),root.point(waist),root.point(chest)},
            YawBy(lateral,root.dir)*root.size,root.point(offhand),root.point(shoulder)};
    }
};
inline Pose Mix(Pose a,Pose b,float u)
{
    return {Mix(a.grip,b.grip,u),Mix(a.end,b.end,u),Mix(a.waist,b.waist,u),Mix(a.chest,b.chest,u)};
}
template<class T> inline T Sample(const std::vector<T>& a,float t)
{
    if(a.size()<2) return a.empty()?T{}:a[0];
    const float k=Sat(t)*float(a.size()-1);
    const size_t i=(std::min)(a.size()-2,size_t(k));
    return Mix(a[i],a[i+1],k-float(i));
}
struct Station {float reach,width;};
using Profile=std::vector<Station>;
struct Curves
{
    Profile sword,outer,upper,beard;
};
enum class Shape:std::uint32_t { Other, Greatsword, Twin, Axe, Jaw };
struct Timing
{
    float length,cue,open,shut,stepIn,stepOut,travel,chain,move,stop,cooldown,damage,commit,missLag,width;
};
struct Track
{
    std::string key;
    Shape shape{};
    Timing time{};
    std::vector<Pass> passes;
    std::vector<Pose> path;
    std::vector<V> bevel,shoulder,offhand;
    bool low=false;
    float choke(float seconds) const
    {
        // Preserve the full, low cut. Regrip the butt before turning back
        // into guard, while there is still room beside the lead knee.
        return low?.58f*Ease(.08f,.465f,seconds)*(1-Ease(time.shut+.006f,1.104f,seconds)):0;
    }
    V recover(V v,V direction,float seconds) const
    {
        if(!low||seconds<=time.shut+.005f||seconds>=1.469f)return v;
        // Wind the head up over the palm and return around the outside
        // shoulder. Apply the same rotation to the shaft and its side
        // basis. Only the dead side of the contact window uses this arc.
        const float Rise=Ease(time.shut+.005f,1.057f,seconds)*(1-Ease(1.071f,1.254f,seconds));
        const float Roll=Ease(time.shut+.015f,1.189f,seconds)*(1-Ease(1.213f,1.469f,seconds));
        const V Across=direction.right().unit();
        const float Lift=Rise*(57.f*Pi/180.f);
        const float C=std::cos(Lift),S=std::sin(Lift);
        return YawBy(v*C+v.cross(Across)*S+Across*(v.dot(Across)*(1-C)),Roll*(102.f*Pi/180.f));
    }
    Frame at(float seconds) const
    {
        const float u=Sat(seconds/time.length);
        Frame f{Sample(path,u),{},{},{}};
        float edgeT=shape==Shape::Greatsword ? u:Ramp(time.open,time.shut,seconds);
        f.lateral=Sample(bevel,edgeT).unit();
        if(shape==Shape::Axe)f.lateral*= (std::max)(1.f,time.width);
        if(low)
        {
            const V axis=f.end-f.grip;
            if(seconds>time.shut+.005f)f.end=f.grip+recover(axis,axis,seconds);
            V shift=(f.end-f.grip)*(choke(seconds)/1.196f);
            f.grip-=shift;f.end-=shift;
        }
        if(!offhand.empty())f.offhand=Sample(offhand,u);
        if(!shoulder.empty())f.shoulder=Sample(shoulder,u);
        return f;
    }
};
class Library
{
    struct Cursor
    {
        const std::uint8_t* p;
        size_t left;
        bool read(void* dest,size_t n)
        {
            if(n>left)return false;
            if(n)std::memcpy(dest,p,n);
            p+=n;left-=n;
            return true;
        }
        template<class T> bool scalar(T& v)
        {
            static_assert(std::is_trivially_copyable_v<T>);
            return read(&v,sizeof(v));
        }
        template<class T> bool list(std::vector<T>& v,size_t limit,size_t minimum=0)
        {
            static_assert(std::is_trivially_copyable_v<T>);
            std::uint32_t n=0;
            if(!scalar(n)||n>limit||n<minimum||size_t(n)>left/sizeof(T))return false;
            v.resize(n);return read(v.data(),sizeof(T)*size_t(n));
        }
    };
    bool parse(Cursor c)
    {
        static_assert(sizeof(Pose)==48 && sizeof(V)==12 && sizeof(Pass)==12 && sizeof(Station)==8 && sizeof(Timing)==60);
        char magic[8];std::uint32_t count=0;
        if(!c.read(magic,8)||std::memcmp(magic,"DEMEDGE2",8)||!c.scalar(count)||count>256||count<1)return false;
        for(Profile* curve : {&profiles.sword,&profiles.outer,&profiles.upper,&profiles.beard})
        {
            if(!c.list(*curve,512,2))return false;
            for(const Station& s:*curve)if(!(s.reach>0 && s.reach<5 && s.width>=0 && s.width<1))return false;
        }
        moves.reserve(count);
        for(std::uint32_t idx=0;idx<count;++idx)
        {
            char key[28];Track track;
            if(!c.read(key,28)||key[27]||!key[0]||find(key))return false;
            track.key=key;track.low=track.key=="HartLowSweep";
            if(!c.scalar(track.shape)||track.shape>Shape::Jaw||!c.scalar(track.time))return false;
            float numbers[15];std::memcpy(numbers,&track.time,60);
            for(float n:numbers)if(!std::isfinite(n))return false;
            if(track.time.length<.001f||track.time.length>120.f)return false;
            if(!c.list(track.passes,96,1)||!c.list(track.path,100000,2)||
               !c.list(track.bevel,100000)||!c.list(track.shoulder,100000)||!c.list(track.offhand,100000))return false;
            for(auto pass:track.passes)
                if(!(pass.start>=0&&pass.end>=pass.start&&pass.end<=track.time.length+.0002f&&std::isfinite(pass.cue)))return false;
            for(auto& k:track.path)if(!(k.grip.valid()&&k.end.valid()&&k.chest.valid()&&k.waist.valid()))return false;
            for(auto& k:track.bevel)if(!k.valid())return false;
            for(auto& k:track.shoulder)if(!k.valid())return false;
            for(auto& k:track.offhand)if(!k.valid())return false;
            if(track.shape==Shape::Greatsword&&track.path.size()!=track.bevel.size())return false;
            moves.push_back(std::move(track));
        }
        return c.left==0;
    }
public:
    Curves profiles;
    std::vector<Track> moves;
    bool load(const void* bytes,size_t size)
    {
        Library candidate;
        if(!bytes||!candidate.parse({static_cast<const std::uint8_t*>(bytes),size}))return false;
        *this=std::move(candidate);
        return true;
    }
    const Track* find(const char* key) const
    {
        for(const auto& move:moves)if(move.key==key)return &move;
        return nullptr;
    }
};
}
