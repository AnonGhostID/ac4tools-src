#!/bin/sh
# Cross-compile AC4Tools.asi with mingw-w64 i686 (MSVC build.bat remains reference).
set -e
cd "$(dirname "$0")"
CXX="${CXX:-i686-w64-mingw32-g++}"
WINDRES="${WINDRES:-i686-w64-mingw32-windres}"
mkdir -p bin obj
"$WINDRES" -O coff -o obj/AC4Tools.res.o AC4Tools.rc || true
RES=""
[ -f obj/AC4Tools.res.o ] && RES="obj/AC4Tools.res.o"
"$CXX" -O2 -shared -std=c++17 -fpermissive -static-libgcc -static-libstdc++ \
  -Ithird_party/imgui -Ithird_party/minhook/include -Ithird_party/minhook/src \
  -o bin/AC4Tools.asi \
  AC4Tools.cpp \
  third_party/imgui/imgui.cpp third_party/imgui/imgui_draw.cpp \
  third_party/imgui/imgui_tables.cpp third_party/imgui/imgui_widgets.cpp \
  third_party/imgui/backends/imgui_impl_dx11.cpp \
  third_party/imgui/backends/imgui_impl_win32.cpp \
  third_party/minhook/src/buffer.c third_party/minhook/src/hook.c \
  third_party/minhook/src/trampoline.c third_party/minhook/src/hde/hde32.c \
  $RES \
  -luser32 -lgdi32 -ld3d11 -ldxgi -ldinput8 -ldxguid -ladvapi32 \
  -ld3dcompiler -ldwmapi -lxinput
echo "Built bin/AC4Tools.asi"
