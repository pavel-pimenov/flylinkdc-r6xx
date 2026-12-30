## 2026-12-30 (4) — Linux/POSIX: единая проверка границы пути в ShareManager
- [x] `client/Util.h`: добавлен helper `Util::isPathSeparator()` / `Util::isPathInside(path, prefix)` — case-insensitive проверка "тот же путь или внутри каталога" с границей по `/`/`\`/`PATH_SEPARATOR` (поддержка корня без завершающего разделителя).
- [x] `client/ShareManager.cpp`: `destinationShared()`, `isShareFolder()`, `addExcludeFolder()`, `removeExcludeFolder()` переведены на `Util::isPathInside()`; закрыт ложный match префикса (`share2` внутри `share`) и унифицирована обработка исключений share на POSIX/Windows.
- [x] Проверка: `cmake --build build-wx -j4` (`flylinkdc_core`, `flylinkdc_wx`, `flylinkdc_wx_core`) — PASS; `build-wx/flyhttp_test` — ALL TESTS PASSED; отдельный smoke-test `Util::isPathInside` (POSIX/Windows-смешанные разделители, case-insensitive, no-trailing-sep) — PASS.
- [ ] Дальше: smoke-запуск `flylinkdc_wx_core` на Linux (GUI/настройки/шары), аудит wx UI путей и оставшихся мест с сырой склейкой/сравнением путей без boundary-check.

## 2026-12-30 (3) — Linux/POSIX: регистронезависимые wildcard-паттерны File/FileFindIter
- [x] `client/File.cpp` (POSIX): `flyPatternMatch()` использует `FNM_CASEFOLD`, чтобы `File::findFiles()` и `FileFindIter` вели себя как Windows-шаблоны (`*.xml*`, `*.XML`, `*.log`) при сканировании шары/списков файлов/логов.
- [x] Проверка: `cmake --build build-wx -j4` — PASS; `build-wx/flyhttp_test` — ALL TESTS PASSED; отдельный POSIX-тест `File::findFiles`/`FileFindIter` с `Mix.XML`, `list.xml.bz2`, `*.*`, `*.XML` — PASS.
- [ ] Дальше: smoke-запуск `flylinkdc_wx_core` на Linux, аудит wx UI-путей/настроек и протокольных `\\` в DirectoryListing.

## 2026-12-30 (2) — Linux/POSIX: границы путей в ShareManager::isShareFolder
- [x] `client/ShareManager.cpp`: `isShareFolder()` и `destinationShared()` на POSIX/Windows корректно распознают подпапки/корни и исключения, даже если корень share хранится без завершающего разделителя (проверка границы по `/`/`\`/`PATH_SEPARATOR`).
- [x] Сборка `cmake --build build-wx -j4` (`flylinkdc_core` + `flylinkdc_wx` + `flylinkdc_wx_core`) — PASS; `build-wx/flyhttp_test` — ALL TESTS PASSED.
- [ ] Дальше: аудит остальных POSIX-проблем (DirectoryListing protocol `\` vs local paths, ShareManager/Queue path boundary cases, smoke `flylinkdc_wx_core` на Linux).

## 2026-12-30 (1) — Linux/POSIX: безопасная склейка пути торрента
- [x] `client/DownloadManager.cpp`: `get_torrent_name()` собирает путь как `save_path + PATH_SEPARATOR_STR + name` с проверкой пустого `save_path` и наличия завершающего разделителя (защита от склейки `dir` + `name` на POSIX/Windows).
- [x] Сборка `cmake --build build-wx -j4` (`flylinkdc_core` + `flylinkdc_wx` + `flylinkdc_wx_core`) — PASS; `build-wx/flyhttp_test` — ALL TESTS PASSED.
- [ ] Дальше: аудит остальных POSIX-проблем (локальные пути в Queue/Share/DirectoryListing протокольные `\`, `File::isAbsolute`/Win32-предположения в core, wx UI пути/настройки), smoke-запуск `flylinkdc_wx_core` на Linux.

## 2026-12-29 (10) — wxWidgets: Queue/Finished/Transfers/Users/PM подключены к ядруру
- [x] `windows/wxQueueFrame.*`: реальная очередь `QueueManager` (`LockFileQueueShared`, `QueueManagerListener` + `CallAfter`), фильтр, remove/remove all, pause/resume/auto priority, колонки size/status/users/TTH.
- [x] `windows/wxFinishedFrame.*`: реальные списки `FinishedManager` (DL/UL, `lockList`/`removeItem`/`removeAll`, фильтр, `FinishedManagerListener`).
- [x] `windows/wxTransfersPane.*`: снимки активных передач из `DownloadManagerListener::Tick`/`UploadManagerListener::Tick` (`TransferData`: пользователь/хаб/статус/скорость/размер/путь), сводка скоростей.
- [x] `windows/wxUsersFrame.*`: избранные пользователи `FavoriteManager` (`LockInstanceUsers`, toggle auto-grant slot, remove, фильтр, `FavoriteManagerListener`).
- [x] `windows/wxPMFrame.*` + `wxHubFrame.*` + `wxMainFrame.*`: отправка PM через `ClientManager::privateMessage`, входящие приватные `ChatMessage` открывают/переиспользуют вкладку PM.
- [x] Сборка `ninja -C build-wx -j8` (macOS, core+wx) — PASS; UI-only `clang++ -fsyntax-only` для изменённых `windows/wx*.cpp` — PASS.
- [ ] Дальше: ADL Search / Public Hubs / Waiting Users / реальный Settings, проверка Windows MSVC `flylinkdc_wx_core.vcxproj`.

## 2026-12-29 (9) — wxWidgets: подключение избранных хабов, логов и статуса ядра к wx UI
- [x] `client/LogManager.h/.cpp`: POSIX-хук `setStatusSpeaker()` (атомарный указатель на функцию) для доставки сообщений ядра в wx-панель логов; Windows-ветка не изменена.
- [x] `client/Util.cpp`: macOS `_NSGetExecutablePath` в `Util::getModuleFileName()` (вместо `/proc/self/exe`) — исправляет путь `Settings/` и создаёт каталог рядом с исполняемым файлом.
- [x] `windows/wxFavHubsFrame.*`: реальные данные `FavoriteManager` (загрузка, добавление/редактирование/удаление, авто-коннект, подключение в новую вкладку `wxHubFrame`, обновление по `FavoriteManagerListener`).
- [x] `windows/wxMainFrame.*`: панель логов из ядра, статус-бар со скоростями/слотами/шарой/хабами, `onRefreshShare` → `ShareManager::refresh_share`, быстрый поиск с автозапуском, авто-коннект избранных хабов.
- [x] `windows/wxSearchFrame.cpp`: безопасная склейка каталога загрузки с именем файла (`AppendPathSeparator`), публичный `search()` для быстрого поиска.
- [x] `windows/wxHubFrame.cpp`: фильтр пользователей в списке онлайна, `getOnlineCount()` для статус-бара.
- [x] Сборка `flylinkdc_core` + `flylinkdc_wx_core` (macOS, Ninja), проверка UI-only ветки без `FLYLINKDC_WITH_CORE`, смоук-запуск; запись в HISTORY.md.
- [ ] Дальше: перенести оставшиеся WTL-окна (Queue / Finished / Users / ADL / Public Hubs / Transfers / Settings / PM), проверить Windows MSVC-сборку `flylinkdc_wx_core.vcxproj`.

## 2026-12-29 (3) — Linux/POSIX: Socket wait/waitConnected на poll()
- [x] `client/Socket.cpp`: POSIX `Socket::wait()`/`waitConnected()` через `poll()` вместо `select()`/`FD_SET`, без лимита `FD_SETSIZE`; таймаут/`EINTR`/невалидный fd, `POLLHUP|POLLERR|POLLNVAL`, проверка `SO_ERROR` и закрытие сокета при ошибке connect.
- [x] Windows-ветка `select()` оставлена без изменений.
- [x] Сборка `ninja -C build-wx -j4`, `flyhttp_test`, POSIX socket loopback test (в т.ч. fd >= 1100, timeout, read/write, EOF, refused connect), smoke `flylinkdc_wx_core` — PASS.
- [ ] Дальше: аудит оставшихся Windows-путей/разделителей в POSIX-ветках (очередь/share/download/list), проверить `Socket::resolve`/`ServerSocket` и пути/переводы строк в wx UI.

## 2026-12-29 (2) — Linux/POSIX: пути настроек, логов, загрузок
- [x] `client/File.cpp` POSIX `ensureDirectory`: родительские каталоги до последнего разделителя, без создания каталога с именем файла (чинит `Logs/System.log`, нулевые загрузки, сертификаты).
- [x] `client/Util.cpp`: создание `Settings/` перед проверкой записи; POSIX fallback в `~/.config/FlylinkDC++/` при любом I/O-отказе (не только Windows error 5); `migrate`/`BackupSettings` через `PATH_SEPARATOR_STR`.
- [x] `client/SettingsManager.cpp`: шаблоны логов по умолчанию через `PATH_SEPARATOR_STR`, миграция PM-шаблона для обоих разделителей, `%[targetdir]` без привязки к `\`.
- [x] `client/QueueItem.cpp`: `targetdrive` только Windows-логика, на POSIX `/`.
- [x] Сборка и проверка: `ninja -C build-wx -j4`, `flyhttp_test` PASS, smoke из read-only каталога создал `~/.config/FlylinkDC++/Logs/System.log` как файл.
- [ ] Дальше: POSIX `Socket::wait/waitConnected` через `poll()` (обойти `FD_SETSIZE`), проверка loopback-соединения; аудит путей share/download.
# TODO






## 2026-12-29 (8) — Linux/POSIX: путь скачивания листинга
- [x] `client/DirectoryListing.cpp`: `download()` нормализует локальный целевой каталог через `AppendPathSeparator()` перед добавлением имени подкаталога (защита от склейки пути).
- [x] Сборка `ninja -C build-wx -j4`, `flyhttp_test` — PASS.
- [ ] Дальше: аудит оставшихся POSIX-проблем (локальные пути в Queue/Share/Download, CWD-зависимые относительные пути, wx UI пути).
## 2026-12-29 (7) — Linux/POSIX: безопасная склейка каталога загрузки
- [x] `client/QueueManager.cpp`: при сборке цели загрузки из `FavoriteManager::getDownloadDirectory()` добавляет разделитель пути перед именем файла (защита от склейки `Downloads` + `file`).
- [x] Сборка `ninja -C build-wx -j4`, `flyhttp_test` — PASS.
- [ ] Дальше: аудит оставшихся POSIX-проблем (локальные пути в Queue/Share/Download, Util/validateFileName для путей, обработка ошибок/errno, wx UI пути).
## 2026-12-29 (6) — Linux/POSIX: findFiles путь+имя
- [x] `client/File.cpp` (POSIX): `findFiles()` добавляет разделитель между базовым путём и именем файла при `append_path=true` (защита от склейки `dir` + `file`).
- [x] Сборка `ninja -C build-wx -j4`, `flyhttp_test` — PASS.
- [ ] Дальше: аудит оставшихся POSIX-проблем (локальные пути в Queue/Share/Download, Util/validateFileName для путей, обработка ошибок/errno, wx UI пути).
## 2026-12-29 (5) — Linux/POSIX: совместимость путей логов
- [x] `client/LogManager.cpp`: на POSIX перед `validateFileName()` нормализует `\` -> `/` в пути лога, чтобы старые Windows-настройки не превращались в плоское имя файла.
- [x] Сборка `ninja -C build-wx -j4`, `flyhttp_test` — PASS.
- [ ] Дальше: аудит оставшихся POSIX-проблем (локальные пути в Queue/Share/Download, Util/validateFileName для путей, обработка ошибок/errno, wx UI пути).
## 2026-12-29 (4) — Linux/POSIX: протокольные пути SearchResult, ShareManager, логи/настройки
- [x] `client/SearchResult.cpp`: `getFilePath()/getFileName()` парсят протокольный путь по `\\` (а не по локальному `PATH_SEPARATOR`), корректно для NMDC/ADC путей на Linux; `getFilePath()` сохраняет прежнюю семантику для директорий.
- [x] `client/QueueManager.cpp`: авто-матч partial list использует `p_sr->getFilePath()` (без локального split протокольной строки).
- [x] `client/SettingsManager.cpp`: дефолт `INT_PREVIEW_CLIENT_PATH` под Windows сохранён, на POSIX — `smplayer`.
- [x] `client/LogManager.cpp`: retry создания каталога лога на POSIX проверяет `ENOENT/ENOTDIR` (а не только Windows code 3).
- [x] `client/DownloadManager.cpp`: debug-лог торрент-статуса собирает путь через `PATH_SEPARATOR_STR`.
- [x] `client/Util.h`: `getFileExtWithoutDot/getFileDoubleExtWithoutDot` (string) отклоняют точку в компоненте каталога, как wstring-варианты.
- [x] `client/ShareManager.cpp`: `addDirectory/removeDirectory` нормализуют путь через `AppendPathSeparator` (корректный поиск/добавление без завершающего `/` на POSIX; сравнения в addDirectory по нормализованному пути).
- [x] Сборка `ninja -C build-wx -j4`, `flyhttp_test`, smoke `flylinkdc_wx_core` (`--help`, 8с под `DISPLAY=:1`) — PASS.
- [ ] Дальше: аудит оставшихся POSIX-проблем (локальные пути в Queue/Share/Download, Util::getFileExt для имён с `\` на Linux, обработка ошибок/errno, wx UI пути).
## 2026-12-29 — Linux/POSIX раунд: File/FileFindIter, сокеты, пути
- [x] `client/File.cpp` POSIX: `FileFindIter` (exact-path + wildcard через `fnmatch` + trailing `/` листинг, `lstat`/`stat`, hidden/link/dir/size/time), `findFiles`/`deleteFiles`/`calcFilesSize` (glob, `*.*`, каталоги с `/`, symlink), `read()` seek 0, `getTimeStamp`/`setTimeStamp` (Unix seconds + `utimensat`), `init` режимы OPEN/CREATE/TRUNCATE, `renameFile` fallback copy+delete, `isExist`/`getSize`/`isAbsolute`.
- [x] `client/CFlylinkDBManager.cpp`: `prepare_scan_folder` POSIX передаёт `<dir>/*` в `FileFindIter`.
- [x] `client/ShareManager.cpp`: `isShareFolder` использует `PATH_SEPARATOR`.
- [x] `client/DownloadManager.cpp`: `get_torrent_name` использует `PATH_SEPARATOR`.
- [x] `client/Socket.cpp/.h`: POSIX timeouts как `timeval`; `WSAEINPROGRESS`.
- [x] Сборка `ninja -C build-wx -j4` успешна (все цели), `flyhttp_test` PASS, временный POSIX File-тест PASS, smoke `flylinkdc_wx_core` 8 с без падений.
- [ ] Дальше: аудит оставшихся Windows-путей/поведения в POSIX-ветках (Util/Queue/Share/DownloadManager), функциональная проверка share-сканирования и загрузок в wx-клиенте.

## 2026-12-28 (продолжение) — OpenSSL 3 + сборка ядра и wx-клиента с ядром на macOS и Linux
- [x] `git push origin wxWidget` — коммит `cf18970e` (Linux-порт + macOS mini + vendored `sockpp/`) на GitHub.
- [x] Порт ядра и wx-клиента с ядром на macOS arm64 (Apple clang, OpenSSL 3):
  - [x] Syntax-probe `client/*.cpp` **82/82 PASS**; `flyServer.cpp`, `AutoUpdatePosix.cpp`, `xmlParser.cpp`, `sqlite3x_*`, `punycode.cpp` PASS; 19 wx-файлов core-клиента (`FLYLINKDC_WITH_CORE`) **19/19 PASS**; 18 остальных `wx*.cpp` без ядра **18/18 PASS**.
  - [x] Исправлены `Util.cpp`, `ShareManager.cpp`, `CFlylinkDBManager.cpp` (POSIX guard'ы, переносимость `chdir`/`getcwd`, `FileFindIter`), `QueueItem.cpp`, `QueueManager.cpp`, `compiler.h` (`LI64_FMT`/`LU64_FMT` для LP64), `CFlyThread.h` (include `w.h`), `XMLParser` (POSIX `xfopen` для wide-путей + `fseeko`/`ftello`), `flyServer.cpp` (Win32 `MediaInfo`/`GetTextResource`/`psapi` под `_WIN32`), `wxFlylinkAppCore.cpp`, `wxHubFrame.h`, `wxSearchFrame.h`, `wxMainFrame.cpp`.
  - [x] Новые переносимые POSIX-файлы: `client/FlyFeatures/AutoUpdatePosix.cpp`, `client/idna/idna_posix.cpp` (IDNA→Punycode через вендорный `punycode.cpp`, без Win32 NLS), `client/webrtc/rtc_base/synchronization/rw_lock_posix.{h,cc}` (pthread_rwlock для `RWLockWrapper`), `leveldb/util/env_posix_test_helper.h` (отсутствующий заголовок leveldb), `zlib-ng/gzread_mangle.h` + `zlib-ng/arch/arm/neon_intrins.h` (недостающие файлы из запиненного апстрима zlib-ng).
  - [x] CMake: общий модуль `cmake/FlylinkPosixCore.cmake` (подключается из корневого `CMakeLists.txt` для APPLE/UNIX и из `wx-linux/CMakeLists.txt`): `flylinkdc_core` (со всеми 81 `client/*.cpp` без `FlyHttp.cpp` + `flyServer` + `sqlite3x` + `xmlParser` + `jsoncpp` + `maxminddb` + `idna_posix` + `rw_lock_posix` + генерируемый `cmake/generate_stringdefs.py` `StringDefs.cpp`), `flyhttp` (httplib 0.72 + `CPPHTTPLIB_OPENSSL_SUPPORT` + OpenSSL 3), статические вендорные `zlib-ng` (zng API + generic arch), `bzip2`, `leveldb` (POSIX), `lua` 5.5, `libtorrent` 2.1.3 (`TORRENT_SSL_PEERS`/`TORRENT_USE_OPENSSL`/`BOOST_ASIO_NO_DEPRECATED`), `boost_thread` (Boost 1.93 из репо).
  - [x] Цели `flylinkdc_wx_core` (wx 3.2 + ядро), `flyhttp`, `flylinkdc_mini`, `flylinkdc_wx_mac_smoke` **собраны и слинкованы на macOS arm64**. Smoke-запуск `flylinkdc_wx_core`: ядро инициализируется и работает стабильно (12 сек без ошибок, штатное завершение по SIGTERM).
- [~] Linux-сборка в Docker (Ubuntu 24.04 arm64, Colima, `g++` + OpenSSL 3 (`libssl-dev`) + wx 3.2):
  - Проверка запущена для целей из `wx-linux/CMakeLists.txt` (`flyhttp_test`, `flylinkdc_wx`, `flylinkdc_wx_core`) и корневого `CMakeLists.txt` (`flylinkdc_wx_core`, `flylinkdc_mini`, `flylinkdc_wx_mac_smoke`).
  - Итог: конфигурация CMake на Linux прошла (g++ 13.3, cmake 3.28, wx 3.2.4, OpenSSL 3.0.13), но сборка прервана OOM: `cc1plus` убит при компиляции `libtorrent/src/session_impl.cpp` на `-j 10` в VM Colima (4 CPU, 7.7 GB RAM, без swap). Это ограничение окружения, не ошибка кода.
  - Что сделать на следующей машине: перезапустить сборку с меньшим параллелизмом (`-j 2`/`-j 1`, можно повторить упавшую цель) или на машине с большим объёмом RAM; после успешной сборки запустить `flyhttp_test`.
- [~] Обновить вендорный OpenSSL до 3 в репозитории (`openssl/` для MSVC, pin OpenSSL 3.5.10 LTS, commit `777d7e2866af4d21e9b1080c696ba5422b953d4f`, конфиг `VC-WIN64A no-asm no-shared no-module no-capieng`):
  - [x] Вендорный OpenSSL 3.5.10 собран на macOS (`libcrypto.a`/`libssl.a` PASS) и сконфигурирован для Win `VC-WIN64A` (сгенерированы конфиг-заголовки и `win-gen` списки `.obj`).
  - [ ] Обновить `openssl/` файлы + `openssl/openssl_2022.vcxproj` (+ `.filters`) по спискам OpenSSL 3.5.10, обновить `vendor-update.py`, `vendor-manifests/openssl.txt`, `vendor-patches/openssl.patch` и сгенерированные заголовки (`opensslconf.h`, `configuration.h`, `bn_conf.h`, `dso_conf.h`, `param_names.h` и пр.). Не включать `OPENSSL_NO_DEPRECATED_3_0`.
  - [ ] (Проверка Windows MSVC на реальной машине не выполнялась — проверяем корректность списков `.c`/`.h` и флагов конфигурации.)

## 2026-12-28 - Сессия: git pull origin/wxWidget (Linux-порт) + совмещение с локальными macOS-правками
- [x] `git pull --ff-only` ветки `wxWidget` (`7b6f1f4a` -> `27786d25`, 7 коммитов с Linux): перед pull локальные незакоммиченные правки сохранены в stash и бэкап-патч, untracked (`sockpp/`, `docs/`, `wxMiniMain.cpp`, `wxMacSmoke.cpp`) не тронуты, после pull возвращены через `git stash pop`.
- [x] Разрешены 5 merge-конфликтов (`HISTORY.md`, `TODO.md`, `client/stdinc.h`, `client/w.h`, `windows/wxFlylinkApp.cpp`):
  - `client/w.h`: единый POSIX-блок вместо двух параллельных (локальный macOS + Linux); убраны дубли типов, `GetTickCount`, `Sleep`, `CFlyTickDelta`, `CFlySafeGuard`, `WM_SPEAKER*`; `TCHAR = wchar_t` (совместимо с `tstring = std::wstring` и `UNICODE`); Windows-ветка без изменений.
  - `client/stdinc.h`: оставлена версия upstream (`stricmp` через `_stricmp`/`_wcsicmp`, которые на POSIX мапятся в `w.h`), дублирующий POSIX-блок локальной версии не нужен.
  - `windows/wxFlylinkApp.cpp`: оставлен `#include <windows.h>` под `#ifdef _WIN32`.
  - `HISTORY.md` / `TODO.md`: сохранены оба блока записей (Linux и macOS).
- [x] Автослияние проверено: `compiler.h` (приём clang), `compiler_flylinkdc.h` (`<cstdint>`/stdint для не-MSVC, `BOOST_USE_WINDOWS_H` под `_WIN32`), `CMakeLists.txt` (локальные macOS/Linux цели `flylinkdc_mini`/`flylinkdc_wx_mac_smoke` не пересекаются с `wx-linux/CMakeLists.txt`), `wxFlylinkAppCore.cpp`.
- [x] Проверочная сборка на macOS arm64 после слияния: `flylinkdc_wx_mac_smoke` и `flylinkdc_mini` пересобраны CMake (Mach-O arm64); syntax-probe `w.h` (standalone) и core-файлов `BaseUtil.cpp`, `Text.cpp`, `SimpleXML.cpp` с `-DFLYLINKDC_USE_HTTPLIB` на Apple clang — PASS (0 ошибок). `wx-config` на этой машине: `/opt/local/Library/Frameworks/wxWidgets.framework/Versions/wxWidgets/3.1/bin/wx-config` (входит в HINTS CMake).
- [x] Слить (объединить) все локальные изменения с пришедшими из `origin/wxWidget` и закоммитить их одним коммитом на ветке `wxWidget` (включая ранее untracked `sockpp/`, `docs/BUILD_MINI_MAC_LINUX.md`, `windows/wxMiniMain.cpp`, `windows/wxMacSmoke.cpp`). Push на GitHub не выполнялся (не запрашивался).
- [ ] (Отложено, вне рамок pull) Довести оставшиеся 4 реальных блокера Linux-ядра (`Util.cpp`, `ShareManager.cpp`, `CFlylinkDBManager.cpp` — см. раздел Linux ниже) и функциональную привязку `flylinkdc_core` к wx UI — продолжение основного трека порта, не относится к слиянию.

## 2026-12-28 — нативная сборка wx-оболочки на Linux + httplib-замена HTTP-клиента (RED OS 8.0.3)

### A. wx-оболочка нативно под Linux
- [x] Пакеты dnf: `gcc-c++ cmake ninja-build wxGTK-devel wxBase-devel` (+ `openssl-devel zlib-devel`, `boost-devel sqlite-devel zlib-ng-devel` для ядра).
- [x] Отвязка `windows/wx*.cpp` от `client/stdinc.h` / `<windows.h>`; `WinMain` под `#ifdef _WIN32`; core-вызовы в `wxHubFrame`/`wxSearchFrame` под `#ifdef FLYLINKDC_WITH_CORE`.
- [x] `wx-linux/CMakeLists.txt`, сборка `build-wx/flylinkdc_wx` (0 ошибок/предупреждений), дымовой запуск под X11.

### B. Замена Windows HTTP-клиента (WinInet) на cpp-httplib 0.72.0
Исходники пользователя: `httplib/httplib.h`, `httplib/httplib.cc` (MIT, Yuji Hirose, v0.72.0).
Цель: один кроссплатформенный HTTP-бэкенд для `CFlyHTTPDownloader` (GET) и `CFlyServerJSON::postQuery` (POST), без `wininet.h` на Linux и с возможностью сборки на Windows (MSVC + вендорный OpenSSL).
- [x] `httplib.cc` компилируется на GCC 13 (`-std=c++17 -DCPPHTTPLIB_OPENSSL_SUPPORT`); для Linux установлены `openssl-devel zlib-devel`.
- [x] Адаптер `client/FlyHttp.h/.cpp`: разбор URL (http/https, IPv6, порт), User-Agent, таймауты (connect/io), proxy, `Cache-Control`, redirect, TLS-проверка сертификата, GET/POST с потоковым приёмом тела, отмена по `ChunkCallback` (поведение `isUserCancel!` сохранено), кастомные ответные заголовки.
- [x] `client/Util.h/.cpp`: `CFlyHTTPDownloader` использует `FlyHttp` при `#ifdef FLYLINKDC_USE_HTTPLIB` (сохранение `IDateReceiveReporter`, `m_get_http_header_item`, mirror-логики); WinInet-ветка остаётся как fallback.
- [x] `client/FlyFeatures/flyServer.cpp`: `CFlyServerJSON::postQuery` (POST + zlib-тело + `X-fly-response`) на `FlyHttp` при `FLYLINKDC_USE_HTTPLIB`; decode (zlib/gzip/plain) вынесен в `decodeFlyServerResponse`.
- [x] `<wininet.h>` убран из `client/Util.h`, `CustomMenuManager.cpp`, `RSSManager.cpp` в httplib-сборке (на Windows остаётся под `#ifndef FLYLINKDC_USE_HTTPLIB`).
- [x] Подключение к сборкам: `client_2022.vcxproj` (+ `.filters`) — `httplib/httplib.cc`, `client/FlyHttp.cpp`, `CPPHTTPLIB_OPENSSL_SUPPORT` (`FLYLINKDC_USE_HTTPLIB` на Windows оставлено отключённым до проверки MSVC). `wx-linux/CMakeLists.txt` — цель `flyhttp` (lib) + `flyhttp_test`, `OpenSSL::SSL`, `Threads::Threads`.
- [x] Тест адаптатора на Linux против локального HTTP-сервера: GET, POST, кастомные заголовки, таймаут, отмена, неверный URL — `build-wx/flyhttp_test`, все PASS.
- [ ] Проверка Windows-сборки (MSVC) после включения флага; при необходимости откат флага до проверки.

### C. Порка platform-слоя ядра `client/` под POSIX (первые шаги, прогресс накоплен)
- [x] `client/w.h`: `#ifdef _WIN32` вокруг `<windows.h>`/Win32-части; добавлен POSIX-слой: `DWORD/BOOL/HWND/...` псевдотипы, `WINAPI`/`CALLBACK` пустые макросы, `_T(x)` → `L##x`, `GetTickCount` (steady_clock), `GetLastError` (errno), `InterlockedExchange` (GCC atomics), `_stricmp/_strnicmp` и т.п., `NUMBERFMT`, `MAX_PATH`, `INFINITE`, `INVALID_HANDLE_VALUE`, `THREAD_PRIORITY_*`, `_snprintf_s/_snwprintf_s`/`_TRUNCATE`, `_UI32_MAX`, `stdinc.h` `stricmp`/`strnicmp` перенесены выше `#include "Util.h"`.
- [x] `client/Text.h`: `#include <tchar.h>` под `_WIN32`; `_T('\x85')` → `_T('\u2026')` (U+2026, эквивалент cp1251).
- [x] `client/CFlyThread.h/.cpp`: Win32-части под `#ifdef _WIN32`; POSIX-реализация потока через `std::thread` + `std::condition_variable` (`join(timeout)`, `is_active`, `starter`, `sleep`, `yield`, `getThreadsCount` из `/proc/self/task`). В Windows-пути нет изменений.
- [x] `client/Semaphore.h`: Win32-части под `#ifdef _WIN32`; POSIX — `std::mutex` + `condition_variable`.
- [x] `client/Socket.h/.cpp`: `ws2tcpip.h` под `_WIN32`; POSIX — `socket_t = int`, `INVALID_SOCKET/SOCKET_ERROR = -1`, `closesocket/ioctlsocket` макросы, errno-совместимые WSA-константы, `setBlocking` через `fcntl`, `#pragma comment(lib, "iphlpapi.lib")` и `::WSAAsyncSelect` под `_WIN32`; include `..\boost\boost\logic\tribool.hpp` → `<boost/logic/tribool.hpp>` (Socket.h, MappingManager.h, SettingsManager.h).
- [x] MSVC-специфичные токены: `##(` в `client/OnlineUser.h`, `ClientManager::##scope` → убраны (GCC-совместимы и MSVC).
- [x] `#include "..\client\Exception.h"` в `client/sqlite/sqlite3x.hpp` → `#include "../client/Exception.h"`.
- [x] `compiler.h`: `#include "compiler_flylinkdc.h"` под `_MSC_VER`; GCC-ветка дополнена wide-форматы `LI64_FMT/LU64_FMT`.
- [x] `client/Exception.h`: `what() const noexcept` (совпадение с `std::exception`).
- [x] Решение: для файловых операций в POSIX-порке ядра использовать `std::filesystem` (вместо Win32 API); Windows-пути остаются без изменений.
- [x] Заменены вхождения `__int64`/`unsigned __int64` на `int64_t`/`uint64_t` во всех core-файлах
- [x] `client/w.h` (POSIX): добавлены шимы для `File.h` (`GENERIC_READ/WRITE`, `FILE_ATTRIBUTE_DIRECTORY`, `FILETIME`, `WIN32_FIND_DATA`); исправлены wstring-версии `ReplaceAllUriSeparatorToPathSeparator`/`ReplaceAllPathSeparatorToUriSeparator` в `client/Util.h` (std::replace не работает с массивом wchar_t).
- [x] Probe-компиляция (`g++ -fsyntax-only` с флагами `-DNDEBUG -DUNICODE -DFLYLINKDC_USE_HTTPLIB -DFLYLINKDC_USE_LASTIP_AND_USER_RATIO -DFLYLINKDC_USE_SQLITE -DFLYLINKDC_USE_EXT_JSON -DRIP_USE_CONNECTION_AUTODETECT`): `client/BaseUtil.cpp` и `client/TimerManager.cpp` — 0 ошибок; `client/Text.cpp` (getCodePage/MultiByteToWideChar), `client/File.cpp` (CreateFile/ReadFile/WriteFile/FindFirstFileEx), `client/Socket.cpp` — ещё блокируют. (CFlylinkDBManager, ShareManager, HashManager, util_flylinkdc.h, CFlyMediaInfo, XMLParser, QueueManager, flyServer и др.); блок в `client/w.h` удалён.
- [x] `client/File.h/.cpp`: POSIX-реализация поверх `<filesystem>`/POSIX fd (`open/read/write/lseek/fstat`, `std::filesystem` для copy/rename/exists/size/findFiles/delete/ensureDirectory). Win32-ветка сохранена. (Пока упрощённо: FileFindIter/паттерны/таймстампы — TODO уточнить.)
- [x] `client/Text.cpp`: POSIX-ветки `acpToWide/wideToAcp/utf8ToWide/wideToUtf8` (UTF-8) без Win32 MultiByteToWideChar.
- [x] Доп. защиты Win32 include: `idna/punycode.{h,cpp}`, `HashManager.cpp` (winioctl), `WildcardsReg.h`, `cperformance.h`, `debug.cpp`, `CompatibilityManager.cpp` (ImageHlp/psapi/iphlpapi/direct), `WinFirewall.cpp` (comutil/comdef). `compiler_flylinkdc.h` сделан безопасным для GCC (прагмы/typedef под _MSC_VER).
- [x] `client/Socket.cpp`: _snprintf/SD_BOTH/getDefaultGateWay под POSIX.
- [x] `client/FsUtils.h/.cpp`: Win32-only реализация под guard; на POSIX заглушка.
- [x] `client/Util.h`: `SysPaths` enum доступен на всех платформах (нужен для кроссплатформенного кода).
- [x] `client/Util.cpp`: POSIX-guard для seed/locale/init sys paths/getModuleFileName (частично; файл целиком ещё не компилируется на Linux).
- [x] `client/CFlyThread.h`: `m_stateCv` сделан mutable для const `is_active()`.
- [x] Probe (g++ -fsyntax-only, Linux): проходят `BaseUtil.cpp`, `TimerManager.cpp`, `Text.cpp`, `File.cpp`, `Socket.cpp`, `Exception.cpp`, `CFlyThread.cpp`, `SimpleXML.cpp`.
- [x] Linux/POSIX compile-unblock (2026-12-28, продолжение): `FsUtils.h` POSIX-стаб совместим с `HashManager.h`; `DownloadManager.h` `<agents.h>` только под MSVC; в `w.h` добавлены шимы `_snprintf/_snwprintf/_sntprintf/_atoi64/sscanf_s/lstrcmpi/lstrcmp/sprintf_s/RGB/byte/Sleep/_totlower`; исправлены case-sensitive include (`socket.h`/`IpGrant.h`/`NmdcHub.h`/`XMLParser/XMLParser.h`). Портированы/защищены: `HashBloom`/`Transfer` (MSVC literals), `MD5Calc` (POSIX File), `LogManager`/`IpGuard`/`IPGrant`/`PGLoader` (Win32 resource/PostMessage), `ADLSearch`/`FavoriteManager`/`SettingsManager` (атомарный rename на POSIX, registry/language guard), `ConnectionManager`/`ConnectivityManager` (PostMessage/MessageBox guard), `Client`/`nmdchub` (CompatibilityManager guards), `SearchManager` (`S_un.S_addr`), `UploadManager` (`sprintf_s`), `DownloadManager` (GCC iterator mismatch + Win32 MessageBox guard), `DCPlusPlus.cpp` (ToolbarManager/WSAStartup/WSACleanup guards), `SharedFileStream` (Win32 mapping guard), `SSLSocket.h`/`CryptoManager.cpp` (ctor access), `WildcardsReg` (`_totlower`), `Util.cpp` частично (filesystem include, getDirSize/validatePath/download path, registry stubs, httplib-guard; registry-дубликат исправлен). Probe (g++-13, syntax-only, все `client/*.cpp`): **78/82 PASS** (включая `CompatibilityManager.cpp` Linux no-op, `HashManager.cpp` с Win32 IO guards). FAIL (реальные): `Util.cpp` (WinInet/Win32 хвост), `ShareManager.cpp` (Win32 UI/message), `CFlylinkDBManager.cpp` (Win32). FAIL (ложный probe): `FlyHttp.cpp` (probe без `-Ihttplib`; в `build-wx` собирается).
- [ ] Дальнейшие: `Client.h`/`Util.cpp` (Reg*/SHGetFolderPath/GetModuleFileName/Win32 API) — Util.cpp частично защищён (getDirSize/validatePath/download path/Wow64/registry stubs, httplib-guard), но ещё не компилируется целиком (следующий блокер: структурно запутанный WinInet/Win32-блок дальше по файлу; требуется аккуратная вычистка под `FLYLINKDC_USE_HTTPLIB`/`_WIN32`); `HashManager.cpp` (Win32 IO); `CFlylinkDBManager.cpp` (Win32); `ShareManager.cpp` (Win32 UI/message). Довести `client/File.cpp` POSIX (setTimeStamp, точный wildcard, symlink/hidden, findFiles семантика), собрать больше core .cpp под Linux.
- [x] Аудит оставшихся Win32-зависимостей в `client/` (subagent): список файлов с незащищёнными Windows include (`idna/punycode.{h,cpp}`, `HashManager.cpp` <winioctl.h>, `CompatibilityManager.cpp` (ImageHlp/psapi/iphlpapi/direct), `FlyFeatures/CProgressDlg.h`, `FlyFeatures/WinFirewall.cpp`, `WildcardsReg.h`, `cperformance.h`, `debug.cpp`), API-вызовов (FindFirstFileEx/RegOpenKeyEx/SHGetFolderPath/InternetOpen/GetModuleFileName/GetProcessMemoryInfo и др.) и порядок работ (Util.h wininet -> httplib, затем file I/O -> std::filesystem, registry -> конфиг, остальное по файлам).
- [~] Собрать ядро `client` нативно под Linux (CMake) и подключить к `wx-linux` (реальный чат/поиск в wx-окнах).
  - [x] `wx-linux/CMakeLists.txt`: добавлена цель `flylinkdc_core` (static lib, C/CXX) из `client/*.cpp` минус 5 блокеров + `sqlite3.c`; исключён `FlyHttp.cpp` (уже в `flyhttp`).
  - [x] Реальная сборка на Linux (RED OS 8.0.3, g++-13, Ninja, Release): `libflylinkdc_core.a` собрана/слинкована успешно (2026-12-28).
  - [x] Экспериментальная линковка `flylinkdc_wx` с `flylinkdc_core` (`target_link_libraries`) — линковка прошла (ELF x86-64 собран). Ядро пока не подключено к UI логике (wx-окна не вызывают core API).
  - [ ] Подключить `flylinkdc_core` к `flylinkdc_wx` по функционалу (реальный чат/поиск в wx-окнах).
  - [~] Добить 5 исключённых файлов и вернуть их в цель.
    - [x] `CompatibilityManager.cpp` — Linux no-op (под `_WIN32`), возвращён в `flylinkdc_core`.
    - [x] `HashManager.cpp` — Win32 IO guarded (getSectorSize/fastHash/VirtualAlloc→new); возвращён в `flylinkdc_core`, core пересобрана.
    - [ ] `Util.cpp` (WinInet/Win32 хвост)
    - [ ] `ShareManager.cpp` (Win32 UI/message)
    - [ ] `CFlylinkDBManager.cpp` (Win32/UI: MessageBox, _T() cp1251 strings, Win32 types; частично guarded)

