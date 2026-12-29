#!/bin/bash
# bench-info.sh: prints your GPU/kernel driver, shader status, and exact A/B + GPU-timing commands for larc-a770.
set -u
HERE=$(cd -- "$(dirname -- "$(readlink -f -- "${BASH_SOURCE[0]}")")" && pwd -P)

echo "=== GPU & kernel driver ==="
if command -v lspci >/dev/null; then
  lspci -k | grep -A3 -E 'VGA|Display' || echo "(no VGA/Display device found)"
else
  echo "(lspci not installed)"
fi
echo "Kernel: $(uname -r)"
echo "CPU:    $(awk -F: '/model name/{print $2; exit}' /proc/cpuinfo | sed 's/^ *//') ($(nproc) threads)"
echo "RAM:    $(awk '/MemTotal/{printf "%.1f GB", $2/1048576}' /proc/meminfo)"

echo
echo "=== Setup checks ==="
for s in a53a7977fe762268 12b0005a30bc18a9 6f225b641c5b0708; do
  if [ -f "$HERE/shaders/$s.compute.dxil" ]; then
    echo "  shader $s: present"
  else
    echo "  shader $s: MISSING (run setup with --larp-on-arc and wine/umu-run)"
  fi
done
[ -d "$HERE/xmx/compiler" ] && echo "  xmx compiler: present" || echo "  xmx compiler: MISSING (XeSS runs on slow general path)"
[ -f "$HERE/driver/libvulkan_intel.so" ] && echo "  driver: present ($(stat -c %y "$HERE/driver/libvulkan_intel.so" | cut -d. -f1))" || echo "  driver: MISSING (run ./build-driver.sh)"

echo
echo "=== Next commands on your PC ==="
cat <<'EOF'
1) Rebuild the driver with patches 12 & 13:
   ./build-driver.sh

2) Validate correctness & compare coalescing (off / full / light):
   ./tests/run.sh

3) Quick A/B checks in settings.env (restart game between runs, same spot):
   ANV_COALESCE=0                # disable submission combining
   ANV_COALESCE_SYNC=full        # compare original 3-flush sync vs new light default
   ANV_COALESCE_MAX=128          # max combined submits (try 64, 128, 256)
   INTEL_LARGE_GRF=0             # disable 256-register mode (or 2 to force)
   LARP_FRAME_GENERATION=off     # measure real fps without XeFG overhead

4) Capture per-pass GPU timings (writes CSV to /tmp/larc-measure.csv):
   INTEL_MEASURE=draw,start=100,count=500,file=/tmp/larc-measure.csv ./larc-a770 play --now
EOF
