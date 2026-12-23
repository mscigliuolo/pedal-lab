#!/bin/sh
# Rigenera desktop/LICENZE-TERZE-PARTI.txt dai testi delle dipendenze (dopo un configure di CMake).
# Da rilanciare quando cambia una versione in cmake/Dependencies.cmake.
set -e
cd "$(dirname "$0")/../.."
D=desktop/build/_deps; J=$D/juce-src/modules; N=$D/namcore-src; OUT=desktop/LICENZE-TERZE-PARTI.txt
T=$(mktemp)
add() { # nome, file
  [ -s "$2" ] || { echo "MANCA: $2" >&2; exit 1; }
  printf '\n================================================================\n%s\n================================================================\n\n' "$1" >> "$T"
  cat "$2" >> "$T"
}
printf '%s\n' "Pedal Lab Desktop usa le librerie elencate qui sotto, ognuna con la sua licenza." \
  "Il codice di Pedal Lab e' sotto AGPLv3: https://github.com/mscigliuolo/pedal-lab" >> "$T"
add "JUCE 8 (usato sotto AGPLv3)" $D/juce-src/LICENSE.md
add "NeuralAmpModelerCore (MIT)" $N/LICENSE
add "Eigen (MPL 2.0) - sorgenti: https://gitlab.com/libeigen/eigen" $N/Dependencies/eigen/COPYING.MPL2
add "Eigen - parti BSD" $N/Dependencies/eigen/COPYING.BSD
add "Eigen - parti Apache 2.0" $N/Dependencies/eigen/COPYING.APACHE
add "Eigen - parti MINPACK" $N/Dependencies/eigen/COPYING.MINPACK
H=$(mktemp); { echo "Copyright (c) 2013-2025 Niels Lohmann"; echo; sed -n '/Permission is hereby granted/,$p' $N/LICENSE; } > "$H"
add "nlohmann/json (MIT)" "$H"
add "Microsoft WebView2 SDK" "$(ls -d $D/webview2/Microsoft.Web.WebView2.*/LICENSE.txt)"
add "Steinberg ASIO (usato sotto GPLv3, opzione b)" $J/juce_audio_devices/native/asio/LICENSE.txt
add "Testo della GPLv3 (per ASIO)" desktop/licenze/GPL-3.0.txt
add "VST3 SDK (MIT)" $J/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt
add "LV2 (ISC)" $J/juce_audio_processors_headless/format_types/LV2_SDK/lv2/COPYING
add "FLAC (BSD)" "$J/juce_audio_formats/codecs/flac/Flac Licence.txt"
add "Ogg Vorbis (BSD)" "$J/juce_audio_formats/codecs/oggvorbis/Ogg Vorbis Licence.txt"
add "jpeglib (Independent JPEG Group)" $J/juce_graphics/image_formats/jpglib/README
add "libpng" $J/juce_graphics/image_formats/pnglib/LICENSE
add "zlib" $J/juce_core/zip/zlib/README
add "HarfBuzz (Old MIT)" $J/juce_graphics/fonts/harfbuzz/COPYING
add "SheenBidi (Apache 2.0)" $J/juce_graphics/unicode/sheenbidi/LICENSE
tr -d '\r' < "$T" > "$OUT"
rm -f "$T" "$H"
echo "$OUT: $(wc -l < "$OUT") righe"
