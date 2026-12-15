// The roots turn with the head. Strands below the shoulders stay on the robe.
layout(std140) uniform Camera {
    mat4 view;
    mat4 projection;
    mat4 viewProj;
    vec3 cameraPos;
    float _pad0;
};

layout(location=0) in vec3 a_Position;
layout(location=1) in vec3 a_Normal;
layout(location=2) in vec2 a_UV;
layout(location=3) in vec4 a_Tangent;
uniform vec3 u_Pivot;
uniform float u_HeadYaw;

out vec3 v_Normal;
out vec3 v_WorldPos;
out vec2 v_UV;
out mat3 v_TBN;
out float v_ViewDepth;

void main() {
    vec3 local = a_Position-u_Pivot;
    float yaw = u_HeadYaw*smoothstep(-.24,.045,local.y);
    float c = cos(yaw), s = sin(yaw);
    mat3 turn = mat3(c,0,-s, 0,1,0, s,0,c);
    v_WorldPos = u_Pivot + turn*local;
    v_Normal = turn*a_Normal;
    vec3 tangent = turn*a_Tangent.xyz;
    v_TBN = mat3(tangent,cross(v_Normal,tangent)*a_Tangent.w,v_Normal);
    v_UV = a_UV;
    vec4 pos = view*vec4(v_WorldPos,1);
    v_ViewDepth = -pos.z;
    gl_Position = projection*pos;
}