## 2026-12-27 - Портирование минимального клиента (macOS arm64 + Linux)
Цель: минимальный wxWidgets-клиент, собирается на Mac и Linux, умеет подключаться к DC-хабам и качать торренты. MediaInfoLib пока отключена.

- [x] Решение: для сокетов использовать sockpp (vendored `sockpp/`, commit b614a77).
- [x] macOS arm64 smoke-build wxWidgets подтверждён (`windows/wxMacSmoke.cpp`).
- [x] Сделать CMake target для macOS/Linux (wxWidgets + minimal core), без MediaInfoLib.
- [x] Добавлен минимальный кроссплатформенный клиент `windows/wxMiniMain.cpp` (wxWidgets + sockpp + libtorrent-rasterbar): подключение к NMDC/ADC hub (auto-detect, chat), отправка/приём сообщений, базовый поиск, добавление magnet/.torrent, статус торрентов.
- [x] Мини-клиент: пароль, сохранение/загрузка настроек, выбор .torrent файлом, ADC handshake/chat/search, NMDC $BadNick/$GetPass/$HubTopic/$SR.
- [x] Мини-клиент: список пользователей, базовый PM (double-click), ADC SID->nick map.
- [ ] Мини-клиент: TLS/ADCS, шифрование NMDC, нормальный ADC handshake (CID/PID).
- [x] Мини-клиент: результаты поиска в таблице (базовый парсинг NMDC $SR / ADC RES), копирование по double-click.
- [ ] Мини-клиент: скачивание из DC (порт клиента передачи файлов / C-C / ADC GET) — большой этап.
- [x] Мини-клиент: путь сохранения торрента в UI + в конфиге.
- [x] Мини-клиент: множественные хабы/вкладки (wxNotebook), конфиг сохраняет несколько хабов.
- [x] Мини-клиент: избранные хабы (сохранение/автоподключение/rename tab/connect all/disconnect all).
- [ ] Мини-клиент: отдельный UI менеджера избранных хабов (импорт/экспорт, порядок, группы).
- [ ] Портировать legacy DC++ core (client/) на portable socket/threads/fs для полной функциональности.
- [x] Портировать `client/w.h` / `client/stdinc.h` на portable (guard WinAPI, stricmp через POSIX-шимы `_stricmp` в `w.h`; базовый POSIX-слой объединён с Linux-портом 2026-12-28, дальнейший порт ядра — в Linux-разделе выше).
- [ ] Убрать/защитить Win32-зависимости в минимальном наборе client-файлов для hub + torrent.
- [x] Подключить sockpp в сборку (vendored `sockpp/`, static) для сетевого слоя мини-клиента.
- [ ] Минимальный wx GUI: подключение к хабу (chat) + добавление/скачивание торрента.
- [x] Проверка сборки на macOS arm64 (`flylinkdc_mini` собран, Mach-O arm64, линкуется с wxWidgets + libtorrent-rasterbar + OpenSSL; sockpp static).
- [ ] Проверка/совместимость сборки на Linux (CMake/toolchain).
  (Примечание: на Linux уже есть `wx-linux/CMakeLists.txt` для wx-оболочки и `flylinkdc_core`; отдельно проверить CMake-цели `flylinkdc_mini`/`flylinkdc_wx_mac_smoke` из корневого `CMakeLists.txt`.)

