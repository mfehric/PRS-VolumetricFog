in vec3 offset;
flat in vec3 radiance;
flat in vec3 axis;
flat in vec2 cone;
flat in float reach;
flat in float thickness;
flat in float setback;
uniform float u_Haze;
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
        weight /= 1.+.34*d+.19*d*d;
    } else {
        // Soft halo on all sides of the rice paper.
        weight = .61*exp(-5.*x*x)*(1.-smoothstep(.66,1.,x));
    }
    FragColor = vec4(radiance*(weight*thickness*u_Haze),0.);
}
