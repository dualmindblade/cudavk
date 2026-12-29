#version 450
layout(location=0) out vec4 colour;
void main() {
    const vec2 p[] = vec2[](vec2(-.8, -.8), vec2(.8, -.8), vec2(0, .8));
    gl_Position = vec4(p[gl_VertexIndex], .5, 1);
    colour = vec4(vec3(equal(ivec3(gl_VertexIndex), ivec3(0,1,2))), 1);
}
