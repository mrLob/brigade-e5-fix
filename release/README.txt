E5WindowFix для Brigade E5: New Jagged Union (Steam, версия 1.13)
=================================================================

Что делает
- Окно или весь экран на любом мониторе, любое разрешение, в том числе 1920x1080.
- Мышь работает правильно, где бы ни стояло окно (без фикса клики уезжают).
- На Mac с Apple Silicon (Wine, Whisky, CrossOver) сцены идут в разы быстрее:
  на M1 Max (1920x1080) начало игры, где много зелени, ускорилось с 3-4 до примерно 20 FPS уже в 1.0,
  а версия 1.1 ещё в 1,5-2 раза быстрее в городах: было 21-27 FPS, стало 37-52 в похожих местах.
  В самых тяжёлых видах пока 17-23 FPS.
Файл E5.exe не меняется, всё делается в памяти при запуске.

Установка
1. Steam: игра > Управление > Просмотреть локальные файлы.
2. Переименуй binkw32.dll в binkw32_orig.dll. Это обязательно: без него игра не запустится.
3. Скопируй в папку игры binkw32.dll и E5WindowFix.ini из архива.
4. При желании поправь E5WindowFix.ini (монитор, размер, режим) и запусти игру как обычно.

Обновление с 1.0
Закрой игру и замени в папке игры только binkw32.dll. Файл binkw32_orig.dll не трогай
и ничего не переименовывай. Старый E5WindowFix.ini подходит.

Удаление
Удали binkw32.dll, E5WindowFix.ini и E5WindowFix.log, переименуй binkw32_orig.dll обратно
в binkw32.dll. Фикс выключает в настройках игры полный экран: верни его там же.
Если что-то потерялось: Steam > Свойства > Установленные файлы > Проверить целостность.

Если что-то не так
- Пропали или мигают объекты: FastDraw=0 в E5WindowFix.ini.
- Не помогло или странно ведут себя персонажи: FastMath=0.
- Проблемы с окном: Mode=off.
- Mac: игра не видит второй монитор, если подключить его после запуска Steam. Перезапусти Steam.
- Счётчик FPS одной строкой внизу экрана: ShowFps=1.
- Подробности запуска пишутся в E5WindowFix.log рядом с игрой.
- Антивирус может насторожиться: это неподписанная DLL, которая меняет игру в памяти.
  Исходный код приложен, библиотеку можно собрать самому (src/build.sh).

Проверено: MacBook Pro M1 Max, macOS 27, Whisky (Wine 11.19), Steam-версия игры.
  Режим: 1920x1080 на весь экран на втором мониторе.
НЕ проверено: оконный режим, другие разрешения, Windows, Linux, Steam Deck, другие издания
игры. На незнакомой версии E5.exe фикс ничего не меняет.


E5WindowFix for Brigade E5: New Jagged Union (Steam, version 1.13)
==================================================================

What it does
- Window or full screen on any monitor at any resolution, 1920x1080 included.
- The mouse works wherever the window is (without the fix clicks land in the wrong place).
- On Apple Silicon Macs (Wine, Whisky, CrossOver) scenes run several times faster:
  on an M1 Max (1920x1080) version 1.0 took the start of the game, full of plants, from 3-4 FPS to about 20,
  and version 1.1 is another 1.5-2 times faster in towns: 21-27 FPS became 37-52 in similar places.
  The heaviest views still run at 17-23 FPS.
E5.exe is not modified, everything happens in memory at start-up.

Install
1. Steam: the game > Manage > Browse local files.
2. Rename binkw32.dll to binkw32_orig.dll. Do not skip this: the game will not start without it.
3. Copy binkw32.dll and E5WindowFix.ini from the archive into the game folder.
4. Edit E5WindowFix.ini if you like (monitor, size, mode) and start the game as usual.

Updating from 1.0
Close the game and replace only binkw32.dll in the game folder. Leave binkw32_orig.dll alone
and do not rename anything. The old E5WindowFix.ini still works.

Uninstall
Delete binkw32.dll, E5WindowFix.ini and E5WindowFix.log and rename binkw32_orig.dll back to
binkw32.dll. The fix turns full screen off in the game's settings: turn it on again there.
If a file is lost: Steam > Properties > Installed Files > Verify integrity.

If something is wrong
- Objects vanish or flicker: FastDraw=0 in E5WindowFix.ini.
- That does not help, or characters behave oddly: FastMath=0.
- Trouble with the window: Mode=off.
- Mac: the game does not see a monitor connected after Steam was started. Restart Steam.
- Frame counter, one line at the bottom of the screen: ShowFps=1.
- E5WindowFix.log next to the game tells what happened at start-up.
- Antivirus software may complain: this is an unsigned DLL that changes the game in memory.
  The source code is included and you can build it yourself (src/build.sh).

Tested: MacBook Pro M1 Max, macOS 27, Whisky (Wine 11.19), Steam version of the game.
  Mode: 1920x1080 in full screen on a second monitor.
NOT tested: window mode, other resolutions, Windows, Linux, Steam Deck, other editions.
With an unknown E5.exe the fix changes nothing.


E5WindowFix do gry Brigade E5: New Jagged Union (Steam, wersja 1.13)
====================================================================

