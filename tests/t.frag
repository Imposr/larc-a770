#version 460
#extension GL_EXT_fragment_shader_barycentric : require
layout(location=0) pervertexEXT in vec4 a[]; layout(location=1) pervertexEXT in float id[]; layout(location=2) in vec4 s; layout(location=3) flat in int fl; layout(location=4) pervertexEXT in int bits[];
layout(location=0) out vec4 o0; layout(location=1) out vec4 o1; layout(location=2) out vec4 o2; layout(location=3) out vec4 o3;
void main() { vec3 b = gl_BaryCoordEXT; o0 = vec4(id[0], id[1], id[2], float(fl)); o1 = vec4(b, gl_FragCoord.w);
 o2 = a[0]*b.x + a[1]*b.y + a[2]*b.z - s; o3 = vec4(intBitsToFloat(bits[0]), intBitsToFloat(bits[1]), intBitsToFloat(bits[2]), a[2].w); }
