How the speed-up was checked (needs your own copy of E5.exe; nothing of the game is included)

1. xcrun objdump -d --x86-asm-syntax=intel --no-show-raw-insn --start-address=0x401000 --stop-address=0x6ed000 E5.exe > e5.asm
2. cand.py lists the functions that use x87 (paths at the end of the file expect <folder>/e5.asm and <folder>/jt/).
3. jt.c + ld.c build the bench: ld.c is a small loader at 0x400000, jt.c maps the code of E5.exe there and runs every
   function twice on the same random data, original and translated, then compares memory, registers and the x87 result.
   zig cc -target x86-windows-gnu -shared -O1 -fno-sanitize=all -Wl,--image-base=0x30000000 jt.c -o jt.dll
   zig cc -target x86-windows-gnu -O1 -Wl,--image-base=0x400000 -Wl,--no-dynamicbase ld.c -o jt.exe
4. drive.py <list> <workers> <runs> runs it in parallel and skips functions that hang. JTSELF=1 compares the original
   with itself: what differs there is noise of the bench.

Known differences: numbers below 1e-38 or beyond 3e38 (x87 keeps a wider range), and texture conversion, where the game
switches x87 to truncation and a colour channel can differ by 1/255.
