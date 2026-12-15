#pragma once

#include "ShrineGeometry.h"
#include "scene/LightBuilder.h"
#include "scene/LightEnvironment.h"

namespace shrine
{
constexpr V lanternRed{1,.021f,.008f};
constexpr V lanternGold{1,.235f,.045f};
constexpr float gateBeamPower=7.f;
constexpr V shrineBase{3.f,.85f,-20.f};

struct Architecture : Geometry
{
    explicit Architecture(LightEnvironment& env) : lights(env) {}
    LightEnvironment& lights;
    size_t gatePoint = 0, gateSpot = 0;

    void light(V p, V color, float power, float radius)
    {
        lights.AddPointLight(PointLightBuilder().Name("Lantern").Position(p)
            .Color(color).Intensity(power).Radius(radius)
            .AttenuationCoeffs(1,.55f,1.8f).CastShadow(false).Build());
    }

    void shaft(const char* name, V position, V direction, V color,
               float power, float reach, float angle)
    {
        lights.AddSpotLight(SpotLightBuilder().Name(name).Position(position)
            .Direction(direction).Color(color).Intensity(power).Radius(reach)
            .Cone(angle*.46f,angle).AttenuationCoeffs(1,.34f,.19f)
            .CastShadow(false).Build());
    }

    void lantern(V p, float k, Surface glow)
    {
        auto at = [=](float h){return p + Y*(h*k);};
        // Lacquered caps, paper body and thin ribs.
        pole(glow,at(-.30f),at(.30f),.19f*k,.19f*k,16);
        for (float sign : {-1.f,1.f})
        {
            box(Iron,at(.33f*sign),V{.44f,.07f,.44f}*k);
            box(Brass,at(.37f*sign),V{.32f,.023f,.32f}*k);
            for (int i=1; i<5; ++i)
                pole(Iron,at(sign*i*.06f),at(sign*i*.06f+.008f),.193f*k,.193f*k,16);
            for (float z : {-1.f,1.f})
                box(Iron,p+V{sign*.148f,0,z*.148f}*k,V{.024f,.62f,.024f}*k);
        }
    }

    void gate(V base, float k)
    {
        auto at = [=](float x,float y,float z=0.f){return base + k*V{x,y,z};};
        for (float side : {-1.f,1.f})
        {
            float x = side*3.25f;
            box(Stone,at(x,0),k*V{1.1f,.54f,1.1f});
            pole(Vermilion,at(x,.17f),at(.93f*x,5.44f),.365f*k,.29f*k,24);
            pole(Iron,at(x,.2f),at(.99f*x,1.03f),.4f*k,.375f*k,24);
            pole(Brass,at(.99f*x,1.f),at(.99f*x,1.06f),.387f*k,.387f*k,24);
            box(Iron,at(.93f*x,5.17f),k*V{.94f,.22f,.85f});
            box(Brass,at(.93f*x,5.08f),k*V{.78f,.045f,.78f});
            box(Vermilion,at(x*.94f,4.35f),k*V{.28f,.61f,.6f});
            const V lamp = at(side*2.53f,3.23f,.44f);
            beam(Iron,lamp,at(side*2.53f,4.37f,.44f),.034f*k,.034f*k);
            box(Iron,at(side*2.53f,4.36f,.26f),k*V{.1f,.1f,.52f});
            lantern(lamp,k*1.21f,Red);
            light(lamp+Z*(.13f*k),lanternRed,12*k*k,5*k);
            shaft("Torii lantern",lamp,{-side*.64f,-1,.55f},{1,.068f,.023f},
                  gateBeamPower*k,4.9f*k,18);
            pole(Vermilion,lamp-Y*(.45f*k),lamp-Y*(.76f*k),.018f*k,.046f*k);
        }
        box(Vermilion,at(0,4.33f),k*V{8.5f,.34f,.37f});
        box(Vermilion,at(0,4.84f),k*V{.4f,1.02f,.33f});
        box(Iron,at(0,4.87f,.27f),k*V{.68f,1.25f,.14f});
        box(Brass,at(0,4.87f,.35f),k*V{.59f,1.17f,.04f});
        box(Iron,at(0,4.87f,.38f),k*V{.53f,1.1f,.04f});
        for (int i=-1; i<=1; ++i)
        {
            V center=at(0,4.87f+i*.295f,.41f);
            beam(Brass,center-k*V{.077f,.077f,0},center+k*V{.077f,.077f,0},k*.21f,k*.02f);
        }

        // Curved lintel, with upward swept ends.
        auto crest = [&](float t){return at(t*4.98f,5.49f+.48f*t*t*t*t);};
        for (int i=-14; i<14; ++i)
        {
            V a=crest(i/14.f), b=crest((i+1)/14.f);
            beam(Vermilion,a,b,.45f*k,.67f*k);
            beam(Iron,a+Y*(.33f*k),b+Y*(.33f*k),.27f*k,.91f*k);
            beam(Brass,a+Y*(.21f*k),b+Y*(.21f*k),.035f*k,.94f*k);
        }

        // Shimenawa rope with folded paper streamers.
        auto rope = [&](float t){return at(t*3.f,3.35f+.66f*t*t,.02f);};
        for (int i=-24; i<24; ++i)
            pole(Rope,rope(i/24.f),rope((i+1)/24.f),.052f*k,.058f*k);
        for (int i=-3; i<=3; ++i)
        {
            V start=rope(.211f*i);
            for(int j=0; j<4; ++j)
            {
                V end=start+k*V{(j%2 ? -.084f : .092f),-.121f,.011f};
                beam(Paper,start,end,.123f*k,.017f*k);
                start=end;
            }
        }
    }