Co robi
- Okno lub pełny ekran na dowolnym monitorze, dowolna rozdzielczość, także 1920x1080.
- Mysz działa poprawnie niezależnie od położenia okna (bez poprawki kliknięcia trafiają obok).
- Na Macach z Apple Silicon (Wine, Whisky, CrossOver) sceny działają kilka razy szybciej:
  na M1 Max (1920x1080) wersja 1.0 przyspieszyła początek gry, gdzie jest dużo roślinności, z 3-4 do około 20 FPS,
  a wersja 1.1 jest w miastach jeszcze 1,5-2 razy szybsza: było 21-27 FPS, jest 37-52 w podobnych miejscach.
  W najcięższych widokach nadal jest 17-23 FPS.
Plik E5.exe nie jest zmieniany, wszystko dzieje się w pamięci podczas uruchamiania.

Instalacja
1. Steam: gra > Zarządzaj > Przeglądaj pliki lokalne.
2. Zmień nazwę binkw32.dll na binkw32_orig.dll. To konieczne: bez tego gra się nie uruchomi.
3. Skopiuj do folderu gry binkw32.dll i E5WindowFix.ini z archiwum.
4. W razie potrzeby zmień E5WindowFix.ini (monitor, rozmiar, tryb) i uruchom grę jak zwykle.

Aktualizacja z 1.0
Zamknij grę i podmień w jej folderze tylko binkw32.dll. Pliku binkw32_orig.dll nie ruszaj
i niczego nie zmieniaj w nazwach. Stary E5WindowFix.ini nadal pasuje.

Usuwanie
Usuń binkw32.dll, E5WindowFix.ini i E5WindowFix.log, a potem zmień nazwę binkw32_orig.dll
z powrotem na binkw32.dll. Poprawka wyłącza pełny ekran w ustawieniach gry: włącz go tam ponownie.
Jeśli brakuje pliku: Steam > Właściwości > Zainstalowane pliki > Sprawdź spójność plików gry.

Jeśli coś nie działa
- Obiekty znikają albo migają: FastDraw=0 w E5WindowFix.ini.
- To nie pomaga albo postacie dziwnie się zachowują: FastMath=0.
- Problemy z oknem: Mode=off.
- Mac: gra nie widzi monitora podłączonego po uruchomieniu Steam. Uruchom Steam ponownie.
- Licznik FPS w jednej linii na dole ekranu: ShowFps=1.
- Przebieg uruchamiania zapisuje się w E5WindowFix.log obok gry.
- Antywirus może ostrzegać: to niepodpisana biblioteka DLL, która zmienia grę w pamięci.
  Kod źródłowy jest dołączony, bibliotekę można zbudować samemu (src/build.sh).

Sprawdzono: MacBook Pro M1 Max, macOS 27, Whisky (Wine 11.19), wersja gry ze Steam.
  Tryb: 1920x1080 na pełnym ekranie na drugim monitorze.
NIE sprawdzono: trybu okna, innych rozdzielczości, Windows, Linuksa, Steam Decka, innych wydań
gry. Przy nieznanej wersji E5.exe poprawka niczego nie zmienia.


E5WindowFix для Brigade E5: New Jagged Union (Steam, версія 1.13)
=================================================================

Що робить
- Вікно або весь екран на будь-якому моніторі, будь-яка роздільна здатність, зокрема 1920x1080.
- Миша працює правильно, де б не стояло вікно (без фікса кліки зміщуються).
- На Mac з Apple Silicon (Wine, Whisky, CrossOver) сцени йдуть у рази швидше:
  на M1 Max (1920x1080) версія 1.0 прискорила початок гри, де багато зелені, з 3-4 до приблизно 20 FPS,
  а версія 1.1 у містах ще в 1,5-2 рази швидша: було 21-27 FPS, стало 37-52 у схожих місцях.
  У найважчих видах поки що 17-23 FPS.
Файл E5.exe не змінюється, усе робиться в пам'яті під час запуску.

Встановлення
1. Steam: гра > Управління > Переглянути локальні файли.
2. Перейменуй binkw32.dll на binkw32_orig.dll. Це обов'язково: без цього гра не запуститься.
3. Скопіюй у теку гри binkw32.dll та E5WindowFix.ini з архіву.
4. За бажання зміни E5WindowFix.ini (монітор, розмір, режим) і запусти гру як завжди.

Оновлення з 1.0
Закрий гру й заміни в її теці тільки binkw32.dll. Файл binkw32_orig.dll не чіпай
і нічого не перейменовуй. Старий E5WindowFix.ini підходить.

Видалення
Видали binkw32.dll, E5WindowFix.ini та E5WindowFix.log, перейменуй binkw32_orig.dll назад
на binkw32.dll. Фікс вимикає в налаштуваннях гри повний екран: увімкни його там само.
Якщо якогось файлу бракує: Steam > Властивості > Встановлені файли > Перевірка цілісності файлів гри.

Якщо щось не так
- Зникли або блимають об'єкти: FastDraw=0 в E5WindowFix.ini.
- Не допомогло або дивно поводяться персонажі: FastMath=0.
- Проблеми з вікном: Mode=off.
- Mac: гра не бачить монітор, підключений після запуску Steam. Перезапусти Steam.
- Лічильник FPS одним рядком унизу екрана: ShowFps=1.
- Подробиці запуску пишуться в E5WindowFix.log поруч із грою.
- Антивірус може насторожитися: це непідписана DLL, яка змінює гру в пам'яті.
  Вихідний код додано, бібліотеку можна зібрати самостійно (src/build.sh).

Перевірено: MacBook Pro M1 Max, macOS 27, Whisky (Wine 11.19), Steam-версія гри.
  Режим: 1920x1080 на весь екран на другому моніторі.
НЕ перевірено: віконний режим, інша роздільна здатність, Windows, Linux, Steam Deck, інші
видання гри. На незнайомій версії E5.exe фікс нічого не змінює.
