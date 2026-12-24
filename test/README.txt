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

Added in 1.1

cand.py follows the disassembly, which loses its place after a data table inside the code, so it missed 24 functions that
use x87. One of them, the ray and triangle test at 564200, matters for speed and was added to src/list-release.txt by hand.

ray.c compares that function, original and translated, on about 490,000 rays per run. Build it as jt.dll, put it with jt.exe
(from ld.c, see above) and E5.exe in one folder and start "jt.exe <seed>"; the result is in ray-<number>.txt.
   zig cc -target x86-windows-gnu -shared -O1 -fno-sanitize=all -fno-omit-frame-pointer -Wl,--image-base=0x30000000 ray.c -o jt.dll

pictures.c draws the same random frames twice, the usual way and with "drawing without waiting", and compares the pictures.
It does not need the game. Start "pictures.exe <seed> <frames>"; eq-<seed>.txt must end with SAME. Built with
-DFRAMELAG=0, which breaks the rotation of buffers on purpose, it must say DIFFERENT.
   zig cc -target x86-windows-gnu -O2 -DDllMain=NotMain pictures.c -o pictures.exe -ld3d8 -lgdi32 -luser32
