// A constrained secondary layer, expressed in unscaled actor space.
// It follows the authored mantle, so spins, jumping and death keep their original silhouettes.
#pragma once
#include "Motion/EdgeTracks.h"
namespace Demi
{
struct ClothPose
{
    std::array<V,18> target{};
    V hip{};
    std::array<V,6> legs{};
    V back{-1,0,0};
};
struct Fabric
{
    using Surface=std::array<V,18>;
    Surface current{},last{},was{};
    float wave=0;
    bool valid=false;
    static V clampLength(V p,float t){return p.sq()<=t*t?p:p.unit()*t;}
    static float clearance(V p,V a,V b,float radius,V fallback,V* fix)
    {
        V line=b-a;
        V nearest=a+line*Sat((p-a).dot(line)/(std::max)(1.e-8f,line.sq()));
        V diff=p-nearest;
        float d=diff.len();
        if(fix&&d<radius)*fix+=(d<.0001f?fallback:diff/d)*(radius-d);
        return d-radius;
    }
    static float contact(const ClothPose& pose,V point,bool king,V* push=nullptr)
    {
        V b=pose.back.flat().unit();
        float extra=king?.028f:0.f;
        // The pelvis follows the spine when prone. A vertical cylinder intersects the floor on a fall.
        V axis=(pose.target[6]-pose.hip-pose.back*.15f).unit();
        float cost=clearance(point,pose.hip-axis*.123f,pose.hip+axis*.06f,.18f+extra,b,push);
        for(int side:{0,3})
        {
            V a=pose.legs[side],k=pose.legs[side+1],f=pose.legs[side+2];
            cost=(std::min)(cost,clearance(point,a,k,.132f+extra,b,push));
            cost=(std::min)(cost,clearance(point,k,f,.111f+extra,b,push));
            cost=(std::min)(cost,clearance(point,f,f-Up*.04f,.105f,b,push));
        }
        return cost;
    }
    void pairDistance(const ClothPose& in,int i,int j,float rigidity)
    {
        V d=current[j]-current[i];
        float len=d.len(),goal=(in.target[j]-in.target[i]).len();
        if(len<.0005f)return;
        V correction=d*((1-goal/len)*rigidity);
        float wi=i%6==0?0.f:.41f;
        current[i]+=correction*wi;
        if(j%6)current[j]-=correction*(1-wi);
    }
    void update(const ClothPose& in,float dt,V displacement,float turn,bool king,float floorLevel,float air=1.f)
    {
        const auto& guide=in.target;
        const bool reset=!valid||dt>.125f||(guide[0]-was[0]).sq()>.25f||!std::isfinite(turn)||displacement.sq()>1.f;
        if(reset){current=last=was=guide;valid=true;dt=1.f/120;turn=0;displacement={};}
        if(dt<=.000001f)return;
        wave=std::fmod(wave+dt,Tau*20);
        const int steps=int(Clamp(std::ceil(dt*120-.0001f),1,12));
        float step=dt/steps;
        V back=in.back.flat().unit();
        const float standing=Ease(.25f,.69f,in.hip.z-floorLevel);
        V side=back.right();
        for(int k=0;k<steps;++k)
        {
            float alpha=float(k+1)/float(steps);
            for(int i=0;i<18;++i)
            {
                int row=i%6;float u=row*.2f;
                V target=Mix(was[i],guide[i],alpha);
                if(row==0){current[i]=last[i]=target;continue;}
                V vel=clampLength(current[i]-last[i],.054f*step*120)*std::exp(-(15.f-6*u)*step);
                last[i]=current[i];
                float spin=Clamp(turn/float(steps),-.18f,.18f);
                V inertia=YawBy(current[i],-spin)-current[i]-displacement/float(steps);
                float pressure=std::sin(wave*3.1f-2.75f*u+i/6*.69f)+.45f*std::sin(wave*6.64f+u*3.47f-i/6);
                V wind=(side*(5.9f*pressure)+back*(3.9f+3.7f*pressure))*u*u*air;
                V acc=(target-current[i])*(660.f-460.f*u)+wind-Up*(3.38f*u);
                current[i]+=vel+acc*(step*step)+inertia*(.07f+.38f*u);
            }
            // Bend and stretch constraints conserve width while the tip lags behind the torso.
            for(int iteration=0;iteration<4;++iteration)
            {
                for(int i=0;i<18;++i)
                {
                    if(i%6==0)continue;
                    pairDistance(in,i-1,i,.85f);
                    if(i>=6)pairDistance(in,i-6,i,.59f);
                    if(i%6>=2)pairDistance(in,i-2,i,.24f);
                }
                for(int i=0;i<18;++i)
                {
                    int row=i%6;
                    if(!row)continue;
                    V target=Mix(was[i],guide[i],alpha);
                    auto& q=current[i];
                    float u=row*.2f;
                    q=target+clampLength(q-target,.044f+.292f*u+(1-standing)*.14f);
                    V adjust{};
                    float overlap=contact(in,q,king,&adjust);
                    if(overlap<0)
                    {
                        // The coat cannot take a shortcut between the legs when direction reverses.
                        if(standing>.55f&&adjust.dot(back)<0)adjust=back*(-overlap+.012f);
                        q+=clampLength(adjust,.068f);
                    }
                    q.z=(std::max)(q.z,floorLevel+.008f+.118f*u*standing);
                    // At the bottom of a fall the floor and thigh can be active simultaneously.
                    if(iteration==3&&overlap<-.0001f)
                    {
                        for(int solve=0;solve<6;++solve)
                        {
                            V finalPush{};
                            float excess=contact(in,q,king,&finalPush);
                            if(excess>-.0005f)break;
                            if(q.z+finalPush.z<floorLevel+.008f)
                            {
                                V outward=finalPush.flat().unit();
                                if(outward.sq()<.5f)outward=back;
                                finalPush=outward*std::sqrt(-.25f*excess);
                            }
                            q+=clampLength(finalPush,.036f);
                        }
                    }
                }
            }
        }
        was=guide;
    }
};
}
