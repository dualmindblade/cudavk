#version 450
layout(location = 0) out vec4 colour;
void main() {
    if (gl_FragCoord.x < 1.) discard;
    gl_FragDepth = 0.75;
    colour = vec4(1,0,0,1);
}