    void stoneLamp(V p, float k, bool lit)
    {
        auto at = [=](float h){return p + Y*(h*k);};
        box(Moss,at(.15f),k*V{.75f,.3f,.75f});
        pole(Stone,at(.3f),at(1.28f),.23f*k,.14f*k,8);
        box(Stone,at(1.29f),k*V{.8f,.19f,.8f});
        box(lit ? Amber : Iron,at(1.62f),k*V{.46f,.51f,.46f});
        for (float x : {-1.f,1.f})
            for(float z : {-1.f,1.f})
                box(Stone,at(1.62f)+k*V{x*.25f,0,z*.25f},k*V{.082f,.55f,.082f});
        box(Moss,at(1.95f),k*V{1.1f,.16f,1.1f});
        pole(Stone,at(2.01f),at(2.34f),.69f*k,.16f*k,4);
        pole(Moss,at(2.33f),at(2.57f),.16f*k,.015f*k,8);
        if (lit) light(at(1.62f),lanternGold,4,4);
    }

    // A stone toro with solid sides. Only the round paper window faces
    // the bridge. Its centre is also the origin of the single warm shaft.
    void shrineLamp(V foot, V direction)
    {
        const V front=glm::normalize(V{direction.x,0,direction.z});
        const V right=glm::cross(Y,front);
        auto at=[&](float x,float y,float z){return foot+right*x+Y*y+front*z;};
        auto slab=[&](Surface s,float y,float width,float h,float depth,float z=0.f){
            beam(s,at(-width*.5f,y,z),at(width*.5f,y,z),h,depth);
        };
        auto band=[&](Surface s,float y,float h,float r0,float r1){
            pole(s,foot+Y*y,foot+Y*(y+h),r0,r1,16);
        };
        slab(Moss,.11f,.91f,.31f,.91f);
        slab(Stone,.31f,.74f,.12f,.74f);
        band(Stone,.37f,.14f,.36f,.21f);
        band(Stone,.51f,.62f,.21f,.17f);
        band(Moss,1.13f,.13f,.17f,.37f);
        slab(Stone,1.31f,.85f,.12f,.85f);
        slab(Moss,1.40f,.96f,.08f,.96f);
        slab(Stone,1.79f,.71f,.70f,.63f,-.04f);

        for (float side : {-1.f,1.f})
        {
            for (float z : {-.31f,.31f})
                beam(Stone,at(.325f*side,1.43f,z),at(.325f*side,2.15f,z),.096f,.096f,right);
            // A recessed diamond motif on each blind side panel.
            V center=at(.358f*side,1.79f,0);
            for (float sign : {-1.f,1.f})
                for (float edge : {-1.f,1.f})
                    beam(Brass,center+Y*(sign*.18f),center+front*(edge*.15f),.024f,.026f,right);
        }

        quad(Amber,at(-.27f,1.52f,.278f),at(.27f,1.52f,.278f),
                   at(.27f,2.06f,.278f),at(-.27f,2.06f,.278f));
        const V window=at(0,1.79f,.355f);
        auto rim=[&](int i,float radius,float z=0.f){
            float a=tau*(i%40)/40;
            V r=right*std::cos(a)+Y*std::sin(a);
            if (radius==0) radius=.35f/std::max(std::abs(std::sin(a)),std::abs(std::cos(a)));
            return window+r*radius+front*z;
        };
        for (int i=0;i<40;++i)
        {
            int j=i+1;
            quad(Stone,rim(i,0),rim(j,0),rim(j,.26f),rim(i,.26f));
            quad(Brass,rim(i,.26f),rim(j,.26f),rim(j,.231f),rim(i,.231f));
            quad(Brass,rim(i,.231f),rim(j,.231f),rim(j,.225f,-.078f),rim(i,.225f,-.078f));
        }
        for (float x : {-.134f,0.f,.134f})
            beam(Timber,at(x,1.55f,.30f),at(x,2.03f,.30f),.018f,.024f,right);
        slab(Timber,1.71f,.49f,.018f,.021f,.31f);
        slab(Stone,2.16f,.86f,.12f,.86f);

        // Square roof, corners swept upwards, with a moss-covered lip.
        for (V n : {front,right,-front,-right})
        {
            auto roof=[&](float u,float t){
                float r=.13f+.56f*t;
                float h=2.22f+.34f*(1-t)*(1-t)+.14f*t*t*u*u*u*u;
                return foot+Y*h+r*(n+glm::cross(Y,n)*u);
            };
            for (int i=-8;i<8;++i)
            {
                float a=i/8.f,b=(i+1)/8.f;
                for (int j=0;j<6;++j)
                {
                    float t=j/6.f,s=(j+1)/6.f;
                    quad(Stone,roof(a,s),roof(b,s),roof(b,t),roof(a,t));
                }
                V l=roof(a,1),r=roof(b,1);
                quad(Moss,l-Y*.09f,r-Y*.09f,r,l);
                quad(Stone,r-Y*.09f,l-Y*.09f,foot+Y*2.13f,foot+Y*2.13f);
            }
        }
        slab(Moss,2.56f,.32f,.08f,.32f);
        band(Stone,2.60f,.12f,.095f,.16f);
        band(Stone,2.72f,.11f,.16f,.085f);
        band(Moss,2.83f,.15f,.085f,0);
        shaft("Shrine lantern",window,direction,{1,.54f,.22f},29,11.f,9.f);
    }