## wxWidget branch (портирование на wxWidgets)
- [x] Создана ветка wxWidget (от master/dark-theme base).
- [x] wxWidgets (F:\src-git\wxWidgets) submodules инициализированы (pcre/expat/jpeg/png/tiff/zlib/scintilla/lexilla/...)
- [x] Сборка статических lib x64 Release: msbuild F:\src-git\wxWidgets\build\msw\wx_vc17.sln /m /p:Configuration=Release /p:Platform=x64 (без samples/tests; только libs). Выход: F:\src-git\wxWidgets\lib\vc_x64_lib (25 .lib).
- [ ] Собрать Debug x64 static (/p:Configuration=Debug /p:Platform=x64) при необходимости.
- [x] Добавлен шаблон props: windows/wxwidgets.props (F:\src-git\wxWidgets include/lib, vc_x64_lib).
- [x] Каркас wx-приложения: windows/wxFlylinkApp.h/.cpp + отдельный проект 
lylinkdc_wx.vcxproj (сборка: compiled/FlylinkDC_wx_x64.exe, MSVC v145, Release x64, static wx libs).
- [x] Готовый wx exe запущен (smoke-run): процесс стартовал и работал, затем закрыт после проверки.
- [ ] Подключить wxWidgets к 
lylinkdc_2022.vcxproj условно (конфигурация/флаг), не ломая WTL-сборку.
- [ ] Определить стратегию миграции: параллельный wx entry / постепенная замена окон (WinMain/MDI).
- [ ] Поэтапный порт UI (окна/диалоги) с сохранения функционала.
- [ ] Ветка содержит stash с незакоммиченными dark-theme правками: stash@{0} (wip-dark-theme-uncommitted).

