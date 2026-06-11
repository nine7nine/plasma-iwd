#!/usr/bin/env bash
# Build the backend with ASan+UBSan, exercise it against live iwd, and report any
# leak whose stack touches THIS codebase (fontconfig/QML-host leaks are ignored).
# Requires a running iwd and a wireless device.
set -euo pipefail

here="$(cd "$(dirname "$0")/.." && pwd)"
prefix=/tmp/iwd-asan
log=$(mktemp)

cmake -S "$here" -B "$here/build-asan" -DENABLE_ASAN=ON -DCMAKE_BUILD_TYPE=Debug >/dev/null
cmake --build "$here/build-asan" -j"$(nproc)" >/dev/null
cmake --install "$here/build-asan" --prefix "$prefix" >/dev/null

# The QML install dir varies by distro (lib/qml vs lib/qt6/qml) — locate the
# plugin and derive the import root from it.
qmlroot="$(dirname "$(find "$prefix" -name libiwdbackend.so)" | sed 's#/io/github/iwd/backend##')"

LD_PRELOAD="$(gcc -print-file-name=libasan.so)" \
ASAN_OPTIONS="detect_leaks=1:verify_asan_link_order=0:fast_unwind_on_malloc=0" \
UBSAN_OPTIONS="print_stacktrace=1" \
QT_ASSUME_STDERR_HAS_CONSOLE=1 QT_QPA_PLATFORM=offscreen \
  timeout 30 qml6 -I "$qmlroot" "$here/test/harness.qml" >"$log" 2>&1 || true

echo "--- backend output ---"
grep -E '^qml: ' "$log" || true

echo "--- hard errors (UAF / overflow / UB) ---"
if grep -qiE 'heap-use-after-free|heap-buffer-overflow|runtime error:|SEGV|double-free' "$log"; then
    grep -iE 'heap-use-after-free|heap-buffer-overflow|runtime error:|SEGV|double-free' "$log"
    echo "FAIL: sanitizer found a hard error"; exit 1
fi
echo "none"

echo "--- leaks attributable to this codebase ---"
if grep -qiE 'iwdbackend\.so|plasma-iwd/plugin|ObjectManager|IwdManager|IwdStation|NetworkModel|IwdDevice' "$log"; then
    grep -nE 'iwdbackend\.so|plasma-iwd/plugin|ObjectManager|IwdManager|IwdStation|NetworkModel|IwdDevice' "$log"
    echo "FAIL: a leak references our code"; exit 1
fi
echo "none — clean"
rm -f "$log"
