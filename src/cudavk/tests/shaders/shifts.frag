#version 450
layout(location = 0) out vec4 colour;
void main()
{
    // All source-level shifts are in 0..31. NIR may remove an explicit
    // mask when only the bottom five bits matter to a shift.
    uvec2 p = uvec2(gl_FragCoord.xy);
    uint index = p.y * 64u + p.x;
    uint byteShift = (index & 3u) * 8u;
    uint amount = (index / 4u) & 31u;
    uint word = 0xe38d4711u;
    uvec2 pair = uvec2(word) >> uvec2(byteShift, amount);
    uvec4 lanes = uvec4(pair, (word << amount) >> 24u, uint(int(word) >> amount));
    colour = vec4(lanes & 255u) / 255.0;
}
