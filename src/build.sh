#!/bin/sh
# Builds binkw32.dll with Zig (https://ziglang.org). No C runtime is linked.
set -e
cd "$(dirname "$0")"
LIB=$(zig env | sed -nE 's/.*lib_dir"? ?[:=] ?"([^"]+)".*/\1/p')
zig cc -target x86-windows-gnu -shared -nostdlib -isystem "$LIB/libc/include/any-windows-any" -O2 -s \
  -fno-builtin -fno-stack-protector -Wall -Wextra -Wno-pointer-to-int-cast \
  $E5DEFS E5WindowFix.c binkw32.def -o binkw32.dll -Wl,-e,DllMain -lkernel32 -luser32 -lgdi32
rm -f binkw32.lib binkw32.pdb
