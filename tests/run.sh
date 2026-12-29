#!/bin/bash
# Small checks of the patched driver on the card: barycentrics against known triangles, the 256-register mode against
# the same shaders without it, and the order of combined submissions. Needs a C compiler, the Vulkan headers and loader, glslangValidator and python.
HERE=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P); D=${DRIVER:-$HERE/../driver/icd.json}
[ -f "$D" ] || { echo "run ./larc-a770 setup first (it writes driver/icd.json)"; exit 1; }
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cp "$HERE"/*.c "$HERE"/t.* "$W"; cd "$W" || exit 1; python3 -I "$HERE/gen.py" || exit 1
for f in t.vert t.mesh t.frag *.comp; do o=$f.spv; [ "${f%.comp}" = "$f" ] || o=${f%.comp}.spv; glslangValidator --target-env vulkan1.3 -o "$o" "$f" > log 2>&1 || { cat log; exit 1; }; done
L=-lvulkan; echo 'int main(void){return 0;}' > l.c; cc -o l l.c -lvulkan 2>/dev/null || L=$(ldconfig -p | sed -n 's/.*libvulkan\.so\.1 .*x86-64.*=> //p' | head -1)
cc -O2 ${VULKAN_HEADERS:+-I "$VULKAN_HEADERS"} -o barytest barytest.c $L -lm && cc -O2 ${VULKAN_HEADERS:+-I "$VULKAN_HEADERS"} -o cstest cstest.c $L && cc -O2 ${VULKAN_HEADERS:+-I "$VULKAN_HEADERS"} -o ordertest ordertest.c $L || exit 1
glslangValidator --target-env vulkan1.3 -S comp -o order.spv "$HERE/order.glsl" > log 2>&1 || { cat log; exit 1; }
export VK_DRIVER_FILES=$D MESA_SHADER_CACHE_DISABLE=true WAIT_MS=30000; bad=0
echo "barycentrics (drawing triangles with known corner values)"
for k in "list 40 200" "strip 60 200" "fan 30 200" "mesh 40 200" "mesh 20000 3"; do ./barytest $k > out 2>&1 && r=ok || { r=FAILED; bad=1; }; echo "  $k: $r"; done
echo "256-register mode (milliseconds for 11 runs: off, on)"
for s in plain40 plain100 slm40 slm56 slm100 loop56 loop100; do g=400000; [ "${s#slm}" = "$s" ] || g=25000; t=()
  for m in 0 1; do a=$(date +%s%N); OUT=$m.bin INTEL_LARGE_GRF=$m ./cstest $s.spv 32 $g 1 1 11 > out 2>&1; grep -q '^ok' out || { tail -1 out; bad=1; }; t+=($(( ($(date +%s%N) - a) / 1000000 ))); done
  cmp -s 0.bin 1.bin && r="same result" || { r="DIFFERENT RESULT"; bad=1; }; echo "  $s: ${t[0]} ${t[1]}  $r"
done
echo "combined submissions (20,000 small ones in a row that depend on each other; milliseconds: off, full, light)"
for k in "0 20000" "1 20000" "2 20000" "3 8000 1" "3 8000 2" "3 8000 3"; do t=(); r=ok
  for cfg in "0:full" "1:full" "1:light"; do a=$(date +%s%N)
    ANV_COALESCE=${cfg%:*} ANV_COALESCE_SYNC=${cfg#*:} timeout 120 ./ordertest $k > out 2>&1
    grep -q '^ok' out || { tail -1 out; r=FAILED; bad=1; }
    t+=($(( ($(date +%s%N) - a) / 1000000 )))
  done
  echo "  $k: ${t[0]} ${t[1]} ${t[2]}  $r"
done
[ $bad = 0 ] && echo "all passed" || { echo "there were failures"; exit 1; }
