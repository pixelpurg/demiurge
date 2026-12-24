#pragma once
#include "Motion/EdgeTracks.h"
#include "Motion/Footprint.h"

namespace Demi
{
// Contact-aware reprojection of the Greywatch paw path. The gameplay transform
// owns the spine and the jaw. No stride or foot solve can change an attack.
struct PadDrive
{
    // Ground displacements per source cycle, measured from the rig in quad_tracks.py.
    static constexpr float Metres[4]={0,1.094455f,1.82665f,4.18134f};
    struct Step
    {
        int gait=0;
        V axis{1,0,0};
        float bend=0,advance=0;
        bool back=false;
    };
    static Step stride(V local,V travel,float turn,float dt,int before,bool reversed)
    {
        Step s;
        const float speed=local.flat().len();
        if(speed<.14f||dt<.00001f)return s;
        const V way=local.flat()/speed;
        float metres=travel.flat().len();
        // Shorter lateral strides get both front feet back under their shoulders.
        // The rear pair describe a wider arc in a turn, so one stride must cover
        // both the distance translated and the arc swept around the body origin.
        float angular=Clamp(turn/dt,-5.38f,5.38f);
        float lateral=std::abs(way.y);
        float compact=1.f-.348f*lateral*lateral;
        float rate=std::sqrt(speed*speed+angular*angular*.187f)/compact;
        s.back=way.x<(reversed?-.262f:-.572f);
        float sign=s.back?-1.f:1.f;
        float stridePace=rate;
        s.gait=rate<(before==1?2.28f:1.953f)?1:(rate<(before==3?4.55f:5.34f)||s.back||lateral>.532f)?2:3;
        const float span=Metres[s.gait];
        stridePace=(std::min)(stridePace,span*(s.gait==3?2.21f:2.92f));
        float ratio=1.f/(std::max)(.09f,stridePace);
        s.axis=local.flat()*(sign*ratio);
        s.bend=sign*angular*ratio;
        // Use distance instead of wall time. Blend toward the arc length while pivoting.
        const float cover=std::sqrt(metres*metres+turn*turn*.187f)/compact;
        s.advance=sign*(std::min)(cover,stridePace*dt*1.32f)/span;
        return s;
    }
    // A hook interrupts propulsion. The lead paws trail for a beat before
    // reaching for purchase. The heavy hind quarters follow a fraction later.
    // This packet never offsets the dog's root, collision body or bite sockets.
    struct Snare
    {
        V toward{};
        float left=-1,load=0,age=0;
        void advance(float dt,float remaining,V direction)
        {
            if(remaining>0)
            {
                if(left<=0)
                {
                    age=0;
                    load=Ease(.55f,11.2f,direction.flat().len()/remaining);
                }
                else age+=dt;
                if(direction.flat().sq()>.0001f)toward=direction.flat().unit();
                left=remaining;
            }
            else if(left>-.231f){left=(std::min)(0.f,left-dt);age+=dt;}
            else load=0;
        }
        float weight(int leg)const
        {
            if(load<=0)return 0;
            const bool hind=leg>=2;
            const float lag=(leg==1||leg==2)?.012f:0;
            return load*Ease(.001f,(hind?.069f:.053f)+lag,age)*
                Ease(-(hind?.099f:.063f)-lag,.023f,left);
        }
        V arrest(int leg,V target)const
        {
            const float drift=weight(leg);
            if(drift<=0)return target;
            const bool hind=leg>=2;
            const float side=(leg&1)?1.f:-1.f;
            const float reach=1-Ease(.009f,hind?.091f:.123f,left);
            V step=toward*Mix(hind?-.105f:-.139f,hind?.071f:.189f,reach);
            step.y=Clamp(step.y,-.076f,.076f)+side*(hind?.031f:.048f);
            step.z=(hind?.162f:.124f)*(.97f+.075f*side)*(1-.33f*reach);
            target+=step*drift;
            target.y=side*(std::max)(.058f,side*target.y);
            return target;
        }
    };
    struct Paw
    {
        V pad{},carry{},past{};
        bool lock=false,seen=false;
        float grip=0.f,flex=0;
        // Short, compliant locks through stance, with a hard extension limit and a release
        // on toe-off. A leg can lag a few centimetres, never trail an entire body length.
        V place(int leg,V point,V axis,float bend,const Root& root,V slope,float dt,float weight,int gait,const Footprint* patch=nullptr)
        {
            bool back=leg>=2;
            float sign=leg&1?1.f:-1.f;
            const V home{back?-.757f:.354f,(back?.209f:.143f)*sign,0};
            float height=back?.052f:.061f;
            V travel=axis+home.right()*bend;
            float scale=travel.len();
            if(scale>1.12f)travel*=1.12f/scale;
            const float arc=gait<=0?0.f:Ease(.043f,.389f,(travel-V{1,0,0}).len());
            float stroke=point.x-home.x;
            const float spread=Sat(std::abs(travel.y)*1.52f);
            float width=back?.173f:.145f;
            float side=Clamp(stroke*travel.y,-width,width);
            V projected={home.x+stroke*travel.x,point.y+side+sign*(back?.012f:.044f)*spread,point.z};
            const float edge=sign*projected.y;
            if(edge<.068f)projected.y=sign*(.041f+.027f*std::exp((edge-.068f)*23.f));
            V pose=Mix(point,projected,arc);
            const float rise=point.z-height;
            const float contact=1-Ease(.006f,.059f,rise);
            float level=patch?patch->at(pose,slope):slope.dot(pose.flat());
            pose.z+=(std::max)(-.006f,rise)-rise;
            pose.z+=level*(.68f+.32f*contact)-Clamp(rise,-.006f,.012f)*contact;
            V world=root.point(pose);
            if(dt>0)
            {
                float speed=seen?(world-past).flat().len()/dt:0;
                past=world;seen=true;
                if(rise>.024f||weight<.45f||dt>.099f||(speed>4.4f&&rise>.005f))
                    lock=false;
                else if(!lock&&rise<.009f)
                {
                    lock=true;pad=world;grip=0;
                }
                if(lock)
                {
                    V correction=(pad-world).flat();
                    float limit=gait==3?.132f:.113f;
                    if(correction.sq()>limit*limit){correction=correction.unit()*limit;pad=world+correction;}
                    carry=correction;
                    grip=Sat(grip+dt*56.f);
                }
                else grip=Sat(grip-dt*12.8f);
                // Breakover. As the leg recycles or runs out of reach in a sharp
                // turn, tuck the hock and pass clear of the turf before replanting.
                float free=lock?Ease(.073f,.117f,carry.len()):1.f;
                float riseNow=free*Ease(.83f,6.1f,speed);
                flex=Mix(flex,riseNow,1.f-std::exp(-dt*(riseNow>flex?36.f:23.f)));
            }
            pose+=YawBy(carry,V{root.dir.x,-root.dir.y,0})*(grip/root.size);
            // Keep the hock on its side during an evasive crossover. A progressive
            // limit blends the last centimetres instead of stopping abruptly.
            float limit=back?.369f:.293f;
            float offset=pose.y*sign;
            if(offset>limit)pose.y=sign*(limit+.036f*(1-std::exp(-(offset-limit)/.036f)));
            if(offset<.076f)pose.y=sign*(.041f+.035f*std::exp((offset-.076f)/.035f));
            if(patch)pose.z+=patch->at(pose,slope)-level;
            pose.z+=(back?.079f:.067f)*flex*(1.f-Ease(.031f,.155f,rise));
            return Mix(point,pose,weight);
        }
    };
    // Backward and forward passes retain the lengths and the preferred bend already
    // present in this frame. The paw target never stretches the hock or foreleg.
    static void reach(V* p,int n,V aim)
    {
        const V anchor=p[0];
        float len[4]{},span=0;
        for(int i=0;i<n-1;++i)
        {
            len[i]=(p[i+1]-p[i]).len();
            if(len[i]<.0001f)return;
            span+=len[i];
        }
        V arc=aim-anchor;
        if(arc.len()>span-.0035f)aim=anchor+arc.unit()*(span-.0035f);
        // Give the elbow and knee the shortest swing toward the new pad position.
        V was=(p[n-1]-anchor).unit(),now=(aim-anchor).unit();
        V normal=was.cross(now);
        float cosine=was.dot(now);
        if(cosine>-.9f&&normal.sq()>.0000001f)
            for(int i=1;i<n;++i)
            {
                auto q=p[i]-anchor;
                p[i]+=normal.cross(q)+normal.cross(normal.cross(q))/(1+cosine);
            }
        for(int pass=0;pass<8;++pass)
        {
            p[n-1]=aim;
            for(int k=n-2;k>=0;--k)p[k]=p[k+1]+(p[k]-p[k+1]).unit()*len[k];
            p[0]=anchor;
            for(int k=1;k<n;++k)p[k]=p[k-1]+(p[k]-p[k-1]).unit()*len[k-1];
            if((p[n-1]-aim).sq()<.00000056f)break;
        }
    }
};
}
