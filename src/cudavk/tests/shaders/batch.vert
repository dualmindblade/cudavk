#version 450
layout(binding=0) uniform Offset { vec2 xy; } offset;
layout(location=0) in vec3 position;
layout(location=2) in vec2 texcoord;
layout(location=0) out vec2 uv;
void main() {
    gl_Position = vec4(position.xy + offset.xy, position.z, 1);
    uv = texcoord;
}
