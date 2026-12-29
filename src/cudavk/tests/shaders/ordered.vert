#version 450
layout(location = 0) flat out uint payload;

void main() {
    // Each row starts with clipped magenta triangles and ends with two
    // unclipped triangles per pixel. The final cyan layer must win every
    // tie, even if the earlier primitives finish clipping after it.
    int lane = gl_InstanceIndex & 255;
    float row = float(gl_InstanceIndex >> 8);
    float x = float(lane & 63);
    const vec2 wide[] = vec2[](vec2(-64, 0), vec2(128, 0), vec2(32, 1));
    const vec2 tiny[] = vec2[](vec2(0, 0), vec2(1, 0), vec2(.5, 1));
    vec2 p = lane < 128 ? wide[gl_VertexIndex]
                        : tiny[gl_VertexIndex] + vec2(x, 0);
    gl_Position = vec4((p + vec2(0, row)) / 32.0 - 1.0, 0, 1);
    payload = lane < 192 ? 0x7fc01234u : 0x80000001u;
}
