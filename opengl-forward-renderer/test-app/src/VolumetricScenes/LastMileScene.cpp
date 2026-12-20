#include "LastMileScene.h"
#include "NightRoad.h"
#include "assets/AssetImporter.h"
#include "core/ShaderProgram.h"
#include "core/Texture2D.h"
#include "scene/LightBuilder.h"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace
{
using namespace roadside;

Camera entrance(bool front=false)
{
    Camera c;
    c.SetPosition(front ? V{-3.21f,1.11f,-7.32f} : V{-3.13f,1.38f,6.87f});
    c.SetTarget(front ? V{-.22f,1.29f,-.78f} : V{-.24f,1.46f,-1.3f});
    c.SetFOV(49);
    c.SetClipPlanes(.07f,105);
    return c;
}

struct Finish
{
    Surface surface;
    const char* name;
    V tint;
    float roughness;
    const char* texture=nullptr;
    V emission{0};
};

constexpr Finish finishes[] = {
    {Stone,"Rain soaked asphalt",{.068f,.077f,.091f},.46f},
    {Paper,"Road paint",{.51f,.49f,.39f},.42f},
    {Deck,"Marker posts",{.53f,.54f,.47f},.56f},
    {Timber,"Utility poles",{.32f,.22f,.15f},.7f,"rough_wood"},
    {Moss,"Roadside",{.31f,.39f,.3f},.76f,"mossy_rock"},
    {Bark,"Pines",{.33f,.36f,.39f},.84f,"bark_brown_02"},
    {Iron,"Steel",{.24f,.25f,.26f},.34f},
    {Brass,"Reflectors",{.67f,.21f,.04f},.25f,nullptr,{.17f,.035f,.005f}},
    {Vermilion,"Petrol blue enamel",{.058f,.116f,.128f},.18f},
    {Void,"Rubber",{.015f,.014f,.017f},.82f},
    {Sky,"Smoked glass",{.014f,.027f,.045f},.12f},
    {Windows,"Sodium bulb",{1,.63f,.24f},.32f,nullptr,{12,5.4f,1.65f}},
    {Red,"Tail lights",{.48f,.004f,.002f},.22f,nullptr,{4.8f,.035f,.006f}},
    {Amber,"Headlights",{.89f,.8f,.62f},.31f,nullptr,{3.2f,2.73f,1.91f}}
};

// Two polished tyre tracks per lane, broken up by patches of rough aggregate.
std::shared_ptr<Texture2D> roadRoughness()
{
    constexpr int n=512;
    std::vector<unsigned char> rgba(n*n*4,255);
    std::mt19937 random{117};
    std::uniform_real_distribution<float> grain(-.067f,.067f);
    for (int y=0;y<n;++y)
        for (int x=0;x<n;++x)
        {
            float u=tau*(x+.5f)/n, v=tau*(y+.5f)/n;
            float wear=std::pow(std::abs(std::sin(2*u)),8.f);
            float pool=glm::smoothstep(.54f,1.36f,std::sin(4*u+std::cos(3*v))+
                       .6f*std::cos(5*v+std::sin(7*u))+.25f*std::sin(21*u+v));
            float value=.84f-.22f*wear-.34f*pool+grain(random);
            rgba[4*(y*n+x)]=static_cast<unsigned char>(255*value);
        }
    return std::make_shared<Texture2D>(Texture2D::CreateFromRGBAData(
        n,n,rgba.data(),TextureColorSpace::Linear));
}

void finishMesh(MeshData& data,const char* name)
{
    data.name=name;
    SubMesh part;
    part.name=name;
    part.indexCount=data.IndexCount();
    part.hasTangents=true;
    data.submeshes.push_back(part);
}
MeshData lightVolumes()
{
    MeshData data;
    data.name="Road mist";
    auto stack=[&](float id,int count){
        for (int layer=0; layer<count; ++layer)
        {
            const float z=(layer+.5f)/count;
            const auto i=data.VertexCount();
            for (V corner : {V{0,0,z}, V{1,0,z}, V{1,1,z}, V{0,1,z}})
                data.vertices.push_back({corner,V{0},{id,1.f/count},glm::vec4{0}});
            data.indices.insert(data.indices.end(),{i,i+1,i+2,i,i+2,i+3});
        }
    };

    // Positive IDs select the three spotlights, negative IDs the tail lights.
    stack(1,64);
    stack(2,104);
    stack(3,104);
    stack(-1,12);
    stack(-2,12);
    finishMesh(data,"Road mist");
    return data;
}
}

