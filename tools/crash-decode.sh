#!/bin/sh
# Zet een crashadres uit de lichtkrant (status > "crash": pc=... bt=...) om in regels code.
# Gebruik:  tools/crash-decode.sh lichtkrant.elf 400d1234 400d5678 ...   (het .elf van DEZELFDE bouw, staat bij de release)
# Heeft arduino-cli het ESP32-pakket geïnstalleerd, dan staat addr2line in ~/.arduino15/packages/esp32/tools/.
ELF="$1"; shift
A2L=$(ls ~/.arduino15/packages/esp32/tools/*/*/bin/xtensa-esp32-elf-addr2line 2>/dev/null | head -1)
[ -z "$A2L" ] && A2L=xtensa-esp32-elf-addr2line
"$A2L" -pfiaC -e "$ELF" "$@"
