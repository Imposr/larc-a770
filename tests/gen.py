#!/usr/bin/env python3
"""Writes compute shaders that keep N values alive at once: N=16 fits into 128 registers at 32 lanes, 40 and more do not.
Every invocation adds its result to a checksum, so two runs can be compared as a whole."""
for n in (16, 40, 56, 100):
    for mode, size in (("plain", 64), ("slm", 1024), ("loop", 64)):
        s = ["#version 460", "#extension GL_KHR_shader_subgroup_basic : require", f"layout(local_size_x={size}) in;",
             "layout(set=0,binding=0,std430) buffer B { uint o[]; };", "layout(push_constant) uniform P { uint pc[16]; };"]
        if mode == "slm": s.append("shared uint s[1024];")
        s.append("void main() { uint id = gl_GlobalInvocationID.x;")
        s += [f"uint v{i} = (id * {n}u + {i}u + pc[0]) * 2654435761u; v{i} ^= v{i} >> 15;" for i in range(n)]
        if mode == "loop": s.append("for (uint t = 0u; t < 2u + (id & 3u); t++) {")
        for r in range(1 if mode == "loop" else 3):
            s += [f"v{i} = v{i} * 1664525u + (v{(i*7+3)%n} ^ (v{(i+13)%n} >> {1+(i+r)%7}u));" for i in range(n)]
            if mode == "slm": s.append(f"s[gl_LocalInvocationIndex] = v{r}; barrier(); v{r+1} += s[(gl_LocalInvocationIndex * 5u + 3u) & 1023u]; barrier();")
        if mode == "loop": s.append("if ((id & 4u) != 0u) v1 += v2; else v3 ^= v4; }")
        s.append("uint x = 0u;"); s += [f"x = (x << 5 | x >> 27) ^ v{i};" for i in range(n)]
        s.append("atomicAdd(o[id & 262143u], x ^ id); }")
        open(f"{mode}{n}.comp", "w").write("\n".join(s))
