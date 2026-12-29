#version 450
layout(binding=1) uniform Material { vec4 tint; } material;
layout(location=0) in vec4 colour;
layout(location=0) out vec4 out_colour;
void main() {
    out_colour = colour * material.tint;
}
