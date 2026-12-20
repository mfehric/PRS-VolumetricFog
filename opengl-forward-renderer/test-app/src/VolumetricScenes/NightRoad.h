#pragma once
#include "ShrineGeometry.h"

namespace roadside
{
using namespace shrine;
constexpr V lamp{-1.15f,4.61f,-.93f};
constexpr float yaw=.19f;
inline V turn(V v)
{
    return {v.x*std::cos(yaw)+v.z*std::sin(yaw),v.y,v.z*std::cos(yaw)-v.x*std::sin(yaw)};
}
inline V world(V p) { return V{.54f,0,.12f}+turn(p); }

// Batch the car in local coordinates, then turn the entire mesh across the lane.
struct Wagon : Geometry
{
    void wheel(V p,float side)
    {
        auto arc=[](int i){float a=i*tau/32; return Y*std::cos(a)+Z*std::sin(a);};
        for (int i=0;i<32;++i)
        {
            V a=arc(i), b=arc(i+1);
            for (float s : {-1.f,1.f})
            {
                V face=p+X*s*.115f;
                quad(Void,face+a*.217f,face+a*.34f,face+b*.34f,face+b*.217f);
                quad(Void,face+b*.217f,face+b*.34f,face+a*.34f,face+a*.217f);
            }
            quad(Void,p-X*.115f+a*.34f,p-X*.115f+b*.34f,p+X*.115f+b*.34f,p+X*.115f+a*.34f);
            V rim=p+X*side*.121f;
            beam(Iron,rim+a*.211f,rim+b*.211f,.023f,.023f);
            if (i%4==0) beam(Iron,rim,rim+a*.2f,.044f,.038f);
        }
        box(Iron,p+X*side*.13f,{.034f,.13f,.13f});
    }

    // Sections run from the nose to the tail. Roll the shoulder inwards
    // above the wheel arches, leaving an opening in the driver's side.
    void shell()
    {
        struct Section { float z, width, height; };
        constexpr Section profile[]={
            {-2.23f,.79f,.81f},{-2.12f,.872f,.86f},{-1.8f,.92f,.91f},
            {-1.05f,.92f,.985f},{.12f,.918f,.956f},{1.73f,.915f,.972f},
            {2.08f,.897f,.945f},{2.22f,.808f,.894f}
        };
        for (int i=0;i<7;++i)
        {
            auto a=profile[i], b=profile[i+1];
            if (i<3 || i>=5)
                quad(Vermilion,{-a.width+.065f,a.height,a.z},{-b.width+.065f,b.height,b.z},
                     {b.width-.065f,b.height,b.z},{a.width-.065f,a.height,a.z});
            for (float s : {-1.f,1.f})
            {
                if (i==3 && s<0) continue;
                V p{s*a.width,a.height-.085f,a.z}, q{s*b.width,b.height-.085f,b.z};
                V r=p+V{-.065f*s,.085f,0}, t=q+V{-.065f*s,.085f,0};
                if (s>0) quad(Vermilion,p,r,t,q);
                else quad(Vermilion,p,q,t,r);
                beam(Iron,r,t,.018f,.021f);
                if (i==3 || i==4) continue;
                V lowA=p-Y*(p.y-.435f), lowB=q-Y*(q.y-.435f);
                if (s>0) quad(Vermilion,lowA,p,q,lowB);
                else quad(Vermilion,lowA,lowB,q,p);
            }
        }
        for (float s : {-1.f,1.f})
        {
            for (float z : {-1.42f,1.42f})
            {
                auto lip=[&](int j){
                    float a=tau*j/40;
                    return V{s*.938f,.34f+.384f*std::sin(a),z+.394f*std::cos(a)};
                };
                for (int j=0;j<20;++j)
                    beam(Void,lip(j),lip(j+1),.046f,.049f);
            }
            for (float z : {.12f,1.04f})
            {
                float end=z+.89f;
                V a{s*.868f,.97f,z}, b{s*.868f,.97f,end};
                V c{s*.762f,1.466f,end-.09f}, d{s*.762f,1.466f,z-.09f};
                if (s>0) quad(Sky,a,d,c,b); else quad(Sky,a,b,c,d);
                beam(Void,a,b,.033f,.041f);
            }
            box(Iron,{s*.934f,.804f,.81f},{.037f,.036f,.18f});
            box(Void,{s*.919f,.61f,.568f},{.029f,.047f,.896f});
            beam(Vermilion,{s*.84f,.94f,-1.05f},{s*.755f,1.5f,-.46f},.085f,.099f);
            if (s>0)
            {
                quad(Sky,{.856f,.96f,-1.01f},{.753f,1.47f,-.46f},
                     {.753f,1.47f,.023f},{.856f,.96f,.09f});
                box(Iron,{1.01f,1.01f,-.79f},{.23f,.115f,.154f});
            }
        }
        // Front grille, lower intake and recessed dual lamps.
        box(Void,{0,.677f,-2.245f},{.86f,.238f,.04f});
        for (int j=-4;j<=4;++j)
            box(Iron,{j*.086f,.678f,-2.271f},{.014f,.207f,.016f});
        box(Void,{0,.409f,-2.305f},{.86f,.084f,.017f});
        box(Iron,{0,.69f,-2.285f},{.112f,.053f,.019f});
        for (float s : {-1.f,1.f})
        {
            box(Void,{s*.64f,.7f,-2.244f},{.422f,.193f,.049f});
            for (float dx : {-.092f,.092f})
            {
                V centre{s*.64f+dx,.702f,-2.28f};
                for (int j=0;j<20;++j)
                {
                    auto lens=[&](float i){
                        float a=tau*i/20;
                        return centre+.076f*(X*std::cos(a)+Y*std::sin(a));
                    };
                    beam(Iron,lens(j),lens(j+1),.012f,.015f);
                    if (j%2==0) quad(Amber,centre,lens(j+2),lens(j+1),lens(j));
                }
            }
        }
        box(Void,{0,.639f,2.225f},{.61f,.184f,.018f});
        box(Iron,{0,.793f,2.238f},{.28f,.026f,.042f});
        box(Red,{0,1.46f,1.915f},{.38f,.033f,.036f});
        pole(Iron,{-.62f,.24f,2.02f},{-.62f,.24f,2.33f},.056f,.056f,16);
    }

