#pragma once
#include "ShrineGeometry.h"

namespace chapel
{
using namespace shrine;

struct Ruins : Geometry
{
    struct Flame { V position, color; float power; };
    std::vector<Flame> flames;

    // Two arcs meet at a point. The openings also cut the directional shadow map.
    void arch(V spring, V horizontal, float span, float rise, float width)
    {
        for (float side : {-1.f,1.f})
        {
            V last=spring+side*span*horizontal;
            for (int k=1;k<=16;++k)
            {
                float t=k/16.f;
                V next=spring+side*span*(1-t*t)*horizontal+rise*t*(1.46f-.46f*t)*Y;
                beam(k%7 ? Stone : Moss,last,next,width,width*1.24f);
                last=next;
            }
        }
    }

    void pillar(V p)
    {
        box(Moss,p+Y*.19f,{1,.85f,1});
        box(Stone,p+Y*.67f,{.86f,.13f,.86f});
        for (int i=0;i<9;++i)
            box(i==0 ? Moss : Stone,p+Y*(.92f+.38f*i),{.59f,.374f,.59f});
        for (V axis : {X,-X,Z,-Z})
        {
            V foot=p+axis*.31f;
            pole(Stone,foot+Y*.72f,foot+Y*4.14f,.121f,.102f,12);
        }
        for (int i=0;i<3;++i)
            box(Stone,p+Y*(4.16f+i*.12f),{.79f+i*.11f,.12f,.79f+i*.11f});
    }

    void votives(V base, bool crimson, int count, float power)
    {
        for (int i=0;i<count;++i)
        {
            float a=i*2.4f;
            V p=base+.116f*std::sqrt(float(i))*(X*std::cos(a)+Z*std::sin(a));
            float h=range(.11f,.33f);
            pole(crimson ? Vermilion : Paper,p,p+Y*h,.049f,.046f,12);
            pole(crimson ? Red : Amber,p+Y*h,p+Y*(h+.077f)+X*.009f,.021f,.002f);
        }
        flames.push_back({base+Y*.39f,crimson ? V{1,.046f,.014f} : V{1,.37f,.085f},power});
    }

    void vigilLamp(V p)
    {
        // A suspended brass cage with a crimson glass core.
        pole(Iron,p+Y*.48f,{p.x,5.04f,p.z},.012f,.012f,7);
        pole(Brass,p+Y*.29f,p+Y*.49f,.215f,.023f,8);
        pole(Red,p-Y*.24f,p+Y*.28f,.135f,.135f,16);
        pole(Brass,p-Y*.41f,p-Y*.24f,.035f,.207f,8);
        for (int i=0;i<8;++i)
        {
            float a=tau*i/8;
            V q=p+.165f*(X*std::cos(a)+Z*std::sin(a));
            pole(Iron,q-Y*.24f,q+Y*.29f,.014f,.014f,6);
        }
        for (float y : {-.24f,-.17f,.21f,.28f})
            pole(Brass,p+Y*y,p+Y*(y+.023f),.188f,.188f,12);
        flames.push_back({p-Y*.12f,{1,.078f,.024f},4.1f});
    }

    void pew(V p, float yaw)
    {
        V u{std::cos(yaw),0,std::sin(yaw)}, v=glm::cross(u,Y);
        auto rail=[&](V centre,float h,float d){
            beam(Timber,centre-u*.94f,centre+u*.94f,h,d);
        };
        rail(p+Y*.49f,.091f,.48f);
        rail(p+Y*.79f+v*.21f,.31f,.066f);
        rail(p+Y*.99f+v*.21f,.074f,.092f);
        for (float s : {-1.f,1.f})
        {
            V q=p+u*s*.87f;
            beam(Timber,q-v*.26f,q+v*.26f,.99f,.105f);
            beam(Deck,q+Y*.53f-v*.29f,q+Y*.53f+v*.29f,.081f,.13f);
        }
    }

