#version 450
layout(binding=0) uniform Offset { vec2 xy; } offset;
layout(location=0) in vec3 position;
layout(location=1) in vec4 tint;
layout(location=0) out vec4 colour;
void main() {
    gl_Position = vec4(position.xy + offset.xy, position.z, 1);
    colour = tint;
}
