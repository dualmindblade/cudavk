#version 450
layout(location=0) out vec4 bytes;
layout(location=1) out vec4 hdr;
layout(location=3) out vec4 swapped;
void main() {
    // Mask a float's sign bit and convert vector integer inputs to float.
    // These are also regression cases for the LLVM backend.
    vec4 pos = uintBitsToFloat(floatBitsToUint(-gl_FragCoord) & uvec4(0x7fffffffu));
    bytes = vec4(uvec4(pos.xyxy) + uvec4(0, 17, 81, 128)) / 255.0;
    hdr = vec4(pos.xy, 0.5, 1.0);
    swapped = vec4(ivec4(-pos.yxyx) + ivec4(200, 201, 202, 203)) / 255.0;
}