    // Stair landing and bridge share the last deck elevation.
    void bridge()
    {
        auto path=[](float t){
            float bend = t*t*(3-2*t);
            return V{3*bend-1.78f*std::sin(t*tau),.85f+.48f*std::sin(t*tau*.5f),3-23*t};
        };
        constexpr int n=84;
        for (int i=0; i<n; ++i)
        {
            V a=path(i/float(n)), b=path((i+1)/float(n));
            V span=glm::normalize(glm::cross(b-a,Y))*range(1.57f,1.63f);
            V mid=(a+b)*.5f-Y*range(.063f,.078f);
            beam(Deck,mid-span,mid+span,.14f,glm::length(b-a)-.009f);
        }
        for (int side : {-1,1})
        {
            auto edge=[&](float t){
                V tangent=path(t+.001f)-path(t-.001f);
                return path(t)+glm::normalize(glm::cross(tangent,Y))*(1.45f*side);
            };
            for (int i=0; i<=14; ++i)
            {
                V p=edge(i/14.f);
                beam(Timber,p-Y*2.f,p+Y*.92f,.145f,.145f);
                box(Iron,p+Y*.93f,{.205f,.08f,.205f});
                box(Brass,p+Y*.88f,{.175f,.033f,.175f});
                if (i<14)
                {
                    V end=edge((i+1)/14.f);
                    beam(Timber,p-Y*.24f,end-Y*.24f,.25f,.24f);
                    if (!(side==1 && i==4))
                    {
                        beam(Vermilion,p+Y*.77f,end+Y*.77f,.098f,.12f);
                        beam(Timber,p+Y*.36f,end+Y*.36f,.07f,.08f);
                    }
                }
                if (i%4==1)
                {
                    V l=p+Y*1.26f;
                    lantern(l,.8f,Amber);
                    light(l-X*(side*.14f),lanternGold,7.5f,4.5f);
                    if (i==1)
                        shaft("Bridge lantern",l,{-side*.47f,-1,-.74f},lanternGold,2.8f,2.5f,25);
                }
            }
        }
        gatePoint=lights.GetPointLights().size();
        gateSpot=lights.GetSpotLights().size();
        gate({0,.85f,3.55f},1);
        gate(path(7/14.f),.63f);
        for(int i=0;i<10;++i)
            box(Stone,shrineBase+V{0,.16f*i-.09f,-.37f*i},{5,.18f,.4f});
    }

