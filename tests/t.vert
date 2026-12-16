#version 460
layout(set=0,binding=0,std430) readonly buffer B { vec4 d[]; };
layout(location=0) out vec4 a; layout(location=1) out float id; layout(location=2) out vec4 s; layout(location=3) flat out int fl; layout(location=4) out float bits;
void main() { int i = gl_VertexIndex; gl_Position = d[2*i]; a = d[2*i+1]; id = float(i); s = d[2*i+1]; fl = i; bits = d[2*i+1].x; }
