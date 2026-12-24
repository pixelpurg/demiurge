#pragma once
#include "Motion/Footprint.h"

namespace Demi
{
// Support in world space. Only the leg solve receives the correction. Motion,
// hit volumes, the upper body, and the player's chosen heading stay independent.
struct Support
{
    V anchor{},previous{},lag{},corrected{};
    bool ready=false,held=false;
    float strength=0,carry=0,release=1,prior=0;
    struct Request
    {
        V sole;
        float height=0;
        bool gait=false;
        float support=0;
    };
    V plant(Request f,const Root& root,const Footprint& bed,V slope,float dt)
    {
        const float size=root.size;
        const float above=f.height;
        const V world=root.point(f.sole);
        const bool advance=dt>.00001f;
        const float delta=Clamp(dt,.003f,.084f);
        const V change=(world-previous).flat();
        const float speed=advance&&ready?change.len()/(delta*size):0;
        const float lift=advance&&ready?(world.z-previous.z)/(delta*size):0;
        const float maxTravel=f.gait?.162f:.086f;
        if(!ready||dt>.097f)
        {
            *this=Support{};
            ready=true;previous=world;
        }
        if(advance)
        {
            V drift=world-anchor;
            float extension=drift.flat().len()/size;
            // A loaded boot stays locked through a turning step. Roll onto the
            // toe before it is dragged behind a dash or a moving attack.
            if(held&&(above>.042f||extension>maxTravel+.019f||(lift>.92f&&above>.008f)))
                held=false;
            bool footDown=above<.018f&&lift<.61f&&speed<(f.gait?3.53f:1.58f);
            if(!held&&footDown)
            {
                anchor=world;
                if(speed<1.56f&&above<.011f)anchor=previous;
                if(strength>.15f)anchor+=lag*(.5f*strength);
                held=true;
                strength=1;
            }
            float lose=0;
            if(held)
            {
                lag=(anchor-world).flat();
                lose=Ease(.72f*maxTravel,maxTravel,lag.len()/size);
                strength=1-.16f*lose;release=0;prior=strength;
            }
            else
            {
                // A fifth-order return at a transition prevents a sudden planted
                // knee snap. When the toe is cycling, preserve the authored arc.
                release=Sat(release+delta*(f.gait?12.38f:18.73f));
                float t=1-release;
                strength=prior*t*t*t*(10+t*(6*t-15));
            }
            previous=world;
            V flow=(world+lag*strength);
            const float free=(flow-corrected).flat().len()/(size*delta);
            float slip=held?lose:Ease(.86f,5.34f,free);
            slip*=1-Ease(.068f,.155f,above);
            if(!f.gait)slip*=.69f;
            if(corrected.sq()<.00001f)slip=0;
            carry=Mix(carry,slip,1-std::exp(-dt*(slip>carry?39.f:31.f)));
            corrected=flow;
        }
        V aimed=f.sole+YawBy(lag,V{root.dir.x,-root.dir.y,0})*(strength/size);
        float contact=1-Ease(.012f,.116f,above);
        float top=bed.at(aimed,slope);
        float y=(std::max)(above,0.f);
        if(held)y=Mix(y,0,strength*contact);
        float shift=carry*(1-Ease(.038f,.194f,above));
        float planted=(std::max)(.0f,y-.037f);
        float clearance=Mix(y,planted,f.support)+(.071f-.039f*f.support)*shift;
        aimed.z=top*(.52f+.48f*contact)+clearance;
        return aimed;
    }
};
}
