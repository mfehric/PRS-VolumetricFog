#include "ForgottenShrineScene.h"
#include "ShrineArchitecture.h"
#include "ShrineForest.h"
#include "ShrineHaunt.h"
#include "assets/AssetImporter.h"
#include "core/ShaderProgram.h"
#include "core/Texture2D.h"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

namespace
{
using namespace shrine;

struct Finish
{
    const char* name;
    V color;
    float roughness;
    const char* texture = nullptr;
    V emission{};
};

constexpr Finish finishes[] = {
    {"Cedar", {.41f,.35f,.33f}, .65f, "rough_wood"},
    {"Lacquer", {2.95f,.21f,.11f}, .34f, "rough_wood"},
    {"Iron", {.029f,.032f,.043f}, .38f},
    {"Brass", {.54f,.31f,.09f}, .28f},
    {"Wet wood", {.64f,.61f,.56f}, .28f, "wood_planks"},
    {"Stone", {.64f,.69f,.78f}, .66f, "rock_face_03"},
    {"Moss", {.46f,.55f,.46f}, .78f, "mossy_rock"},
    {"Bark", {.43f,.45f,.47f}, .83f, "bark_brown_02"},
    {"Foliage", {.012f,.044f,.031f}, .9f},
    {"Maple", {.39f,.014f,.005f}, .75f},
    {"Hemp", {.41f,.28f,.14f}, .83f},
    {"Paper", {.65f,.61f,.5f}, .85f},
    {"Scarlet lanterns", {.26f,.005f,.003f}, .78f, nullptr, {12,.38f,.097f}},
    {"Candles", {.32f,.086f,.009f}, .89f, nullptr, {5.6f,.93f,.138f}},
    {"Shoji", {.20f,.012f,.002f}, .87f, nullptr, {.37f,.035f,.006f}},
    {"Pumpkin", {.58f,.091f,.008f}, .64f, nullptr, {.035f,.003f,0}},
    {"Carved fire", {.42f,.08f,.001f}, .72f, nullptr, {5.6f,.68f,.026f}},
    {"Burial cloth", {1.13f,1.18f,1.26f}, .94f, "rock_face_03"},
    {"Hollow", {.004f,.003f,.007f}, 1},
    {"Eyes", {.07f,.001f,0}, .62f, nullptr, {6,.018f,.003f}},
    {"Lake", {1,1,1}, .15f},
    {"Night sky", {1,1,1}, 1}
};
static_assert(std::size(finishes)==SurfaceCount);

Camera entrance()
{
    Camera c;
    c.SetPosition({.61f,3.14f,12.86f});
    c.SetTarget({.44f,3.21f,-10});
    c.SetFOV(52);
    c.SetClipPlanes(.08f,115);
    return c;
}

// Thin paper glows brightest around the flame, fading towards the frame.
std::shared_ptr<Texture2D> paperGlow()
{
    constexpr int size=64;
    std::array<unsigned char, size*size*4> rgba{};
    for(int y=0; y<size; ++y)
        for(int x=0; x<size; ++x)
        {
            float u=(x+.5f)/size-.5f, v=(y+.5f)/size-.5f;
            float glow=std::exp(-7*u*u-14*v*v);
            int i=4*(y*size+x);
            rgba[i]=static_cast<unsigned char>(49+206*glow);
            rgba[i+1]=static_cast<unsigned char>(8+247*glow);
            rgba[i+2]=static_cast<unsigned char>(255*glow*glow);
            rgba[i+3]=255;
        }
    return std::make_shared<Texture2D>(Texture2D::CreateFromRGBAData(
        size,size,rgba.data(),TextureColorSpace::Linear));
}

void approach(Architecture& g)
{
    g.box(Stone,{0,-.23f,8},{7,1.94f,10});
    for(int j=0;j<14;++j)
        for(int i=-2;i<=2;++i)
        {
            V p{i*1.16f+(j%2)*.43f,.767f,3.4f+j*.77f};
            g.box((i+j)%4==0 ? Moss : Stone,p,{1.149f,g.range(.14f,.18f),.756f});
        }
    g.stoneLamp({-3.89f,.76f,5.74f},.94f,true);
    g.stoneLamp({4.45f,.76f,5.74f},.94f,false);
    g.light({2.01f,1.17f,7.24f},{1,.17f,.012f},1.68f,1.85f);
    for (int i=0;i<160;++i)
    {
        V p{g.range(-2.6f,2.6f),.857f,g.range(3.45f,11.8f)};
        float a=g.range(0,tau);
        V dir{std::cos(a),0,std::sin(a)};
        V w=glm::cross(Y,dir)*.034f;
        g.quad(Maple,p-dir*.063f,p-w,p+dir*.079f+Y*.018f,p+w);
    }
    for(V p : {V{3,0,-2},V{7,0,-11},V{-4,0,-1},V{-5,0,-10},V{5,0,-13}})
    {
        g.box(Timber,p,{.61f,.18f,.61f});
        g.lantern(p+Y*.36f,.72f,Amber);
    }
}

// Batch all the local shafts into one decorative draw. Signed IDs in UV.x
// select a spotlight or point light from the renderer's existing light block.
MeshData lanternSheets(const LightEnvironment& lights)
{
    MeshData data;
    data.name="Lantern mist";
    auto stack=[&](int id,int count){
        for (int layer=0; layer<count; ++layer)
        {
            const float z=(layer+.5f)/count;
            const auto i=data.VertexCount();
            for (V corner : {V{0,0,z}, V{1,0,z}, V{1,1,z}, V{0,1,z}})
                data.vertices.push_back({corner,Z,{float(id),1.f/count}});
            data.indices.insert(data.indices.end(),{i,i+1,i+2,i,i+2,i+3});
        }
    };
    // The long, narrow beams by the steps need closer spacing up front.
    const auto& spots=lights.GetSpotLights();
    for (int i=0; i<int(spots.size()); ++i)
        stack(i+1,spots[i].radius>7.f ? 96 : 36);
    for (int i=0; i<int(lights.GetPointLights().size()); ++i) stack(-i-1,12);
    SubMesh part;
    part.name=data.name;
    part.indexCount=data.IndexCount();
    data.submeshes.push_back(part);
    return data;
}

void environment(Geometry& g)
{
    g.quad(Water,{-14,0,6},{14,0,6},{14,0,-22},{-14,0,-22});
    for(V axis : {X,-X,Y,-Y,Z,-Z})
    {
        V p=axis*60.f;
        V u=(std::abs(axis.y)>.5f ? Z : Y)*60.f;
        V v=glm::cross(u,axis);
        g.quad(Sky,p-u-v,p+u-v,p+u+v,p-u+v);
    }
}
}