bool LastMileScene::Setup()
{
    auto shader=AssetImporter::LoadShader("assets/shaders/mesh.vert","assets/shaders/mesh.frag");
    m_night=AssetImporter::LoadShader("assets/shaders/mesh.vert","assets/shrine/night.frag");
    m_mist=AssetImporter::LoadShader("assets/shrine/lanterns.vert","assets/shaders/road_mist.frag");
    if (!shader || !shader->IsValid() || !m_night || !m_night->IsValid() ||
        !m_mist || !m_mist->IsValid()) return false;
    SetSceneName("The Last Mile");
    SetCamera(entrance(true));
    SetSkyboxVisible(false);
    SetClearColor({.004f,.007f,.016f,1});
    SetAmbientLight({.15f,.21f,.36f},.115f);
    auto& lights=GetLights();
    lights.Clear();
    lights.SetDirectionalLight(DirectionalLightBuilder().Name("Cold moon")
        .Direction({-.52f,-.32f,1}).Color({.31f,.49f,.86f}).Intensity(.86f)
        .CastShadow(true).ShadowResolution(2048,2048).ShadowBias(.00045f,.01f).PCFRadius(1).Build());
    auto spot=[&](const char* name,V p,V dir,V color,float power,float reach,float angle){
        lights.AddSpotLight(SpotLightBuilder().Name(name).Position(p).Direction(dir)
            .Color(color).Intensity(power).Radius(reach).Cone(angle*.55f,angle)
            .AttenuationCoeffs(1,.34f,.19f).CastShadow(false).Build());
    };
    spot("Failing streetlight",lamp-Y*.12f,{.14f,-1,.08f},{1,.52f,.19f},9.f,7.3f,32.f);
    for (float side : {-1.f,1.f})
    {
        spot("Low beam",world({side*.64f,.702f,-2.31f}),turn({side*.037f,-.053f,-1}),
             {1,.88f,.72f},side<0 ? 9.4f : 8.1f,15.f,10.5f);
        lights.AddPointLight(PointLightBuilder().Name("Brake light")
            .Position(world({side*.665f,.69f,2.39f})).Color({1,.01f,.003f})
            .Intensity(1.42f).Radius(2.77f).AttenuationCoeffs(1,.86f,2.22f).CastShadow(false).Build());
    }
    lights.AddPointLight(PointLightBuilder().Name("Open door").Position(world({-.81f,1.23f,-.38f}))
        .Color({1,.51f,.19f}).Intensity(.56f).Radius(1.51f)
        .AttenuationCoeffs(1,.78f,2.4f).CastShadow(false).Build());

    fog.enabled=true;
    fog.shadows=true;
    fog.backend=VolumetricBackend::CPU;
    fog.fogColor={.145f,.24f,.46f};
    fog.ambientIntensity=.026f;
    fog.density=.052f;
    fog.anisotropy=.17f;
    fog.maxDistance=49;
    fog.width=320;
    fog.steps=88;
    bloomRadius=3.5f;
    bloomThreshold=.75f;

    Wagon g;
    g.build();
    g.road();
    for (V axis : {X,-X,Y,-Y,Z,-Z})
    {
        V p=axis*54.f;
        V u=(std::abs(axis.y)>.5f ? Z : Y)*54.f;
        V v=glm::cross(u,axis);
        g.quad(Water,p-u-v,p+u-v,p+u+v,p-u+v);
    }
    finishMesh(g.batches[Water],"Clouds");
    m_sky=std::make_unique<Mesh>(g.batches[Water]);
    m_haze=std::make_unique<Mesh>(lightVolumes());

    auto pbr=std::make_shared<Material>(shader);
    auto submit=[&](std::unique_ptr<MaterialInstance> material,V origin,float scale,float yaw){
        RenderItem item;
        item.meshMulti=m_meshes.back().get();
        item.material=material.get();
        item.transform.SetTranslation(origin);
        item.transform.SetScale(V{scale});
        item.transform.SetRotation(glm::angleAxis(yaw,Y));
        item.flags.castShadow=true;
        item.flags.receiveShadow=true;
        AddObject(item);
        m_materials.push_back(std::move(material));
    };
    for (const auto& f : finishes)
    {
        auto& data=g.batches[f.surface];
        if (data.indices.empty()) continue;
        finishMesh(data,f.name);
        m_meshes.push_back(std::make_shared<Mesh>(data));
        auto material=std::make_unique<MaterialInstance>(pbr);
        material->SetName(f.name);
        material->SetVec4("u_TintColor",glm::vec4(f.tint,1));
        material->SetFloat("u_RoughnessValue",f.roughness);
        material->SetFloat("u_MetallicValue",f.surface==Brass || f.surface==Iron ? .68f : 0.f);
        material->SetVec3("u_EmissiveColor",f.emission);
        material->SetFloat("u_EmissiveStrength",1.f);
        if (f.texture)
        {
            std::string path=std::string("assets/shrine/")+f.texture;
            auto diffuse=AssetImporter::LoadTexture(path+"_diff_1k.jpg",TextureColorSpace::sRGB);
            auto normal=AssetImporter::LoadTexture(path+"_nor_gl_1k.jpg",TextureColorSpace::Linear);
            if (!diffuse || !normal) return false;
            material->SetTexture(TextureSlot::Albedo,diffuse);
            material->SetTexture(TextureSlot::Normal,normal);
            material->SetFloat("u_NormalScale",f.surface==Stone ? .37f : .71f);
        }
        if (f.surface==Windows) m_bulb=material.get();
        if (f.surface==Stone)
        {
            auto normal=AssetImporter::LoadTexture("assets/shrine/rock_face_03_nor_gl_1k.jpg",TextureColorSpace::Linear);
            if (!normal) return false;
            material->SetTexture(TextureSlot::Normal,normal);
            material->SetFloat("u_NormalScale",.093f);
            material->SetTexture(TextureSlot::Roughness,roadRoughness());
        }
        submit(std::move(material),V{0},1,0);
    }

    auto place=[&](const std::string& name,V origin,float scale,float yaw,V tint){
        const auto model=AssetImporter::LoadModel("assets/shrine/models/"+name+"/"+name+".gltf");
        if (!model.IsValid() || model.materials.empty()) return false;
        const auto& maps=model.materials.front();
        auto albedo=AssetImporter::LoadTexture(maps.diffusePath,TextureColorSpace::sRGB);
        auto normal=AssetImporter::LoadTexture(maps.normalPath,TextureColorSpace::Linear);
        auto orm=AssetImporter::LoadTexture(maps.metallicRoughnessPath,TextureColorSpace::Linear);
        if (!albedo || !normal || !orm) return false;
        m_meshes.push_back(model.mesh);
        auto material=std::make_unique<MaterialInstance>(pbr);
        material->SetName(name);
        material->SetTexture(TextureSlot::Albedo,albedo);
        material->SetTexture(TextureSlot::Normal,normal);
        material->SetTexture(TextureSlot::SpecularGlossiness,orm);
        material->SetBool("u_IsPackedMetalRough",true);
        material->SetFloat("u_NormalScale",.74f);
        material->SetFloat("u_RoughnessValue",1.f);
        material->SetFloat("u_MetallicValue",0.f);
        material->SetVec4("u_TintColor",glm::vec4(tint,1));
        submit(std::move(material),origin,scale,yaw);
        return true;
    };
    return place("ghost-woman-in-white-dress",{-1.96f,.946f,-9.7f},1.f,.13f,{.44f,.47f,.54f});
}

