#version 450
layout(local_size_x=64) in;
layout(push_constant) uniform P { uint k; uint heavy; };
layout(set=0,binding=0) buffer B { uint v[]; };
void main(){ uint i = gl_GlobalInvocationID.x; uint x = v[i]; for(uint j=0;j<=heavy;j++) x = x*1664525u + k + j; v[i] = x; }
