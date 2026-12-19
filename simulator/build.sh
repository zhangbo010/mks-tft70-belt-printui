#!/bin/bash
set -euo pipefail
SIM="$(cd "$(dirname "$0")" && pwd)"
UA="$SIM/../MKS-TFT70-Firmware-master/MKS-TFT70-Firmware-master/User/ui_app"
FONT="$SIM/../MKS-TFT70-Firmware-master/MKS-TFT70-Firmware-master/User/others/fontHz18.c"
mkdir -p "$SIM/build" "$SIM/out"
CFLAGS="-w -std=c++11 -O1 -I $SIM/stubs -I $UA"
for f in ui_gfx ui_font ui_icon ui_widget ui_pages ui_notify; do clang++ $CFLAGS -c "$UA/$f.cpp" -o "$SIM/build/$f.o"; done
clang -w -std=c11 -O1 -I "$SIM/stubs" -c "$UA/ui_font16.c" -o "$SIM/build/ui_font16.o"
clang -w -std=c11 -O1 -I "$SIM/stubs" -c "$UA/ui_icon_data.c" -o "$SIM/build/ui_icon_data.o"
clang -w -std=c11 -O1 -I "$SIM/stubs" -c "$FONT" -o "$SIM/build/fontHz18.o"
clang++ $CFLAGS -c "$SIM/sim_main.cpp" -o "$SIM/build/sim_main.o"
clang++ $CFLAGS -c "$SIM/sim_stubs.cpp" -o "$SIM/build/sim_stubs.o"
clang++ "$SIM"/build/*.o -o "$SIM/build/tft70_sim"
"$SIM/build/tft70_sim" "$SIM/out"
python3 "$SIM/ppm_to_png.py" "$SIM/out"
echo "Done: $SIM/out"
