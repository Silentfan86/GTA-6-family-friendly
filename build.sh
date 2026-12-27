#!/bin/sh
# Baut gta-6-family-friendly.asi. SDK = Ordner "SDK" aus einem ViceHook-Release. Braucht: pip install ziglang
SDK="${1:?Pfad zum SDK-Ordner von ViceHook angeben}"
python3 -m ziglang c++ -target x86_64-windows-gnu -O2 -std=c++17 -shared -s -Wall -Wextra \
  -DNOMINMAX -DWIN32_LEAN_AND_MEAN -isystem "$SDK/inc" src/gta-6-family-friendly.cpp "$SDK/lib/ViceHook.lib" -o gta-6-family-friendly.asi
