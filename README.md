# E5WindowFix for Brigade E5: New Jagged Union

A small fix for the Steam version 1.13 of the game.

- **Screen:** full screen or a window on any monitor, at any resolution, 1920x1080 included.
- **Mouse:** clicks land in the right place wherever the window is.
- **Speed on Apple Silicon Macs** (Wine, Whisky, CrossOver): on an M1 Max at 1920x1080 version 1.0 took the start of the game from 3-4 FPS to about 20. Version 1.1 is another 1.5-2 times faster in towns: 21-27 FPS became 37-52 in similar places. The heaviest views still run at 17-23. The menu runs at 120 FPS even without the fix, so do not judge by it.

`E5.exe` is not modified, everything happens in memory at start-up.

## Install

1. Download `E5WindowFix-1.1.zip` from the [latest release](https://github.com/mrLob/brigade-e5-fix/releases/latest).
2. In Steam: the game > Manage > Browse local files.
3. Rename `binkw32.dll` to `binkw32_orig.dll`. The game will not start without this step.
4. Copy `binkw32.dll` and `E5WindowFix.ini` from the archive into the game folder.
5. Start the game as usual. Settings are in `E5WindowFix.ini`.

**Updating from 1.0:** close the game and replace only `binkw32.dll`. Leave `binkw32_orig.dll` alone and do not rename anything.

Uninstalling, settings and troubleshooting are described in [README.txt](release/README.txt) in English, Russian, Polish and Ukrainian.

## How it works

The library is loaded by the game as `binkw32.dll` and passes all video calls on to the original one.

- Window, monitor and mouse calls of the game are translated, so the window can be anywhere and larger than the picture.
- The game computes with x87 instructions, which Rosetta runs very slowly. 662 functions of the game are translated to SSE2 in memory (`src/x87jit.h`). In towns one of them, the test of a ray against a triangle, took half of the main thread's time.
- Sprites are drawn in one call instead of one call each.
- Under Wine on a Mac the game and Wine's drawing thread used to take turns, because every write to a vertex buffer waited for the drawing. Buffers are now used in rotation, so both threads work at the same time.
- Wine's check for OpenGL errors after every call is switched off.

All of these speed-ups are on by default only on Apple Silicon. `FastDraw=0` and `FastMath=0` in `E5WindowFix.ini` turn them off.

## Build

With [Zig](https://ziglang.org): `sh src/build.sh`. How the speed-ups were checked is described in [test/README.txt](test/README.txt).

## Tested

MacBook Pro M1 Max, macOS 27, Whisky (Wine 11.19), 1920x1080 in full screen on a second monitor.

Not tested: window mode, other resolutions, Windows, Linux, Steam Deck, other editions of the game. With an unknown `E5.exe` the fix changes nothing. Antivirus software may complain about an unsigned DLL that changes a game in memory.

This is an unofficial fan-made fix. It contains no files of the game.

---

# E5WindowFix для Brigade E5: New Jagged Union

Небольшой фикс для Steam-версии 1.13: игра на весь экран или в окне на любом мониторе, правильная мышь и в разы больше FPS на Mac с Apple Silicon (на M1 Max начало игры ускорилось с 3-4 до примерно 20 FPS, а города в версии 1.1 с 21-27 до 37-52). Файл `E5.exe` не меняется.

1. Скачай `E5WindowFix-1.1.zip` из [последнего релиза](https://github.com/mrLob/brigade-e5-fix/releases/latest).
2. В Steam: игра > Управление > Просмотреть локальные файлы.
3. Переименуй `binkw32.dll` в `binkw32_orig.dll`. Без этого шага игра не запустится.
4. Скопируй в папку игры `binkw32.dll` и `E5WindowFix.ini` из архива.
5. Запусти игру как обычно.

**Обновление с 1.0:** закрой игру и замени только `binkw32.dll`. Файл `binkw32_orig.dll` не трогай и ничего не переименовывай.

Настройки, удаление и решение проблем: [README.txt](release/README.txt) на русском, английском, польском и украинском.

## License

[MIT](LICENSE)