void LastMileScene::OnUpdate(float dt,IInputProvider& input)
{
    glm::vec3 movement{};
    UpdateStandardCameraAndPlayer(dt,input,m_player,movement);
    if (!input.ShouldBlockKeyboard() && input.IsKeyPressed(GLFW_KEY_HOME))
        SetCamera(entrance(true));
    if (!input.ShouldBlockKeyboard() && input.IsKeyPressed(GLFW_KEY_END))
        SetCamera(entrance(false));
    m_time+=dt;
    // Brief brownout followed by a slower restart. Keep the car lights steady.
    float t=std::fmod(m_time,10.8f);
    float level=.975f+.025f*std::sin(8.f*t);
    if (t>3.65f && t<3.97f) level=.17f;
    if (t>7.13f && t<8.65f) level=.008f+.97f*glm::smoothstep(7.92f,8.65f,t);
    auto& spots=GetLights().GetSpotLights();
    if (!spots.empty()) spots.front().intensity=9.f*level;
    if (m_bulb) m_bulb->SetFloat("u_EmissiveStrength",level);
}

void LastMileScene::OnPostRender()
{
    m_night->Bind();
    m_night->SetUniform("u_Model",glm::translate(glm::mat4(1),GetCamera().GetPosition()));
    m_night->SetUniform("u_Seconds",m_time);
    m_night->SetUniform("u_Lake",false);
    m_sky->DrawAll();

    // Keep the scene depth intact for the host's directional fog pass.
    if (!fog.enabled || fog.density<=0 || fog.scatteringAlbedo<=0) return;
    const GLboolean blend=glIsEnabled(GL_BLEND);
    GLboolean depthWrite;
    GLint srcRGB,dstRGB,srcAlpha,dstAlpha;
    glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWrite);
    glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB);
    glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE,GL_ONE,GL_ZERO,GL_ONE);
    m_mist->Bind();
    m_mist->SetUniform("u_Head",glm::mat4(1));
    m_mist->SetUniform("u_Haze",fog.density*fog.scatteringAlbedo*.51f);
    m_haze->DrawAll();
    glBlendFuncSeparate(srcRGB,dstRGB,srcAlpha,dstAlpha);
    if (!blend) glDisable(GL_BLEND);
    glDepthMask(depthWrite);
}
