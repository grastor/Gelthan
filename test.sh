#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
[[ -f build/imports.h ]] || python3 build.py Gelthan.exe
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
gcc -O0 -fshort-wchar -fno-builtin -I build test_native.c -o "$tmp/native-test"
"$tmp/native-test"
echo 'PASS: native movement, sound, tabs, drafts, replies, idle/bored at 120 s, closed chat, late response, parallel work'
node plugin/test.mjs
node plugin/test_chat.mjs
node plugin/test_multisession.mjs
node plugin/test_startup.mjs
bash -n install.sh
echo 'PASS: installer syntax'
