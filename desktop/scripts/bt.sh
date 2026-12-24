#!/bin/sh
# Build Release + test. Uso: desktop/scripts/bt.sh [filtro-ctest]
# Log in desktop/build/logs/ (non versionati): cercarci dentro con grep, non leggerli interi.
cd "$(dirname "$0")/../.." || exit 1

# CMake: prima dal PATH, poi dall'installazione WinGet (per utente).
if command -v cmake >/dev/null 2>&1; then
  CMAKE=cmake; CTEST=ctest
else
  B=$(ls -d "$LOCALAPPDATA"/Microsoft/WinGet/Packages/Kitware.CMake_*/cmake-*/bin 2>/dev/null | tail -1)
  [ -n "$B" ] || { echo "CMAKE NOT FOUND (installalo: winget install Kitware.CMake)"; exit 1; }
  CMAKE="$B/cmake.exe"; CTEST="$B/ctest.exe"
fi

W=desktop/build/logs
mkdir -p "$W"
"$CMAKE" -S desktop -B desktop/build > $W/configure.log 2>&1 || { echo CONFIGURE FAILED; tail -20 $W/configure.log; exit 1; }
"$CMAKE" --build desktop/build --config Release --parallel --target pedallab_tests -- -v:minimal -nologo > $W/build.log 2>&1
rc=$?
if [ $rc -ne 0 ]; then echo "BUILD FAILED"; grep -E "error C|error LNK|: error" $W/build.log | sed 's/\[C:.*//' | head -15; exit 1; fi
if [ -n "$1" ]; then "$CTEST" --test-dir desktop/build -C Release -j 8 -R "$1" --output-on-failure > $W/test.log 2>&1; else "$CTEST" --test-dir desktop/build -C Release -j 8 --output-on-failure > $W/test.log 2>&1; fi
rc=$?; grep -q "No tests were found" $W/test.log && { echo "NO TESTS FOUND"; exit 1; }; grep -E "FAILED|REQUIRE|with expansion|^  [0-9-]|Failed|tests passed" $W/test.log | head -40; exit $rc
