#pragma once

#include "core/MeshData.h"
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <array>
#include <cmath>
#include <random>

namespace shrine
{
using V = glm::vec3;
constexpr V X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr float tau = glm::two_pi<float>();

enum Surface {
    Timber, Vermilion, Iron, Brass, Deck, Stone, Moss, Bark, Needles, Maple,
    Rope, Paper, Red, Amber, Windows, Gourd, Ember, Shroud, Void, Eyes, Water, Sky, SurfaceCount
};

// One indexed mesh per material, including all repetitions of static props.
// UV distances are measured in world units so boards at different scales match.
struct Geometry
{
    std::array<MeshData, SurfaceCount> batches;
    std::mt19937 random{1977};

    float range(float low, float high)
    {
        return std::uniform_real_distribution<float>(low, high)(random);
    }

    void quad(Surface s, V a, V b, V c, V d, float tile = 2.f)
    {
        auto& m = batches[s];
        const auto i = m.VertexCount();
        V u = b-a, v = d-a;
        V normal = glm::cross(u,v);
        if (glm::dot(normal,normal) < 1.e-14f) return;
        normal = glm::normalize(normal);
        glm::vec4 tangent{glm::normalize(u),1};
        const bool luminous = s==Windows || s==Amber || s==Red;
        const float w = luminous ? 1.f : glm::length(u)/tile;
        const float h = luminous ? 1.f : glm::length(v)/tile;
        m.vertices.insert(m.vertices.end(), {
            {a,normal,{0,0},tangent}, {b,normal,{w,0},tangent},
            {c,normal,{w,h},tangent}, {d,normal,{0,h},tangent}
        });
        m.indices.insert(m.indices.end(), {i,i+1,i+2,i,i+2,i+3});
    }

    // Oriented rectangular beam. Its first axis follows the grain of the wood.
    void beam(Surface s, V a, V b, float height, float depth, V up = Y)
    {
        V axis = glm::normalize(b-a);
        if (std::abs(glm::dot(axis,up)) > .999f) up = -X;
        V z = glm::normalize(glm::cross(axis,up));
        V y = glm::cross(z,axis) * (.5f*height);
        z *= .5f*depth;
        quad(s, a-y+z,b-y+z,b+y+z,a+y+z);
        quad(s, b-y-z,a-y-z,a+y-z,b+y-z);
        quad(s, a+y+z,b+y+z,b+y-z,a+y-z);
        quad(s, a-y-z,b-y-z,b-y+z,a-y+z);
        quad(s, b-y+z,b-y-z,b+y-z,b+y+z);
        quad(s, a-y-z,a-y+z,a+y+z,a+y-z);
    }

    void box(Surface s, V p, V size)
    {
        const V r = X*(size.x*.5f);
        beam(s, p-r,p+r,size.y,size.z);
    }

    void pole(Surface s, V a, V b, float r0, float r1, int sides = 10)
    {
        const V axis = glm::normalize(b-a);
        const V u = glm::normalize(glm::cross(axis, std::abs(axis.y) > .95f ? Z : Y));
        const V v = glm::cross(axis,u);
        auto& m = batches[s];
        const float height = glm::length(b-a);
        for (int j=0; j<=sides; ++j)
        {
            const float angle = tau*j/sides;
            V n = u*std::cos(angle) + v*std::sin(angle);
            glm::vec4 tangent{glm::cross(axis,n),1};
            V normal = glm::normalize(n + axis*((r0-r1)/height));
            const bool luminous = s==Red || s==Amber;
            const float t = luminous ? angle*2.f/tau : angle*r0*.5f;
            auto i = m.VertexCount();
            m.vertices.push_back({a+n*r0,normal,{t,0},tangent});
            m.vertices.push_back({b+n*r1,normal,{t,luminous ? 1.f : height*.5f},tangent});
            if (j) m.indices.insert(m.indices.end(), {i-2,i,i+1,i-2,i+1,i-1});
        }
    }

    // A broken ring profile keeps adjacent boulders from sharing a silhouette.
    void rock(V p, V scale, Surface s)
    {
        constexpr int count = 8;
        std::array<V,count> lower, upper;
        for (int i=0; i<count; ++i)
        {
            float a = tau*i/count;
            V radial{std::cos(a),0,-std::sin(a)};
            lower[i] = p+scale*(radial*range(.82f,1.2f)-Y*.65f);
            upper[i] = p+scale*(radial*range(.45f,.96f)+Y*range(.45f,1.f));
        }
        for (int i=0; i<count; ++i)
        {
            int j = (i+1)%count;
            quad(s,lower[i],lower[j],upper[j],upper[i]);
        }
        for (int i=0; i<count; i+=2)
            quad(s,upper[i],upper[i+1],upper[(i+2)%count],p+Y*scale.y);
    }
};
}
