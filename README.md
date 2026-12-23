# E5WindowFix for Brigade E5: New Jagged Union

A small fix for the Steam version 1.13 of the game.

- **Screen:** full screen or a window on any monitor, at any resolution, 1920x1080 included.
- **Mouse:** clicks land in the right place wherever the window is.
- **Speed on Apple Silicon Macs** (Wine, Whisky, CrossOver): on an M1 Max at 1920x1080 the start of the game went from 3-4 FPS to about 20, up to 30 at times. Simpler places run at 50-70. The menu runs at 120 FPS even without the fix, so do not judge by it.

`E5.exe` is not modified, everything happens in memory at start-up.

## Install

1. Download `E5WindowFix-1.0.zip` from the [latest release](https://github.com/mrLob/brigade-e5-fix/releases/latest).
2. In Steam: the game > Manage > Browse local files.
3. Rename `binkw32.dll` to `binkw32_orig.dll`. The game will not start without this step.
4. Copy `binkw32.dll` and `E5WindowFix.ini` from the archive into the game folder.
5. Start the game as usual. Settings are in `E5WindowFix.ini`.

Uninstalling, settings and troubleshooting are described in [README.txt](release/README.txt) in English, Russian, Polish and Ukrainian.

## How it works

The library is loaded by the game as `binkw32.dll` and passes all video calls on to the original one.

- Window, monitor and mouse calls of the game are translated, so the window can be anywhere and larger than the picture.
- The game computes with x87 instructions, which Rosetta runs very slowly. 661 functions of the game are translated to SSE2 in memory (`src/x87jit.h`). This is on by default only on Apple Silicon.
- Sprites are drawn in one call instead of one call each.

## Build

With [Zig](https://ziglang.org): `sh src/build.sh`. How the translated functions were checked is described in [test/README.txt](test/README.txt).

## Tested

MacBook Pro M1 Max, macOS 27, Whisky (Wine 11.19), 1920x1080 in full screen on a second monitor.

Not tested: window mode, other resolutions, Windows, Linux, Steam Deck, other editions of the game. With an unknown `E5.exe` the fix changes nothing. Antivirus software may complain about an unsigned DLL that changes a game in memory.

This is an unofficial fan-made fix. It contains no files of the game.

---

# E5WindowFix для Brigade E5: New Jagged Union

Небольшой фикс для Steam-версии 1.13: игра на весь экран или в окне на любом мониторе, правильная мышь и в разы больше FPS на Mac с Apple Silicon (на M1 Max в начале игры было 3-4 FPS, стало около 20, местами до 30). Файл `E5.exe` не меняется.

1. Скачай `E5WindowFix-1.0.zip` из [последнего релиза](https://github.com/mrLob/brigade-e5-fix/releases/latest).
2. В Steam: игра > Управление > Просмотреть локальные файлы.
3. Переименуй `binkw32.dll` в `binkw32_orig.dll`. Без этого шага игра не запустится.
4. Скопируй в папку игры `binkw32.dll` и `E5WindowFix.ini` из архива.
5. Запусти игру как обычно.

Настройки, удаление и решение проблем: [README.txt](release/README.txt) на русском, английском, польском и украинском.

## License

[MIT](LICENSE)
