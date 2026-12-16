// Use the normal forward material after cutting out the gaps between leaves.
// The fern has a separate grayscale mask in the otherwise unused AO slot.
#define main shadeFern
#include "../shaders/mesh.frag"
#undef main

void main()
{
    if (texture(u_AOMap, v_UV).r < .5) discard;
    shadeFern();
}