    void shrine()
    {
        const V p=shrineBase+V{0,1.44f,-4};
        box(Moss,p+V{0,-1.55f,-2.5f},{10,3,6.4f});
        box(Timber,p+V{0,0,-2.5f},{10.5f,.25f,6.65f});
        box(Timber,p+V{0,2.2f,-3},{8.95f,4.3f,4.9f});
        for(int i=-3; i<=3; ++i)
        {
            float x=i*1.42f;
            V wall=p+V{x,2,-.52f};
            box(Windows,wall,{1.23f,3.46f,.08f});
            for(int j=-2;j<=2;++j)
                box(Iron,wall+V{.22f*j,0,.06f},{.04f,3.56f,.07f});
            for(int j=-4;j<=4;++j)
                box(Timber,wall+V{0,.38f*j,.06f},{1.3f,.05f,.09f});
            if (i==0) continue; // Doorway
            V pillar=p+V{x,0,.34f};
            pole(Vermilion,pillar,pillar+Y*4.4f,.18f,.15f,12);
            for(int j=0;j<3;++j)
                box(j==1 ? Iron : Vermilion,pillar+Y*(3.64f+j*.21f),
                    {.52f+j*.24f,.2f,.47f+j*.23f});
        }
        box(Vermilion,p+V{0,3.65f,.23f},{10,.28f,.4f});
        box(Iron,p+V{0,1.71f,.05f},{2.28f,3.21f,.2f});
        box(Red,p+V{0,1.71f,.17f},{.055f,3.16f,.04f});
        for(int j=-4; j<=4; ++j)
        {
            box(Timber,p+V{0,1.71f+j*.355f,.21f},{2.24f,.035f,.055f});
        }
        for(float sign : {-1.f,1.f})
        {
            box(Brass,p+V{sign*.18f,1.67f,.25f},{.08f,.29f,.08f});
            box(Iron,p+V{sign*1.71f,3.45f,.55f},{.034f,.56f,.034f});
            lantern(p+V{sign*1.71f,2.68f,.55f},1.45f,Red);
            light(p+V{sign*1.71f,2.73f,1},lanternRed,12,5);
            shrineLamp(shrineBase+V{sign*2.92f,0,-.4f},{sign*.38f,-.083f,1});
        }
        // A tiled roof with raised corners, ridge caps and a second upper tier.
        for(float k : {1.f,.68f})
        {
            V ridge=p+V{0, k==1.f ? 4.2f : 6.42f,-2.5f};
            auto roof=[=](float u,float v){
                float h=2.72f*(1-std::abs(v))*(1-std::abs(v))+.95f*u*u*u*u;
                return ridge+k*V{u*(4.4f+1.76f*std::abs(v)),h,v*4.72f};
            };
            for (int side : {-1,1})
            {
                for (int i=-28; i<=28; ++i)
                {
                    float u=i/28.f;
                    for(int j=0;j<9;++j)
                    {
                        float a=side*j/9.f, b=side*(j+1)/9.f;
                        V l=roof(u,a), r=roof(u,b);
                        beam(Iron,l,r,.14f*k,.29f*k);
                        pole(Stone,l+Y*(.075f*k),r+Y*(.075f*k),.042f*k,.042f*k,6);
                    }
                    if (i<28)
                    {
                        V a=roof(u,side), b=roof((i+1)/28.f,side);
                        beam(Vermilion,a-Y*(.17f*k),b-Y*(.17f*k),.24f*k,.23f*k);
                        beam(Brass,a-Y*(.065f*k),b-Y*(.065f*k),.045f*k,.31f*k);
                    }
                }
            }
            for(int i=-12;i<12;++i)
                beam(Iron,roof(i/12.f,0),roof((i+1)/12.f,0),.44f*k,.4f*k);
        }
    }
};
}
