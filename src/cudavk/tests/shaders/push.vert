#version 450
layout(push_constant) uniform Push { vec4 offset; vec4 tint; } pc;
layout(location=0) in vec3 position;
layout(location=1) in vec4 tint;
layout(location=0) out vec4 colour;
void main() {
    gl_Position = vec4(position.xy * vec2(.4, 1) + pc.offset.xy, position.z, 1);
    colour = tint * pc.tint;
}