    void sanctuary()
    {
        for (int j=0;j<3;++j)
            box(Stone,{0,.065f+j*.15f,-8.46f-j*.36f},{6.8f-j*.53f,.21f,4.6f-j*.72f});
        box(Stone,{0,.94f,-8.55f},{2.64f,.99f,.94f});
        box(Deck,{0,1.48f,-8.55f},{3.12f,.14f,1.21f});
        for (float s : {-1.f,1.f})
        {
            votives({s*1.05f,1.55f,-8.52f},true,11,4.7f);
            box(Stone,{s*3.05f,3.18f,-10},{2.02f,6.7f,.54f});
            pillar({s*2,0,-9.71f});
            pole(Iron,{s*.91f,.46f,-10},{s*.91f,5.09f,-10},.046f,.046f);
        }
        arch({0,4.32f,-10},X,2,2.64f,.41f);
        // Open rose window behind the altar.
        V hub{0,4.44f,-9.94f};
        for (int j=0;j<48;++j)
        {
            auto radial=[](int i){return X*std::cos(tau*i/48)+Y*std::sin(tau*i/48);};
            V a=radial(j), b=radial(j+1);
            for (float r : {.33f,1.57f,1.72f})
                beam(Stone,hub+r*a,hub+r*b,.093f,.19f);
            if (j%4==0) pole(Iron,hub+.33f*a,hub+1.57f*a,.038f,.054f);
        }
        box(Timber,{0,2.59f,-8.89f},{.145f,2.43f,.14f});
        box(Timber,{0,3.18f,-8.89f},{1.24f,.14f,.14f});
    }

    void nave()
    {
        for (int j=0;j<20;++j)
            for (int i=-1;i<=1;++i)
            {
                if ((i==-1 && j==4) || (i==1 && j==9)) continue;
                V p{i*.824f,range(-.079f,-.056f),9.f-j*.79f};
                box(range(0,1)<.13f ? Moss : Stone,p,{.81f,.27f,.776f});
                if (i) box(Brass,p+V{i*.31f,.136f,0},{.032f,.006f,.765f});
            }
        for (float s : {-1.f,1.f})
        {
            for (int j=0;j<6;++j)
            {
                float z=10.f-j*4;
                pillar({s*4,0,z});
                if (j==5) break;
                V sill{s*4,.33f,z-2};
                box(Moss,sill,{.62f,1.12f,3.4f});
                arch({s*4,4.35f,z-2},Z,2,2.34f,.41f);
                if (j!=2)
                    for (float dz : {-.57f,.57f})
                        pole(Stone,sill+Y*.55f+Z*dz,sill+Y*5.62f+Z*dz,.083f,.068f);
                if (j<4) pew({s*2.5f,0,z-3.9f},range(-.18f,.18f));
                if (j==1 || j==3)
                {
                    V base{s*1.56f,0,z-1.52f};
                    box(Moss,base+Y*.18f,{.68f,.78f,.68f});
                    box(Stone,base+Y*.62f,{.74f,.1f,.74f});
                    votives(base+Y*.67f,j==3,7,j==1 ? 3.7f : 2.8f);
                }
            }
        }
        for (float z : {6.f,2.f,-6.f})
        {
            arch({0,4.26f,z},X,4,3.2f,.34f);
            box(Timber,{0,5.1f,z},{8.31f,.21f,.27f});
            for (float s : {-1.f,1.f})
                beam(Timber,{s*3.92f,4.4f,z},{s*.05f,7.56f,z},.31f,.26f);
        }
        box(Timber,{4,4.73f,0},{.28f,.26f,20});
        for (int j=0;j<17;++j)
        {
            float z=7.9f-j;
            float length=range(.7f,3.9f);
            beam(Timber,{4,4.73f,z},{4-length,4.73f+.69f*length,z},.11f,.91f);
        }
        vigilLamp({-2.41f,2.45f,2});
        vigilLamp({2.41f,2.87f,2});
        sanctuary();
    }
};
}