    void build()
    {
        shell();
        box(Void,{0,.365f,0},{1.54f,.28f,4.28f});
        box(Vermilion,{0,.649f,1.59f},{1.58f,.48f,1.26f});
        box(Vermilion,{0,.61f,-1.59f},{1.57f,.398f,1.26f});
        box(Vermilion,{0,1.51f,.71f},{1.55f,.078f,2.37f});
        box(Void,{0,.826f,-.87f},{1.67f,.212f,.36f});
        for (float s : {-1.f,1.f})
        {
            for (float z : {-1.42f,1.42f})
                wheel({s*.836f,.34f,z},s);
            box(Vermilion,{s*.879f,.62f,.59f},{.089f,.65f,.96f});
            if (s>0) box(Vermilion,{s*.879f,.62f,-.44f},{.089f,.65f,1.08f});
            box(Iron,{s*.9f,.281f,0},{.051f,.08f,2.04f});
            for (float z : {.11f,1.04f,1.97f})
                beam(Vermilion,{s*.875f,.91f,z},{s*.759f,1.5f,z-.092f},.085f,.086f);
            beam(Iron,{s*.68f,1.61f,-.33f},{s*.68f,1.61f,1.71f},.04f,.042f);
            for (float z : {-.31f,1.68f})
                box(Iron,{s*.68f,1.57f,z},{.052f,.086f,.063f});
            box(Void,{s*.41f,.55f,-.31f},{.68f,.16f,.64f});
            box(Void,{s*.41f,.86f,.003f},{.66f,.67f,.16f});
            box(Void,{s*.41f,1.29f,.02f},{.34f,.19f,.13f});
            box(Iron,{s*.665f,.715f,2.229f},{.45f,.212f,.041f});
            for (int i=0;i<3;++i)
                box(Red,{s*.665f,.66f+i*.056f,2.254f},{.39f,.043f,.025f});
        }
        quad(Sky,{-.87f,.94f,2.09f},{.87f,.94f,2.09f},{.76f,1.48f,1.88f},{-.76f,1.48f,1.88f});
        quad(Sky,{.87f,.94f,-1.09f},{-.87f,.94f,-1.09f},{-.76f,1.48f,-.46f},{.76f,1.48f,-.46f});
        box(Vermilion,{0,.919f,2.095f},{1.72f,.061f,.154f});
        box(Iron,{0,.404f,2.22f},{1.88f,.14f,.16f});
        box(Iron,{0,.404f,-2.22f},{1.88f,.14f,.16f});
        box(Paper,{0,.65f,2.23f},{.46f,.128f,.028f});
        for (int i=-3;i<=3;++i)
            box(Void,{i*.052f,.65f,2.245f},{.023f,.071f,.009f});
        beam(Iron,{-.46f,.98f,2.09f},{.16f,1.18f,2.015f},.018f,.021f);
        V hinge{-.9f,.61f,-.96f}, edge=hinge+V{-.96f,0,.51f};
        beam(Vermilion,hinge,edge,.65f,.082f);
        beam(Iron,hinge-Y*.18f,edge-Y*.18f,.039f,.094f);
        for (V p : {hinge,edge}) beam(Iron,p+Y*.31f,p+Y*.84f,.052f,.04f);
        beam(Iron,hinge+Y*.84f,edge+Y*.84f,.044f,.048f);
        box(Iron,hinge+V{-.19f,.42f,-.034f},{.207f,.11f,.13f});
        beam(Iron,edge+Y*.18f,edge+Y*.18f+V{.155f,0,-.084f},.036f,.107f);
        for (int j=0;j<24;++j)
        {
            auto steering=[](int i){
                float a=tau*i/24;
                return V{-.41f,.96f,-.62f}+.173f*(X*std::cos(a)+V{0,.85f,-.52f}*std::sin(a));
            };
            beam(Void,steering(j),steering(j+1),.031f,.031f);
        }
        box(Amber,{-.63f,1.449f,-.37f},{.15f,.021f,.096f});
        for (auto& batch : batches)
            for (auto& v : batch.vertices)
            {
                v.position=world(v.position);
                v.normal=turn(v.normal);
                v.tangent=glm::vec4(turn(V{v.tangent}),v.tangent.w);
            }
    }