Все задачи и план сессии фиксируются здесь, чтобы можно было продолжить работупосле разрыва сессии (пропал интернет, закрыт терминал и т.п.).
## Интеграция Sentry (crash reporting)
Цель: отправлять стек падения в Sentry при краше приложения (Windows x64).
- [x] Вендорирован `sentry-native` 0.7.20 (117 файлов, манифест + запись в `vendor-update.py`).
- [x] Проект `sentry-native/sentry-native_2022.vcxproj` (static lib, backend **inproc**, `SENTRY_BUILD_STATIC`).
- [x] Подключение к `flylinkdc_2022.vcxproj` + `FlyLinkDC_2022.sln` (ProjectReference, include, libs dbghelp/Winhttp/version).
- [x] Модуль `windows/CrashReporter.{h,cpp}` (init/shutdown/addBreadcrumb, fatal-обработчики terminate/purecall/invalid_parameter).
- [x] Вызовы в `windows/main.cpp` (init после `SettingsManager::load()`; shutdown на выходе).
- [x] Release|x64 Build — 0 предупреждений/0 ошибок; `dumpbin /dependents` показывает `dbghelp.dll`, `WINHTTP.dll`, `VERSION.dll` (только системные DLL); смоук-тест запуска EXE.
- [ ] **BLOCKER**: подставить реальный Sentry DSN в `windows/CrashReporter.cpp` (`g_sentry_dsn_default`). Сейчас пустой — `sentry_init` вызывается, но события не отправляются.
- [ ] Загрузить PDB (`compiled/flylinkdc_x64.pdb`, Debug+Release) в Sentry для символизации стека под релиз `A_VERSIONSTRING`.
- [ ] Проверить реальную отправку события при падении (тестовый crash-триггер или ручной `__debugbreak`/`abort`).
- [ ] Debug|x64 сборка sentry-native и всего решения (сейчас проверен только Release).
## AddressSanitizer (нагрузочное тестирование)
Цель: найти и исправить нарушения памяти под нагрузкой. Пользователь запускает ASan-сборку,ASan при нарушении пишет отчёты в `build-win\asan-logs\asan_errors.log`; агент затеманализирует лог и правит код.
- [x] Опциональный ASan-режим: корневой `Directory.Build.targets` (`/p:FlyASan=true`;  инструментирует все проекты, включая вендоров; объекты в `asan\`, exe  `compiled\flylinkdc_x64_asan.exe`, копия рантайм-DLL). Без флага — no-op.
- [x] Скрипты `build-win/build-asan.ps1` и `build-win/run-asan.cmd`  (`continue_on_error=1` + `COE_LOG_FILE`, продолжает работу и пишет все ошибки в лог).
- [x] ASan-сборка Release|x64 собрана (W=3 E=0, EXE=37776384).
- [x] Первый прогон: `stack-use-after-scope` в `SimpleXML::getBoolChildAttrib` /  `FavoriteManager::load` — ИСПРАВЛЕНО (статическая пустая строка вместо  default-временного в `client/SimpleXML.h`); повторный 30-секундный прогон чист.
- [ ] Пользователь: прогнать нагрузочный тест на ASan-сборке, передать  `asan_errors.log` для анализа.
- [x] Прогон 2026-10-15: пользователь запустил `FlylinkDC_Debug_x64.exe` (это  **Debug**, не ASan — в импортах нет `clang_rt.asan_dynamic-x86_64.dll`),  ASan-лог пуст. Падение — срабатывание `dcassert` в  `CFlyServerJSON::postQuery` (`flyServer.cpp:2417`, `l_un_compress_result == Z_OK`):  ответ на `fly-zget` (93 байта) не распаковывается (`Z_DATA_ERROR`, -3). Разбор  WER-дампа `%LOCALAPPDATA%\CrashDumps\FlylinkDC_Debug_x64.exe.3668.dmp`,  `compiled\debug-trace.log`, `System.log`, `flylinkdc-Exception-error.log`.  **ИСПРАВЛЕНО**: авто-детект zlib/gzip, потоковый `zng_inflate`,  fallback на необработанное тело, `dcassert` убран. Debug|x64 и ASan Release|x64  собраны без ошибок. См. HISTORY.md (2026-10-15).
- [x] Повторный ASan-прогон (2026-10-15 19:35–19:41) — **чисто**: `asan_errors.log`  не создан (0 ошибок памяти), новых дампов нет. Причина падения подтверждена в  `System.log`: сервер вернул `Error fly-server-test-port` HTML (94 байта = тело из  дампа) вместо zlib; новый код обрабатывает это без краха.
- [ ] Разобрать и исправить все последующие находки ASan.
- [ ] По завершении решить судьбу ASan-инфраструктуры (оставить в репо / вынести в docs).
## Тёмная тема интерфейса WTL (Light/Dark)
Цель: полный тёмный UI с опцией возврата к светлой теме.
- [x] Phase A — инфраструктура: настройка `THEME` + `ThemeMode`, `isDarkTheme()`,  тёмная палитра-переопределение дефолтов в `SettingsManager::get(IntSetting)`,  тег/дефолт/import-export dctheme, строки `THEME_LIGHT/DARK`.
- [x] Phase B — `Colors::getSysColor` + `WinUtil::applyDarkTitleBar` (DWM),  миграция `GetSysColor` в видимых компонентах (табы, списки/выделение,  transfers, search, emoticons, colors pages, public hubs, GradientLabel).
- [x] Phase C — комбо выбора темы в `AppearancePage` (`IDC_THEME_COMBO`),  live re-apply (`Colors::init()` в `write()` + заголовок/RedrawWindow),  форс краски PropPage-диалогов в тёмном режиме.
- [x] Phase D — каркас: лёгкий `windows/Colors.h` (`FlyTheme::getSysColor`,  разрыв цикл. include WinUtil.h ← wtl_flylinkdc.h); `Colors::getSysColor`  (WinUtil.cpp) делегирует в него; ссылки `wtl_flylinkdc.h:241`, `flattabctrl.h`,  `PopupDlg.h` (фон INFOBK + owned brush), включая мёртвые `DimEdit.h`,  `grid/PropertyGrid.h`, `MiniHTML.h`, `PropertyList.h`, `PropertyView.h`.
- [x] Phase D — остаточный проход по окнам/компонентам:
- [x] меню и общие контролы (скроллбары, заголовки колонок, тултипы) —    uxtheme (`WinUtil::initDarkMode`/`applyDarkMode`, DarkMode_Explorer).
- [x] все MDI-фреймы (применение в `MDITabChildWindowImpl::Create`).
- [x] сплиттеры (`windows/SearchFrm.h`, `CFlySplitterWindowT::DrawSplitterBar`).
- [x] owner-draw элементы: аудит — прямых системных цветов не осталось (всё через `Colors::getSysColor`).
- [x] проверка на светлой теме (регрессии) и дымовой запуск exe — требует GUI, вручную.
- [x] Phase D — сборочные фиксы Debug x64 (MSVC доступен в текущем окружении,  VS 18 Insiders): `PropertyList.h` (`FlyTheme::getSysColor`, `CBrush::CreateSolidBrush`),  `AppearancePage.cpp` (combo `AddString`).
- [x] Тёмная тема по умолчанию — ОТКАЧЕНО (решение пользователя): тёмная тема  выглядит плохо, переведены не все элементы, в диалогах чёрный текст на сером  не виден. Дефолт возвращён на `THEME_LIGHT` (`client/SettingsManager.cpp:676`).  ru-локализация комбо оставлена (`ThemeDark`/`ThemeLight` в  `compiled/Lang/ru-RU.xml`), переключение: `Файл → Settings (F12) →  «UI Settings» → «FlylinkDC++ Themes» → Light/Dark`.
- [x] **BLOCKER снят (2026-10-21)**: тёмная тема доделана — чёрный текст в диалогах заменён
  на светлый, тёмный фон добавлен всем диалогам проекта (см. ниже «Phase E»).

### Phase E — тёмная тема «везде» (2026-10-21, продолжение сессии)
Цель: тёмный фон и **светлый (белый) текст** во всех диалогах, а не только в
страницах настроек; тёмные меню/тулбар/статусбар.

- [x] `windows/Colors.h` — палитра дополнена индексами, которые раньше не
  переопределялись и оставались светлыми в тёмной теме: `COLOR_SCROLLBAR`,
  `COLOR_MENUBAR`, `COLOR_MENUHILIGHT`, `COLOR_ACTIVEBORDER`,
  `COLOR_INACTIVEBORDER`, `COLOR_3DDKSHADOW`, `COLOR_INACTIVECAPTIONTEXT`,
  `COLOR_DESKTOP`.
- [x] `windows/Colors.h` — общий помощник `FlyTheme::handleCtlColor()`:
  ставит `SetTextColor`/`SetBkColor`/`SetBkMode` и возвращает кисть.
  Добавлен кеш кистей (`FlyTheme::getDialogBrush()`) — раньше кисть создавалась
  на каждое сообщение `WM_CTLCOLOR*` (утечка GDI).
- [x] `windows/PropPage.cpp` — **главная причина «чёрного текста на сером»**:
  `PropPage::OnCtlColorDlg()`/`OnCtlColorStatic()` возвращали тёмную кисть, но
  **не выставляли цвет текста** (оставался системный `COLOR_WINDOWTEXT` = чёрный).
  Теперь в тёмной теме вызывается `FlyTheme::handleCtlColor()`.
- [x] `windows/NetworkPage.cpp`, `windows/PropPageTextStyles.cpp` — обработчики
  `WM_CTLCOLOR*` возвращали 0, но **не сбрасывали `bHandled`** → цепочка
  `CHAIN_MSG_MAP(PropPage)` не доходила до `PropPage`, страница оставалась
  светлой. Исправлено.
- [x] `windows/CZDCPage.h` — страница не имела `CHAIN_MSG_MAP(PropPage)` →
  вообще не обрабатывала `WM_CTLCOLOR*`. Добавлено.
- [x] `windows/FlyThemeDlg.h` (**новый**) — миксин `CFlyThemeDlg` с обработчиками
  `WM_CTLCOLORDLG/STATIC/BTN/EDIT/LISTBOX/SCROLLBAR/MSGBOX` и `WM_INITDIALOG`
  (применение тёмного режима ОС к контролам диалога). Подключён к **37 диалогам**:
  25 диалогов `windows/`, 7 страниц мастера `windows/Wizards/`, 3 диалога
  `client/FlyFeatures/`, `TreePropertySheet`. Правки внесены скриптом
  `build-win/theme-dialogs.py` (побайтово, CP1251 не портится).
- [x] `windows/main.cpp` — `WinUtil::initDarkMode()` вызывается сразу после
  загрузки настроек, до создания первого окна: иначе режим тёмной темы ОС
  включался слишком поздно и меню/тулбар оставались светлыми.
- [x] `windows/MainFrm.cpp` — `WinUtil::applyDarkMode(m_hWnd)` после создания
  меню, тулбаров и статусбара (они создаются позже `MainFrame::OnCreate`).
- [x] `windows/WinUtil.cpp` — `applyDarkMode()`/`applyDarkModeToWindow()`
  делегируют в `FlyTheme` (единый источник), `AllowDarkModeForWindow` вызывается
  для **всех** дочерних окон, список классов с темой `DarkMode_Explorer` расширен
  (`Button`, `Static`, `ListBox`, `SysTabControl32`, `ToolbarWindow32`,
  `ReBarWindow32`, `ComboBoxEx32`, `msctls_progress32`, `msctls_trackbar32`,
  `msctls_updown32`, `RichEdit*`).
- [x] `client/FlyFeatures/MiniHTML.h` — неизвестный цвет HTML-имени больше не
  рисуется чёрным (`Colors::getSysColor(COLOR_WINDOWTEXT)`).
- [x] `windows/flattabctrl.h` — рамка неактивной вкладки брала жёсткий
  `RGB(160,160,160)` → берётся из темы (`COLOR_BTNSHADOW`).
- [x] Тёмная тема **по умолчанию** — включена снова
  (`client/SettingsManager.cpp`: `setDefault(THEME, THEME_DARK)`). Причина отката
  («чёрный текст на сером») устранена. Вернуть Light — одна строка там же.
- [x] Проверка: Debug|x64 и Release|x64 — 0 предупреждений / 0 ошибок; дымовой
  запуск Release|x64 + снимки экрана (`build-win/shot.ps1`, `build-win/pixel.ps1`):
  страницы настроек — тёмный фон, белый текст, тёмные кнопки/поля ввода;
  фон обычных диалогов — тёмный (проверено по пикселям: `#242628`).

### Что осталось на вечер (план продолжения)
- [ ] **Меню, тулбар, статусбар остаются светлыми на Windows 10 22H2** с
  светлой системной темой: это ограничение ОС (тёмный режим Win32-контролов
  рисует только сама ОС). На Windows 11 22H2+ (`SetPreferredAppMode(ForceDark)`)
  они будут тёмными — вызовы API проверены, режим включается
  (`SetPreferredAppMode` возвращает 2 = ForceDark). **Проверить на Windows 11.**
- [ ] Кнопки/списки/RichEdit **внутри** диалогов на Windows 10 остаются
  светлыми по той же причине (фон и текст диалога — тёмные, это сделано
  приложением). На Windows 11 они станут тёмными автоматически.
- [ ] Сделать `WM_CTLCOLORSTATIC` без `TRANSPARENT` (тёмная кисть явно) — если
  на Windows 11 статики будут «протекать» фоном окна.
- [ ] Проверить живую смену темы (Light → Dark) на открытых диалогах:
  `Colors::init()` → `applyDarkModeToAllWindows()` + `RedrawWindow`; для
  уже открытых диалогов может потребоваться перерисовка (проверить).
- [ ] Проверить регрессии в светлой теме: `PropPage` теперь вызывает
  `handleCtlColor` **только** в тёмной теме, ветка `SETTINGS_WINDOW_COLORIZE`
  сохранена без изменений.
- [x] `windows/FlyThemeDlg.h` / `windows/FlyThemeControls.h` ??? ? `flylinkdc_2022.vcxproj` ? `flylinkdc_2022.vcxproj.filters` (????????? 2026-12-20).
  файл не включён в проект (сборка работает, но он не виден в обозревателе).
- [ ] Обновить `compiled/Lang/ru-RU.xml`/en-файл, если добавляются новые строки
  (сейчас новых строк нет — используются существующие `ThemeDark`/`ThemeLight`).
- [ ] Финальный контрольный прогон: Debug|x64 **Rebuild** + Release|x64
  **Rebuild** (0/0), дымовой запуск EXE.

## Обновление вендорных библиотек (vendor-update.py)
Скрипт `vendor-update.py` скачивает вендорные исходники с upstream-URL,синхронизирует их в репозиторий, заново накладывает локальные патчи проектаи делает git-commit. Запуск из корня репозитория:`python vendor-update.py [--vendor NAME] [--dry-run] [--no-commit] [--list]`Архивы кэшируются в `build-win/vendor-cache` (директория в .gitignore).
- [x] sqlite: 3.50.4 -> 3.54.0 (`45872dc1`), ????? 3.54.0 -> 3.55.0 (2026-12-20, vendor-update.py; ????????? ????? sqlite_fly.h/pragma/pragma once reapplied).
- [ ] openssl: pinned `b372b1f7` (1.1.1x-dev). Upstream latest 3.6.5/4.1.1 (major API/manifest jump, vendored subset/patches ????????????) ? ?????????? ???????? ?? ????????? ????????+Windows-??????.
- [x] wtl: 10.0 -> 10.0 (10.0.10320) — сравнение с upstream и применение всех  5 локальных патчей даёт 1:1 воспроизведение текущего дерева, commit не нужен.
- [x] zlib-ng: пин develop f18efb822a2fc24a1209a836d51bb217476fc08e (2.3.90).  Обновление выполнено. upstream перестроил дерево: `zlib-ng.h`/`zconf-ng.h` стали  генерируемыми из `*.h.in`, добавлен `zlib_name_mangling-ng.h`; `crc32.h`,  `crc32_fold*`, `insert_string_roll.c`/`insert_string_tpl.h` удалены/переименованы.  Заголовки сгенерированы CMake (`-DZLIB_COMPAT=OFF`) и положены в LF.  `zlib-ng_2022.vcxproj` (+`.filters`) пересобран: ClCompile 48 / ClInclude 52.  Введён курируемый манифест `vendor-manifests/zlib-ng.txt` (только library-исходники,  без test/tools/CMakeLists/чужих архитектур) — `vendor-update.py` переведён с  `'tree': True` на `'select'`. Воспроизведение: add=0 update=0 delete=0 unchanged=106.  Debug x64 Rebuild 0/0 (exe 54457856); Release x64 Rebuild 0/0 (exe 20656640).
- [x] Остальные вендоры в конфиг скрипта (по аналогии).
- [x] jsoncpp (база 1.9.6, амальгамация `amalgamate.py`), maxminddb 1.7.1,  boost 1.88, leveldb 1.23, ZenLib 0.4.41 — заведены в конфиг (`select` +  `generate` + внешние патчи `vendor-patches/*.patch` через `git apply`,  манифесты `vendor-manifests/*.txt`). Для каждого проверено 1:1  воспроизведение дерева, `--dry-run` проходит. Коммит пока НЕ создан  (вся работа в working tree: vendor-update.py, vendor-patches/, vendor-manifests/).
- [x] Вендоры второй волны заведены и проверены 1:1 (манифест + патч == дерево):  bzip2 1.0.8, lua 5.4.6, unrar 6.23 (`unrarsrc-6.2.10`; у rarlab несогласованная  нумерация — 6.2.3 = 6.20 beta 3), libtorrent 2.1.0, mediainfolib 25.07,  snappy 1.2.0, selene (pin `5cde61c6…`), openssl (pin `b372b1f7…`,  OpenSSL_1_1_1-stable `1.1.1x-dev`). Скрипт: добавлена EOL-нормализация  распакованного upstream в LF (`normalize_lf`), `re.MULTILINE` для версий,  опциональный второй столбец в манифесте; фикс `git apply` (из корня репо с  `--directory` и `autocrlf=false`). Патчи генерируются против LF-нормализованных  деревьев (mediainfolib/unrar с CRLF-upstream). Проверка всех 8: sync →  `git add` → пустой `git diff --cached` → 0 ошибок `git apply`. Артефакты  (`vendor-manifests/*.txt`, `vendor-patches/*.patch`, правки `vendor-update.py`)  пока в working tree, коммит по запросу.
- [x] Обновления до актуальных версий (безопасный набор), выверено 1:1:  lua 5.4.6->5.4.9, unrar 6.23->6.24, jsoncpp 1.9.6->1.9.8, snappy 1.2.0->1.3.1.  Патчи: lua — только $Id:; unrar — UnRAR.vcxproj + win32stm.cpp; jsoncpp — реальные  правки FlylinkDC (остальное было upstream-дрейфом); snappy — патч удалён  (upstream 1.3.1 уже имеет эти overload-ы). URL в vendor-update.py обновлены,  diff у snappy убран. Закоммичено (`7f623158`).
- [x] libtorrent 2.1.0->2.1.2: база форка — upstream `e2b12e72` (RC_2_1, 2025-07-26).  Ребаз дал 2 конфликта (`src/http_parser.cpp` — квалификация `libtorrent::read_until`;  `src/identify_client.cpp` — перенос `-MG` в начало), разрешены вручную. Патч  перегенерирован (16081 б, 12 файлов), verify 499/0. Новый disk-I/O бэкенд pread  (14 файлов: `src/{pread_disk_io,pread_storage,disk_cache,back_pressure,precomputed_block_hashes}.cpp`,  `include/libtorrent/pread_disk_io.hpp`, `include/libtorrent/aux_/{pread_disk_job,pread_storage,disk_cache,back_pressure,precomputed_block_hashes,merge_block_requests,visit_block_iovecs}.hpp`,  `include/libtorrent/random.hpp`) добавлен в манифест (485->499), дерево и  `libtorrent_2022.vcxproj` (+8 ClInclude/+5 ClCompile) с `.filters`. `vendor-update.py  --vendor libtorrent` воспроизводит: add=0 update=12 delete=0 unchanged=487. Закоммичено `59ea1ac3` (Debug x64 собран 0/0).
- [x] mediainfolib 25.07->26.10: база форка — тег v25.07 (2025-07-29, `History_DLL.txt`  совпал). 17 конфликтов ребаза разрешены вручную (upstream — чистки warnings и новые  сигнатуры/рефакторинг; сохранены правки форка: zlib-ng `zng_*`, доп. include в PreComp.h,  `Offset` в File_Pac.cpp, класс `File__Base_Avc_Hevc`). Добавлены 3 новых парсера  (`Image/File_AmigaIcon`, `Video/File_Apv`, `Video/File_Av2`) в манифест (509->515),  дерево и `MediaInfoLib_2022.vcxproj` (+.filters). Патч перегенерирован (172771 б, 110 файлов),  verify 515/0; `vendor-update.py --vendor mediainfolib` -> add=0 update=110 delete=0 unchanged=405.  Закоммичено `9d541b1f` (правки сборочных ошибок + патч — `47f48519`); Debug x64 собран 0/0.
- [ ] При первом реальном прогоне новых вендоров создаются коммиты через  `commit()` (git add → porcelain → commit). Нюанс на Windows при  core.autocrlf=true: у LF-исходников (tar.gz с GitHub) после синка  `git status` может показывать файлы как Modified — это артефакт stat/EOL-представления  (контент байт-в-байт совпадает, проверено hash-object); после `git add`  porcelain чистый и повторный синк даёт «no changes».  Поэтому перед коммитом дерева достаточно `git add` (скрипт делает сам);  уровень безопасной проверки — `git diff --stat` пустой.
- [x] Debug|x64 и Release|x64 (Build + чистый Rebuild solution) — 0 предупреждений/0 ошибок.
- [ ] Дымовой запуск exe на Windows.
## Сборка (правила — только Docker, см. AGENTS.md)

- [ ] `docker build --tag flylinkdc-build:ubuntu26.04 - < Dockerfile`
- [ ] Dockerfile: настроить сборку Windows-библиотек, решить совместимость  ATL/MSVC для кросс-компиляции. Не подменять функционал заглушками.
- [ ] При успешной линковке: проверка импортов `x86_64-w64-mingw32-objdump -p`  и проверка запуска EXE на Windows.
## Аудит апгрейдов вендоров (2026-10-13)

- [x] Проверены upstream-релизы всех вендоров. Актуальны: sqlite 3.54.0, zlib-ng 2.3.90 (develop-pin),  jsoncpp 1.9.8, libtorrent 2.1.2, mediainfolib 26.10, snappy 1.3.1, wtl 10.0.10320,  bzip2 1.0.8, leveldb 1.23, ZenLib 0.4.41. Запинены: selene/openssl.
- [x] maxminddb 1.7.1 -> 1.14.1. upstream уже содержит большинство форк-харденинга  (can_multiply, SSIZE_MAX, sa_family_t, проверки overflow, clang-pragma). Новый патч минимальный:  `#pragma warning(4201)` для MSVC в maxminddb.h; локальный `maxminddb_config.h` (не синкается)  задаёт MMDB_UINT128_IS_BYTE_ARRAY=1 и PACKAGE_VERSION "1.14.1". upstream убрал `projects/VS12/maxminddb_config.h`.  Версия читается теперь из maxminddb_config.h. Debug x64 Rebuild 0/0 (exe 54460416); Release x64 Rebuild 0/0 (exe 20656640).  Закоммичено.
- [x] Удалён неиспользуемый вендор unrar (153 файла + проект UnRAR.vcxproj): не входит ни в  одно решение, не линкуется и не вызывается из кода. Убраны каталог, манифест, патч, запись  в vendor-update.py (14 вендоров), кеш и артефакты. Release x64 Build 0/0. См. HISTORY.md.
- [x] boost 1.88.0 -> 1.92.0. Манифест — по модулям (полные деревья 67 каталогов); новый  `vendor-manifests/boost.txt` = 7713 записей (7677 `boost/` + 36 `libs/`), удалены 98 файлов,  пропавших в 1.92 (regex/v4, smart_ptr/detail, asio/detail и т.п.), + `libs/system/src/error_code.cpp`  (System стал header-only в 1.92). Убраны ссылки на `error_code.cpp` в `boost-regex_2022`,  `MakeDefs`, `client_test`, `test-console` (+.filters/`local_free_on_destruction.hpp`). Патч  `boost.patch` (strtoll) актуализирован; исправлен баг CRLF в рабочей копии патча + добавлен  `.gitattributes` (`vendor-patches/*.patch text eol=lf`). Проверка: dry-run add=1410 update=4283;  повторный — update=2 unchanged=7711 (стабильно). Debug|x64 и Release|x64 Rebuild — 0/0, exit=0.  См. HISTORY.md. Коммит НЕ создан (правило: только по запросу).
- [ ] lua 5.4.9 -> 5.5.1 (мажор 5.5, отложено).
- [ ] Коммит обновления boost (boost/ + манифест/патч/vcxproj/.gitattributes) — по запросу пользователя.
## Рефакторинг client (2026-10-15)
Цель: автономный поиск и исправление реальных дефектов (переполнения, OOB,утечки) в коде `client` без изменения вендорных библиотек. Сборка обязанаоставаться зелёной (W=0 E=0).
- [x] `client\OnlineUser.h`, `client\FavoriteUser.h`, `client\FlyFeatures\GradientLabel.h`  — 32-битные переполнения при переводе в байты (int64) / `wcsncpy` в `GradientLabel`.
- [x] `client\SimpleXMLReader.cpp:398` — `inRange(c, 0, 9)` -> `inRange(c, '0', '9')`  (проверка цифр в XML-объявлении всегда падала).
- [x] `client\MD5Calc.cpp:29` — инвертированное условие `h_File == INVALID_HANDLE_VALUE`  -> `!=` (функция всегда возвращала "").
- [x] `client\HashManager.cpp:425-428` — утечка handle `h` при `GetFileSizeEx == FALSE`.
- [x] `client\FlyFeatures\AutoUpdate.cpp:629` — `outSize = file.m_size + 1` при буфере  `file.m_size`: 1-байтный heap over-read/overflow -> `outSize = file.m_size`.
- [x] `client\FlyFeatures\VideoPreview.cpp` — `string header = buff.data()` читал за  границей буфера при полном recv (без NUL); утечка сокета на ошибке recv.
- [x] `client\nmdchub.cpp` — `connectToMeParse`: OOB/`erase` на пустом `port`;  `searchParse` (и `client\SearchQueue.cpp:251`): `atoi` из недоверенного ответа  хаба -> `TypeModes` вне диапазона (UB в `hasType`/`1 << type`) -> кламп в `TYPE_ANY`.
- [x] `client\AdcCommand.h:232` — `toSID`: `*reinterpret_cast<const uint32_t*>(aSID.data())`  (unaligned-чтение + OOB на строке < 4). Гвард `aSID.size() < sizeof(uint32_t) -> 0` + `memcpy`.  Вызывающие `AdcHub.cpp:500/536/566/580` передают недоверенные ADC-параметры → реальный OOB.
- [x] `client\User.cpp:565` — `Identity::getTag`: `char l_tagItem[128]` + `_snprintf` (не  терминирует при усечении) + `return l_tagItem` → чтение за стеком; `l_version` берётся из  недоверенного тега (`AP`/`VE`) удалённого пользователя. Добавлена явная терминация.
- [x] `client\FlyFeatures\VideoPreview.cpp` — 8 мест `_snprintf(buff.data(), buff.size(), ...)`  в `vector<char>(8192)`/`LocalArray<CHAR,256>` и последующее `buff.data()` как C-строка  (в т.ч. `User-Agent` от клиента) → heap/stack over-read при усечении. Добавлена терминация.
- [x] `client\Client.cpp:842` (`LocalArray<char,200>`) и `:976` (`AutoArray<char>(512)`) —  тот же `_snprintf`-без-`NUL` в логах (ник/hub name/URL недоверенные). Добавлена терминация.
- [x] `client\ConnectivityManager.cpp:86` — `AutoArray<char> buf(512)` + `_snprintf` → терминация.
- [x] `client\CompatibilityManager.cpp:246` — `sprintf_s` возвращает `-1` при усечении →  `temp.resize((size_t)-1)` бросал `std::length_error`; результат проверяется.
- [x] Сборка Debug|x64 (`build_dbg_refactor5.log`) и Release|x64 (`build_rel_refactor5.log`)  — W=0 E=0, exit=0 (локальный MSBuild VS 18 Insiders).
- [x] Отложенные кандидаты проверены — в текущей конфигурации это мёртвый код (фикс не даёт  runtime-эффекта), поэтому не менялись: `HttpConnection::substr` (файл под  `FLYLINKDC_USE_CROOKED_HTTP_CONNECTION`, макрос нигде не определён), `CFlyProfiler`  (только `_M_IX86` + закомментированный `__PROFILER_ENABLED__`), `WinFirewall` COM leaks  (вызывающие под отключённым `FLYLINKDC_USE_SSA_WINFIREWALL`). `PropertyItemImpl.h` `wcsncpy`  признано безопасным (zero-init буферы / cchMax = len+1).
- [x] `C26451` в `flylinkdc.ruleset` — пробовалось, откачено (52 warning в `windows/`, вне scope).
## История / статус прошлых сессий

- [x] Аудит PCH/дублей инклудов: PCH уже оптимален во всех проектах (Create+Use),  дублей фактически нет; убраны 2 повтора в windows/MainFrm.cpp. ClCompile не узкое  место (см. запись в HISTORY.md).
- [x] Ускорение сборки MSVC (Release Rebuild): протестированы MTT, EnableClServerMode,  BuildPassReferences, /CGTHREADS:8 и снятие /PROFILE — все медленнее или без выигрыша  относительно базы 2.16-2.21 мин; стандартные /m + /MP + /LTCG:incremental оптимальны.  Метрики в build-win/build-stats.csv, запись в HISTORY.md.
- [x] Инкрементальная Build vs Rebuild: Build перелинковывает только затронутое (LTCG  «1768 of 152382 functions (1.2%) were compiled»), что даёт 0.47 мин на правку 1 файла  и 0.01 мин на no-op против ~2.2 мин Rebuild. Рекомендация: в повседневной работе  использовать цель Build, Rebuild только для чистых/контрольных прогонов (HISTORY.md).
- [x] WPO (/GL + /LTCG) для Release|x64, /analyze доведён до 0/0 (см. HISTORY.md).
- [x] Сборка Release|x64 в VS 18 Insiders: 0 предупреждений/0 ошибок  (см. HISTORY.md).
## 2026-10-16 (продолжение сессии)
- [x] Найдены и исправлены все небезопасные `_snprintf` (FinishedManager.cpp, ClientManager.cpp, Socket.cpp, UploadManager.cpp, windows/MainFrm.cpp) — добавлена гарантия NUL-терминации в логах.
- [x] Сделан полный аудит всех потенциально опасных мест: `size()-N`, `memcpy`/`strcpy`, `_snprintf`; найден 1 реальный дефект — исправлен в `FinishedManager.cpp`.

## Рефакторинг и поиск ошибок (2026-10-19)
Цель: автономный аудит собственного кода (не вендоров) на реальные дефекты памяти,
логики и безопасности; сборка Debug|x64 и Release|x64 должна остаться зелёной (W=0 E=0).

### Инструменты
- [x] `build-win/analyze.ps1` — прогон MSVC `/analyze` (`RunCodeAnalysis=true`) по решению
  с выгрузкой находок в `build-win/analysis/analyze_<name>_<config>.txt`
  (формат `file|line|rule|message`). Прогон Debug|x64: 255 находок, из них 49 в
  собственном коде `client/` + `windows/`.
- [x] `build-win/fix-todo-newlines.py` — восстановление переводов строк в `TODO.md`
  (файл был записан вообще без переводов строк).

### Найдено и исправлено (память / безопасность)
- [x] `windows/PublicHubsFrm.cpp:240` — **heap overflow на 1 байт**: буфер распаковки bzip2
  имел ровно `size*20` байт, а `l_out[outSize] = 0` писал за его конец, если распакованные
  данные занимали весь буфер. Буфер увеличен на 1 байт + проверка индекса. (HIGH)
- [x] `client/Encoder.cpp:80` (`fromBase32`) — запись `dst[offset]` при `len == 0`
  (соль ADC-хаба длиной 1 символ → `saltBytes = 0` → OOB-запись в 0-байтовый буфер).
  Добавлен гвард `dst == nullptr || len == 0`; `client/AdcHub.cpp:1463` — буфер не нулевой.
- [x] `client/Encoder.cpp:120` (`isBase32`) — `g_base32Table[src[i]]` с `signed char`
  → отрицательный индекс (OOB-чтение) для не-ASCII magnet-хэша; добавлен
  `(unsigned char)`-cast.
- [x] `client/QueueItem.cpp:132` (`calculateAutoPriority`) — деление на `getSize()`,
  которое может быть 0 (размер файла задаёт удалённый пир) → `EXCEPTION_INT_DIVIDE_BY_ZERO`.
  Добавлена проверка `getSize() <= 0`.
- [x] `client/UploadManager.cpp:293` и `:374` — проверка `(start + size) > sz` обходилась
  при `aBytes == -1` и `aStartPos > sz` (отрицательный размер) и при переполнении
  `int64` (`aBytes` близко к `INT64_MAX`). Размер и старт проверяются раздельно.
- [x] `client/SearchManager.cpp:303` — UDP-парсер `$SR` искал `" ("` через `rfind` по всему
  буферу: при подделанном пакете `j < i` → `size_t`-underflow в `substr` и подстановка
  чужого TTH в результат поиска. Поля разбираются от конца сообщения.
- [x] `client/iplist.cpp:291`, `client/PGLoader.cpp:63,141` — `substr(linestart, lineend - linestart - 1)`
  → underflow на пустой строке (весь остаток файла становился одной «строкой» правила);
  при LF-файлах терялся последний символ строки. Разбор переписан (CRLF/LF).
- [x] `client/File.cpp:437,449` (`formatPath`) — `path[1]` на пустой строке (OOB-чтение).
- [x] `client/Util.cpp:3170` (`getTempPath`) — `GetTempPath` возвращает требуемый размер
  буфера при переполнении → чтение за пределами `LocalArray<TCHAR, MAX_PATH>`.
- [x] `client/MD5Calc.cpp:20` (`CalcMD5FromFile`) — handle `CreateFile` не закрывался
  для пустых файлов и файлов > 4 ГБ (`GetFileSize` → `0xFFFFFFFF` → `int` → -1);
  заменён на `GetFileSizeEx`.
- [x] `client/FlyFeatures/flyServer.cpp:2351` — `l_dwBytesAvailable + 1` переполнял `DWORD`
  (0xFFFFFFFF → 0) при размере ответа от сервера.
- [x] `client/AdcHub.cpp:935` — `Util::toUInt32(...) * 8` считалось в 32 битах
  (переполнение → `m == 0`).
- [x] `client/AdcHub.cpp:289` — `*(short*)i->c_str()` (нарушение strict-aliasing +
  невыровненное чтение) заменено на чтение двух байт.
- [x] `client/BufferedSocket.cpp:329` — `substr(8, l_marker_tth - 8)` → underflow
  при коротком `$Search`-пакете; добавлена проверка длины префикса.
- [x] `client/nmdchub.cpp:376` — тег `L:` (`$MyINFO`) конвертировался через `Util::toInt`
  (знаковый) и умножался на 1024 в 32 битах → произвольный лимит от хаба.
- [x] `client/XMLParser/xmlParser.cpp:2291` (`parseFile`) — `(int)_ftelli64(f)` обрезал
  размер файла, `malloc` не проверялся → `fread(NULL, ...)` для файлов > 2 ГБ.
- [x] `windows/WinUtil.cpp:2083` — в `RegSetValueEx` для `DCLST_SHELL_DESC` передавалась
  длина **другой** строки (`MAGNET_SHELL_DESC`).
- [x] `windows/WinUtil.cpp:1991,1996,2000,2086,2090` — размер `REG_SZ` считался как
  `sizeof(TCHAR) * len + 1` вместо `sizeof(TCHAR) * (len + 1)` → значение без
  терминального нуля (нечётная длина).
- [x] `windows/WinUtil.cpp:1785,1837,1879,1921,1969,2045` — `RegQueryValueEx` получал
  размер буфера в символах вместо байт → обрезанное значение команды.
- [x] `windows/PropPage.cpp:202` — кисть `CreateSolidBrush` создавалась на каждое
  сообщение `WM_CTLCOLOR*` → утечка GDI-объектов (сотни в секунду). Кисть переиспользуется.
- [x] `windows/BarShader.h:209` — ключ кэша градиента не учитывал флаг `bLight`
  (плоский градиент и «объёмный» кэшировались под одним ключом).
- [x] `windows/CheckTargetDlg.cpp:32,44`, `windows/SpyFrame.cpp:354` — `_snwprintf` без
  гарантированного NUL → чтение за пределами буфера.

### Найдено и исправлено (безопасность цепочки обновления)
- [x] `client/FlyFeatures/AutoUpdate.cpp` — загруженный пакет обновления **не проверялся
  по TTH** из подписанного манифеста, а скачивался по обычному HTTP → MITM мог подменить
  payload (произвольный код, устанавливаемый `FlyUpdate.exe`). Добавлена проверка TTH
  скачанного файла (`Util::getTTH_MD5`) до записи на диск; при несовпадении файл удаляется.
- [x] `client/FlyFeatures/AutoUpdate.cpp` — распаковка zip считала признаком успеха флаг
  «есть ещё данные» (`UnZFilter` возвращает `Z_OK` при незавершённом потоке) → zip-обновления
  не устанавливались, а обрезанный payload принимался за корректный. То же для bzip2
  (результат разжатия игнорировался). Буфер на 1 байт больше ожидаемого размера.
- [x] `client/FlyFeatures/AutoUpdate.cpp` — размер файла из манифеста не проверялся
  (`new byte[m_size]` с отрицательным/огромным значением → `bad_alloc` без обработки).
- [x] `client/FlyFeatures/AutoUpdate.cpp` — путь и имя файла из манифеста не проверялись
  (path traversal → запись файла вне папки обновления). Добавлена проверка
  `isSafeRelativePath()`.
- [x] `client/FlyFeatures/AutoUpdate.cpp:322` — инвертированный флаг
  `l_is_invalid_sign_update = false` при неуспешной проверке подписи второго манифеста.
- [x] `client/FlyFeatures/flyServer.cpp` — конфиг fly-server (обычный HTTP, без подписи):
  невалидный `regex_find_ip` приводил к необработанному `std::regex_error` → падение.
  Добавлена валидация регулярки при загрузке конфига и `try/catch` в `windows/HubFrame.cpp`.
- [x] `client/FlyFeatures/flyServer.cpp` — список расширений `mediainfo_ext` из того же
  конфига подставлялся в SQL без экранирования → SQL-инъекция в локальную БД.

### Найдено и исправлено (COM / прочее)
- [x] `client/FlyFeatures/WinFirewall.cpp` — HRESULT `get_GloballyOpenPorts` не проверялся,
  указатель оставался неинициализированным → разыменование мусора (падение).
  Переписано на RAII-обёртку `CFlyComPtr` — заодно устранена утечка COM-ссылок
  (2..5 ссылок на каждый запрос).
- [x] `client/Client.cpp:401` — при несовпадении keyprint TLS-соединение не закрывалось:
  сессия с недоверенным пиром оставалась открытой.

### Проверка сборки
- [x] Debug|x64 Build — 0 предупреждений / 0 ошибок после каждого пакета правок.
- [ ] Финальный контрольный прогон: Debug|x64 **Rebuild** + Release|x64 **Rebuild** (0/0).
- [ ] Дымовой запуск EXE на Windows (требует GUI, вручную).
- [ ] Проверить обновление с реального сервера (исправленный путь проверки TTH).

### Отложено
- [ ] `windows/TreePropertySheet.cpp:212` (`doCamShoot`) — утечка GDI-объектов и
  `DeleteDC()` вместо `ReleaseDC()`. Код под неактивным макросом
  `SCALOLAZ_PROPPAGE_CAMSHOOT` → не компилируется, правка без проверки сборкой.
- [ ] Подпись манифеста обновления — SHA-1 + RSA-1024 (`client/FlyFeatures/AutoUpdate.cpp:780`).
  Требуется перевыпуск ключа на стороне сервера, менять только вместе с ним.
- [ ] `client/FlyFeatures/flyServer.cpp` — конфиг и обновления по HTTP: переход на HTTPS.

### Продолжение сессии 2026-10-19 (вторая половина)

#### Найдено и исправлено (память / безопасность)
- [x] `client/Util.cpp:1057` — буфер IDNA (`LocalArray<char, MAX_HOST_LEN>`) не оставался
  NUL-терминированным, если хост в ACP-конвертации был длиннее 255 байт → чтение за
  пределами стекового буфера в `IDNA_convert_to_ACE()`. Хост берётся из URL хаба
  (сети) и из `Favorites.xml`.
- [x] `client/SettingsManager.cpp` — настройки `*_COLUMNS_SORT` (`HUBFRAME_`,
  `SEARCH_`, `QUEUE_`, `FINISHED_DL/UL_`, `UPLOAD_QUEUE_`, `USERS_`,
  `HUBS_PUBLIC/FAVORITES/RECENTS_`, `DIRLIST_`, `TRANSFERS_`) не проверялись и
  использовались как индекс колонки (обрезается до `uint8_t`) → выход за границу
  массива колонок окна. Добавлена проверка диапазона `-1..31` + проверка в
  `windows/TypedListViewCtrl.h` (`setSortColumn`, `findColumn`, `getRealSortColumn`)
  и в `windows/ExListViewCtrl.cpp` (`insert`).
- [x] `client/FavoriteManager.cpp:1368` — `HeaderSort` из `Favorites.xml` (файл
  приходит и с ISP-сервера) не проверялся и использовался как индекс колонки.
- [x] `client/FavoriteManager.cpp:1077` — разыменование `nullptr`: хабы, помеченные
  в ISP-файле как `ISPDelete="1"`, отсутствуют в `g_favoriteHubs`.
- [x] `client/FavoriteManager.cpp:1982` (`removeallRecent`) — утечка всех
  `RecentHubEntry` (в векторе хранятся указатели).
- [x] `client/HashManager.cpp:644` — в fallback-ветке (когда `VirtualAlloc` не
  удался) выделялся **один** буфер `g_HashBufferSize`, а `fastHash()` пишет во вторую
  половину → переполнение heap на 16 МБ. Буфер теперь `g_HashBufferSize * 2`,
  добавлена проверка в `fastHash()`.
- [x] `client/HashManager.cpp:84` — `blockSize` из NTFS-Alternate-Stream (`.gltth`)
  не проверялся → деление на ноль или гигантский `AutoArray` → `bad_alloc` без
  обработки. Добавлена проверка + защита в `client/MerkleTree.h` (`calcBlocks`).
- [x] `client/SSLSocket.cpp:70,149` — при неудачном `SSL_new()` `checkSSL()` не
  бросает исключение (пустой handle) → разыменование `nullptr` в `SSL_set_verify()`.
- [x] `client/CFlylinkDBManager.cpp:4458` — размер blob'а дерева TTH обрезался до
  `int` (переполнение → `NULL` в БД) + `getLeaves()[0]` без проверки на пустоту.
- [x] `client/SSL.h:73` — `scoped_handle::operator=(scoped_handle&&)` не освобождал
  прежний ресурс → утечка OpenSSL-объектов.
- [x] `client/DownloadManager.cpp:668` — `+ " Error = " = e.getError()`: присваивание
  вместо конкатенации → терялся весь контекст ошибки.
- [x] `client/DownloadManager.cpp:845` — отсутствующий `break` в
  `case SEV_RECOVERABLE` → неизвестная восстановимая ошибка пира обрабатывалась как
  «успех» и соединение не закрывалось.
- [x] `client/SettingsManager.cpp:1720` (`COLOR_AVOIDING`) — сложение `int` из
  файла настроек переполнялось (UB) и отрицательное значение принималось.
- [x] `client/SimpleXML.cpp:249` (`fromXML`) — при исключении парсинга объект
  оставался с итератором на освобождённом потомке (use-after-free при
  последующем `getChildData()`).
- [x] `client/CompatibilityManager.cpp:172` — `FreeLibrary()` для модуля, полученного
  через `GetModuleHandle()` (счётчик ссылок не увеличивался) → риск выгрузки
  `ntdll.dll`.
- [x] `client/CompatibilityManager.cpp:1082,1166` — перебор дисков начинался с
  `C:` при бите 0 = `A:` → неверный учёт сетевых дисков в статистике.

#### Найдено и исправлено (windows/UI)
- [x] `windows/SearchFrm.cpp:2994` — `(i - 1) % size` даёт `-1` при `i == 0`
  → чтение `wnds[-1]` и `SetFocus()` с мусорным HWND (обычное Shift+Tab из строки
  поиска).
- [x] `windows/BarShader.cpp:520` — цикл `_x <= w` писал пиксель за правой границей
  DIB (в соседней ветке — `_x < w`).
- [x] `windows/TypedListViewCtrl.h:230` — `wcsncpy` без NUL-терминации в буфер
  `LVN_GETDISPINFO` (размер буфера задаёт common control) → чтение за его границей.
- [x] `windows/UsersFrame.cpp:307` — `SETTING(FAVUSERLIST_DBLCLICK)` из
  пользовательского конфига использовался как индекс массива без проверки.
- [x] `windows/PublicHubsFrm.cpp:385` — `-1` при разборе строк ISP-списка: терялся
  последний символ строки и происходил underflow на пустой строке.
- [x] `windows/QueueFrame.cpp:1256` — `CheckMenuItem()` с id-команды, но без
  `MF_BYCOMMAND` (трактовалось как позиция) → текущее значение не отмечалось.
- [x] `windows/SearchFrm.cpp:3448` — пропущена запятая: `"720p" "x264"` склеивалось в
  `"720px264"`, категория `x264` не создавалась.

#### Найдено и исправлено (потоки)
- [x] `client/QueueManager.cpp:393` (`userIsDownloadedFiles`) — `g_userQueueMap`
  читалась без блокировки, хотя писатели держат `QueueItem::g_cs` (рекурсивный
  мьютекс) → гонка с `insert()` (перехеширование карты).
- [x] `client/QueueItem.h` — `isWaiting()` и `getDownloadsSegmentCount()` читали
  `m_downloads` без `m_fcs_download`.
- [x] `client/QueueItem.cpp:329` (`isFinished`) — `m_done_segment.size()` читалось
  до захвата `m_fcs_segment`.
- [x] `client/UploadManager.h:115` (`getUploadCount`) и `client/UploadManager.cpp:1215`
  — `g_uploads.size()` читалось без `g_csUploadsDelay`.
- [x] `client/CFlylinkDBManager.h:780` (`get_tth_cache_size`) — размер кэша читался
  без `g_tth_cache_cs`.
- [x] `client/AdcHub.h:45`, `client/nmdchub.h:57` (`getUserCount`) — размер списка
  пользователей читался без `m_cs`.
- [x] `client/ShareManager.h:440` — размеры кэшей читались без своих блокировок.
- [x] `client/FlyFeatures/flyServer.cpp:2532,2599,2676` — `.empty()` на
  счётчиках fly-server читался без блокировки (писатели — потоки хабов).

#### Проверка сборки
- [x] Debug|x64 **Rebuild** — 0 предупреждений / 0 ошибок, exit=0 (EXE=54887936).
- [x] Release|x64 **Rebuild** — 0 предупреждений / 0 ошибок, exit=0 (EXE=20752896).
- [ ] Дымовой запуск EXE на Windows (требует GUI, вручную).
- [ ] Проверить обновление с реального сервера (исправленный путь проверки TTH).

#### Отложено (требует архитектурной переработки)
- [ ] `client/OnlineUser.h:162` (`Identity::setNick`) — ник пира пишется без
  блокировки, а `getNick()` возвращает `const string&` → use-after-free при смене
  ника. Исправление требует возврата значения по копии (97 мест вызова,
  `Client::getMyNick()` тоже возвращает ссылку) — риск регрессий слишком велик
  для автоматического применения.
- [ ] `client/CFlylinkDBManager.cpp:227` (`errorDB`) — модальный `MessageBox` и
  HTTP-POST выполняются под глобальной блокировкой БД → блокировка всех операций с
  БД до реакции пользователя. Требуется вынести отчёт за пределы блокировки.
- [ ] `client/ShareManager.cpp:985,1727` — полное сканирование ФС выполняется под
  эксклюзивной блокировкой шары → хабы перестают отвечать на `$Search` на время
  сканирования. Требуется разделить «сбор дерева» и «публикацию».
- [ ] `client/ConnectionManager.cpp:1369` — сырой `Client*` используется после
  освобождения блокировки списка клиентов → UAF при отключении хаба.
- [ ] `windows/TreePropertySheet.cpp:212` (`doCamShoot`) — утечка GDI-объектов и
  `DeleteDC()` вместо `ReleaseDC()`. Код под неактивным макросом
  `SCALOLAZ_PROPPAGE_CAMSHOOT` → не компилируется.
- [ ] Подпись манифеста обновления — SHA-1 + RSA-1024
  (`client/FlyFeatures/AutoUpdate.cpp:780`). Требуется перевыпуск ключа на стороне
  сервера, менять только вместе с ним.
- [ ] `client/FlyFeatures/flyServer.cpp` — конфиг и обновления по HTTP: переход на
  HTTPS.

### ВАЖНО: кодировка исходников (CP1251) и инструменты правки
- [x] Русские комментарии в `client/` и `windows/` хранятся в **CP1251** (это не валидный
  UTF-8!). Любой инструмент, который читает файл как UTF-8 и записывает его обратно,
  заменяет байты `0x80..0xFF` на `U+FFFD` (EF BF BD) — комментарии портятся, а
  `git diff` показывает «невидимые» изменения в сотнях строк.
- [x] Восстановлено: `build-win/repair-cp1251.py` — по pristine-копии из git
  (`git show HEAD:<file>`) восстанавливает оригинальные байты всех повреждённых строк
  (сопоставление по «скелету» строки: ASCII-часть + маркер не-ASCII-участка).
  Прогон после правок: 654 строки восстановлены, 1 строка — вручную
  (`client/CompatibilityManager.cpp`, там менялась буква диска рядом с русским комментарием).
- [ ] **Правило на будущее**: правки исходников выполнять так, чтобы байты CP1251
  сохранялись — например, скриптом на Python в режиме `rb`/`wb` (замена ASCII-строк
  побайтово) либо `git apply` с патчем, в котором только ASCII-строки. После правок
  проверять `git diff --stat`: изменённых строк должно быть столько же, сколько
  реально затронуто.
- [x] Проверено: `git diff --stat` после восстановления — 1066 добавлений / 187
  удалений в 51 файле (только реальные правки), сборка Debug|x64 и Release|x64 — 0/0.

### Итог сессии 2026-10-19
- [x] Инструменты: `build-win/analyze.ps1` (MSVC `/analyze`), `build-win/repair-cp1251.py`
  (восстановление комментариев CP1251), `build-win/update-todo*.py`,
  `build-win/update-history*.py`, `build-win/fix-todo-newlines.py`.
- [x] Найдено и исправлено **53 дефекта** в собственном коде `client/` и `windows/`
  (память, безопасность цепочки обновления, гонки потоков, логика, реестр, GDI).
  Полный список — в `HISTORY.md`, раздел «2026-10-19».
- [x] Количество находок `/analyze` в собственном коде: 49 → 26 (оставшиеся —
  теоретические `_snprintf` без терминации и стилистические замечания).
- [x] **Контрольная сборка**: Debug|x64 Rebuild — 0 предупреждений / 0 ошибок
  (EXE=54883840); Release|x64 Rebuild — 0 предупреждений / 0 ошибок (EXE=20748800).
- [x] `git diff --stat`: 51 файл, изменения только по существу (комментарии CP1251
  восстановлены, `git diff` не показывает «мусорных» строк).
- [x] Дымовой запуск EXE на Windows (Release|x64, 2026-10-19 20:58 и 21:12): процесс жив 20 с,
  32 потока, 119 МБ ОЗУ, подключение к хабам (хабы fly-server.ru, dchub.one, cifracom),
  новых дампов нет. В `System.log` — только безобидная ошибка (несуществующая папка
  `Settings\Certificates\`, создаётся по мере надобности), без исключений и assert-ов.
- [x] В повторном запуске (после восстановления компиляции) клиент скачал файл с хаба («1976-06.djvu») — проверка протокола работает в рабочем режиме.
- [ ] Не выполнено (нужен GUI/окружение): реальная проверка автообновления с сервера
  (с исправленной проверкой TTH), тест в тёмной теме.

- [x] **Финальная контрольная сборка** (2026-10-20 02:31-02:36):
  Debug|x64 Rebuild — 0 предупреждений / 0 ошибок (EXE=54908928);
  Release|x64 Rebuild — 0 предупреждений / 0 ошибок (EXE=20761600).
- [x] **Финальный дымовой запуск** (Release|x64): процесс жив 30 с, 32 потока, 124 МБ ОЗУ,
  подключение к хабам, проброс портов через UPnP, новых дампов нет, в `System.log` нет
  исключений и assert-ов.
- [x] **В репозитории не осталось ни одного повреждённого байта U+FFFD** (проверены все
  отслеживаемые файлы).

### Восстановление комментариев CP1251 по всему репозиторию (2026-10-19)
- [x] Проверено: коммит `32a9e4ed` («refactor: defensive _snprintf/strcpy/memcpy fixes»)
  записал 7 файлов с уже повреждёнными байтами (U+FFFD вместо CP1251):
  `windows/MainFrm.cpp`, `client/ClientManager.cpp`, `client/OnlineUser.h`,
  `client/Socket.cpp`, `client/FinishedManager.cpp`, `client/idna/idna.cpp`,
  `client/ADLSearch.h`. Повреждение попало в репозиторий (коммит), а не появилось
  в этой сессии.
- [x] Восстановлено через `build-win/repair-cp1251.py`: строки сопоставляются по
  «скелету» (ASCII-часть + маркер не-ASCII-участка) с эталонными ревизиями
  (`32a9e4ed^`, `3f329713`, `58ebbbf8`), оригинальные байты CP1251 возвращаются.
  Итог: **0 байт U+FFFD во всём репозитории** (проверены все отслеживаемые
  `.cpp/.h/.rc/.xml/.txt/.md`).
- [x] Сборка после восстановления: Debug|x64 Rebuild — 0/0 (EXE=54883840),
  Release|x64 Rebuild — 0/0 (EXE=20748800).
- [x] `client/ADLSearch.h:21` — единственная строка, которую не удалось сопоставить
  автоматически (имя автора с латинской «ö», испорчено ещё в 2024 г.):
  восстановлена вручную (0xF6 в CP1251).

### Продолжение сессии 2026-10-19 (третья часть, ~4 ч)

#### Найдено и исправлено (windows/UI)
- [x] `windows/FlyUpdateDlg.cpp:90` и `windows/AboutLogDlg.h:53` — **переполнение стека**:
  `EM_GETTEXTRANGE` пишет в буфер `LocalArray<TCHAR, MAX_PATH>` строку произвольной длины
  (длина берётся из диапазона, а буфер — 260 символов). В `FlyUpdateDlg` текст приходит из
  скачанного по HTTP описания обновления → удалённый сервер (или MITM) присылает ссылку
  длиннее 259 символов → переполнение стека. Буфер выделяется по длине диапазона.
- [x] `windows/PopupDlg.h:149` — кисть `CreateSolidBrush` создавалась на каждое сообщение
  `WM_CTLCOLORSTATIC` → утечка GDI-объектов (всплывающие окна создаются постоянно).
- [x] `windows/SharePage.cpp:234` — сравнивался буфер с путём каталога вместо его имени
  (`vName` не использовался) → переименование шары выполнялось всегда, даже если имя
  не изменилось.
- [x] `windows/FolderTree.cpp:129` — после `NetApiBufferFree` указатель не обнулялся →
  **двойное освобождение** при неудачном `NetShareEnum`.
- [x] `windows/dclstGenDlg.cpp:366` — разыменование `_tth.get()`, когда TTH не рассчитан
  (файл не удалось прочитать) → падение.
- [x] `windows/RangesPage.cpp:105` — `LB_GETTEXT` не пишет терминатор → в строке оставался
  встроенный NUL → адрес не разбирался и кнопка «удалить» ничего не делала.
- [x] `windows/MessagePanel.cpp:271` — два раза проверялся `SHOW_EMOTIONS_BTN` вместо
  `SHOW_MULTI_CHAT_BTN` → панель сообщений рассчитывалась неправильной ширины.
- [x] `windows/EmoticonsDlg.cpp:118` — скрытый модальный диалог (нет эмотиконов) →
  **зависание всего клиента**.
- [x] `windows/SoundsPage.cpp:173` — `LVITEM` с `LVIF_TEXT` и `pszText == NULL` →
  запись по нулевому указателю (кнопка «Play»).
- [x] `windows/SoundsPage.cpp:212` — `GetSelectionMark()` возвращает -1, если элемент не
  помечен → `g_SoundsTable[-1]` (OOB).
- [x] `windows/PortalBrowser.cpp:456` — отрицательный код ошибки от DLL использовался как
  индекс массива → OOB-чтение.
- [x] `windows/PortalBrowser.cpp:213` — `FreeLibrary` вызывался дважды (деструктор и
  обработчик ошибки) → двойное выгрузка модуля.
- [x] `windows/AdvancedPage.cpp:101` — результат `SetDlgItemText` (BOOL) присваивался
  строке → формат iTunes затирался одним символом.
- [x] `windows/Players.cpp:96` — в поле «жанр» попадало название трека (copy-paste) и
  BSTR жанра не освобождался.
- [x] `windows/Players.cpp:266` — `WideCharToMultiByte` в неинициализированный буфер →
  чтение за пределами кучи при ошибке конвертации.
- [x] `windows/Players.cpp:466` — лишний `AddRef()` у COM-объекта → утечка на каждый
  «now playing».
- [x] `windows/PropPageTextStyles.h:79` — кисть сохранялась в свойстве окна, старая
  не удалялась → утечка GDI; на `WM_DESTROY` свойство тоже не удалялось.
- [x] `windows/PropPageTextStyles.cpp:298` — имя шрифта писалось только в редактируемый
  стиль, а charset/размер — во все → стили чата становились непоследовательными.
- [x] `windows/JAControl.cpp:150` — часы делились на 360 вместо 3600 → «10:00:00» вместо
  «1:00:00» в спаме Winamp.
- [x] `windows/PrivateFrame.cpp:86` — ключ счётчика личных сообщений отличался от ключа
  увеличения/уменьшения → счётчик никогда не уменьшался, и пользователю блокировались
  личные сообщения (>10) навсегда. Ключи унифицированы, уменьшение проверяется.
- [x] `windows/PopupsPage.cpp:167,183` — шрифт, выбранный в диалоге, терялся (сохранялся
  исходный `LOGFONT`) → шрифт всплывающих окон нельзя было изменить.

#### Найдено и исправлено (client/)
- [x] `client/ConnectionManager.cpp:808` — **прослушивающий сокет пересоздавался каждые
  250 мс**: новый сокет не получал `SO_REUSEADDR`, поэтому после отключения любого пира
  (порт в `TIME_WAIT`) `bind()` падал и слушатель не работал минутами. Сокет
  пересоздаётся только после реальной ошибки.
- [x] `client/CFlylinkDBManager.cpp:2142` — инвертированный `memcmp`: `l_is_need_update`
  становилось истинным, когда данные **не** изменились → данные возобновления торрента
  никогда не обновлялись в БД.
- [x] `client/CFlylinkDBManager.cpp` — 14绑定 `p_nick` (`User::m_nick`) со `SQLITE_STATIC`:
  SQLite не копирует строку, а ник меняется потоком хаба → **use-after-free** в БД.
  Заменено на `SQLITE_TRANSIENT`.
- [x] `client/ClientManager.cpp:1311` — инвертированный `dcassert` (срабатывал при каждом
  обновлении ника) → падение отладочной сборки.
- [x] `client/ConnectionManager.cpp:1421` — `setErrors(0)` выполнялось для **всех** файлов в
  очереди → сбрасывался флаг «ошибка протокола» (-1) у других пиров.
- [x] `client/ClientManager.cpp:481` (`findHub`) — порт из недоверенного ответа UDP-поиска
  обрезался до 16 бит (порт 0 → поиск ника во всех хабах). Добавлена проверка диапазона.
- [x] `client/ClientManager.cpp` — сырой `Client*` использовался после освобождения
  блокировки списка клиентов → UAF. Добавлен `ClientManager::completeAutodetect()`,
  который работает под блокировкой списка.
- [x] `client/SettingsManager.cpp:1338` — `RegQueryValueEx` без проверки результата →
  буфер без NUL → чтение за пределами стека.
- [x] `client/MappingManager.cpp:89` — при неизвестном статусе порта терялась вся
  информация о порте.
- [x] `client/WildcardsReg.cpp:180` — `size_t`-underflow в `substr` → `std::out_of_range`.
- [x] `client/StrUtil.h` — переполнение знакового типа в `stringToInt` (UB) → насыщение.
- [x] `client/TransferData.cpp:40` — узкая строка `""` передавалась в `%s` широкого
  `_snwprintf` → чтение за пределами литерала.
- [x] `client/MerkleCheckOutputStream.h:35` — деление на размер блока дерева, который может
  быть 0 → `EXCEPTION_INT_DIVIDE_BY_ZERO`.
- [x] `client/Segment.h:105` — `contains()` сравнивал концы через `==` вместо `>=`.
- [x] `client/HashValue.h:118` — `hash<HashValue<T>*>` хешировал данные за указателем, а
  `equal_to` сравнивал значения → несогласованная пара для контейнера.
- [x] `client/OnlineUser.h` / `client/User.h` — ник пира (`Identity::m_user_nick`,
  `User::m_nick`) изменялся без блокировки, а `getNick()` возвращал ссылку → **use-after-free**
  при смене ника. Добавлены per-object рекурсивные мьютексы, геттеры возвращают копию.
  Блокировка ника не удерживается при обращении к БД (порядок блокировок не инвертирован).
- [x] `client/FlyFeatures/CProgressDlg.h` — рабочий поток мог пережить диалог (use-after-free)
  и потерять handle потока. Добавлены heap-прокси интерфейса прогресса с блокировкой и
  ожидание потока в деструкторе.
- [x] `client/FlyFeatures/MiniHTML.h` — переполнение `szTag[16]` длинным тегом, `lstrcpy` в
  `lfFaceName[32]`, чтение за пределами стека при закрывающем теге без открывающего и
  бесконечный цикл на неизвестном HTML-entity.
- [x] `client/FlyFeatures/PropertyItemImpl.h` — `ATLTRY` проглатывал `bad_alloc` (указатель
  оставался неинициализированным), `wcsncpy` без NUL, `_alloca` с длиной из удалённых
  данных (переполнение стека UI-потока).
- [x] `client/CFlylinkDBManager.cpp` (`errorDB`) — модальный `MessageBox` показывался под
  глобальной блокировкой БД → все операции с БД зависали до реакции пользователя. Диалог
  теперь показывается только когда БД неработоспособна, остальные ошибки пишутся в лог.

#### Рефакторинг
- [x] `windows/WinUtil.cpp` — четыре почти одинаковые функции регистрации обработчиков
  протоколов (`dchub`, `nmdcs`, `adc`, `adcs`, ~40 строк каждая) заменены одной общей
  `internalRegisterUrlProtocolHandler()` (~120 строк дублирования удалено). Именно из-за
  дублирования размер `REG_SZ` считался по-разному в копиях, и ошибка была исправлена
  только в одной из них.
- [x] `client/StrUtil.h`, `client/OnlineUser.h`, `client/User.h` — имена локальных переменных
  и параметров приведены к соглашениям из `AGENTS.md` (`l_`, `p_`, `m_`).

#### Инструменты
- [x] `build-win/patch.py`, `build-win/apply-patches.py` + `build-win/patches-*.json` —
  побайтовое применение правок (обычный редактор портит комментарии CP1251).
- [x] `build-win/refactor-winutil-registry.py` — рефакторинг регистрации протоколов.
- [x] `build-win/repair-cp1251.py` — восстановление комментариев CP1251 (см. выше).

### Продолжение сессии 2026-10-20 (четвёртая часть)

#### Найдено и исправлено (клиент)
- [x] `client/DownloadManager.cpp:607` — **удалённый DoS**: пир мог объявить дерево без
  единого leaf'а (`bytes == 0`), тогда `bl * 0 < fileSize` всегда истинно и цикл
  `bl *= 2` крутился вечно (100 % CPU в потоке загрузки). Добавлена проверка пустого
  дерева с корректным завершением загрузки.
- [x] `client/QueueManager.cpp:1320` (`checkTarget`) — `aTarget[1]`/`aTarget[2]` без
  проверки длины → чтение за пределами строки (пустой атрибут `Target` в файле очереди).
- [x] `client/UploadManager.cpp:92` — проверка `getSocket()` выполнялась **после**
  разыменования `getSocket()->getIp()`.
- [x] `client/SettingsManager.cpp:1912` — файл настроек заменялся неатомарно
  (`delete` + `rename`): падение между ними оставляло клиент вообще без настроек.
  Заменено на `MoveFileEx(MOVEFILE_REPLACE_EXISTING)`.
- [x] `client/CFlylinkDBManager.cpp:1843` (`is_download_tth`) — общая подготовленная
  SQLite-статмента использовалась из нескольких потоков **без** блокировки БД.
- [x] `client/CFlylinkDBManager.cpp:2155` — `&p_resume[0]` на пустом векторе (UB).
- [x] `client/CFlylinkDBManager.cpp:3562` (`is_table_exists`) — имя таблицы
  подставлялось в SQL конкатенацией → потенциальная SQL-инъекция; заменено на
  параметр.
- [x] `client/CFlylinkDBManager.cpp:1333` — счётчик неотправленных статистик
  обнулялся и при недоступном сервере → записи терялись безвозвратно.
- [x] `client/HashManager.cpp:136` — `getLeaves()[0]` на пустом векторе (файл меньше
  размера блока).
- [x] `client/CFlyThread.cpp:121` (`Thread::start`) — handle потока сохранялся только
  при успехе первой попытки создания; при успехе второй handle терялся → поток не
  присоединялся, handle утекал.
- [x] `client/FlyFeatures/flyServer.h:436` — деструктор `CFlyServerAdapter` не
  присоединял поток запросов → поток жил дольше адаптера (use-after-free).
- [x] `client/FlyFeatures/fuSearch.cpp:34` — `Scan()` всегда возвращал `false`,
  игнорируя результат `ProcessFolder()`.

#### Найдено и исправлено (windows)
- [x] `windows/flattabctrl.h:812` (`SwitchTo`) — `m_active` может быть `nullptr`
  (после закрытия последней вкладки) → разыменование `nullptr` по кнопкам «назад/вперёд».
- [x] `windows/DirectoryListingFrm.h:627` — `l_filename.length() - 8` при длине имени
  меньше 8 → underflow и чтение за пределами кучи (файл с именем `files`).
- [x] `windows/MainFrm.cpp:2584` — таймер главного окна уничтожался до подтверждения
  выхода: если пользователь отменял выход, таймер больше не работал (не обновлялись
  скорость/часы/подсказка трея).
- [x] `windows/MainFrm.cpp:1519` — `CB_ERR` (-1) сравнивался с `uint32_t` → проверка
  ошибки всегда истинна; при ошибке `new _TCHAR[0]` и переполнение кучи.
- [x] `windows/MainFrm.cpp:2271` — `_tcsncpy` без NUL-терминации в буфер подсказки.
- [x] `windows/DirectoryListingFrm.cpp:1485` — пункт меню «избранные каталоги»
  индексировал список целей очереди (другая база id) → файл скачивался не туда.
- [x] `windows/DirectoryListingFrm.cpp:1307` (и 585, 1800) — `dl->getUser()` может быть
  `nullptr` (локальный список) → разыменование `nullptr`.
- [x] `windows/DCLSTPage.cpp:66` — индекс комбо «Ask/Search/Download/Open» не
  соответствовал значениям настройки `DCLST_ACTION` (сдвиг на единицу) → выбор
  «Download» сохранялся как «скачать и открыть».
- [x] `windows/TreePropertySheet.cpp:269` — `LoadLibrary("user32")` при каждом движении
  ползунка прозрачности без `FreeLibrary` → рост счётчика ссылок модуля.
- [x] `windows/Players.cpp` — четыре `BSTR` от iTunes (`album`, `artist`, `name`,
  `version`) не освобождались → утечка на каждый `/itunes`.
- [x] `windows/PopupManager.cpp` — `LoadLibrary("user32")` без `FreeLibrary` на каждое
  всплывающее окно; старый битмап заменялся без удаления.
- [x] `windows/ChatCtrl.cpp` — `IStorage`/`ILockBytes` перезаписывались без
  `Release()` на каждом смайлике; `IOleClientSite`/`IRichEditOle` не освобождались
  при неудачной вставке смайлика.
- [x] `windows/SearchFrm.h:956` — `m_search`/`m_wnd` перезаписывались, пока
  предыдущий поток поиска их читал (гонка данных).
- [x] `windows/SearchFrm.cpp:218` — потоки поиска торрентов не присоединялись в
  деструкторе → работали после уничтожения окна (use-after-free).
- [x] `windows/WaitingUsersFrame.cpp:547` — граница цикла обновления видимых строк
  не учитывала `l_top_index` → часть строк не обновлялась.
- [x] `windows/FinishedFrameBase.h:1039` — массив ширин колонок был на один элемент
  короче → колонка «сетевой трафик» имела ширину 10 пикселей.

#### Рефакторинг
- [x] `client/Text.h` — две перегрузки `tformat` (на 1 и на 3 аргумента) заменены
  одной вариативной: `Text::tformat` теперь поддерживает любое число аргументов, а
  вызовы вида `buf.resize(_snwprintf(...))` (при усечении `resize(-1)` → исключение)
  заменены на безопасный `Text::tformat` в `client/User.cpp` и `windows/QueueFrame.cpp`.
- [x] `windows/WinUtil.cpp` — регистрация обработчиков протоколов (4 копии) заменена
  одной общей функцией (см. выше).
- [x] `client/Util.cpp` (`formatExactSize`) — `_snwprintf` писал строку в себя же
  (перекрывающиеся буферы, UB) → отдельный буфер результата.
- [x] `client/DirectoryListing.cpp` — оператор «запятая» в предикате заменён явным
  кодом.

#### Инструменты
- [x] `build-win/patches-*.json` + `build-win/apply-patches.py` — набор побайтовых
  правок (по 36 наборов за сессию).

### Исправление насыщения при разборе чисел (2026-10-20, перед пушем)
- [x] `client/Util.h` — `Util::toInt()`/`toInt64()` использовали `atoi()`/`_atoi64()`:
  значение строки вне диапазона типа — это **неопределённое поведение** (переполнение
  знакового типа). Теперь значение **насыщается** на границах диапазона
  (`INT_MAX`/`INT_MIN`/`INT64_MAX`/`INT64_MIN`). Проверено отдельным тестом
  (`build-win/check-strutil.cpp`).
- [x] Найдена и исправлена ошибка в первом варианте исправления: знаковый бит типа
  вычислялся сдвигом вправо (`>> 31` → 1 вместо 0x80000000), из-за чего **любое**
  значение насыщалось до нуля. Ошибка поймана модульным тестом, а не сборкой.
  Итог: `build-win/check-strutil.cpp` — все проверки проходят; значения в пределах
  диапазона не изменились.
- [x] `client/StrUtil.h` — тот же алгоритм (файл сейчас никем не подключается, но
  приведён в соответствие).
- [x] `client/Text.h` — новая вариативная `tformat()` проверена отдельным тестом
  (`build-win/check-tformat.cpp`): 1..4 аргумента, усечение результата.
- [x] Сборка: Debug|x64 — 0/0, Release|x64 — 0/0.

### Рефакторинг и поиск ошибок (2026-10-21, сессия r6, раунд 6 — завершение)

- [x] `client/DownloadManager.cpp` — счётчики состояния торрентов
  (`m_torrent_resume_count`, `m_torrent_rename_count`) уменьшались без проверки →
  значение могло стать отрицательным (и тип `int` → 0xFFFFFFFF) → цикл выхода из
  клиента (`while (m_torrent_resume_count > 0)`) не завершался никогда, а resume-данные
  торрента не сохранялись.
- [x] `windows/DirectoryListingFrm.h` — поток разбора списка файлов должен был
  обязательно сообщить об окончании работы: ранние выходы из функции оставляли окно
  ждать поток вечно (зависание при закрытии). Добавлен guard (RAII) с общим состоянием.

#### Итог сессии
- [x] **Исправлено 96 дефектов** в 119 файлах (+2603 / −499 строк).
- [x] Debug|x64 Rebuild — 0/0 (EXE=54982656); Release|x64 Rebuild — 0/0
  (EXE=20800000).
- [x] MSVC `/analyze`: находок в собственном коде 24 → 18, новых нет.
- [x] Дымовой запуск Release|x64 (3 раза): процесс жив, подключение к хабам, исключений
  в `System.log` нет, новых дампов нет.

### Рефакторинг и поиск ошибок (2026-10-21, сессия r6, раунд 5 — атомарность и блокировки)

#### Найдено и исправлено
- [x] `client/Transfer.h/.cpp` — счётчики прогресса передачи (`m_pos`, `m_actual`,
  `m_runningAverage`) менялись из потока сети и читались из потока таймера и UI без
  синхронизации → «скачущая» скорость и «рвущиеся» проценты. Сделаны атомарными.
- [x] `client/QueueManager.h/.cpp` — флаги состояния очереди (`g_dirty`, `g_lastSave`,
  `g_is_exists_queueFile`) менялись из потоков хабов → потеря флага «изменено»
  (очередь не сохранялась) → сделаны атомарными.
- [x] `client/FavoriteManager.cpp` — поля избранного пользователя изменялись под
  **разделяемым** (read) замком → гонка с писателями → сделано `CFlyWriteLock`.
- [x] `client/FavoriteManager.cpp` — сохранение `Favorites.xml` не было защищено: два
  потока писали в один и тот же временный файл → смешанное содержимое → избранное
  терялось. Добавлена блокировка.
- [x] `client/LogManager.cpp` — `log()` помечена `noexcept`, но внутри создаются строки
  и элементы карты → `std::bad_alloc` → `std::terminate`. Тело вынесено в
  `logInternal()` и обёрнуто в `try/catch`.
- [x] `client/UploadManager.cpp` — зарезервированный слот сохранялся как `uint32_t` при
  64-битном таймере → обрезка → слот «жил» 49 дней вместо заданного времени.

#### Проверка сборки
- [x] Debug|x64 Rebuild — 0/0 (EXE=54981632); Release|x64 Rebuild — 0/0
  (EXE=20798464).
- [x] Дымовой запуск Release|x64: процесс жив (31 поток, 114 МБ), исключений и
  новых дампов нет.

### Рефакторинг и поиск ошибок (2026-10-21, сессия r6, раунд 4 — очередь и передачи)

Продолжение раунда 3: аудит менеджеров загрузки/выгрузки и менеджера очереди.

#### Найдено и исправлено (очередь)
- [x] `client/QueueManager.cpp` — **OOB-запись по индексу**: значение `Priority` из файла
  `Queue.xml` не проверялось и использовалось как индекс массива `g_userQueueMap` (6
  элементов) → `Priority="2147483647"` → запись за пределы массива. Значение
  проверяется при загрузке очереди.
- [x] `client/QueueManager.cpp` — **бесконечный цикл + `pop_front()` пустого deque** в
  обработчике авто-поиска: размер очереди меняется другими потоками, и при опустошении
  очереди условие цикла становилось истинным навсегда.
- [x] `client/QueueManager.h/.cpp` — карта очередей пользователей (`g_userQueueMap`)
  была **без всякой блокировки** (макрос `FLYLINKDC_USE_USER_QUEUE_CS` нигде не был
  определён) → гонка на `unordered_map` между потоком поиска и потоками соединений.
  Включена блокировка (рекурсивная — снятие источника вызывается под ней).
- [x] `client/QueueManager.cpp` — умножение значения настройки на 1024 выполнялось в
  32 битах (знаковое переполнение) → неверный приоритет файлов.

#### Найдено и исправлено (передачи)
- [x] `client/DownloadManager.cpp` — в ветке `catch(...)` файл загрузки обнулялся, но
  сама загрузка **не снималась** (слот файла занят навсегда), а следующая запись
  данных разыменовывала `nullptr` → падение. Загрузка снимается через
  `failDownload()`, добавлена проверка файла загрузки.
- [x] `client/DownloadManager.cpp` — число параметров команды `$ADCSND` не проверялось:
  пир без параметров вызывал assert (в debug) или «успешную» загрузку нулевого
  размера (в release) с ложной меткой «файл недоступен».
- [x] `client/DownloadManager.cpp` — позиция старта от пира не сверялась с запрошенной,
  если размер файла был неизвестен.
- [x] `client/DownloadManager.cpp` — `find_last_of(".!fl")` вместо `rfind(".!fl")`:
  искался последний **символ** из набора, а не подстрока → имя завершённого файла
  торрента обрезалось на 4 символа.
- [x] `client/UploadManager.cpp` — `std::bad_alloc` из `prepareFile()` не ловился
  (`Exception` — не `std::exception`) → исключение выходило из `noexcept`-функции →
  `std::terminate` → падение клиента.
- [x] `client/UploadManager.cpp` — счётчик соединений пользователя уменьшался дважды
  (загрузка удалялась из списка повторно) → неверный учёт числа соединений.

#### Проверка сборки
- [x] Debug|x64 Build — 0/0 после каждого пакета правок.

### Рефакторинг и поиск ошибок (2026-10-21, сессия r6, раунд 3 — заключительный)

Продолжение раунда 2: разбор последних находок аудита + проверка включённого «быстрого
пути» хеширования отдельным тестом.

#### Найдено и исправлено
- [x] `client/HashManager.cpp` — **быстрое хеширование никогда не работало**: размер
  сектора тома брался из третьего параметра `GetDiskFreeSpace` (это общий объём тома в
  байтах, а не размер сектора) → проверка выравнивания всегда была ложной. Размер
  сектора теперь запрашивается через `IOCTL_DISK_GET_DRIVE_GEOMETRY`; при неизвестном
  размере сектора быстрый путь не используется.
- [x] `build-win/check-fasthash.cpp` + `build-win/build-check-fasthash.cmd` — отдельный
  тест логики чтения быстрого пути (небуферизованные перекрывающиеся чтения): данные
  совпадают с обычным буферизованным чтением для размеров 0; 1; 4095; 4096; 4097;
  1 МБ; 16 МБ ± 1; 32 МБ + 12345 — **все проверки пройдены** (тест включал
  «включение» быстрого пути).
- [x] `windows/DirectoryListingFrm.h/.cpp` — **use-after-free**: рабочий поток разбора
  списка файлов обращался к уже уничтоженному окну (окно удаляется при закрытии
  приложения, поток при этом жив). Добавлено общее состояние потока и окна: поток
  проверяет «живость» окна перед каждым обращением, деструктор окна сбрасывает флаг,
  прерывает разбор и ждёт завершения потока.
- [x] `client/SSL.cpp` — результат `PEM_read_X509` не проверялся (повреждённый файл
  сертификата).
- [x] `client/CryptoManager.cpp` — пути к сертификату, заданные пользователем,
  затирались при каждом старте (настройка сохраняется на диск); CN сертификата больше
  не дополняется мусором до 39 символов (иначе поиск ника по CID давал чужой ник).
- [x] `client/DebugManager.cpp` — `noexcept`-функции создавали строки (исключение
  `std::bad_alloc` → `std::terminate`).
- [x] `client/TimerManager.h` — флаг `g_isRun` (пишет поток таймера, читают другие
  потоки) → `std::atomic`.
- [x] `client/ShareManager.h` — счётчик `g_hits` (пишут потоки хабов) → `std::atomic`.
- [x] `windows/HubFrame.cpp`, `client/ConnectionManager.cpp` — код под неактивными
  макросами исправлен (иначе проект не собирался бы при их включении).

#### Проверка сборки
- [x] Debug|x64 Rebuild — 0/0 (EXE=54963712); Release|x64 Rebuild — 0/0 (EXE=20793856).
- [x] MSVC `/analyze`: находок в собственном коде 24 → 18 (новых нет).
- [x] Дымовой запуск Release|x64: процесс жив, исключений в `System.log` нет, новых
  дампов нет.

### Рефакторинг и поиск ошибок (2026-10-21, сессия r6, раунд 2)

Продолжение аудита: 4 раунда параллельного анализа подсистем (менеджеры клиентов,
страницы настроек, крупные окна интерфейса, криптография/утилиты/XML).
Итог раунда: **ещё 48 исправлений** в 30 файлах.

#### Найдено и исправлено (client/)
- [x] `client/User.cpp` — **use-after-free / double free объекта `m_ratio_ptr`**: блокировка
  `m_ratio_cs` была объявлена под макросом `FLYLINKDC_USE_RATIO_CS`, который нигде не
  определён → объект коэффициента UD удалялся в потоке хаба, пока UI-поток читал его.
  Блокировка включена безусловно (`setLastNick`, `setIP`, `initRatioL`, `flushRatio`),
  член `m_ratio_cs` в `User.h` больше не зависит от макроса.
- [x] `client/Util.cpp` — генератор случайных чисел (`Util::rand`) использовал общее
  состояние без блокировки → гонка из десятков потоков; засевание — время в секундах
  (предсказуемо). Добавлена блокировка и смешанное засевание.
- [x] `client/CID.cpp` — идентификатор клиента (192 бита) генерировался
  предсказуемым генератором (он же попадает в CN сертификата TLS) → генерация через
  `RAND_bytes` OpenSSL.
- [x] `client/ConnectionManager.cpp` — `getConnection()` помечена `noexcept`, но внутри
  `new` и вставка в множество → `std::bad_alloc` → `std::terminate`. Добавлена
  обработка, вызывающие проверяют результат.
- [x] `client/ConnectionManager.cpp` — общие контейнеры `g_downloads`/`g_uploads`
  очищались без блокировки; повторная вставка в `catch`-блоке `addOnUserUpdated`
  могла бросить исключение снова (необработанное).
- [x] `client/Client.cpp` — при исключении из `connect()` сокет не возвращался в пул;
  добавлена обработка `std::bad_alloc`; «висячий» указатель на `FavoriteHubEntry`
  (запись из потока хаба, удаление из UI-потока) заменён на копию под блокировкой
  (новый `FavoriteManager::getFavoriteHubEntryCopy`).
- [x] `client/Client.cpp` — `allowPrivateMessagefromUser()` без проверки
  `m_replyTo` на `nullptr` (такая же проверка в `UserManager`).
- [x] `client/ClientManager.cpp` — `putClient()` стирал из реестра запись **другого**
  клиента с тем же URL.
- [x] `client/Flags.h` — флаги (`User::ONLINE` и др.) менялись без атомарности
  (неатомарный read-modify-write из разных потоков) → `std::atomic` + копирующий
  конструктор.
- [x] `client/ConnectionManager.h` / `client/UserManager.h` — счётчики
  `g_ConnToMeCount` и `g_isEmptyIgnoreList` → `std::atomic`.
- [x] `client/SimpleXMLReader.cpp` — **бесконечный цикл** при разборе XML с
  нераспознанной entity в объявлении кодировки (`entref()` не потребляет байты) →
  зависание потока разбора списка файла, пришедшего от пира.
- [x] `client/SimpleXMLReader.cpp` — лимит размера проверялся после чтения (буфер мог
  вырасти на 64 КБ сверх лимита); `&buf[bufPos]` при `bufPos == buf.size()`.
- [x] `client/CryptoManager.cpp` — `&kp[0]` по пустому вектору (результат
  `X509_digest` при ошибке) → выход за границы; тот же дефект в `client/AdcHub.cpp`.
- [x] `client/CryptoManager.cpp` — результат `PEM_write_*` не проверялся: при ошибке
  оставался обрезанный (пустой) ключ/сертификат; `RSA_new()`/`DH_new()` — без проверки
  на `NULL`; параметр `minValidityDays` не использовался (сертификат, истекающий через
  час, считался валидным и не перегенерировался).
- [x] `client/SSLSocket.cpp` — `X509_STORE` освобождался только в одной ветке (утечка
  OpenSSL-объекта); `SSL_get_cipher_name()` может вернуть `NULL`.
- [x] `client/BZUtils.cpp` — проверка «конец данных» использовала `insize` (размер
  входа вызывающей стороны, всегда не ноль) вместо `zs.avail_in` → обрезанный
  bz2-архив принимался как корректный.
- [x] `client/ThrottleManager.cpp` — результат чтения сокета (`-1` при ошибке)
  преобразовывался в `size_t` → счётчик токенов увеличивался вместо уменьшения;
  отрицательный «бакет» индивидуального лимита давал `SIZE_MAX` (лимит не работал);
  `localtime()` (общий буфер) заменён на потокобезопасный `localtime_s`.
- [x] `client/Encoder.cpp` — `toBase32()` дописывал результат в переиспользуемый
  буфер вместо замены содержимого.
- [x] `client/TaskQueue.h` — пропущена `;` после `dcassert` (ловушка для `else`),
  декремент счётчика блокировок без проверки (переполнение → отбрасывание всех задач).
- [x] `client/Singleton.h` — при исключении из конструктора указатель оставался
  висящим.
- [x] `client/ConnectivityManager.cpp` — флаг `g_is_running` не сбрасывался на
  успешном пути → автоопределение соединения больше не выполнялось.
- [x] `client/Speaker.h` — `shrink_to_fit()` при каждом добавлении слушателя.
- [x] `client/Transfer.cpp` — `getLastActivity()` разыменовывал уже удалённое
  соединение.

#### Найдено и исправлено (windows/)
- [x] `windows/BarShader.h` — **утечка GDI**: `DeleteObject()` вызывался для битмапа,
  выбранного в DC (удаление не выполнялось, дескриптор терялся) — утечка на каждой
  перерисовке меню и при очистке кэша. Сохранён и восстановлен прежний битмап.
- [x] `windows/DirectoryListingFrm.cpp` — обращение к каталогу как к файлу
  (`m_file`/`m_dir` — union) → чтение мусора; проверены тип элемента и `nullptr`.
- [x] `windows/HubFrame.cpp` — `LOWORD(count_char)` обрезал индекс символа в чате
  (после 65535 символов в чат подставлялся не тот ник); `substr` с отрицательным
  размером при `maxlen` от хаба меньше 5.
- [x] `windows/UsersFrame.cpp` — **бесконечный цикл** в `onRemove` (строка могла
  остаться в списке) → зависание интерфейса.
- [x] `windows/SearchFrm.cpp` — инвертированная проверка токена поиска: результаты
  чужих поисков не отбрасывались.
- [x] `windows/QueueFrame.cpp` — `erase(end())` при отсутствии элемента в карте (UB).
- [x] `windows/TransferView.cpp` — после удаления элемента сканирование начиналось с
  индекса 1 (первый элемент пропускался, строка оставалась в списке передач).
- [x] `windows/MainFrm.cpp` — `str[0]` по пустому вектору (UB); `std::out_of_range`
  при разборе командной строки из одного символа.
- [x] `windows/FinishedFrameBase.h` — утечка `FinishedItemInfo` при удалении записей
  журнала (объект не удалялся контролом).
- [x] `windows/PublicHubsFrm.cpp` — в множество попадали строки с «хвостовыми» NUL.
- [x] `windows/GeneralPage.cpp` — `LimitText` применялся к статической надписи вместо
  поля e-mail; фильтр `<`/`>` использовал неверный ID контрола; `GetCurSel()` == -1
  попадал в настройку.
- [x] `windows/PropPage.cpp` — `T_STR`/`T_INT` не проверяли результат чтения → при
  отсутствующем контроле настройка затиралась пустым значением.
- [x] `windows/PropPageTextStyles.cpp` — в `WM_CTLCOLORSTATIC` возвращалось `TRUE`
  вместо кисти.
- [x] `windows/BarShader.cpp` — инвертированный `dcassert` (не защищал от выхода за
  границы массива модификаторов).
- [x] `windows/SoundsPage.cpp` — число путей в таблице больше числа элементов
  списка; «сброс звуков» применял произвольную тему (контрол был отсоединён).

#### Проверка сборки
- [x] Debug|x64 Rebuild — 0 предупреждений / 0 ошибок (EXE=54957568);
  Release|x64 Rebuild — 0/0 (EXE=20792832).
- [x] Дымовой запуск Release|x64: процесс жив (32 потока, 125 МБ), исключений в
  `System.log` нет, новых дампов нет.

### Рефакторинг и поиск ошибок (2026-10-20, сессия r6)

Цель: автономный аудит собственного кода (`client/`, `windows/`) на реальные дефекты
памяти, логики, безопасности и потоков. Сборка Debug|x64 и Release|x64 должна остаться
зелёной (W=0 E=0). Инструменты: MSVC `/analyze` (`build-win/analyze.ps1`) + 9 раундов
параллельного аудита подсистем + побайтовые правки (`build-win/apply-patches.py`).

#### Инструменты (новое)
- [x] `build-win/apply-patches.py` — поддержка кодировки патча (`"enc": "cp1251"`) и
  числа замен (`"count": N`, `0` — заменить все вхождения). Русские комментарии в
  исходниках хранятся в CP1251 — без этого правки портили кодировку.
- [x] `build-win/mkpatch.py` — сборка патча из диапазона строк исходника (точное
  совпадение байтов, без ручного перенабора отступов).

#### Сеть и протокол (`client/`)
- [x] `client/Socket.cpp` — **переполнение heap-буфера в рукопожатии SOCKS5**: ответ
  прокси (10 байт) писался в вектор `connStr`, размер которого определяется запросом
  (при `SOCKS_RESOLVE` и имени хоста короче 3 символов — меньше 10 байт). Ответ вынесен
  в отдельный буфер.
- [x] `client/Socket.cpp` — **утечка дескриптора сокета**: при неудачном подключении
  `m_sock` обнулялся без `closesocket()`.
- [x] `client/Socket.cpp` — `writeAll()` игнорировал результат `wait()` при заполненном
  буфере отправки → бесконечный цикл (100 % CPU потока).
- [x] `client/SSLSocket.cpp` — `waitWant()` при `SSL_ERROR_WANT_WRITE` ждал чтение и
  возвращал признак записи → всегда `false` → TLS-рукопожатие всегда прерывалось.
- [x] `client/SearchQueue.cpp` — чтение очереди поиска без блокировки (гонка GUI-потока и
  потока таймера на `std::deque`).
- [x] `client/UploadManager.cpp` — проверка `m_slotQueue.empty()` до захвата `m_csQueue`.
- [x] `client/nmdchub.cpp`, `client/SearchQueue.cpp` — `atoi` на типе поиска из сети:
  значение `INT_MIN` → `INT_MIN - 1` (переполнение знакового типа, UB). Разбор через
  насыщающий `Util::toInt64`.
- [x] `client/nmdchub.cpp` — `$SearchRule Int/IntPas`: `l_int * 1000` переполняло
  знаковый `int` (значение приходит от хаба) → мусорный интервал поиска.
- [x] `client/nmdchub.cpp` — `sscanf_s("%u")` с указателями на `int` (нарушение
  контракта) и чтение `m_users.size()` без блокировки.
- [x] `client/AdcCommand.cpp` — `toCode()` читал 2 байта пустого параметра команды.
- [x] `client/AdcSupports.cpp` — `double → uint32_t` вне диапазона (UB) из `$MyINFO`.
- [x] `client/DirectoryListing.cpp` — `atoi`/`_atoi64` на атрибутах XML от пира;
  `tolower()` с отрицательным `char`.

#### Очередь, хранилище, хеширование (`client/`)
- [x] `client/QueueManager.cpp` — **бесконечный цикл в `QueueManagerWaiter::execute`**:
  указатель на элемент очереди не обновлялся → после переноса элемента цикл крутился
  вечно и поток фоновых задач переставал работать (100 % CPU).
- [x] `client/QueueManager.cpp`, `client/QueueItem.cpp` — **use-after-free**: в списке
  источников PFS сохранялись итераторы карты источников и использовались после
  освобождения блокировки. Сохраняется копия `PartialSource::Ptr`; обход карт
  источников выполняется под `QueueItem::g_cs` (порядок блокировок не изменён).
- [x] `client/QueueManager.cpp` — флаг `FLAG_PARTIAL` выставлялся раньше ссылки на
  источник → другой поток разыменовывал `nullptr`.
- [x] `client/QueueManager.cpp` — `getSourcesL().begin()->first` на пустой карте.
- [x] `client/QueueItem.cpp` — обход `PartsInfo` по парам без проверки чётности → чтение
  за пределами вектора (данные от пира).
- [x] `client/SharedFileStream.cpp` — `memcpy` в memory-mapped файл без проверки границ
  (добавлен размер отображённого региона).
- [x] `client/HashManager.cpp` — неограниченный размер дерева TTH из файла пользователя →
  `std::bad_alloc` вне обработчика → аварийное завершение потока хеширования.
- [x] `client/Util.cpp` — `getDirSize()`: рекурсия без ограничения глубины (junction →
  переполнение стека); `validateFileName()` не нейтрализовал `..` в начале и в конце
  пути; `loadP2PGuard()` терял последний символ строки при LF-окончаниях;
  `RegQueryValueEx`/`RegEnumValue` без проверки результата и без гарантированного NUL.
- [x] `client/Util.h` — `toUInt32()` на базе `atoi()` (UB на переполнении) заменён на
  насыщающий `stringToInt`; устранено предупреждение C4146 в шаблоне.
- [x] `client/FavoriteManager.cpp` — неатомарная замена `Favorites.xml` (delete + rename)
  → заменено на `MoveFileEx`; `moveUserCommand()` менял местами элемент с
  несуществующим соседом.
- [x] `client/ADLSearch.cpp` — `ADLSearch.xml` писался прямой записью с `TRUNCATE` →
  атомарная замена; `matchListing()` (noexcept) не ловил `std::bad_alloc`.
- [x] `client/GeoIP.cpp` — `malloc` без проверки (разыменование `NULL` в `MMDB_open`).
- [x] `client/WildcardsReg.cpp` — `search()` при `ignoreCase == false` сравнивал данные
  предыдущего вызова; `interval()` — underflow `size_t` → исключение `out_of_range`.
- [x] `client/File.cpp` — `File::read()` обрезал размер файла до 32 бит.
- [x] `client/CryptoManager.cpp` — `&aKP[0]` на пустом векторе (UB).
- [x] `client/SearchManager.cpp` — `getPartsString()` читал за пределами `PartsInfo`.
- [x] `client/BufferedSocket.cpp` — `std::bad_alloc` при вставке в буфер отправки не
  обрабатывался → необработанное исключение в потоке → падение клиента.
- [x] `client/FsUtils.cpp` — `1 << ind` (знаковый сдвиг на 31 — UB) и гонка на кэше
  томов между потоком хеширования и потоком окна (блокировка восстановлена).
- [x] `client/TaskQueue.h` — чтение очереди задач без блокировки.
- [x] `client/BaseUtil.h` — `AutoArray` заполнял только `size` байт вместо
  `size * sizeof(T)`.
- [x] `client/HashBloom.cpp` — деление на ноль на пустом фильтре; `copy_to()` не
  очищал приёмник (биты «залипали»).
- [x] `client/UserInfoBase.cpp` — `pm_msg()` не проверял пустого пользователя.
- [x] `client/CFlyThread.cpp` — **исключение из потока необработанно** → `std::terminate`
  → падение клиента. Добавлен `try/catch` в точке входа потока (`Thread::starter`).
- [x] `client/ShareManager.cpp` — флаги `m_is_refreshing`/`m_updateXmlListInProcess` не
  сбрасывались при ошибке (поток не запущен / `bad_alloc`) → обновление шары больше никогда
  не происходило. Добавлены RAII-guard'ы.
- [x] `client/ShareManager.cpp` — индекс TTH хранил итераторы `unordered_set`,
  инвалидируемые при rehash → use-after-free; после вставки в набор файлов записи
  индекса обновляются.
- [x] `client/ShareManager.cpp` — `on(TTHDone)` удалял из индекса запись **другого**
  файла с тем же TTH и не перезаписывал существующий ключ → файл пропадал из поиска.
- [x] `client/ShareManager.cpp` — `destinationShared()` читал `path[size-1]` без проверки
  длины; `AdcSearch::hasExt()` — `set_difference` с пересекающимися диапазонами и
  неотсортированными входами; список исключений читался без блокировки.
- [x] `client/CFlylinkDBManager.cpp` — общие prepared-команды (`load_last_ip_and_user_stat`,
  `load_transfer_historgam`, `load_transfer_history`, `load_ignore`) использовались без
  блокировки БД из нескольких потоков (гонка, порча `sqlite3_stmt`).
- [x] `client/CFlylinkDBManager.cpp` — имя таблицы подставлялось в SQL конкатенацией
  (потенциальная инъекция) → добавлен белый список; `get_block_size_sql()` с
  отрицательным размером файла → бесконечный цикл в `calcBlockSize` (переполнение
  `uint64`); переполнение `size_t` в `rfind` → переставлен порядок проверок.
- [x] `client/MerkleTree.h` — `calcBlockSize()` мог зациклиться при переполнении
  произведения (`uint64`).
- [x] `client/MappingManager.h` — глобальные строки внешнего IP и шлюза изменялись из
  одного потока и читались из других без блокировки.
- [x] `client/ResourceManager.cpp` — `shrink_to_fit()` освобождал буфер глобальных строк
  локализации, которые читаются другими потоками → use-after-free.
- [x] `client/FinishedManager.cpp` — `delete` по `shared_ptr` (double free) в коде под
  неактивным макросом.
- [x] `client/UserManager.cpp` — флаг пустого списка ignore изменялся под read-замком.

#### Автообновление и fly-server (`client/FlyFeatures/`)
- [x] `client/FlyFeatures/AutoUpdate.cpp` — ветка распаковки **zip** была без
  `try/catch` (в отличие от bzip2) → исключение из потока → `std::terminate` → падение
  клиента.
- [x] `client/FlyFeatures/AutoUpdate.cpp` — **проверка подписи манифеста пропускалась** при
  нулевом суммарном размере (`PackedSize` по умолчанию «0») → неподписанный манифест
  считался доверенным. Проверка выполняется всегда.
- [x] `client/FlyFeatures/AutoUpdate.cpp` — TTH payload'а проверялся после записи на диск;
  теперь хеш считается по распакованному буферу до записи. `Version` из манифеста
  фильтруется перед подстановкой в путь (path traversal), папка обновления создаётся
  заново для каждого запуска, пустой путь папки отвергается.
- [x] `client/FlyFeatures/flyServer.cpp` — списки конфигурации не очищались перед
  загрузкой (накопление данных при перезагрузке раз в 12 ч); распаковка ответа без
  ограничения размера (zip-бомба); `sprintf_s` с именем файла из протокола;
  `getRandomMirrorServer()` возвращал ссылку на элемент вектора.
- [x] `client/FlyFeatures/InetDownloaderReporter.cpp` — список окон и строка состояния
  без блокировки (GUI-поток и поток обновления).

#### XML-парсер (`client/XMLParser/`)
- [x] `xmlParser.cpp` — **неограниченная рекурсия** при разборе вложенных элементов →
  переполнение стека на документе из сети (манифест обновления парсится до проверки
  подписи). Добавлен лимит глубины (256).
- [x] `xmlParser.cpp` — `getNextChar()` уходил за терминатор строки на усечённой
  UTF-8-последовательности → чтение за пределами буфера.
- [x] `xmlParser.cpp` — `decodeSize()` (base64) при строке из одних `=` уходил назад за
  начало буфера → чтение мусора и огромный размер буфера.
- [x] `xmlParser.cpp` — `positionOfChildNode()` зацикливался, если элемент не найден.

#### Интерфейс (`windows/`)
- [x] `windows/PropPageTextStyles.cpp` — **выход за границы массива**: `GetCurSel()`
  возвращает -1 при отсутствии выделения → `colours[-1].value = ...` (запись за
  пределы статического массива) и `TextStyles[-1]`.
- [x] `windows/PopupDlg.h` — шрифты создавались **после** `Create()`, а `WM_CREATE`
  приходит синхронно → неинициализированный `HFONT` в `onCreate()`; кисть фона
  удалялась, но оставалась в классе окна (общий для всех popup'ов).
- [x] `windows/EmoticonsDlg.cpp` — `DeleteObject()` вызывался с объектом окна, а не с
  GDI-объектом; статический `g_pDialog` не сбрасывался в деструкторе.
- [x] `windows/JAControl.cpp` — `WM_COPYDATA` читался как строка без проверки `cbData`.
- [x] `windows/Players.cpp` — неинициализированные `BSTR` (`genre`, `version`) и
  непроверенные `HRESULT`; `BSTR version` не освобождался; underflow в `substr` для
  короткого имени файла.
- [x] `windows/PropPage.cpp` — `throw;` вне активного исключения → `std::terminate()`.
- [x] `windows/QueueFrame.cpp` — **use-after-free**: в данные пунктов контекстного меню
  сохранялся адрес элемента карты источников (источник мог быть удалён, пока меню
  открыто). Сохраняется копия пользователя.
- [x] `windows/MainFrm.cpp` — **переполнение heap-буфера** в автодополнении Quick Search.
- [x] `windows/WinUtil.cpp` — `HRESULT` объединялись побитовым `|` при создании ярлыка
  (ярлык не сохранялся + утечка COM); `RegQueryValueEx` без проверки результата;
  `LoadLibrary` без `FreeLibrary`.
- [x] `windows/WinUtil.h` — `ReleaseDC()` с чужим окном (утечка GDI-DC).
- [x] `windows/PopupManager.cpp` — `_tcsncpy` без NUL в `NOTIFYICONDATA`; переполнение
  `uint16_t` в счётчике позиций popup'ов; `substr` с отрицательным размером при
  `MAX_MSG_LENGTH < 3`.
- [x] `windows/BarShader.cpp` — `BitBlt` получал координаты вместо размеров прямоугольника;
  деление на ноль в `BuildModifiers` при высоте 1.
- [x] `windows/dclstGenDlg.cpp` — деление на ноль (`_filesCount == 0`) в прогресс-баре.
- [x] `windows/FinishedFrameBase.h` — `delete l_entry` выполнялся только в одной ветке
  → утечка объекта при удалении из истории.
- [x] `windows/SearchFrm.cpp` — утечка объекта сообщения при раннем выходе из
  `onSpeaker` (закрытое окно).
- [x] `windows/MessagePanel.cpp` — `GetSel()` без проверки → `len - end` underflow.
- [x] `windows/UsersFrame.cpp` — разыменование `nullptr` (нет выбранного элемента) и
  отсутствующая проверка `user` во второй ветке контекстного меню.
- [x] `windows/FolderTree.cpp` — `AppendPathSeparator()` применён к чужой переменной
  (исключённую папку нельзя было ни исключить, ни вернуть); разыменование `nullptr`
  при SPACE без выделения; выход за границы `m_dwMediaID[26]`; `m_pNTBufferFree`
  без проверки.
- [x] `windows/TypedListViewCtrl.h` — порядок колонок из настроек не проверялся на
  корректность перестановки → рассинхронизация состояния контрола.
- [x] `windows/SearchFrm.h` — `delete` объекта поиска выполнялся **вне** критической
  секции, защищающей множество (use-after-free / double free).
- [x] `windows/TransferView.cpp` — разыменование пустого `UserPtr` (коэффициент UD).
- [x] `windows/OMenu.cpp` — `erase(end())` при отсутствии пункта в списке.
- [x] `windows/WaitingUsersFrame.cpp` — разыменование `nullptr` в custom draw.
- [x] `windows/BaseChatFrame.cpp` — `restoreStatusFromCache()` без проверки контрола.
- [x] `windows/SoundsPage.cpp` — «сброс звуков по умолчанию» вызывался до заполнения
  списка (не работал) и делал повторный `Attach` элемента управления.
- [x] `windows/PopupsPage.cpp`, `windows/AdvancedPage.cpp` — значение настройки
  использовалось как индекс combo-box без проверки диапазона (`CB_ERR` → -1 в настройках).

#### Проверка сборки
- [x] Debug|x64 Build — 0 предупреждений / 0 ошибок после каждого пакета правок.
- [x] **Финальный контрольный прогон**: Debug|x64 Rebuild — 0/0 (EXE=54956544);
  Release|x64 Rebuild — 0/0 (EXE=20787200).
- [x] **Дымовой запуск** (Release|x64, 2026-10-20 22:15–22:18): процесс жив (35 потоков,
  129 МБ ОЗУ), подключение к хабам (dc.fly-server.ru, dchub.one), обновление шары
  работает (атомарное переименование файлов), новых дампов нет, в `System.log` нет
  исключений и assert-ов (единственная запись — отсутствующая папка
  `Settings\Certificates\`).

#### Отложено (требует переработки архитектуры или проверки на сервере)
- [ ] `client/FlyFeatures/flyServer.cpp` — глобальные переменные конфигурации
  (списки зеркал, хабов, регулярные выражения) пишутся потоком конфигурации и
  читаются другими потоками без блокировки → нужен переход на атомарную подмену
  общей структуры (`shared_ptr<const Config>`).
- [ ] `client/ResourceManager.cpp` — строки локализации перечитываются в GUI-потоке
  при смене языка, а читаются другими потоками (`STRING(x)` возвращает ссылку) →
  нужен переход на копирование или на immutable-схему с атомарной подменой.
- [ ] `client/HashManager.cpp` (`fastHash`) — размер сектора тома берётся не из того
  параметра `GetDiskFreeSpace` (быстрый путь хеширования не работал); требуется
  запрос геометрии диска и проверка выравнивания буфера.
- [ ] `client/ShareManager.cpp` — индекс TTH хранит итераторы `unordered_set`
  (инвалидируются при rehash); надёжное решение — перевести набор файлов на
  `std::list` (итераторы стабильны).
- [ ] `client/ShareManager.cpp` — глобальные счётчики (`g_hits`, `g_lastSharedFiles`,
  `g_CurrentShareSize`) изменяются без синхронизации.
- [ ] `windows/DirectoryListingFrm.h` — рабочий поток обращается к объекту окна и к
  элементам TreeView из чужого потока (use-after-free при закрытии окна).
- [ ] `client/ConnectionManager.cpp:1369` — сырой `Client*` используется после
  освобождения блокировки списка клиентов.
- [ ] `client/OnlineUser.h:162` (`Identity::setNick`) — ник пира пишется без
  блокировки, геттер возвращает ссылку (требуется возврат значения по копии).
- [ ] Конфиг fly-server и обновления по HTTP → HTTPS + подпись конфигуга (серверная
  часть не в этом репозитории).
- [ ] Подпись манифеста обновления — SHA-256 + RSA-2048 (требует перевыпуска ключа).

## 2026-12-26 - vendor libs
- [x] SQLite: sqlite-amalgamation-3550000.zip ???????? (????????? ? build-win/vendor-cache/sqlite-6b05f8c9f624.zip). ????? client/sqlite/sqlite3.{c,h} ????????? ? amalgamation 3550000 (3.55.0, 2026-12-07) ????? ?????? vendor-update.py (sqlite_fly.h + pragma); shell.c/sqlite3ext.h ??? ?????????. vendor-update.py ??? ????????? ?? 3550000.
- [ ] ?????? vendored-??????????: ??????? ???? ??? zlib-ng 2.3.3, libtorrent 2.1.3, boost 1.93.0, lua 5.5.1, sentry-native 0.17.8, ZenLib 0.4.42, MediaInfoLib 26.12, OpenSSL 4.1.1. ?? ???????? ?????????????: libtorrent/ZenLib/MediaInfoLib ???? ????????? ??????/manifest/vcxproj; boost/lua/sentry/openssl - major jump, ????? Windows-??????/?????????. jsoncpp/maxminddb/leveldb/bzip2/snappy/wtl/selene - ??? ????? ??????? ??? ??????? ?????????.
- [ ] ??? ????????? ??????? ?????????: ????????? Windows-?????? (Debug|x64+Release|x64) ? smoke-run.

## 2026-10-21 (продолжение сессии) — тёмная тема интерфейса
Цель: доделать тёмную тему — тёмный фон и белый текст во всех диалогах,
тёмные меню/тулбар, убрать «чёрный текст на сером фоне».
- [x] Аудит тёмной темы (`windows/Colors.h`, `WinUtil.cpp`, все `WM_CTLCOLOR*`).
  Найдена главная причина: `PropPage` возвращал тёмную кисть, но не выставлял
  цвет текста; ещё 2 страницы рвали цепочку сообщений (`bHandled`), 1 страница
  вообще не цеплялась к `PropPage`; 35 обычных диалогов не обрабатывали
  `WM_CTLCOLOR*` вовсе.
- [x] Реализация (см. «Phase E» в разделе «Тёмная тема интерфейса WTL»):
  палитра, общий `FlyTheme::handleCtlColor()`, миксин `CFlyThemeDlg` для 37
  диалогов, включение тёмного режима ОС до создания окон, применение его к
  меню/тулбару/статусбару.
- [x] Инструменты: `build-win/theme-dialogs.py` (подключение миксина к диалогам,
  побайтово, с сохранением CP1251), `build-win/theme-patches.py` (остальные
  правки), `build-win/shot.ps1` + `build-win/pixel.ps1` (дымовой запуск со
  снимками экрана и проверкой цветов пикселей).
- [x] Сборка: Debug|x64 Build — 0/0; Release|x64 Build — 0/0.
- [x] Визуальная проверка (Release|x64, снимки экрана): страницы настроек —
  тёмный фон + белый текст; обычные диалоги — тёмный фон (`#242628`).
- [ ] Проверка на Windows 11 (меню/тулбар/кнопки становятся тёмными через
  `SetPreferredAppMode(ForceDark)`); на Windows 10 22H2 с светлой системной
  темой ОС не рисует тёмными Win32-контролы.
- [ ] Финальный Rebuild обеих конфигураций.


## 2026-10-21 (session continuation) - dark theme
- [x] CFlyThemeDlg applies to real dialog HWND and reapplies on WM_FLY_THEME_CHANGED/live switch.
- [x] WM_CTLCOLORSTATIC uses OPAQUE bg in dark mode (less bleed-through).
- [x] Status bars subclassed/painted dark (generic msctls_statusbar32 + frame status bars).
- [x] PublicHubs filter/list WM_CTLCOLOR respects dark theme.
- [x] FlyThemeDlg.h/FlyThemeControls.h are present in vcxproj/filters.
- [ ] Build/check not run: Docker and MSBuild unavailable in this environment. Need Debug|x64+Release|x64 Rebuild and smoke run.
- [ ] Verify on Windows 10/11: menu/toolbar/command bar, status bars, combo/list/edit inside dialogs, live Light<->Dark switch.


## 2026-10-21 (final audit) - dark theme
- [x] Restore CP1251 comments corrupted by the editor (0 U+FFFD left).
- [x] Restore updateQuickSearches() in MainFrm::OnCreate.
- [x] TreePropertySheet selection uses dark highlight colors.
- [x] CFlyThemeDlg applies the theme from onInitDialog() to the parent of the focused control.
- [x] Dark title bar for dialogs via FlyTheme::applyDarkTitleBar().
- [x] Buttons with BS_BITMAP/BS_ICON are left to the OS (images preserved).
- [ ] Build/check still not run: Docker and MSBuild unavailable. Need Debug|x64+Release|x64 Rebuild and smoke run.
- [x] Status-bar tooltips are themed (dark tip colors), including MainFrm and BaseChatFrame.

## 2026-12-20 (branch dark-theme) - dark theme
- [x] InputBox: dark owner background/CTLCOLOR, title bar and child controls.
- [x] MDI child frames: dark client background via MDITabChildWindowImpl::WM_ERASEBKGND.
- [x] SearchFrame: status-bar progress/text uses FlyTheme colors.
- [x] GradientLabel: theme-aware gradient colors.
- [x] DimEdit: theme-aware default placeholder color.
- [ ] Build/check not run: Docker and MSBuild unavailable. Need Debug|x64+Release|x64 Rebuild and smoke run on Windows 10/11.
- [ ] Verify dark/light live switch and opened MDI windows after applying the theme.

## 2026-12-20 (autonomous session) - dark theme
План: править только тему, CP1251-файлы — побайтово, коммитить и пушить отдельными шагами; посторонние правки в client/ не трогать.
- [x] InputBox: исправить светлую тему после WM_ERASEBKGND (пропуск erase в светлом режиме) — раунд 3.
- [x] Owner-draw: WaitingUsersFrame, SearchFrm/SearchFrm.cpp, flattabctrl — заменить жёстко заданные цвета на SETTING(...)/FlyTheme — раунд 4.
- [ ] Проверить активные RGB() в windows/ и client/FlyFeatures/ на неучтённые owner-draw участки.
- [ ] Коммит/пуш и финальная проверка доступности сборки (Docker/MSBuild отсутствуют).

## 2026-12-20 (vendor libs)
- [x] `python vendor-update.py --no-commit` ��� zenlib, mediainfolib, wtl, zlib-ng, jsoncpp, maxminddb, boost, leveldb, bzip2, lua, libtorrent, snappy, sentry-native, selene (�����/���� ���宦���).
- [ ] ZenLib 0.4.42 / MediaInfoLib 26.12 ������� (��� ����� ����): ����� ������ ��������� `vendor-patches/zenlib.patch` ��� 0.4.42; MediaInfoLib 26.12 ������ tinyxml2 (����� ��४�� manifest + `mediainfolib/MediaInfoLib_2022.vcxproj`) � ����� ���������� �����. ���� �஢�ન �� ��㯭�.
- [ ] OpenSSL �� �室����: ������ ��⥫쭠� ����樨 �� 3.0.19 (�. 蠣 ��).
- [ ] ��ண�/ᡮમ Docker/MSBuild �� ���㭥��.

## 2026-12-21 (wxWidgets migration, branch wxWidget)
- [x] Создана ветка `wxWidget`; несвязанные незакоммиченные dark-theme правки сохранены в stash `stash@{0}: On wxwidget: wip-dark-theme-uncommitted` (`AGENTS.md`, `windows/InputBox.cpp`, `windows/MainFrm.cpp`, `windows/OMenu.cpp`).
- [x] `AGENTS.md`: удалено правило про Docker/Ubuntu build (MSVC/x64 сборка).
- [x] Собран wxWidgets (master, static, x64, v143) из `F:\src-git\wxWidgets` -> `lib/vc_x64_lib` (без samples/tests/demos).
- [x] Создан каркас wx-приложения: `flylinkdc_wx.vcxproj`, `windows/wxwidgets.props`, `windows/wxFlylinkApp.*`, `windows/wxMainFrame.*` (AUI shell: меню/toolbar/статусбар, transfers/log panes, стартовая вкладка).
- [x] Добавлены wx-окна/заготовки: `windows/wxHubFrame.*` (+ double-click user -> PM stub), `windows/wxPMFrame.*`, `windows/wxFavHubsFrame.*`, `windows/wxSearchFrame.*` (initial query), `windows/wxQueueFrame.*`, `windows/wxTransfersPane.*`, `windows/wxUsersFrame.*`, `windows/wxFinishedFrame.*` (DL/UL), `windows/wxADLSearchFrame.*`, `windows/wxTextFrame.*` (Notepad/Stats), `windows/wxSettingsDialog.*` (tree/pages).
- [x] MainFrame: Quick search (toolbar), Refresh action, toggle Transfers pane, About dialog, UI timer/status polish, tray icon (minimize/restore).
- [x] Добавлены wx-заготовки: `wxPublicHubsFrame`, `wxWaitingUsersFrame`, `wxPMFrame`, `wxFlylinkTaskBarIcon`, `wxHashProgressFrame`.
- [x] Favorite Hubs: connect/double-click открывает hub-tab (stub address).
- [x] MainFrame: singleton-открытие основных окон (не плодить дубликаты).
- [x] Проверено: `MSBuild flylinkdc_wx.vcxproj /m /p:Configuration=Release /p:Platform=x64 /v:minimal` собирает `compiled/FlylinkDC_wx_x64.exe` после каждого шага.
- [x] Экспериментальная core-сборка: `flylinkdc_wx_core.vcxproj` + `windows/wxFlylinkAppCore.cpp` + `windows/wxCoreBridgeStubs.cpp` (stubs для `g_RAM_*`, `g_is_auto_open_queue`, `g_DisableTestPort`, `g_settings`, `ToolbarManager::load/save/shutdown`). Линкуется с `client.lib`/deps (`/GR-`, `/MT`, v143), собирает `compiled/FlylinkDC_wx_core_x64.exe`, smoke-run OK.
- [ ] `dcpp::startup/shutdown` в `wxFlylinkAppCore.cpp` подключены под флаг `--init-core` (безопасный дефолт — без init). Нужно проверить реальный init/prefs paths/resources на Windows.
- [ ] Убрать `/FORCE:MULTIPLE` в `flylinkdc_wx_core.vcxproj`, аккуратно разрешить дубли символов.
- [ ] Порт реальной логики из WTL (`MainFrm`, Hub/Private/Queue/Search/Settings pages) с сохранением работоспособности WTL-сборки.
- [ ] Интеграция с core (`client.lib` / dcpp startup-shutdown): блокер ABI/зависимостей (`maxminddb` символы в client.lib, `boost__type_index__abi` RTTI mismatch `/GR-` vs `/GR`, неразрешённые GUI-глобалы `g_RAM_*`, `ToolbarManager::load/save`, `g_DisableTestPort`, `g_is_auto_open_queue`). Нужен мост/сборка в совместимой конфигурации.
- [ ] Реальный порт MainFrame/Hub/Search/Queue/Settings из WTL (`windows/main.cpp`, `windows/MainFrm.*` и др.) в wx.
- [ ] Сборка/проверка основного `flylinkdc_2022.sln` после миграционных изменений не выполнялась.
## ZenLib/MediaInfoLib -> vendor (manifests, 2026-12-26)
- [x] ZenLib (0.4.42) и mediainfl (26.12) синхронизированы через vendor-update.py/manifests (dry-run: add=0 update=0).
- [x] Удалены лишние артефакты (merge-vendors.bat, ZenLib_2022.vcxproj.user, vc17 для Zenlib/mediainfl).
- [x] Исправлены ссылки каталогов в sln/vcxproj (zenlib->Zenlib, MediaInfoLib->mediainfl, source->Source).
- [ ] Коммит синка Zenlib/mediainfl + проектных файлов (по запросу пользователя).
## 2026-12-27 - build Release|x64 + commit
- [x] Release|x64 build via MSBuild (vcvars64 + MSBuild.exe) of FlyLinkDC_2022.sln; exit code 0; exe compiled\flylinkdc_x64.exe (valid PE, MZ header).
- [x] Working tree changes (line endings, untracked vendor files, deletions) committed.## 2026-12-27 wx simplified client (hub chat + search + torrent download)
- [x] Switched to wxWidget; dark-theme fixes committed/pushed (57c57150).
- [x] Build wx mini-client (flylinkdc_wx_core) with real core startup.
- [x] Hub chat: connect via ClientManager, show incoming chat, send message, basic user list.
- [x] Search: send search, show results, double-click download to queue.
- [x] Fix crash on startup (-1073741819): init core prerequisites in wxFlylinkAppCore (Util/Settings/Resource/Timer/ClientManager/Throttle/Log + startup + ConnectivityManager::setup_connections). Exe starts, window stays running.
- [ ] Torrent/magnet download: open magnet/.torrent, add to queue/libtorrent, show in transfers.
- [ ] Keep UI minimal (no settings/media/extra windows).
- [ ] Deferred: dark-theme Win10 "Sounds/Providers" gray listview remains.

## 2026-12-27 - macOS (arm64, MacPorts) build attempt
- [x] Переключено на ветку `wxWidget`.
- [ ] Установить зависимости MacPorts: `sudo port install wxWidgets-3.2` (и при необходимости `sudo port select --set wxWidgets wxWidgets-3.2`).
- [ ] Адаптировать CMakeLists.txt для macOS/wxWidgets (сейчас Windows-only: mingw пути, WinAPI defs/libs, нет target для wx).
- [ ] Портировать/изолировать Windows-зависимости в `client/` и wx-обвязке для сборки на macOS (сейчас `client` тянет WinAPI; wxCore тянет winsock2/client startup).
- [x] Фундамент: `client/w.h`, `client/stdinc.h`, `client/compiler_flylinkdc.h`, `client/compiler.h` — POSIX/clang-совместимость (probe: Text.cpp доходит до `Util.h` -> `wininet.h`).
- [ ] Следующий блокер legacy core: `client/Util.h`/`Util.cpp` (wininet.h, WinAPI), затем Socket/BufferedSocket/Thread/File.
- [ ] После установки wxWidgets попробовать собрать минимальный wx scaffold (отдельный target без Windows-клиентского core).
- [ ] Сокеты: использовать `sockpp` (https://github.com/pavel-pimenov/sockpp.git) — vendored в `sockpp/` (upstream b614a77). Интегрировать в сборку/заменить WinSock-слой при портировании на macOS/Linux.