bool ForgottenShrineScene::Setup()
{
    auto mesh = AssetImporter::LoadShader("assets/shaders/mesh.vert","assets/shaders/mesh.frag");
    auto night = AssetImporter::LoadShader("assets/shaders/mesh.vert","assets/shrine/night.frag");
    m_lanterns=AssetImporter::LoadShader("assets/shrine/lanterns.vert","assets/shrine/lanterns.frag");
    if (!mesh || !mesh->IsValid() || !night || !night->IsValid() ||
        !m_lanterns || !m_lanterns->IsValid()) return false;

    SetSceneName("The Forgotten Shrine");
    SetSkyboxVisible(false);
    SetClearColor({.007f,.015f,.04f,1});
    SetCamera(entrance());
    SetAmbientLight({.15f,.22f,.43f},.16f);
    GetLights().SetDirectionalLight(DirectionalLightBuilder().Name("Moon")
        .Direction({-.246f,-.403f,1}).Color({.29f,.46f,.84f}).Intensity(1.04f)
        .CastShadow(true).ShadowResolution(1024,1024).ShadowBias(.0005f,.012f).PCFRadius(1).Build());
    fog.enabled = true;
    fog.backend = VolumetricBackend::CPU;
    fog.fogColor = {.16f,.31f,.56f};
    fog.density = .042f;
    fog.ambientIntensity = .031f;
    fog.anisotropy = .20f;
    bloomRadius = 4.f;
    bloomThreshold = .58f;
    fog.maxDistance = 52;
    fog.width = 320;
    fog.steps = 88;

    Architecture g(GetLights());
    g.bridge();
    g.shrine();
    approach(g);
    Forest(g).build();
    haunt(g);
    environment(g);
    m_haze=std::make_unique<Mesh>(lanternSheets(GetLights()));
    m_gatePoint=g.gatePoint;
    m_gateSpot=g.gateSpot;

    auto pbr=std::make_shared<Material>(mesh);
    auto glow=paperGlow();
    m_night=night;
    for (int i=0; i<SurfaceCount; ++i)
    {
        const auto& f=finishes[i];
        auto& data=g.batches[i];
        data.name=f.name;
        SubMesh part;
        part.name=f.name;
        part.indexCount=data.IndexCount();
        part.hasTangents=true;
        data.submeshes.push_back(part);

        m_meshes.push_back(std::make_shared<Mesh>(data));
        if (i==Sky || i==Water) continue;
        auto material=std::make_unique<MaterialInstance>(pbr);
        material->SetName(f.name);
        material->SetFloat("u_RoughnessValue",f.roughness);
        material->SetFloat("u_MetallicValue",i==Brass ? .65f : 0.f);
        material->SetVec3("u_EmissiveColor",f.emission);
        material->SetVec4("u_TintColor",glm::vec4(f.color,1));
        if (f.texture)
        {
            std::string path=std::string("assets/shrine/")+f.texture;
            auto albedo=AssetImporter::LoadTexture(path+"_diff_1k.jpg", TextureColorSpace::sRGB);
            auto normal=AssetImporter::LoadTexture(path+"_nor_gl_1k.jpg", TextureColorSpace::Linear);
            if (!albedo || !normal) return false;
            material->SetTexture(TextureSlot::Albedo,albedo);
            material->SetTexture(TextureSlot::Normal,normal);
            material->SetFloat("u_NormalScale",i==Deck ? .39f : .72f);
        }
        if (i==Red || i==Amber || i==Windows)
            material->SetTexture(TextureSlot::Emissive,glow);
        if (i==Red) m_flame=material.get();
        RenderItem item;
        item.meshMulti=m_meshes.back().get();
        item.material=material.get();
        m_materials.push_back(std::move(material));
        AddObject(item);
    }
    return true;
}

