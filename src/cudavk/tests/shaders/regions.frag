#version 450
#extension GL_EXT_samplerless_texture_functions : require
layout(binding=1) uniform utexture2DArray regions;
layout(location=0) out vec4 colour;
void main() {
    // Layer zero is the first visible layer, not the first subresource.
    uvec4 a = texelFetch(regions, ivec3(2, 1, 0), 0);
    uvec4 b = texelFetch(regions, ivec3(1, 3, 1), 0);
    bool ok = all(equal(textureSize(regions, 0), ivec3(4,4,2))) &&
              all(equal(a, uvec4(0, 1, 128, 255))) &&
              all(equal(b, uvec4(254, 192, 3, 7)));
    colour = ok ? vec4(0, 1, 0, 1) : vec4(1, 0, 0, 1);
}
