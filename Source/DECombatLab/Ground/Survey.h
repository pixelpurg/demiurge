// Elder Gate survey used by locomotion, placement and aiming. There is only one walking envelope.
#pragma once
#include "Motion/EdgeTracks.h"
#include <queue>

namespace Demi
{
struct GroundCell
{
    std::int16_t land,foot,river;
    std::uint8_t earth,stone,rock,light,flags,wet;
    bool connected() const{return (flags&8)!=0;}
    bool ground() const{return (flags&4)!=0;}
    bool water() const{return (flags&2)!=0;}
    bool walk() const{return (flags&1)!=0;}
};
struct Placement
{
    V position;
    float yaw;
    V scale;
    float slope;
};
struct Stand
{
    std::string tree;
    std::vector<Placement> instances;
};
struct Circle
{
    V at{};
    float radius=0;
    bool blocks(V location) const{return (at-location).flat().sq()<radius*radius;}
};
class Survey
{
    bool parse(const void* input,std::size_t n)
    {
        const std::uint8_t* cursor=static_cast<const std::uint8_t*>(input);
        auto readBytes=[&](void* target,std::size_t count){
            if(count>n)return false;
            if(count)std::memcpy(target,cursor,count);
            cursor+=count;n-=count;
            return true;
        };
        static_assert(sizeof(GroundCell)==12 && sizeof(Placement)==32);
        char magic[4];
        unsigned batches=0;
        if(!cursor||!readBytes(magic,4)||std::memcmp(magic,"GAT1",4)||!readBytes(&side,4)||
           !readBytes(&cell,4)||!readBytes(&offset,4)||!readBytes(&batches,4))return false;
        if(side<169||side>1025||side%2==0||cell!=.25f||!std::isfinite(offset)||batches>1024)return false;
        half=side/2;
        pixels.resize(side*side);
        if(!readBytes(pixels.data(),sizeof(GroundCell)*pixels.size()))return false;
        for(unsigned i=0;i<batches;++i)
        {
            char name[32];unsigned count=0;
            if(!readBytes(name,32)||name[31]||!name[0]||!readBytes(&count,4)||count>100000||!count)return false;
            for(const char* c=name;*c;++c)if(!((*c>='a'&&*c<='z')||(*c>='0'&&*c<='9')||*c=='_'))return false;
            if(sizeof(Placement)*count>n)return false;
            auto& stand=grove.emplace_back();
            stand.tree=name;
            stand.instances.resize(count);
            if(!readBytes(stand.instances.data(),sizeof(Placement)*count))return false;
            for(const Placement& t:stand.instances)
                if(!t.position.valid()||!t.scale.valid()||!std::isfinite(t.yaw)||!std::isfinite(t.slope))return false;
        }
        return n==0&&legal({})&&legal(Entry)&&legal(Home);
    }
public:
    static constexpr float Radius=20.f;
    inline static constexpr V Home{.943f,2.031f,0};
    inline static constexpr V Entry{-.871f,-2.037f,0};
    int side=0,half=0;
    float cell=.25f,offset=0;
    std::vector<GroundCell> pixels;
    std::vector<Stand> grove;
    bool load(const void* in,std::size_t n)
    {
        Survey replacement;
        if(!replacement.parse(in,n))return false;
        *this=std::move(replacement);
        return true;
    }
    int row(float x)const{return int(Clamp(x/cell+float(half)+.5f,0.f,float(side-1)));}
    int index(V point)const{return row(point.x)*side+row(point.y);}
    const GroundCell& get(V point)const{return pixels[index(point)];}
    V xy(int id)const{return {float(id/side-half)*cell,float(id%side-half)*cell,0};}
    V groundPoint(int id)const{return xy(id)+Up*(pixels[id].foot/512.f);}
    float level(V p)const
    {
        const float x=Clamp(p.x/cell+float(half),0,float(side-1));
        const float y=Clamp(p.y/cell+float(half),0,float(side-1));
        const int i=(std::min)(int(x),side-2),j=(std::min)(int(y),side-2);
        const int a=i*side+j;
        const int h=get(p).foot;
        auto f=[&](int i){int target=pixels[i].foot;return float(std::abs(target-h)<152 ? target:h);};
        return Mix(Mix(f(a),f(a+1),y-j),Mix(f(a+side),f(a+side+1),y-j),x-i)/512.f;
    }
    V normal(V p)const
    {
        V a{cell,0,0},b{0,cell,0};
        return V{level(p-a)-level(p+a),level(p-b)-level(p+b),cell*2}.unit();
    }
    V project(V p)const{p.z=level(p);return p;}
    bool legal(V p,float radius=Radius)const
    {
        if(p.flat().sq()>radius*radius+.00001f)return false;
        return radius<=Radius ? get(p).connected():get(p).walk();
    }
    bool ray(V start,V direction,V& pick)const
    {
        direction=direction.unit();
        if(direction.z>=-.05f)return false;
        // Skip only the empty air. Then intersect at < 1/10 cell, refining the first tread.
        float nearTime=(std::max)(0.f,(12.f-start.z)/direction.z);
        float endTime=(std::min)(135.f,(-8.f-start.z)/direction.z);
        for(float t=nearTime;t<=endTime;t+=.0249f)
        {
            V at=start+direction*t;
            if(at.z>level(at))continue;
            float lo=(std::max)(0.f,t-.0249f),hi=t;
            for(int iter=0;iter<10;++iter)
            {
                const float mid=(lo+hi)*.5f;
                at=start+direction*mid;
                if(at.z>level(at))lo=mid;else hi=mid;
            }
            pick=project(start+direction*hi);return true;
        }
        return false;
    }
    // Validate on both axes at every cell crossing. Supercover avoids diagonal seams and wall cuts.
    template<class Check> bool walkLine(V a,V b,const Check& pass)const
    {
        int x=row(a.x),y=row(a.y),x1=row(b.x),y1=row(b.y);
        auto cellOK=[&](int i,int j){return pass(i*side+j);};
        if(!cellOK(x,y))return false;
        const int stepX=(x1>x?1:-1),stepY=(y1>y?1:-1);
        const float dx=x1==x?0.f:cell/std::abs(b.x-a.x),dy=y1==y?0.f:cell/std::abs(b.y-a.y);
        float nextX=x1==x?1.e8f:((float(x-half)+.5f*stepX)*cell-a.x)/(b.x-a.x);
        float nextY=y1==y?1.e8f:((float(y-half)+.5f*stepY)*cell-a.y)/(b.y-a.y);
        while(x!=x1||y!=y1)
        {
            if(x==x1)nextX=1.e8f;
            if(y==y1)nextY=1.e8f;
            if(std::abs(nextX-nextY)<.000001f)
            {
                if(!cellOK(x+stepX,y)||!cellOK(x,y+stepY))return false;
                x+=stepX;y+=stepY;nextX+=dx;nextY+=dy;
            }
            else if(nextX<nextY){x+=stepX;nextX+=dx;}
            else {y+=stepY;nextY+=dy;}
            if(!cellOK(x,y))return false;
        }
        return true;
    }
    bool clear(V a,V b,float radius=Radius)const
    {
        return legal(a,radius)&&legal(b,radius)&&walkLine(a,b,[&](int id){return radius<=Radius?pixels[id].connected():pixels[id].walk();});
    }
    V halt(V a,V b,float radius=Radius)const
    {
        if(clear(a,b,radius))return project(b);
        float l=0,h=1;
        for(int i=0;i<11;++i){float m=(l+h)*.5f;if(clear(a,Mix(a,b,m),radius))l=m;else h=m;}
        return project(Mix(a,b,l));
    }
    V slide(V a,V delta,float radius=Radius)const
    {
        if(delta.flat().sq()<1.e-12f)return project(a);
        V end=a+delta.flat();
        if(clear(a,end,radius))return project(end);
        V limit=halt(a,end,radius);
        V remain=(end-limit).flat();
        V best=limit;
        if(limit.flat().sq()>radius*radius-.4f)
        {
            V orbit=end.flat().unit()*(radius-.001f);
            if(clear(limit,orbit,radius))best=orbit;
        }
        for(V axis: {V{remain.x,0,0},V{0,remain.y,0}})
        {
            V candidate=limit+axis;
            if((candidate-end).flat().sq()<(best-end).flat().sq()&&clear(limit,candidate,radius))best=candidate;
        }
        return project(best);
    }
    V closest(V desired,float radius=Radius) const
    {
        V goal=desired.flat();
        if(goal.sq()>radius*radius)goal=goal.unit()*radius;
        if(legal(goal,radius))return project(goal);
        float best=1.e10f;
        V result{};
        for(int range=1;range<int(2*radius/cell)+2;++range)
        {
            for(int k=-range;k<=range;k++)for(int sign:{-1,1})for(int axis:{0,1})
            {
                int x=row(goal.x)+(axis?k:sign*range);
                int y=row(goal.y)+(axis?sign*range:k);
                if(x<0||y<0||x>=side||y>=side)continue;
                V p=xy(x*side+y);
                float f=(p-goal).sq();
                if(f<best&&legal(p,radius)){best=f;result=p;}
            }
            if(best<(range-.5f)*(range-.5f)*cell*cell)break;
        }
        return project(result);
    }
};
// Local route finder. Only nodes visited by this query need initialization. Retain the scratch buffers.
class Paths
{
    struct Node{int parent=-1,visit=-1,g=0;};
    struct Visit{int id,f,g;bool operator<(const Visit& rhs)const{return f>rhs.f||(f==rhs.f&&g<rhs.g);}};
    std::vector<Node> state;
    int serial=0;
public:
    bool route(const Survey& map,V from,V to,std::vector<V>& result,Circle avoid={},float radius=Survey::Radius)
    {
        result.clear();
        if(!map.legal(from,radius)||!map.legal(to,radius))return false;
        const int start=map.index(from),goal=map.index(to),side=map.side;
        auto allowed=[&](int id){
            if(id==start||id==goal)return true;
            const GroundCell& cell=map.pixels[id];
            if(radius>Survey::Radius ? !cell.walk()||map.xy(id).sq()>radius*radius:!cell.connected())return false;
            return !avoid.blocks(map.xy(id));
        };
        if(map.walkLine(from,to,allowed)){result.push_back(map.project(to));return true;}
        if(state.size()!=map.pixels.size()||serial>2000000000){state.assign(map.pixels.size(),Node{});serial=0;}
        ++serial;
        std::priority_queue<Visit> open;
        auto estimate=[&](int id){
            const int a=std::abs(id/side-goal/side),b=std::abs(id%side-goal%side);
            return 10*(std::max)(a,b)+4*(std::min)(a,b);
        };
        state[start]={-1,serial,0};open.push({start,estimate(start),0});
        while(!open.empty())
        {
            Visit v=open.top();open.pop();
            if(v.g!=state[v.id].g)continue;
            if(v.id==goal)
            {
                std::vector<int> path;
                for(int at=goal;at!=start;at=state[at].parent)path.push_back(at);
                V last=from;
                for(int i=int(path.size())-1;i>=0;)
                {
                    int j=0;
                    for(;j<i;++j)
                        if(map.walkLine(last,j==0?to:map.xy(path[j]),allowed))break;
                    last=j==0?map.project(to):map.groundPoint(path[j]);
                    if(!map.walkLine(i==int(path.size())-1?from:result.back(),last,allowed))return false;
                    result.push_back(last);i=j-1;
                }
                return true;
            }
            for(int x:{-1,0,1})for(int y:{-1,0,1})
            {
                if(!(x||y))continue;
                int next=v.id+x*side+y;
                if(!allowed(next))continue;
                if(x&&y&&(!allowed(v.id+x*side)||!allowed(v.id+y)))continue;
                int cost=v.g+(x&&y?14:10);
                Node& node=state[next];
                if(node.visit==serial&&node.g<=cost)continue;
                node={v.id,serial,cost};open.push({next,cost+estimate(next),cost});
            }
        }
        return false;
    }
};
}