void ForgottenShrineScene::OnUpdate(float dt, IInputProvider& input)
{
    V movement{};
    UpdateStandardCameraAndPlayer(dt,input,m_player,movement);
    if (!input.ShouldBlockKeyboard() && input.IsKeyPressed(GLFW_KEY_HOME)) SetCamera(entrance());
    if (!input.ShouldBlockKeyboard() && input.IsKeyPressed(GLFW_KEY_END))
    {
        Camera c=entrance();
        c.SetPosition({-.58f,2.88f,1.4f});
        c.SetTarget({1.7f,2.9f,-16.f});
        SetCamera(c);
    }
    m_time+=dt;
    const float pulse=.96f+.04f*std::sin(m_time*4.3f)-.29f*std::pow(std::max(0.f,std::sin(m_time*1.19f)),46.f);
    m_flame->SetFloat("u_EmissiveStrength",pulse);
    // Bridge lamps are built before the gates. Flicker the first red lantern.
    auto& lights=GetLights();
    lights.GetPointLights()[m_gatePoint].intensity=12.f*pulse;
    lights.GetSpotLights()[m_gateSpot].intensity=gateBeamPower*pulse;
}

// These two opaque surfaces use the host camera and light blocks, but no PBR
// textures or shadow casters. Draw into HDR before the normal fog pass.
void ForgottenShrineScene::OnPostRender()
{
    m_night->Bind();
    m_night->SetUniform("u_Model",glm::mat4(1));
    m_night->SetUniform("u_Lake",true);
    m_night->SetUniform("u_Seconds",m_time);
    m_meshes[Water]->DrawAll();
    m_night->SetUniform("u_Model",glm::translate(glm::mat4(1),GetCamera().GetPosition()));
    m_night->SetUniform("u_Lake",false);
    m_meshes[Sky]->DrawAll();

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
    m_lanterns->Bind();
    m_lanterns->SetUniform("u_Haze",fog.density*fog.scatteringAlbedo);
    m_haze->DrawAll();
    glBlendFuncSeparate(srcRGB,dstRGB,srcAlpha,dstAlpha);
    if (!blend) glDisable(GL_BLEND);
    glDepthMask(depthWrite);
}
