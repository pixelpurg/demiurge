#pragma once
#include "Motion/Hands.h"

namespace Demi
{
// Free carry is measured independently of weapon collision. Contact poses always
// come from the physical edge track. A move cannot gain reach from this table.
struct HandleSample
{
    V palm,axis,edge;
};
inline HandleSample Mix(HandleSample a,HandleSample b,float u)
{
    return {Mix(a.palm,b.palm,u),Mix(a.axis,b.axis,u),Mix(a.edge,b.edge,u)};
}

class GuardLibrary
{
    struct Take
    {
        std::string name;
        bool axe;
        std::vector<HandleSample> keys;
    };
    std::vector<Take> takes;
public:
    bool load(const void* source,size_t bytes)
    {
        static_assert(sizeof(HandleSample)==36);
        auto ptr=static_cast<const uint8_t*>(source);
        auto get=[&](void* target,size_t count)
        {
            if(!ptr||count>bytes)return false;
            std::memcpy(target,ptr,count);bytes-=count;ptr+=count;return true;
        };
        char id[8];uint32_t count=0;
        if(!get(id,8)||std::memcmp(id,"DEGRIP01",8)||!get(&count,4)||count!=55)return false;
        std::vector<Take> ready;ready.reserve(count);
        for(unsigned i=0;i<count;++i)
        {
            char key[32];uint32_t axe=0,n=0;
            if(!get(key,sizeof key)||!key[0]||key[31]||!get(&axe,4)||axe>1||!get(&n,4)||n<2||n>5000)return false;
            for(const auto& other:ready)if(other.axe==bool(axe)&&other.name==key)return false;
            Take row{key,bool(axe),{}};
            row.keys.resize(n);
            if(!get(row.keys.data(),row.keys.size()*sizeof(HandleSample)))return false;
            for(auto& a:row.keys)
                if(!a.palm.valid()||!a.axis.valid()||!a.edge.valid()||a.palm.len()>3.f||
                   std::abs(a.axis.sq()-1)>.0001f||std::abs(a.edge.sq()-1)>.0001f||std::abs(a.edge.dot(a.axis))>.0001f)return false;
            ready.push_back(std::move(row));
        }
        if(bytes)return false;
        takes=std::move(ready);
        return true;
    }
    bool sample(bool axe,const char* name,float time,Mount& out) const
    {
        if(name)for(auto& row:takes)if(row.axe==axe&&row.name==name)
        {
            HandleSample pose=Sample(row.keys,time);
            out={};
            out.center=pose.palm;out.forward=pose.axis;out.side=pose.edge;
            out.roll=axe?0.f:-84.f*(Pi/180.f);
            out.align();
            return true;
        }
        return false;
    }
};
}
