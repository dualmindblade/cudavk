#version 450
layout(location = 0) flat out uint payload;
void main() {
    // All but the final instance (left) or primitive (right) are degenerate.
    const int limit = 262144;
    bool left = gl_InstanceIndex == 7 + limit && gl_VertexIndex >= 3 && gl_VertexIndex < 6;
    bool right = gl_InstanceIndex == 9 && gl_VertexIndex >= 3 + limit * 3;
    int i = gl_VertexIndex % 3;
    // The provoking vertex is clipped away. Its integer varying must survive.
    const vec2 p[] = vec2[](vec2(0.,-2.),vec2(-.5,1.),vec2(.5,1.));
    vec2 pos = p[i] + vec2(left ? -.5 : .5,0.);
    gl_Position = vec4(left || right ? pos : vec2(0.), .5, 1.);
    payload = i == 0 ? (left ? 0x7fc01234u : 0x80000001u) : 0u;
}
