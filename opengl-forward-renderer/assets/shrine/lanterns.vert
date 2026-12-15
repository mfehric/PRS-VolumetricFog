// Scene decoration: a stack of camera-facing translucent sheets per light.
// Bound the sheets by the lamp's volume in view space. Opaque objects clip
// individual sheets via the existing depth buffer.
layout(location=0) in vec3 a_Position;
layout(location=1) in vec3 a_EyePosition;
layout(location=2) in vec2 a_UV;
layout(location=3) in vec4 a_EyeBeam;
uniform mat4 u_Head;
layout(std140) uniform Camera {
    mat4 view;
    mat4 projection;
    mat4 viewProj;
    vec3 cameraPos;
    float _pad0;
};
#include "../shaders/light_block.glsl"

out vec3 offset;
flat out vec3 radiance;
flat out vec3 axis;
flat out vec2 cone;
flat out float reach;
flat out float thickness;
flat out float setback;

// Concentrate layers near the narrow end of a cone. The two edges of
// each layer determine how much light it contributes.
float layerDepth(float t, float lo, float hi) {
    if (hi <= 0.) return lo*(1.-t)*(1.-t);
    if (lo >= 0.) return hi*t*t;
    return mix(lo,hi,t);
}

void main() {
    // ID zero is a local eye effect. Keep the renderer's lights for the lamps.
    int id = int(a_UV.x);
    vec3 origin;
    float z = a_Position.z;
    setback = 0.;
    if (id == 0) {
        // Only the doorway spirit has a fractional eye ID.
        mat4 eyeView = a_UV.x > 0. ? view*u_Head : view;
        origin = (eyeView*vec4(a_EyePosition,1)).xyz;
        reach = abs(a_EyeBeam.w);
        if (a_EyeBeam.w > 0.) {
            axis = normalize(mat3(eyeView)*a_EyeBeam.xyz);
            cone = cos(radians(vec2(2.0,.8)));
            radiance = vec3(80.,.19,.03);
        } else {
            radiance = vec3(95.,.24,.05);
        }
    } else if (id > 0) {
        GpuSpotLight light = u_SpotLights[id-1];
        origin = (view*vec4(light.position,1)).xyz;
        axis = normalize(mat3(view)*light.direction);
        cone = vec2(light.outerCos,light.innerCos);
        reach = light.radius;
        radiance = light.color*light.intensity*float(light.enabled);
    } else {
        GpuPointLight light = u_PointLights[-id-1];
        origin = (view*vec4(light.position,1)).xyz;
        reach = min(1.38,.34*light.radius);
        radiance = light.color*light.intensity*float(light.enabled);
    }
    if (id > 0 || (id == 0 && a_EyeBeam.w > 0.)) {
        float slope = sqrt(max(0.,1.-cone.x*cone.x))/max(cone.x,.001);
        // Extend the cone back to its virtual apex so the beam already
        // spans the glowing aperture at the actual face of the lamp.
        float aperture = id == 0 ? .012 : mix(.13,.21,1.-smoothstep(.16,.25,slope));
        setback = aperture/max(.01,slope);
        origin -= axis*setback;
        float lengthToApex = reach+setback;
        vec3 extent = slope*sqrt(max(vec3(0),1.-axis*axis));
        vec3 low = axis-extent, high = axis+extent;
        float a = min(0.,low.z)*lengthToApex, b = max(0.,high.z)*lengthToApex;
        float front = layerDepth(z-.5*a_UV.y,a,b);
        float back = layerDepth(z+.5*a_UV.y,a,b);
        thickness = back-front;
        float depth = .5*(front+back);
        // Only draw the part of this plane that the cone can intersect.
        float nearT = depth<0. ? depth/min(-.0001,low.z) : depth/max(.0001,high.z);
        float farT = lengthToApex;
        if (high.z < -.0001) farT = min(farT,depth/high.z);
        if (low.z > .0001) farT = min(farT,depth/low.z);
        vec2 left = min(nearT*low.xy,farT*low.xy);
        vec2 right = max(nearT*high.xy,farT*high.xy);
        offset = vec3(mix(left,right,a_Position.xy),depth);
    } else {
        offset = (2.*a_Position-1.)*reach;
        thickness = 2.*reach*a_UV.y;
        axis = vec3(0);
        cone = vec2(0);
    }
    gl_Position = projection*vec4(origin+offset,1);
}
