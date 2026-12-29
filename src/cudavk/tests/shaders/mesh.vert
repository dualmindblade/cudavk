#version 450
layout(binding=0) uniform View { mat4 transform; } view;
layout(push_constant) uniform Object { vec4 offset; } object;
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 uv;
layout(location=0) out vec4 colour;
void main() {
    gl_Position = view.transform * vec4(position + object.offset.xyz, 1);
    colour = vec4(uv.x, 1.0 - uv.x, max(normal.z, 0), 1);
}
