#version 450
layout(location = 0) out vec4 colour;
void main() {
    vec2 uv = gl_FragCoord.xy;
    vec2 dx = dFdxFine(uv);
    vec2 dy = dFdyFine(uv);
    float v = uv.x * uv.y;
    bool good = all(equal(dx, vec2(1,0))) && all(equal(dy, vec2(0,1))) &&
        dFdx(v) == uv.y && dFdy(v) == uv.x &&
        dFdxCoarse(v) == floor(uv.y * .5) * 2. + .5 &&
        dFdyCoarse(v) == floor(uv.x * .5) * 2. + .5;
    colour = good ? vec4(0.,1.,0.,1.) : vec4(0.);
}
