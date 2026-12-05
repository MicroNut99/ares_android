#!/bin/bash
# build.sh <FBNeo checkout> <out dir> [linux|windows] - m92host: FBNeo's M92 driver (patched: patch_m92.py) + m92host.cpp as
# libm92host.so (Linux) or m92host.dll (Windows, mingw-w64 from Linux). The FBNeo checkout: tools/m92host/fetch_fbneo.sh.
set -e
F=$(readlink -f "$1")/src; O=$(mkdir -p "$2" && readlink -f "$2"); T=${3:-linux}; H=$(cd "$(dirname "$0")" && pwd)
# CXX / CC / LF from the environment win (the Windows CI builds it natively in MSYS2's clang64: CXX=clang++ CC=clang LF=-static)
if [ "$T" = windows ]; then CXX=${CXX:-x86_64-w64-mingw32-g++}; CC=${CC:-x86_64-w64-mingw32-gcc}; OUT=m92host.dll; LF=${LF:-"-static -static-libgcc -static-libstdc++"};
else CXX=${CXX:-g++}; CC=${CC:-gcc}; OUT=libm92host.so; LF=${LF:-}; fi
B=$O/obj_$T; mkdir -p "$B"
INC="-I$H -I$F/burner/headless -I$F/burn -I$F/burn/devices -I$F/burn/snd -I$F/cpu -I$F/cpu/nec -I$F/burn/drv/irem -I$F/intf -I$F/burner"
FL="-O2 -fPIC -w -DLSB_FIRST -fvisibility=hidden -fno-strict-aliasing"
python3 "$H/patch_m92.py" "$F/burn/drv/irem/d_m92.cpp" "$B/d_m92_host.cpp" "$H/m92h_block.inc"
SRCS="$B/d_m92_host.cpp $F/burn/drv/irem/irem_cpu.cpp $F/burn/load.cpp $F/burn/burn_memory.cpp $F/burn/tiles_generic.cpp
 $F/burn/tilemap_generic.cpp $F/burn/timer.cpp $F/burn/burn_sound.cpp $F/burn/burn_sound_c.cpp $F/burn/devices/pic8259.cpp
 $F/burn/snd/burn_ym2151.cpp $F/burn/snd/iremga20.cpp $F/burn/snd/msm6295.cpp $F/cpu/nec_intf.cpp $F/cpu/nec/nec.cpp
 $F/cpu/nec/v25.cpp $F/burn/burn_bitmap.cpp $F/burn/burn_pal.cpp $H/m92host.cpp"
OBJS=""
for s in $SRCS; do o=$B/$(basename "${s%.*}").o; $CXX -c $FL $INC "$s" -o "$o"; OBJS="$OBJS $o"; done
$CC -c $FL $INC "$F/burn/snd/ym2151.c" -o "$B/ym2151.o"
$CXX -shared -o "$O/$OUT" $OBJS "$B/ym2151.o" $LF
cp "$F/license.txt" "$O/FBNeo_license.txt"
echo "$O/$OUT"
