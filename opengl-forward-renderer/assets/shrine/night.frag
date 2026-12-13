// Surface materials only. The renderer applies volumetrics after the opaque pass.
in vec3 v_WorldPos;
out vec4 FragColor;

layout(std140) uniform Camera {
    mat4 view;
    mat4 projection;
    mat4 viewProj;
    vec3 cameraPos;
    float _pad0;
};
#include "../shaders/light_block.glsl"

uniform bool u_Lake;
uniform float u_Seconds;

float hash(vec2 p) {
    vec3 q = fract(p.xyx * vec3(.1031,.1030,.0973));
    q += dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}

float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f*f*(3.0-2.0*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+vec2(1)),f.x),f.y);
}

vec3 sky(vec3 ray, vec3 moon) {
    vec2 p = ray.xz / max(.08,ray.y+.13);
    float cloud = .55*noise(2.0*p)+.3*noise(6.0*p)+.15*noise(18.0*p);
    vec3 color = mix(vec3(.047,.094,.17), vec3(.002,.006,.025),smoothstep(0.,.72,ray.y));
    color *= .18+.45*cloud;
    float d = length(ray-moon);
    color += vec3(.38,.65,1.) * (.34*exp(-6.*d)+.77*exp(-23.*d)) * cloud;
    float disc = 1.-smoothstep(.036,.038,d);
    return color + vec3(.78,1.15,1.62) * disc * (.64+.36*noise(p*43.));
}

vec3 lake(vec3 ray, vec3 moon) {
    vec2 p = v_WorldPos.xz;
    float t = u_Seconds*.29;
    float w = noise(p*vec2(2.1,8.)+t)+.45*noise(p*vec2(4.,17.)-t);
    vec3 normal = normalize(vec3(.09*(w-.725),1.,.066*sin(p.y*12.+w*6.+t)));
    vec3 r = reflect(ray,normal);
    vec3 color = vec3(.001,.004,.009)+vec3(.01,.022,.042)*w;
    color += vec3(.083,.17,.32) * pow(max(dot(r,moon),0.),175.);
    // Stretch each lamp's specular lobe vertically over the moving ripples.
    for (int i=0; i<u_NumPointLights; ++i) {
        if (u_PointLights[i].enabled==0u) continue;
        vec3 delta = u_PointLights[i].position-v_WorldPos;
        vec3 l = normalize(delta);
        float alignment = max(dot(normalize(r.xz),normalize(l.xz)),0.);
        float y = r.y-l.y;
        float reflection = pow(alignment,240.) * exp(-18.*y*y);
        color += u_PointLights[i].color * u_PointLights[i].intensity *
                 reflection * w*w / (1.+dot(delta,delta));
    }
    return color;
}

void main() {
    vec3 ray = normalize(v_WorldPos-cameraPos);
    vec3 moon = normalize(-u_Directional.direction);
    FragColor = vec4(u_Lake ? lake(ray,moon) : sky(ray,moon),1.);
}
