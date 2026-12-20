in vec3 offset;
flat in vec3 radiance;
flat in vec3 axis;
flat in vec2 cone;
flat in float reach;
flat in float thickness;
flat in float setback;
uniform float u_Haze;
layout(std140) uniform Camera {
    mat4 view;
    mat4 projection;
    mat4 viewProj;
    vec3 cameraPos;
    float _pad0;
};
out vec4 FragColor;

void main() {
    float d = length(offset-axis*setback);
    float x = d/max(.001,reach);
    float weight;
    if (cone.y > 0.) {
        float axial = dot(offset,axis);
        if (axial < setback) discard;
        float cosine = axial/max(length(offset),.0001);
        float penumbra = smoothstep(cone.x,cone.y,cosine);
        float core = smoothstep(cone.y,1.,cosine);
        float strength = mix(.88,1.92,1.-smoothstep(.08,.26,radiance.g/max(.001,radiance.r)));
        weight = strength*penumbra*(.42+.58*core)*(1.-smoothstep(.58,1.,x));
        // Only the car has long-range spots. Keep the streetlight and tail lights local.
        if (reach > 10.) {
            vec3 radial = offset - axial*axis;
            float height = abs(dot(radial,view[1].xyz)) / max(.01,axial);
            float beam = 1.-smoothstep(.046,.152,height);
            weight = 1.38*penumbra*mix(.25,1.,beam)*(.5+.5*core)
                     *(1.-smoothstep(.48,1.,x));
            weight /= 1.+.29*d+.098*d*d;
        } else {
            weight /= 1.+.34*d+.19*d*d;
        }
    } else {
        // Rear light halo.
        weight = .61*exp(-5.*x*x)*(1.-smoothstep(.66,1.,x));
    }
    FragColor = vec4(radiance*(weight*thickness*u_Haze),0.);
}