    void road()
    {
        quad(Stone,{-3.6f,0,25},{3.6f,0,25},{3.6f,0,-52},{-3.6f,0,-52},7.2f);
        for (int i=-10;i<=4;++i)
            box(Paper,{0,.002f,i*5.f},{.105f,.003f,2.13f});
        for (float s : {-1.f,1.f})
        {
            box(Paper,{s*3.28f,.002f,-13},{.095f,.003f,76});
            box(Moss,{s*16,-.48f,-12},{24.8f,.9f,78});
            for (int i=-10;i<=5;++i)
            {
                V p{s*3.95f,0,i*4.f};
                box(Deck,p+Y*.34f,{.14f,1.12f,.16f});
                box(Iron,p+Y*.74f,{.16f,.23f,.17f});
                box(Brass,p+V{0,.74f,.09f},{.106f,.089f,.021f});
            }
            for (int i=0;i<105;++i)
            {
                V p{s*range(4.65f,23),-.46f,range(-43,17)};
                float h=range(6,19);
                V top=p+V{range(-1,1),h,range(-1,1)};
                pole(Bark,p,top,h*.023f,.054f,11);
                rock(p,{range(.6f,2.4f),range(.8f,3.1f),range(.8f,2.5f)},Moss);
                for (int j=0;j<9;++j)
                {
                    V q=glm::mix(p,top,range(.39f,.91f));
                    V fork=q+V{range(-3,3),range(.56f,2),range(-2,2)};
                    pole(Bark,q,fork,.11f,.047f,7);
                    for (float d : {-1.f,1.f})
                        pole(Bark,fork,fork+V{d*1.14f,range(.6f,1.87f),.32f},.044f,.004f,6);
                }
            }
        }
        V post{-3.89f,0,lamp.z};
        pole(Iron,post,post+Y*4.85f,.117f,.059f,16);
        pole(Iron,post,post+Y*.65f,.19f,.158f,16);
        pole(Iron,post+Y*4.81f,lamp+Y*.2f,.056f,.049f);
        pole(Iron,post+Y*3.71f,lamp+Y*.2f-X*1.15f,.038f,.037f);
        pole(Iron,lamp+Y*.04f,lamp+Y*.23f,.39f,.16f,20);
        pole(Windows,lamp-Y*.08f,lamp+Y*.04f,.24f,.335f,20);
        box(Windows,lamp-Y*.08f,{.32f,.018f,.32f});
        for (int i=0;i<4;++i)
        {
            V a{4.72f,0,11.f-14*i};
            pole(Timber,a,a+Y*6.f,.139f,.096f);
            box(Timber,a+Y*5.8f,{1.6f,.13f,.14f});
            if (i==3) break;
            for (float dx : {-.61f,.61f})
            {
                auto wire=[&](float t){return a+V{dx,5.87f-3*t*(1-t),-14*t};};
                for (int j=0;j<18;++j)
                    pole(Void,wire(j/18.f),wire((j+1)/18.f),.017f,.017f,5);
            }
        }
    }
};
}
