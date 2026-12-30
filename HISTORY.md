## 2026-12-30 (4) - Linux/POSIX: единая проверка границы пути в ShareManager
- `client/Util.h`: добавлены `Util::isPathSeparator()` и `Util::isPathInside(path, prefix)` — общий case-insensitive helper для проверки, что путь совпадает с префиксом каталога или находится внутри него; граница принимается только по `/`, `\` или `PATH_SEPARATOR`, поэтому префикс без завершающего разделителя обрабатывается корректно.
- `client/ShareManager.cpp`: `destinationShared()`, `isShareFolder()`, `addExcludeFolder()`, `removeExcludeFolder()` используют `Util::isPathInside()` вместо разрозненных префиксных сравнений. Исправляет ложные срабатывания вида `.../share2` как подкаталог `.../share` и делает логику исключений/проверки шары одинаковой для POSIX и Windows-путей.
- Проверка: `cmake --build build-wx -j4` (`flylinkdc_core`, `flylinkdc_wx`, `flylinkdc_wx_core`) — PASS; `build-wx/flyhttp_test` — ALL TESTS PASSED; отдельный smoke-test `Util::isPathInside` (границы `/`/`\`, case-insensitive, корень без завершающего разделителя) — PASS.

## 2026-12-30 (3) - Linux/POSIX: регистронезависимые wildcard-паттерны File/FileFindIter
- `client/File.cpp` (POSIX-ветка): `flyPatternMatch()` передаёт `FNM_CASEFOLD` в `fnmatch()`, приводя поведение `File::findFiles()`/`FileFindIter` к Windows-register-insensitive wildcard-поиску (`*.xml*`, `*.XML`, `*.log`). Сохранена special-case обработка `*`/`*.*` как «все файлы».
- Проверка: `cmake --build build-wx -j4` (`flylinkdc_core`, `flylinkdc_wx`, `flylinkdc_wx_core`) — PASS; `build-wx/flyhttp_test` — ALL TESTS PASSED; отдельный POSIX-тест `File::findFiles()`/`FileFindIter` на смешанном регистре (`Mix.XML`, `list.xml.bz2`, `*.*`, `*.XML`) — PASS.

## 2026-12-30 (2) - Linux/POSIX: границы путей в ShareManager::isShareFolder
- `client/ShareManager.cpp`: `isShareFolder()` и `destinationShared()` теперь считают подпапкой/корнем share только путь с корректной границей каталога (`PATH_SEPARATOR` или `/`/`\`) и поддерживают корни share/exclude без завершающего разделителя. Исправляет ложные отрицания/пропуски при thorough-проверке и проверке destination-shared на POSIX.
- Проверка: `cmake --build build-wx -j4` (`flylinkdc_core`, `flylinkdc_wx`, `flylinkdc_wx_core`) — PASS; `build-wx/flyhttp_test` — ALL TESTS PASSED.

## 2026-12-30 (1) - Linux/POSIX: безопасная склейка пути торрента
- `client/DownloadManager.cpp`: `get_torrent_name()` теперь собирает путь сохранения торрента безопасно (`save_path` пустой -> только имя; есть завершающий разделитель -> конкатенация без дублирования; иначе вставляется `PATH_SEPARATOR_STR`). Устраняет латентную склейку `save_path + name` без разделителя на POSIX/Windows.
- Проверка: `cmake --build build-wx -j4` (`flylinkdc_core`, `flylinkdc_wx`, `flylinkdc_wx_core`) — PASS; `build-wx/flyhttp_test` — ALL TESTS PASSED.

## 2026-12-29 (10) - wxWidgets: Queue/Finished/Transfers/Users/PM подключены к ядруs: Queue/Finished/Transfers/Users/PM подключены к ядру
- `windows/wxQueueFrame.h/.cpp`: панель очереди подключена к `QueueManager` (чтение через `LockFileQueueShared`, слушатель `QueueManagerListener` с обновлением через `CallAfter`). Показываются цель/размер/приоритет/источники/статус/TTH, есть фильтр, удаление выбранного/всех, pause/resume, toggle auto-priority. В UI-only сборке без `FLYLINKDC_WITH_CORE` остаётся информационная заглушка.
- `windows/wxFinishedFrame.h/.cpp`: история Finished Downloads/Uploads подключена к `FinishedManager` (`lockList`/копирование snapshot, `removeItem`/`removeAll`, `FinishedManagerListener`).
- `windows/wxTransfersPane.h/.cpp`: нижняя панель передач показывает активные download/upload из `DownloadManagerListener::Tick`/`UploadManagerListener::Tick` (`TransferData`: пользователь, хаб, статус, скорость, размер, путь) и сводку D/U скоростей.
- `windows/wxUsersFrame.h/.cpp`: избранные пользователи из `FavoriteManager` (`LockInstanceUsers`, фильтр, toggle auto-grant slot, remove, `FavoriteManagerListener`).
- `windows/wxPMFrame.*`, `windows/wxHubFrame.*`, `windows/wxMainFrame.*`, `windows/wxFlylinkApp.h`: PM отправляет сообщения через `ClientManager::privateMessage` (при известном `HintedUser`); входящие приватные `ChatMessage` из `wxHubFrame` маршрутизируются в PM-вкладку главного окна (переиспользование по пользователю/вкладке).
- Проверка: `ninja -C build-wx -j8` (macOS, `flylinkdc_core` + `flylinkdc_wx_core`) — PASS; `clang++ -fsyntax-only` для изменённых `windows/wx*.cpp` без `FLYLINKDC_WITH_CORE` — PASS (кроме `wxFlylinkAppCore.cpp`, который по смыслу core-only).

## 2026-12-29 (9) - wxWidgets: избранные хабы, логи и статус ядра в wx UI
- `client/LogManager.h/.cpp` (только POSIX): добавлен `setStatusSpeaker()` с атомарным указателем на функцию; `speak_status_message()` доставляет сообщения ядра в зарегистрированный обработчик wx (без `_WIN32` и без гонки по `g_isLogSpeakerEnabled`). Windows-ветка `PostMessage(WM_SPEAKER)` не изменена.
- `client/Util.cpp` (macOS): `Util::getModuleFileName()` использует `_NSGetExecutablePath()` вместо несуществующего `/proc/self/exe`; исправлен путь `PATH_EXE`/`Settings/` и устранено создание лишнего каталога `flylinkdcflylinkdcSettings/` в CWD при старте.
- `windows/wxFavHubsFrame.h/.cpp`: вместо заглушки подключён `FavoriteManager` — список из `LockInstanceHubs::getFavoriteHubs()`, диалог добавления/редактирования (имя, адрес с нормализацией `dchub://`, описание, ник, пароль, автоподключение), удаление, сохранение через `save_favorites()`, подключение в новую вкладку `wxHubFrame`, автообновление по `FavoriteManagerListener` через `CallAfter`. В UI-only сборке без `FLYLINKDC_WITH_CORE` сохранена заглушка.
- `windows/wxMainFrame.h/.cpp`: панель логов подключена к `LogManager::setStatusSpeaker()` (на POSIX); статус-бар обновляется таймером из `DownloadManager::getRunningAverage()`, `UploadManager::getRunningAverage()/getFreeSlots()/getSlots()`, `ShareManager::getShareSize()` и числа хабов/пользователей; `onRefreshShare()` вызывает `ShareManager::refresh_share()`; быстрый поиск открывает `wxSearchFrame` и сразу запускает поиск; при старте выполняется `connectAutoFavorites()`; стартовая страница и лог отражают реальное состояние core.
- `windows/wxFlylinkAppCore.cpp`: вызов `m_pMainFrame->connectAutoFavorites()` после инициализации ядра, заголовок окна обновлён.
- `windows/wxSearchFrame.h/.cpp`: добавлен публичный `search()`; путь загрузки нормализуется через `AppendPathSeparator()` перед склейкой с именем файла (аналогично правкам в `QueueManager`/`DirectoryListing`).
- `windows/wxHubFrame.h/.cpp`: фильтр онлайн-пользователей по нику (`EVT_TEXT` + кэш строк) и `getOnlineCount()` для статус-бара.
- Проверка: `cmake -S . -B build-wx -G Ninja -DFLYLINK_BUILD_CORE_WX=ON`, `ninja -C build-wx -j8 flylinkdc_core flylinkdc_wx_core` — PASS; `clang++ -fsyntax-only` для изменённых `windows/wx*.cpp` без `FLYLINKDC_WITH_CORE` — PASS; смоук-запуск `build-wx/flylinkdc_wx_core` с чистым `Settings/` — без падений, конфигурация и `Logs/System.log` создаются рядом с exe. Windows MSVC-сборка на этой машине недоступна.

## 2026-12-29 (8) - Linux/POSIX: нормализация целевого пути при скачивании DirectoryListing
- `client/DirectoryListing.cpp`: `DirectoryListing::download()` нормализует локальный `aTarget` через `AppendPathSeparator()` и добавляет имя подкаталога с `PATH_SEPARATOR_STR` только для не-root директорий. Устраняет латентную склейку локального пути (`/downloads` + `DirName`) при скачивании папок из file list.
- Проверка: `ninja -C build-wx -j4`, `build-wx/flyhttp_test` — ALL TESTS PASSED.
## 2026-12-29 (7) - Linux/POSIX: разделитель при сборке пути загрузки
- `client/QueueManager.cpp`: при формировании локальной цели загрузки (`FavoriteManager::getDownloadDirectory(ext) + aTarget`) каталог загрузки нормализуется через `AppendPathSeparator()`. Устраняет латентную склейку каталога и имени файла, если каталог загрузки/настройка задан без завершающего разделителя (актуально для POSIX, безопасно для Windows).
- Проверка: `ninja -C build-wx -j4`, `build-wx/flyhttp_test` — ALL TESTS PASSED.
## 2026-12-29 (6) - Linux/POSIX: безопасная склейка пути в File::findFiles
- `client/File.cpp` (POSIX-ветка): `File::findFiles()` при `append_path=true` нормализует базовый путь через `AppendPathSeparator()` перед добавлением имени найденного файла/каталога. Устраняет латентную склейку пути и имени, если вызывающий передал каталог без завершающего разделителя (Windows-ветка опирается на тот же контракт вызывающего, POSIX-ветка теперь устойчива).
- Проверка: `ninja -C build-wx -j4`, `build-wx/flyhttp_test` — ALL TESTS PASSED.
## 2026-12-29 (5) - Linux/POSIX: совместимость Windows-путей в настройках логов
- `client/LogManager.cpp`: на POSIX путь лога нормализует `\` в `/` до `Util::validateFileName()`. Это сохраняет совместимость со старыми Windows-настройками/шаблонами путей (`Settings\Logs\...`), которые иначе на Linux превращались бы в плоское имя файла из-за замены `\` на `_` в POSIX-ветке `validateFileName()`.
- Проверка: `ninja -C build-wx -j4`, `build-wx/flyhttp_test` — ALL TESTS PASSED.
## 2026-12-29 (4) - Linux/POSIX: протокольные пути SearchResult, нормализация ShareManager, логи/preview
- `client/SearchResult.cpp`:
  - `getFilePath()/getFileName()` теперь разбирают DC-протокольный путь по `\\` (внутреннее представление NMDC/ADC), а не по локальному `PATH_SEPARATOR`; это чинит разбор удалённых результатов поиска на Linux, где `PATH_SEPARATOR` = `/`.
  - `getFilePath()` сохраняет прежнюю семантику для директорий (возвращает путь каталога, включая завершающий разделитель, если он есть).
- `client/QueueManager.cpp`: авто-матч partial list после поиска берёт каталог через `p_sr->getFilePath()` вместо локального split по протокольной строке.
- `client/ShareManager.cpp`: `addDirectory()`/`removeDirectory()` нормализуют путь через `AppendPathSeparator()`; `addDirectory()` использует нормализованный путь во всех проверках/сравнениях/вставке. Исправляет добавление/удаление шары без завершающего `/` на POSIX и ложное совпадение префикса sibling-каталогов.
- `client/SettingsManager.cpp`: дефолт `INT_PREVIEW_CLIENT_PATH` оставлен Windows-путём только под `_WIN32`; на POSIX по умолчанию `smplayer`.
- `client/LogManager.cpp`: retry при ошибке записи лога создаёт каталог на POSIX при `ENOENT`/`ENOTDIR` (раньше проверялся только Windows code 3).
- `client/DownloadManager.cpp`: debug-лог статуса торрента собирает `save_path`/`name` через `PATH_SEPARATOR_STR` (вместо жёсткого `\\`).
- `client/Util.h`: `getFileExtWithoutDot()`/`getFileDoubleExtWithoutDot()` для `std::string` отклоняют точку, найденную в компоненте каталога (как wstring-варианты).
- Проверка: `ninja -C build-wx -j4`, `build-wx/flyhttp_test` — ALL TESTS PASSED, smoke `build-wx/flylinkdc_wx_core --help` и 8с под `DISPLAY=:1` (timeout 124) — без падений.
## 2026-12-29 (3) - Linux/POSIX: Socket::wait/waitConnected через poll()
- `client/Socket.cpp` (POSIX-ветка, Windows не затронута):
  - `Socket::wait()` и `Socket::waitConnected()` переведены с `select()`/`FD_SET` на `poll()`; снято ограничение `FD_SETSIZE` (1024) и устранено неопределённое поведение при дескрипторах >= 1024.
  - добавлен `pollSocketWait()`: таймаут клампится до `INT_MAX`, `EINTR` повторяется через `airdc_check`, невалидный сокет/пустой набор событий ждёт таймаут (как `select` с пустым набором fd), `POLLHUP`/`POLLERR`/`POLLNVAL` трактуются как готовность чтения/записи аналогично `select`.
  - `waitConnected()` проверяет `SO_ERROR`; при ошибке соединения сокет закрывается и возвращается `false`.
- Проверка: `ninja -C build-wx -j4`; `build-wx/flyhttp_test` — ALL TESTS PASSED; POSIX-тест сокетов (loopback connect/accept, timeout `wait(read)`, `wait(write)`, приём данных, EOF/HUP, невалидный сокет, дескриптор >= 1100 через `F_DUPFD`, отказ соединения) — PASS; smoke-запуск `build-wx/flylinkdc_wx_core` — без падений.

## 2026-12-29 (2) - Linux/POSIX: пути настроек, логов и загрузок, ensureDirectory
- `client/File.cpp` (POSIX-ветка): `File::ensureDirectory()` теперь повторяет семантику Windows — создаёт только родительские каталоги до последнего разделителя и не создаёт каталог с именем файла. Ранее при передаче полного пути к файлу (логи, `QueueManager::add`, сертификаты) на Linux создавался каталог `System.log`/`<file>`, из-за чего лог не писался, а нулевые загрузки падали на открытии.
- `client/Util.cpp`:
  - при первом запуске рядом с exe создаётся `Settings/` до проверки на запись; если каталог недоступен для записи (установка в `/usr/bin` и т.п.), на POSIX выполняется fallback в `~/.config/FlylinkDC++/` с `moveSettings()` (раньше проверялся только Windows-код ошибки 5, поэтому fallback на Linux не срабатывал);
  - `Util::migrate()` и `Util::BackupSettings()` используют `PATH_SEPARATOR_STR` вместо жёсткого `\\`.
- `client/SettingsManager.cpp`: шаблоны логов по умолчанию (`LOG_FILE_MAIN_CHAT`, `LOG_FILE_STATUS`, `LOG_FILE_PRIVATE_CHAT`) собираются через `PATH_SEPARATOR_STR`; миграция старого шаблона PM-логов понимает оба разделителя; проверка `%[targetdir]` не зависит от разделителя.
- `client/QueueItem.cpp`: `targetdrive` для `TEMP_DOWNLOAD_DIRECTORY` вычисляется как `C:\` только под `_WIN32`; на POSIX используется `/`.
- Проверка на Linux: `ninja -C build-wx -j4` — все цели собраны; `flyhttp_test` — все тесты PASS; запуск `flylinkdc_wx_core` из read-only каталога с чистым `HOME` создал конфигурацию в `~/.config/FlylinkDC++/` и обычный файл `Logs/System.log` (не каталог).

## 2026-12-29 - Linux/POSIX: File/FileFindIter, сокеты и пути
- `client/File.cpp` (POSIX-ветка, Windows не затронута):
  - `FileFindIter` переписан: точный путь возвращает один элемент (как `FindFirstFile`), wildcard-шаблоны (`*`, `?`, `[...]`) обрабатываются через `fnmatch` по basename, путь с завершающим `/` листит каталог; `lstat`+`stat` дают корректные `isLink()`/`isDirectory()`/`getSize()`, для висячей symlink размер 0; dot-файлы помечаются hidden.
  - `findFiles`/`deleteFiles`/`calcFilesSize`: нормализация ведущих `/`/`\` в шаблоне, glob-семантика Windows (`*.*` = все файлы), каталоги в `findFiles` с суффиксом `/`, symlink-to-dir не считается каталогом в delete/calc, исправлен пропуск инкремента итератора.
  - `File::read()` ищет в начало файла (как в Windows); `getTimeStamp`/`setTimeStamp` на Unix seconds через `stat`/`utimensat`; `getSize`/`isExist` согласованы с Windows-семантикой; `init` учитывает `CREATE_NEW`/`CREATE_ALWAYS`/`OPEN_ALWAYS`/`TRUNCATE_EXISTING`; `renameFile` при ошибке делает copy+delete (в т.ч. между ФС); `deleteFileT` использует `unlink`; `isAbsolute` на POSIX принимает любой путь, начинающийся с `/`.
- `client/CFlylinkDBManager.cpp`: `prepare_scan_folder` POSIX передаёт в `FileFindIter` явный шаблон `<dir>/*`.
- `client/ShareManager.cpp`: `isShareFolder` использует `PATH_SEPARATOR` вместо жёсткого `'\\'`.
- `client/DownloadManager.cpp`: `get_torrent_name` склеивает путь через `PATH_SEPARATOR`.
- `client/Socket.cpp`/`Socket.h`: POSIX `SO_SNDTIMEO`/`SO_RCVTIMEO` задаются как `struct timeval` (мс -> сек/мкс), `WSAEINPROGRESS` обрабатывается как non-blocking.
- Проверка на Linux (g++ 13.3.1, OpenSSL 3.5.9, wxGTK 3.2.8): `ninja -C build-wx -j4` — все цели собраны; `build-wx/flyhttp_test` — все тесты PASS; временный POSIX-тест `File`/`FileFindIter` (wildcard, symlink, timestamps, read/seek, rename, find/delete/calc) — PASS; smoke-запуск `flylinkdc_wx_core` под `DISPLAY=:1` 8 с — без падений.

## 2026-12-28 - Полная сборка ядра и wx-клиента с ядром на macOS (OpenSSL 3), портабельные фиксы и CMake-модуль для POSIX
- `cmake/FlylinkPosixCore.cmake` (новый, общий для macOS и Linux; подключён в корневом `CMakeLists.txt` и `wx-linux/CMakeLists.txt`): цели `flyhttp` (`httplib/httplib.cc` + `client/FlyHttp.cpp`, `CPPHTTPLIB_OPENSSL_SUPPORT`, OpenSSL 3 `find_package(OpenSSL 3 REQUIRED)`), `flylinkdc_core` и статические вендорные зависимости `flylinkdc_zlib` (`zlib-ng` без `ZLIB_COMPAT`, с `arch/generic` и `WITH_GZFILEOP`), `flylinkdc_bzip2`, `flylinkdc_leveldb` (`LEVELDB_PLATFORM_POSIX`), `flylinkdc_lua` (Lua 5.5 из `lua/`), `flylinkdc_libtorrent` (вендорный libtorrent 2.1.3, статически с `TORRENT_USE_OPENSSL`/`TORRENT_USE_LIBCRYPTO`/`BOOST_ASIO_NO_DEPRECATED`), `flylinkdc_boost_thread` (Boost 1.93 pthread/future из репо).
- Цель `flylinkdc_wx_core` (19 файлов `windows/wx*.cpp` из `flylinkdc_wx_core.vcxproj`, `FLYLINKDC_USE_WX` + `FLYLINKDC_WITH_CORE`) собирается как в корневом CMake (через `wx-config`), так и в `wx-linux/CMakeLists.txt` (через `find_package(wxWidgets 3.2)`). В `wx-linux` glob исключает точки входа mini/smoke, добавлены `flyhttp_test` и опция `FLYLINK_BUILD_WX_CORE`.
- `cmake/generate_stringdefs.py` (новый): POSIX-генератор `client/StringDefs.cpp` (`g_strings`/`g_names`) из `client/StringDefs.h` — аналог шага `MakeDefs.exe` в `client_2022.vcxproj`, вызывается через `add_custom_command` в build-каталог.
- Доведены до компиляции под OpenSSL 3 на macOS оставшиеся файлы ядра (probe 82/82 `client/*.cpp`, 19/19 wx core, 18/18 wx non-core):
  - `client/Util.cpp`: баланс скобок в `getBinaryDataFromInet*`, Win32 `getDownloadPath`/`playSound`/`GetTextResource`/`WriteTextResourceToFile` под `_WIN32`, POSIX `getTempPath` через `std::filesystem`.
  - `client/ShareManager.cpp`: Win32 `MessageBox`/`PostMessage` под `_WIN32` (POSIX `g_is_auto_open_queue`).
  - `client/CFlylinkDBManager.cpp` (переведён в UTF-8 BOM): POSIX `chdir`/`getcwd`, `FileFindIter` для `prepare_scan_folder`, `MessageBox`/`ShellExecute` под `_WIN32`.
  - `client/QueueItem.cpp`, `client/QueueManager.cpp`: явный `int64_t` для времени (`time_t` = `long` на Darwin vs `int64_t` = `long long`).
  - `client/compiler.h`: в ветку `SIZEOF_LONG == 8` добавлены отсутствующие `LI64_FMT`/`LU64_FMT` (чинит сборку wx с ядром на LP64).
  - `client/CFlyThread.h`: добавлен `#include "w.h"` для типов `DWORD`/`THREAD_PRIORITY_*`/`InterlockedExchange`.
  - `client/XMLParser/xmlParser.h/.cpp`: сохранён `FILEAPICSTR` (`const wchar_t*` при `_XML_FAST_UTF8_FILES_FOR_WINDOWS`), добавлена POSIX-перегрузка `xfopen` для широких путей (UTF-32→UTF-8) и `fseeko`/`ftello`.
  - `client/FlyFeatures/flyServer.cpp`: инклюды `MediaInfo`/`ZenLib` и вызовы `getExtMediaInfo`/`getMediaInfo`, `GetTextResource`, `psapi.h`, `MessageBox`, Teredo/IPv6 Win32-функции обёрнуты в `_WIN32` (POSIX-заглушки для отсутствующих библиотек); `Json::Int64`/`Json::UInt64` касты. Глобальные флаги `FLYLINKDC_USE_MEDIAINFO_SERVER`/`GATHER_STATISTICS` не отключались.
  - `client/File.cpp`: определение `FileFindIter::end` перенесено и в POSIX-ветку (раньше было только в `#ifdef _WIN32`).
- Новые переносимые POSIX-модули (Windows-ветки не затронуты):
  - `client/FlyFeatures/AutoUpdatePosix.cpp` — определение `AutoUpdate::g_exitOnUpdate` (на POSIX не нужен весь Win32 `AutoUpdate.cpp`).
  - `client/idna/idna_posix.cpp` — `IDNA_init`/`IDNA_convert_to_ACE`/`IDNA_convert_from_ACE` для UTF-8 доменов через вендорный `punycode.cpp` (замена Win32 NLS `idna.cpp` на POSIX).
  - `client/webrtc/rtc_base/synchronization/rw_lock_posix.{h,cc}` — `RWLockPosix` на `pthread_rwlock_t` (используется уже существующей POSIX-веткой `rw_lock_wrapper.cc`).
- Восстановлены отсутствовавшие вендорные заголовки, необходимые для сборки:
  - `leveldb/util/env_posix_test_helper.h` (объявление `EnvPosixTestHelper` из апстрима leveldb, инклюдится в `env_posix.cc`).
  - `zlib-ng/gzread_mangle.h` (сгенерирован из `gzread_mangle.h.in` с дефолтным пустым `ZLIB_SYMBOL_PREFIX`) и `zlib-ng/arch/arm/neon_intrins.h` (из запиненного коммита `f18efb82...`); манифест `vendor-manifests/zlib-ng.txt` обновлён (`arch/arm/neon_intrins.h` + упоминание сгенерированного `gzread_mangle.h`).
- `windows/wxFlylinkAppCore.cpp` (`detectUncompatibleSoftware`/`caclPhysMemoryStat` под `_WIN32`), `windows/wxHubFrame.h`/`wxSearchFrame.h`/`wxMainFrame.cpp` (подключение `client/stdinc.h` в ветке `FLYLINKDC_WITH_CORE`).
- Проверка на macOS arm64: все цели CMake (`flylinkdc_wx_core`, `flylinkdc_core`, `flyhttp`, `flylinkdc_libtorrent` и др., `flylinkdc_mini`, `flylinkdc_wx_mac_smoke`) собраны и слинкованы с OpenSSL 3 (`/opt/local/libexec/openssl3`); `flylinkdc_wx_core` запущен и проработал 12 с без ошибок и падений.


## 2026-12-28 - Linux/POSIX порт ядра (продолжение): больше core .cpp компилируется на Linux
- `client/FsUtils.h`: POSIX-стаб `CFsTypeDetector` дополнен `OnDeviceChange`/`SetNotifyWnd(HWND)`/хранением `m_hWnd` (совместимость с `HashManager.h` под `RIP_USE_STREAM_SUPPORT_DETECTION`), что разблокировало компиляцию зависимых файлов.
- `client/DownloadManager.h`: `<agents.h>` (MSVC Concurrency Runtime) подключается только под `_MSC_VER`; на Linux макрос `FLYLKINKDC_USE_TORRENT_AGENTS_CONC_TIMER` не включается.
- `client/w.h`: добавлены POSIX-шимы `_snprintf`, `_snwprintf`, `_sntprintf`, `_atoi64`, `sscanf_s` (для совместимости с существующим кодом).
- Исправлены регистрозависимые include для Linux (case-sensitive FS): `client/iplist.cpp` (`socket.h` -> `Socket.h`), `client/IPGrant.cpp` (`IpGrant.h` -> `IPGrant.h`), `client/SearchQueue.cpp`/`client/nmdchub.cpp`/`client/ClientManager.cpp` (`NmdcHub.h` -> `nmdchub.h`), `client/ResourceManager.cpp` (`XMLParser/XMLParser.h` -> `XMLParser/xmlParser.h`).
- Портабельные фиксы: `client/HashBloom.cpp` (`1i64` -> `static_cast<uint64_t>(1)`), `client/Transfer.cpp` (`1000I64` -> `1000LL`), `client/MD5Calc.cpp` POSIX-ветка чтения файла через `File`, `client/PGLoader.cpp`/`client/IpGuard.cpp`/`client/IPGrant.cpp` — запись примерных ini из Win32-ресурсов только под `_WIN32`, `client/LogManager.cpp` — `PostMessage`/`CompatibilityManager` только под `_WIN32`, `client/ADLSearch.cpp` — атомарная замена файла через `File::renameFile` на POSIX (Win32 `MoveFileEx` сохранён).
- `client/Util.cpp`: Linux-ветка для выбора `PATH_DOWNLOADS` (без `CompatibilityManager`/Win32 `getDownloadPath`), POSIX-реализация `getDirSize()` на `std::filesystem`, `validatePath()` на POSIX через `std::filesystem::is_directory`, мелкие Win32-guard'ы (`runningIsWow64`).
- Дополнительно (продолжение): в `client/w.h` добавлены POSIX-шимы `lstrcmpi/lstrcmp/lstrcmpiA/lstrcmpA`, `sprintf_s`, `RGB`, `byte`, `Sleep`; это разблокировало несколько core-файлов.
- `client/ConnectionManager.cpp`: `PostMessage` UI-уведомление только под `_WIN32`.
- `client/ConnectivityManager.cpp`: Win32 `MessageBox` заменён на `LogManager::message` на Linux (оба места).
- `client/Client.cpp`: `CompatibilityManager::isWine()` только под `_WIN32`.
- `client/FavoriteManager.cpp`/`client/SettingsManager.cpp`: атомарная замена файла через `File::renameFile` на POSIX (Win32 `MoveFileEx` сохранён); в `SettingsManager.cpp` include/вызовы `ToolbarManager` (Win32 UI) под `_WIN32`.
- `client/SearchManager.cpp`: `in_addr.S_un.S_addr` (Win32) -> `s_addr` на POSIX.
- `client/UploadManager.cpp`: собирается после `sprintf_s` shim.
- `client/DownloadManager.cpp`: `m_cs_alert_handler` под guard таймера агентов; добавлен `Sleep` shim (но файл всё ещё не компилируется из-за несвязанной с портом ошибки итератора libtorrent/unordered_set).
- `client/nmdchub.cpp`: Win32 `CompatibilityManager` (Teredo/IPv6/RAMFree) под guard; `shrink_to_fit()` на list под `_MSC_VER`.
- `client/Util.cpp`: добавлен `<filesystem>`; Win32 registry-функции выделены под `#ifdef _WIN32` с POSIX-стабами (пустые/false/0); исправлен дублированный блок registry после неудачной вставки; `INTERNET_FLAG_CACHE_IF_NET_FAIL` в getDataFromInetSafe защищён под `#ifndef FLYLINKDC_USE_HTTPLIB`. Файл целиком ещё не компилируется (следующий блокер: WinInet/Win32 API дальше по файлу).
- `client/DownloadManager.cpp`: фикс несвязанного с портом GCC-ошибки (присваивание const_iterator в iterator при поиске torrent handle) + guard Win32 MessageBox под `_WIN32`; файл проходит syntax-probe.
- `client/SettingsManager.cpp`: Win32-registry блок автоопределения языка инсталлятора (HKEY/RegOpenKeyEx) обёрнут в `#ifdef _WIN32` с POSIX-fallback на `getLanguageFileFromOldName()`; файл проходит syntax-probe.
- `client/DCPlusPlus.cpp`: `ToolbarManager` include/shutdown и `WSAStartup/WSACleanup` под `_WIN32` — syntax-probe PASS.
- `client/WildcardsReg.cpp`: shim `_totlower` в `w.h` — syntax-probe PASS.
- Итоговый probe всех `client/*.cpp` (82 файла, g++-13, Linux): **76 PASS / 6 FAIL** (реальные: `Util.cpp`, `CompatibilityManager.cpp`, `ShareManager.cpp`, `HashManager.cpp`, `CFlylinkDBManager.cpp`; ложный: `FlyHttp.cpp` из-за include-path probe).
- `wx-linux/CMakeLists.txt`: добавлена экспериментальная цель `flylinkdc_core` (static lib, C/CXX) из `client/*.cpp` минус 5 блокеров + `client/sqlite/sqlite3.c` (без `FlyHttp.cpp`, он в `flyhttp`). Реальная сборка **успешна**: `ninja -j4 flylinkdc_core` → `build-wx/libflylinkdc_core.a` слинкована (RED OS 8.0.3, g++-13, Ninja, Release).
- Экспериментальная линковка `flylinkdc_wx` с `flylinkdc_core` прошла (ELF x86-64 `build-wx/flylinkdc_wx` собран). Это только проверка сборки/линковки; функциональная интеграция core→wx UI ещё не сделана.
- `client/CompatibilityManager.cpp`: обёрнут в `#ifdef _WIN32` (Linux no-op, класс объявлен только под Win32 в header) — syntax-probe PASS, возвращён в `flylinkdc_core`, core пересобрана успешно.
- `client/HashManager.cpp`: Win32 IO-путь (getSectorSize/CreateFileW/DeviceIoControl, fastHash/OVERLAPPED/NO_BUFFERING, VirtualAlloc/VirtualFree) guarded под `_WIN32`; на Linux fastHash отключён (fallback на обычное хеширование), буфер через `new[]`. Syntax-probe PASS, возвращён в `flylinkdc_core`, core пересобрана успешно.
- `client/SharedFileStream.cpp`: Win32 file-mapping (CreateFileMapping/MapViewOfFile/UnmapViewOfFile/CloseHandle) guarded под `_WIN32`; на Linux используется обычный `File` I/O (без mmap) — syntax-probe PASS.
- `client/SSLSocket.h`: ctor `SSLSocket(SSL_CTX*, Socket::Protocol)` сделан public (доступ уже подразумевался friend CryptoManager; GCC блокировал) — `CryptoManager.cpp` syntax-probe PASS.
- Проверка (syntax-only, g++-13, Linux): проходят `AdcCommand, AdcSupports, ADLSearch, BaseUtil, BufferedSocket, BZUtils, CFlyLockProfiler, CFlyProfiler, CFlyThread, CFlyUserRatioInfo, ChatMessage, CID, Client, ClientManager, ConnectionManager, ConnectivityManager, DebugManager, DirectoryListing, Download, DownloadManager, Encoder, Exception, FavoriteManager, File, FinishedManager, FsUtils, GeoIP, GeoManager, HashBloom, HttpConnection, IPGrant, IpGuard, iplist, LogManager, MappingManager, MD5Calc, MerkleTree, PGLoader, QueueItem, QueueManager, ResourceManager, SearchManager, SearchQueue, SearchResult, ServerSocket, SimpleXML, SimpleXMLReader, Socket, Text, ThrottleManager, TimerManager, Transfer, TransferData, UploadManager, User, UserCommand, UserConnection, UserInfo, UserInfoBase, UserManager, ZUtils, nmdchub`. Не проходят пока (Linux): `Util.cpp` (остаточные WinInet/Win32 API), `SettingsManager.cpp` (HKEY/Win32), `ShareManager` (Win32 UI/message), `SharedFileStream` (Win32 mapping), `CryptoManager` (API/private ctor), `HashManager.cpp`/`CFlylinkDBManager.cpp` (Win32 IO/DB) и др.

## 2026-12-26 - ZenLib/MediaInfoLib -> vendor (manifests)
- ZenLib (0.4.42) и MediaInfoLib (26.12) переведены на чистый vendor-статус: `vendor-update.py --vendor zenlib --vendor mediainfl` (dry-run: add=0 update=0; upstream 0.4.42 / 26.12 уже синхронизированы).
- Манифесты `vendor-manifests/zenlib.txt`, `vendor-manifests/mediainfl.txt`; патчи `vendor-patches/zenlib.patch`, `vendor-patches/mediainfl.patch` удалены.
- mediainfl: добавлены новые upstream-файлы (Auro, CountMessages, CountPlural, Export_EbuCorePlus, Export_EbuQc, File_JpegXL, File_Mmt*, File_SmpteSt209450, File__Nalu, tfsxml_tinyxml2); удалён tinyxml2 (26.12).
- Убраны лишние артефакты: `Zenlib/merge-vendors.bat`, `Zenlib/ZenLib_2022.vcxproj.user`, `Zenlib/vc17`, `mediainfl/vc17`.
- Исправлены ссылки на каталоги в `FlyLinkDC_2022.sln`, `flylinkdc_2022.vcxproj`, `client_2022.vcxproj`, `flylinkdc_wx_core.vcxproj`, `mediainfl/MediaInfoLib_2022.vcxproj`: `zenlib\` -> `Zenlib\`, `MediaInfoLib\` -> `mediainfl\`, `...\source` -> `...\Source`, `$(ProjectDir)../ZenLib/Source` -> `$(ProjectDir)../Zenlib/Source`.
## 2026-12-26 - SQLite 3.55.0 / vendor check
- Verified `sqlite-amalgamation-3550000.zip` (matches `build-win/vendor-cache/sqlite-6b05f8c9f624.zip`, SHA256 identical). `client/sqlite/sqlite3.{c,h}` already match amalgamation 3550000 (3.55.0, 2026-12-07, source `c63252be...`) with local `vendor-update.py` patches applied; `shell.c`/`sqlite3ext.h` identical. `vendor-update.py --vendor sqlite --dry-run` shows no content delta.
- Checked other vendored libs (`vendor-update.py --dry-run` + upstream releases): no safe auto-update applied. Upstream newer: zlib-ng 2.3.3 tag, libtorrent 2.1.3, boost 1.93.0, lua 5.5.1, sentry-native 0.17.8, ZenLib 0.4.42, MediaInfoLib 26.12, OpenSSL 4.1.1. Blockers: libtorrent/ZenLib/MediaInfoLib have patch/manifest/vcxproj conflicts (per prior notes); boost/lua/sentry/openssl are major jumps needing Windows build validation; jsoncpp/maxminddb/leveldb/bzip2/snappy/wtl/selene have no new pinned release for current manifests. No build run (no MSBuild/Docker here).

## 2026-10-21 (продолжение сессии 4) — тёмная тема: тёмный фон и белый текст везде
### Тёмная тема интерфейса (Phase E)
- [x] `windows/PropPage.cpp` — **устранена главная проблема тёмной темы**:
  обработчики `WM_CTLCOLOR*` возвращали тёмную кисть, но не выставляли цвет
  текста, поэтому текст оставался системным `COLOR_WINDOWTEXT` (чёрный) и не
  читался на тёмном фоне. В тёмной теме теперь вызывается общий
  `FlyTheme::handleCtlColor()` (цвет текста + цвет фона + режим фона).
- [x] `windows/NetworkPage.cpp`, `windows/PropPageTextStyles.cpp` — обработчики
  `WM_CTLCOLORSTATIC` не сбрасывали `bHandled`, из-за чего цепочка
  `CHAIN_MSG_MAP(PropPage)` обрывалась и страница оставалась непокрашенной.
- [x] `windows/CZDCPage.h` — добавлен `CHAIN_MSG_MAP(PropPage)`.
- [x] `windows/Colors.h` — палитра дополнена (`COLOR_SCROLLBAR`, `COLOR_MENUBAR`,
  `COLOR_MENUHILIGHT`, `COLOR_ACTIVEBORDER`, `COLOR_INACTIVEBORDER`,
  `COLOR_3DDKSHADOW`, `COLOR_INACTIVECAPTIONTEXT`, `COLOR_DESKTOP`); добавлены
  общий обработчик `FlyTheme::handleCtlColor()`, кеш кистей (была утечка GDI на
  каждом `WM_CTLCOLOR*`), `allowDarkModeForWindow()`, `setWindowTheme()`,
  `applyDarkModeToWindow()` (все вызовы uxtheme — динамические, без зависимости
  от `uxtheme.lib` в клиентской библиотеке).
- [x] `windows/FlyThemeDlg.h` (новый) — миксин `CFlyThemeDlg`: тёмный фон и
  светлый текст для всех `WM_CTLCOLOR*` + применение тёмного режима ОС к
  контролам диалога. Подключён к 37 диалогам (25 в `windows/`, 7 страниц
  мастера, 3 в `client/FlyFeatures/`, `TreePropertySheet`).
- [x] `windows/main.cpp` — `WinUtil::initDarkMode()` перенесён в самое начало
  (сразу после загрузки настроек): режим тёмной темы ОС должен включаться до
  создания первого окна, иначе меню и тулбар остаются светлыми.
- [x] `windows/MainFrm.cpp` — `WinUtil::applyDarkMode(m_hWnd)` после создания
  меню, тулбаров и статусбара.
- [x] `windows/WinUtil.cpp` — `applyDarkMode()`/`applyDarkModeToWindow()`
  делегируют в `FlyTheme`; `AllowDarkModeForWindow` вызывается для всех
  дочерних окон; список классов с темой `DarkMode_Explorer` расширен
  (`Button`, `Static`, `ListBox`, `SysTabControl32`, `ToolbarWindow32`,
  `ReBarWindow32`, `ComboBoxEx32`, `msctls_progress32`, `msctls_trackbar32`,
  `msctls_updown32`, `RichEdit*`).
- [x] `client/FlyFeatures/MiniHTML.h` — неизвестное имя цвета HTML больше не
  даёт чёрный текст на тёмном фоне.
- [x] `windows/flattabctrl.h` — рамка неактивной вкладки берёт цвет из темы
  (был жёсткий `RGB(160,160,160)`).
- [x] Тёмная тема снова включена по умолчанию
  (`client/SettingsManager.cpp`: `setDefault(THEME, THEME_DARK)`) — причина
  отката («чёрный текст на сером») устранена.
- [x] Инструменты: `build-win/theme-dialogs.py`, `build-win/theme-patches.py`
  (побайтовые правки, CP1251 не портится), `build-win/shot.ps1`,
  `build-win/pixel.ps1` (дымовой запуск + снимки экрана + проверка цветов).
- [x] Сборка: Debug|x64 Build — 0 предупреждений / 0 ошибок; Release|x64 Build —
  0/0. Визуальная проверка: страницы настроек и обычные диалоги — тёмный фон
  (`#242628`) и белый текст.
- [ ] На Windows 11 22H2+ меню/тулбар/кнопки достанут тёмную отрисовку от ОС
  (`SetPreferredAppMode(ForceDark)` — вызовы проверены, режим включается);
  на Windows 10 22H2 с светлой системной темой ОС Win32-контролы не
  перекрашивает. Требуется проверка на Windows 11.
## 2026-10-21 (продолжение 3)
### Раунд 6: завершение сессии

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

## 2026-10-21 (продолжение 2)
### Раунд 4: менеджер очереди и менеджеры передач

- `client/QueueManager.cpp` — **OOB-запись по индексу**: значение `Priority` из файла
  `Queue.xml` не проверялось и использовалось как индекс массива `g_userQueueMap` из 6
  элементов (`Priority="2147483647"` → запись за пределы массива).
- `client/QueueManager.cpp` — **бесконечный цикл и `pop_front()` пустого deque** в
  обработчике авто-поиска (размер очереди меняется другими потоками).
- `client/QueueManager.h/.cpp` — карта очередей пользователей `g_userQueueMap` была **без
  блокировки** (макрос `FLYLINKDC_USE_USER_QUEUE_CS` нигде не определён) → гонка на
  `unordered_map` между потоком поиска и потоками соединений. Включена рекурсивная
  блокировка (снятие источника вызывается под ней).
- `client/QueueManager.cpp` — умножение значения настройки на 1024 в 32 битах
  (знаковое переполнение) → неверный приоритет файлов.
- `client/DownloadManager.cpp` — ветка `catch(...)` обнуляла файл загрузки, но не
  снимала саму загрузку (слот файла занят навсегда), а следующая запись данных
  разыменовывала `nullptr` → падение.
- `client/DownloadManager.cpp` — число параметров `$ADCSND` не проверялось (assert от
  пира в debug / ложная метка «файл недоступен» в release); позиция старта не сверялась
  с запрошенной при неизвестном размере файла.
- `client/DownloadManager.cpp` — `find_last_of(".!fl")` вместо `rfind(".!fl")`: имя
  завершённого файла торрента обрезалось на 4 символа.
- `client/UploadManager.cpp` — `std::bad_alloc` из `prepareFile()` не ловился → выход из
  `noexcept`-функции → `std::terminate` → падение клиента.
- `client/UploadManager.cpp` — счётчик соединений пользователя уменьшался дважды при
  повторном удалении загрузки из списка.

### Раунд 5: атомарность общих счётчиков и блокировки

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

## 2026-10-21 (продолжение)
### Раунд 3: проверка «быстрого» хеширования, поток разбора списка файлов, мелочи

- `client/HashManager.cpp` — **быстрое хеширование никогда не работало**: размер сектора
  тома брался из третьего параметра `GetDiskFreeSpace` (общий объём тома в байтах, а не
  размер сектора) → проверка выравнивания буфера всегда давала «не выровнено» и путь
  отключался. Размер сектора теперь запрашивается через
  `IOCTL_DISK_GET_DRIVE_GEOMETRY`; при неизвестном размере сектора быстрый путь не
  используется.
- `build-win/check-fasthash.cpp` (+ `build-win/build-check-fasthash.cmd`) — отдельный тест
  логики чтения быстрого пути (небуферизованные перекрывающиеся чтения): для размеров
  0; 1; 4095; 4096; 4097; 1 МБ; 16 МБ ± 1; 32 МБ + 12345 данные **совпадают** с
  обычным буферизованным чтением — все проверки пройдены.
- `windows/DirectoryListingFrm.h/.cpp` — **use-after-free**: рабочий поток разбора
  списка файлов обращался к уже уничтоженному окну (окно удаляется при закрытии
  приложения, поток при этом жив). Добавлено общее состояние потока и окна: поток
  проверяет «живость» окна перед каждым обращением, деструктор окна сбрасывает флаг,
  прерывает разбор и ждёт завершения потока; ошибка разбора больше не пишется в
  уничтоженное окно.
- `client/SSL.cpp` — результат `PEM_read_X509` не проверялся.
- `client/CryptoManager.cpp` — пути к сертификату, заданные пользователем, затирались
  при каждом старте; CN сертификата не дополняется мусором до 39 символов (иначе поиск
  ника по CID давал чужой ник).
- `client/DebugManager.cpp` — `noexcept`-функции создавали строки (`std::bad_alloc` →
  `std::terminate`).
- `client/TimerManager.h`, `client/ShareManager.h` — флаги и счётчики, которые пишутся
  одними потоками и читаются другими, → `std::atomic`.
- `windows/HubFrame.cpp`, `client/ConnectionManager.cpp` — исправлен код под неактивными
  макросами (иначе проект не собирался бы при их включении).
- Контрольная сборка: Debug|x64 Rebuild — 0/0 (EXE=54963712), Release|x64 Rebuild — 0/0
  (EXE=20793856); MSVC `/analyze`: находок в собственном коде 24 → 18; дымовой запуск
  Release|x64 — без исключений и дампов.

## 2026-10-21
### Рефакторинг и поиск ошибок: раунд 2 (менеджеры, страницы настроек, окна, криптография)

Продолжение автономного аудита: 4 раунда параллельного анализа подсистем
(`client/ConnectionManager`, `ClientManager`, `UserManager`; `windows/` — страницы
настроек; крупные окна интерфейса; `client/` — OpenSSL, XML, утилиты). Итог раунда —
**ещё 48 исправлений** в 30 файлах. Контрольная сборка Debug|x64 и Release|x64
(Rebuild) — 0 предупреждений / 0 ошибок; дымовой запуск — без исключений.

#### Управление памятью и гонки данных
- `client/User.cpp` — **use-after-free / double free** объекта коэффициента UD: блокировка
  `m_ratio_cs` была под неопределённым макросом `FLYLINKDC_USE_RATIO_CS` → объект
  удалялся в потоке хаба, пока его читал UI-поток. Блокировка включена безусловно.
- `client/Util.cpp` — генератор случайных чисел без блокировки (гонка из десятков
  потоков) и с предсказуемым засеванием (время в секундах).
- `client/CID.cpp` — идентичность клиента (192 бита, попадает в CN сертификата TLS)
  генерировалась предсказуемо → переход на `RAND_bytes` OpenSSL.
- `client/Flags.h` — неатомарный read-modify-write над флагами (`User::ONLINE`) →
  `std::atomic` + копирующий конструктор.
- `client/ConnectionManager.h`, `client/UserManager.h` — неатомарные счётчики
  `g_ConnToMeCount` и `g_isEmptyIgnoreList`.
- `client/Client.cpp` — «висячий» `FavoriteHubEntry*` из потока хаба → копия под
  блокировкой (новый `FavoriteManager::getFavoriteHubEntryCopy`).
- `client/ClientManager.cpp` — `putClient()` стирал из реестра запись другого клиента
  с тем же URL.
- `client/ConnectionManager.cpp` — общие контейнеры очищались без блокировки;
  повторная вставка в `catch`-блоке могла бросить исключение снова.
- `client/ConnectivityManager.cpp` — флаг `g_is_running` не сбрасывался на успешном
  пути → автоопределение соединения больше не выполнялось.
- `client/Transfer.cpp`, `client/Speaker.h`, `client/Singleton.h` — разыменование
  удалённого соединения; лишняя реаллокация при добавлении слушателя; висящий
  указатель при исключении из конструктора.

#### Падения и обработка исключений
- `client/ConnectionManager.cpp` — `getConnection()` была `noexcept`, но внутри `new` и
  вставка в множество: `std::bad_alloc` → `std::terminate` (сеть → падение клиента).
- `client/SimpleXMLReader.cpp` — **бесконечный цикл** при разборе XML с
  нераспознанной entity в объявлении кодировки → зависание потока разбора списка
  файла от пира.
- `client/CryptoManager.cpp`, `client/AdcHub.cpp` — `&kp[0]` по пустому вектору
  (выход за границы) при ошибке вычисления дайджеста.
- `client/CryptoManager.cpp` — не проверялся результат `PEM_write_*` (файл ключа
  обрезался и оставался пустым), `RSA_new()`/`DH_new()` — без проверки на `NULL`,
  параметр `minValidityDays` не использовался (сертификат, истекающий через час,
  не перегенерировался).
- `client/SSLSocket.cpp` — утечка `X509_STORE` (освобождался только в одной ветке);
  `SSL_get_cipher_name()` может вернуть `NULL`.
- `client/BZUtils.cpp` — обрезанный bz2-архив принимался как корректный (проверялось
  не то значение).
- `client/ThrottleManager.cpp` — `-1` от чтения сокета превращался в `SIZE_MAX`
  (счётчик токенов рос вместо уменьшения); отрицательный «бакет» индивидуального
  лимита отключал лимит; `localtime()` (общий буфер) заменён на `localtime_s`.
- `client/Encoder.cpp` — `toBase32()` дописывал результат в переиспользуемый буфер.
- `client/TaskQueue.h` — пропущенная `;` после `dcassert`; декремент счётчика
  блокировок без проверки (переполнение → отбрасывание всех задач).

#### Логика и интерфейс
- `windows/BarShader.h` — **утечка GDI**: `DeleteObject()` для битмапа, выбранного в DC
  (удаление не выполнялось) — на каждой перерисовке меню и при очистке кэша.
- `windows/DirectoryListingFrm.cpp` — обращение к каталогу как к файлу (union
  `m_file`/`m_dir`) → чтение мусора.
- `windows/HubFrame.cpp` — `LOWORD()` обрезал индекс символа в чате (после 65535
  символов подставлялся не тот ник); `substr` с отрицательным размером при `maxlen` от
  хаба меньше 5.
- `windows/UsersFrame.cpp` — бесконечный цикл в `onRemove` (строка могла остаться в
  списке) → зависание интерфейса.
- `windows/SearchFrm.cpp` — инвертированная проверка токена поиска.
- `windows/QueueFrame.cpp` — `erase(end())` при отсутствии элемента в карте.
- `windows/TransferView.cpp` — после удаления элемента сканирование начиналось с
  индекса 1 (первая строка оставалась в списке передач).
- `windows/MainFrm.cpp` — `str[0]` по пустому вектору; `std::out_of_range` при разборе
  командной строки из одного символа.
- `windows/FinishedFrameBase.h` — утечка `FinishedItemInfo` при удалении записей.
- `windows/PublicHubsFrm.cpp` — строки с «хвостовыми» NUL в множестве.
- `windows/GeneralPage.cpp` — `LimitText` на статической надписи вместо поля e-mail;
  фильтр `<`/`>` с неверным ID; `GetCurSel()` == -1 в настройке.
- `windows/PropPage.cpp` — при отсутствующем контроле настройка затиралась пустым
  значением.
- `windows/PropPageTextStyles.cpp` — в `WM_CTLCOLORSTATIC` возвращалось `TRUE` вместо
  кисти.
- `windows/BarShader.cpp` — инвертированный `dcassert` (не защищал от OOB).
- `windows/SoundsPage.cpp` — «сброс звуков» применял произвольную тему (контрол был
  отсоединён).

## 2026-10-20
### Рефакторинг и поиск ошибок: сессия r6 (аудит `client/` + `windows/`)

Цель: автономный аудит собственного кода на реальные дефекты памяти, логики,
безопасности и потоков. Метод: MSVC `/analyze` (250 находок, новых нет) + 9 раундов
параллельного аудита подсистем + побайтовые правки с сохранением кодировки CP1251 в
исходниках. Итог: **81 исправление** в 60 файлах. Контрольная сборка Debug|x64 и
Release|x64 (Rebuild) — 0 предупреждений / 0 ошибок.

#### Сеть и протокол
- `client/Socket.cpp` — **переполнение heap-буфера в рукопожатии SOCKS5**: 10-байтный
  ответ прокси писался в вектор `connStr`, размер которого определяется запросом
  (при `SOCKS_RESOLVE` и имени хоста короче 3 символов — меньше 10 байт).
- `client/Socket.cpp` — утечка дескриптора сокета при неудачном подключении
  (`m_sock` обнулялся без `closesocket()`).
- `client/Socket.cpp` — `writeAll()` игнорировал результат `wait()` при заполненном
  буфере отправки → бесконечный цикл (100 % CPU потока).
- `client/SSLSocket.cpp` — `waitWant()` при `SSL_ERROR_WANT_WRITE` ждал чтение и
  возвращал признак записи → всегда `false` → TLS-рукопожатие всегда прерывалось.
- `client/SearchQueue.cpp`, `client/UploadManager.cpp` — чтение списков без блокировки
  (гонка GUI-потока и рабочих потоков).
- `client/nmdchub.cpp`, `client/SearchQueue.cpp` — `atoi` на типе поиска из сети
  (`INT_MIN - 1` — переполнение знакового типа, UB); `$SearchRule Int` — переполнение
  `int` при умножении на 1000; `sscanf_s("%u")` с `int*`; чтение `m_users.size()` без
  блокировки.
- `client/AdcCommand.cpp` — чтение 2 байт пустого параметра команды.
- `client/AdcSupports.cpp` — `double → uint32_t` вне диапазона (UB) из `$MyINFO`.
- `client/DirectoryListing.cpp` — `atoi`/`_atoi64` на атрибутах XML от пира; `tolower()`
  с отрицательным `char`.

#### Очередь, хранилище, хеширование
- `client/QueueManager.cpp` — **бесконечный цикл** в `QueueManagerWaiter::execute`:
  указатель на элемент очереди не обновлялся → поток фоновых задач переставал работать.
- `client/QueueManager.cpp`, `client/QueueItem.cpp` — **use-after-free**: итераторы карты
  источников сохранялись в списке PFS и использовались после освобождения блокировки;
  флаг `FLAG_PARTIAL` выставлялся раньше ссылки на источник (→ `nullptr`).
- `client/QueueManager.cpp` — `getSourcesL().begin()->first` на пустой карте.
- `client/QueueItem.cpp` — обход `PartsInfo` по парам без проверки чётности (OOB).
- `client/SharedFileStream.cpp` — `memcpy` в memory-mapped файл без проверки границ.
- `client/HashManager.cpp` — неограниченный размер дерева TTH из файла пользователя →
  `std::bad_alloc` вне обработчика → аварийное завершение потока хеширования.
- `client/Util.cpp` — `getDirSize()`: рекурсия без ограничения глубины (junction →
  переполнение стека); `validateFileName()` не нейтрализовал `..` в начале и в конце
  пути; `loadP2PGuard()` терял последний символ строки; `RegQueryValueEx`/`RegEnumValue`
  без проверки результата и без гарантированного NUL.
- `client/Util.h` — `toUInt32()` на базе `atoi()` (UB) заменён на насыщающий
  `stringToInt`; устранено предупреждение C4146.
- `client/FavoriteManager.cpp` — неатомарная замена `Favorites.xml`; `moveUserCommand()`
  менял местами элемент с несуществующим соседом.
- `client/ADLSearch.cpp` — неатомарная запись `ADLSearch.xml`; `matchListing()` (noexcept)
  не ловил `std::bad_alloc`.
- `client/GeoIP.cpp` — `malloc` без проверки (разыменование `NULL` в `MMDB_open`).
- `client/WildcardsReg.cpp` — `search()` при `ignoreCase == false` сравнивал данные
  предыдущего вызова; `interval()` — underflow `size_t` → `out_of_range`.
- `client/File.cpp`, `client/CryptoManager.cpp`, `client/SearchManager.cpp`,
  `client/BufferedSocket.cpp`, `client/FsUtils.cpp`, `client/TaskQueue.h`,
  `client/BaseUtil.h`, `client/HashBloom.cpp`, `client/UserInfoBase.cpp`,
  `client/FinishedManager.cpp`, `client/UserManager.cpp` — обрезание размера файла до
  32 бит; `&aKP[0]` на пустом векторе; чтение за пределами `PartsInfo`; необработанный
  `bad_alloc` в потоке сокета; сдвиг `1 << 31` (UB) и гонка на кэше томов; чтение
  очереди задач без блокировки; `memset` на `size` байт вместо `size * sizeof(T)`;
  деление на ноль на пустом bloom-фильтре и «залипание» битов; отсутствующая проверка
  пустого пользователя; `delete` по `shared_ptr` (double free).

#### Потоки, БД, шара
- `client/CFlyThread.cpp` — **исключение из потока необработанно** → `std::terminate` →
  падение клиента. Добавлен `try/catch` в точке входа потока.
- `client/ShareManager.cpp` — флаги `m_is_refreshing`/`m_updateXmlListInProcess` не
  сбрасывались при ошибке → обновление шары больше никогда не происходило (RAII-guard).
- `client/ShareManager.cpp` — индекс TTH хранил итераторы `unordered_set`,
  инвалидируемые при rehash (use-after-free); после вставки записи индекса обновляются.
- `client/ShareManager.cpp` — `on(TTHDone)` удалял из индекса запись другого файла с тем
  же TTH и не перезаписывал существующий ключ → файл пропадал из поиска по TTH.
- `client/ShareManager.cpp` — `destinationShared()` читал `path[size-1]` без проверки;
  `AdcSearch::hasExt()` — `set_difference` с пересекающимися диапазонами; список
  исключений читался без блокировки.
- `client/CFlylinkDBManager.cpp` — четыре общие prepared-команды использовались без
  блокировки БД из нескольких потоков (гонка, порча `sqlite3_stmt`); имя таблицы
  подставлялось в SQL конкатенацией (инъекция) → белый список; отрицательный размер
  файла → бесконечный цикл в `calcBlockSize`; переполнение `size_t` в `rfind`.
- `client/MerkleTree.h` — `calcBlockSize()` мог зациклиться при переполнении `uint64`.
- `client/MappingManager.h` — глобальные строки внешнего IP и шлюза без блокировки.
- `client/ResourceManager.cpp` — `shrink_to_fit()` освобождал буфер глобальных строк
  локализации, которые читаются другими потоками (use-after-free).

#### Автообновление, fly-server, XML-парсер
- `client/FlyFeatures/AutoUpdate.cpp` — ветка распаковки zip без `try/catch` →
  исключение из потока → падение клиента; **проверка подписи манифеста пропускалась**
  при нулевом суммарном размере → неподписанный манифест считался доверенным; TTH
  payload'а проверялся после записи на диск (теперь по буферу до записи); `Version` из
  манифеста фильтруется (path traversal); папка обновления создаётся заново.
- `client/FlyFeatures/flyServer.cpp` — списки конфигурации не очищались перед загрузкой
  (рост данных раз в 12 ч); распаковка ответа без ограничения размера (zip-бомба);
  `sprintf_s` с именем файла из протокола; `getRandomMirrorServer()` возвращал ссылку.
- `client/FlyFeatures/InetDownloaderReporter.cpp` — список окон и строка состояния без
  блокировки.
- `client/XMLParser/xmlParser.cpp` — **неограниченная рекурсия** при разборе вложенных
  элементов (переполнение стека на документе из сети); `getNextChar()` уходил за
  терминатор строки; `decodeSize()` (base64) уходил назад за начало буфера;
  `positionOfChildNode()` зацикливался.

#### Интерфейс (`windows/`)
- `windows/PropPageTextStyles.cpp` — **выход за границы массива**: `GetCurSel()` == -1 →
  `colours[-1].value = ...` и `TextStyles[-1]`.
- `windows/PopupDlg.h` — неинициализированный `HFONT` в `onCreate()` (шрифты создавались
  после `Create()`); кисть фона удалялась, но оставалась в классе окна.
- `windows/EmoticonsDlg.cpp` — `DeleteObject()` с объектом окна; висящий `g_pDialog`.
- `windows/JAControl.cpp` — `WM_COPYDATA` читался как строка без проверки `cbData`.
- `windows/Players.cpp` — неинициализированные `BSTR` и непроверенные `HRESULT`;
  утечка `BSTR version`; underflow в `substr`.
- `windows/PropPage.cpp` — `throw;` вне активного исключения → `std::terminate()`.
- `windows/QueueFrame.cpp` — **use-after-free**: в данные пунктов контекстного меню
  сохранялся адрес элемента карты источников.
- `windows/MainFrm.cpp` — **переполнение heap-буфера** в автодополнении Quick Search.
- `windows/WinUtil.cpp` — `HRESULT` объединялись побитовым `|` (ярлык не сохранялся +
  утечка COM); `RegQueryValueEx` без проверки; `LoadLibrary` без `FreeLibrary`.
- `windows/WinUtil.h` — `ReleaseDC()` с чужим окном (утечка GDI-DC).
- `windows/PopupManager.cpp`, `windows/BarShader.cpp`, `windows/dclstGenDlg.cpp`,
  `windows/FinishedFrameBase.h`, `windows/SearchFrm.cpp`, `windows/MessagePanel.cpp`,
  `windows/UsersFrame.cpp`, `windows/FolderTree.cpp`, `windows/TypedListViewCtrl.h`,
  `windows/SearchFrm.h`, `windows/TransferView.cpp`, `windows/OMenu.cpp`,
  `windows/WaitingUsersFrame.cpp`, `windows/BaseChatFrame.cpp`, `windows/SoundsPage.cpp`,
  `windows/PopupsPage.cpp`, `windows/AdvancedPage.cpp` — отсутствие NUL в
  `NOTIFYICONDATA`; `BitBlt` с координатами вместо размеров; деление на ноль в
  прогресс-баре; утечка `FinishedItemPtr`; утечка объекта сообщения; underflow в
  `GetSel`; `nullptr` в контекстных меню; ошибка в пути исключённой папки (её нельзя
  было ни исключить, ни вернуть); выход за границы `m_dwMediaID[26]`; непроверенный
  порядок колонок из настроек; `delete` вне критической секции множества; разыменование
  пустого `UserPtr`; `erase(end())`; отсутствующие проверки `nullptr`.

#### Инструменты
- `build-win/apply-patches.py` — поддержка кодировки патча (`"enc": "cp1251"`) и числа
  замен (`"count"`); без этого правки русских комментариев портили кодировку.
- `build-win/mkpatch.py` — сборка патча из диапазона строк исходника (точное
  совпадение байтов).

#### Проверка
- Debug|x64 Rebuild — 0/0 (EXE=54956544); Release|x64 Rebuild — 0/0 (EXE=20787200).
- Дымовой запуск Release|x64: процесс жив (35 потоков, 129 МБ), подключение к хабам,
  обновление шары работает, новых дампов нет, в `System.log` нет исключений.

## 2026-10-19
### Рефакторинг и поиск ошибок: собственный код `client/` + `windows/`
Цель: автономный аудит кода проекта (без вендоров) на реальные дефекты памяти, логики и
безопасности. Метод: MSVC `/analyze` (`build-win/analyze.ps1`, 255 находок, 49 — в
собственном коде) + параллельный ручной аудит по подсистемам + проверка каждого вывода по
исходникам. Сборка Debug|x64 и Release|x64 — 0 предупреждений / 0 ошибок.

#### Память и безопасность
- `windows/PublicHubsFrm.cpp:240` — **переполнение heap-буфера на 1 байт**: буфер распаковки
  bzip2 имел ровно `size*20` байт, `l_out[outSize] = 0` писал за его конец, если
  распакованные данные занимали весь буфер (реально для XML-списка хабов). Буфер +1 байт,
  индекс проверяется.
- `client/Encoder.cpp:80` — `fromBase32()` писал `dst[0]` при `len == 0`; соль ADC-хаба длиной
  1 символ давала `saltBytes = 0` → запись в 0-байтовый буфер. Гвард `dst == nullptr || len == 0`.
  `client/AdcHub.cpp:1463` — буфер соли теперь всегда непустой.
- `client/Encoder.cpp:120` — `isBase32()` индексировал таблицу знаковым `char` → отрицательный
  индекс (OOB-чтение) для не-ASCII magnet-хэша. Добавлен `(unsigned char)`-cast.
- `client/QueueItem.cpp:132` — деление на `getSize()` (размер файла задаёт удалённый пир)
  при `Size="0"` → `EXCEPTION_INT_DIVIDE_BY_ZERO` и падение клиента.
- `client/UploadManager.cpp:293,374` — проверка `(start + size) > sz` обходилась при
  `aBytes == -1` со `start > sz` (отрицательный размер в поток) и при переполнении `int64`
  (`aBytes` ≈ `INT64_MAX`). Старт и длина проверяются раздельно.
- `client/SearchManager.cpp:303` — UDP-парсер `$SR` искал `" ("` через `rfind` по всему буферу:
  в подделанном пакете позиция оказывалась меньше текущего курсора → `size_t`-underflow в
  `substr` и подстановка чужого TTH в результат поиска. Поля разбираются от конца сообщения.
- `client/iplist.cpp:291`, `client/PGLoader.cpp:63,141` — `substr(linestart, lineend - linestart - 1)`
  давал underflow на пустой строке (правилом становился весь остаток файла) и терял последний
  символ строки в LF-файлах. Разбор переписан с корректной обработкой CRLF/LF.
- `client/File.cpp:437,449` — `path[1]` на пустом пути (OOB-чтение).
- `client/Util.cpp:3170` — `GetTempPath` при нехватке буфера возвращает требуемый размер →
  чтение за пределами `LocalArray<TCHAR, MAX_PATH>`.
- `client/MD5Calc.cpp:20` — `CreateFile` не закрывался для пустых файлов и файлов > 4 ГБ
  (`GetFileSize` → `0xFFFFFFFF` → `int` → -1). Заменён на `GetFileSizeEx`.
- `client/FlyFeatures/flyServer.cpp:2351` — `l_dwBytesAvailable + 1` переполнял `DWORD`.
- `client/AdcHub.cpp:935` — `Util::toUInt32(...) * 8` считалось в 32 битах (переполнение).
- `client/AdcHub.cpp:289` — `*(short*)i->c_str()`: нарушение strict-aliasing и невыровненное
  чтение байтов от хаба. Заменено на чтение двух байт.
- `client/BufferedSocket.cpp:329` — underflow в `substr(8, l_marker_tth - 8)` на коротком
  `$Search`-пакете.
- `client/nmdchub.cpp:376` — тег `L:` из `$MyINFO` конвертировался знаковым `Util::toInt` и
  умножался на 1024 в 32 битах → произвольный лимит от хаба.
- `client/XMLParser/xmlParser.cpp:2291` — `(int)_ftelli64(f)` обрезал размер файла, результат
  `malloc` не проверялся → `fread(NULL, ...)` для файлов > 2 ГБ.
- `windows/WinUtil.cpp:2083` — в `RegSetValueEx` для `DCLST_SHELL_DESC` передавалась длина
  другой строки (`MAGNET_SHELL_DESC`).
- `windows/WinUtil.cpp:1991,1996,2000,2086,2090` — размер `REG_SZ` считался как
  `sizeof(TCHAR) * len + 1` → значение без терминального нуля.
- `windows/WinUtil.cpp:1785,1837,1879,1921,1969,2045` — `RegQueryValueEx` получал размер
  буфера в символах вместо байт → обрезанное значение команды в реестре.
- `windows/PropPage.cpp:202` — кисть `CreateSolidBrush` создавалась на каждое сообщение
  `WM_CTLCOLOR*` → утечка GDI-объектов (сотни в секунду). Кисть переиспользуется и
  пересоздаётся только при смене цвета темы.
- `windows/BarShader.h:209` — ключ кэша градиента не учитывал `bLight` (плоский и «объёмный»
  градиенты кэшировались под одним ключом).
- `windows/CheckTargetDlg.cpp:32,44`, `windows/SpyFrame.cpp:354` — `_snwprintf` без
  гарантированного NUL → чтение за пределами буфера.

#### Безопасность цепочки обновления
- `client/FlyFeatures/AutoUpdate.cpp` — **скачанный пакет обновления не проверялся по TTH**
  из подписанного манифеста и загружался по обычному HTTP: MITM (или скомпрометированное
  зеркало) мог подменить payload → произвольный код, устанавливаемый `FlyUpdate.exe`.
  Теперь TTH скачанного файла сверяется с подписанным манифестом (`Util::getTTH_MD5`),
  при несовпадении файл удаляется и обновление отклоняется.
- `client/FlyFeatures/AutoUpdate.cpp` — распаковка zip считала успехом флаг «есть ещё данные»
  (`UnZFilter` возвращает `Z_OK`, пока поток не завершён) → zip-обновления не устанавливались,
  а обрезанный payload принимался за корректный. Для bzip2 результат разжатия игнорировался
  вовсе. Буфер выделяется на 1 байт больше ожидаемого размера, проверяется полное
  потребление входа и точное совпадение размера.
- `client/FlyFeatures/AutoUpdate.cpp` — размер файла из манифеста не проверялся
  (`new byte[m_size]` с отрицательным значением → `bad_alloc` без обработки).
- `client/FlyFeatures/AutoUpdate.cpp` — путь и имя файла из манифеста не проверялись
  (path traversal → запись файла вне папки обновления). Добавлена проверка
  `isSafeRelativePath()`.
- `client/FlyFeatures/AutoUpdate.cpp:322` — инвертированный флаг `l_is_invalid_sign_update`
  при неуспешной проверке подписи второго манифеста.
- `client/FlyFeatures/flyServer.cpp` — конфиг fly-server приходит по обычному HTTP без подписи:
  невалидный `regex_find_ip` приводил к необработанному `std::regex_error` → падение клиента.
  Регулярка проверяется при загрузке конфига, в `windows/HubFrame.cpp` добавлен `try/catch`.
- `client/FlyFeatures/flyServer.cpp` — список расширений `mediainfo_ext` из того же конфига
  подставлялся в SQL без экранирования → SQL-инъекция в локальную БД. Значения экранируются.

#### COM и прочее
- `client/FlyFeatures/WinFirewall.cpp` — HRESULT `get_GloballyOpenPorts` не проверялся,
  указатель оставался неинициализированным → разыменование мусора (падение). Модуль
  переписан на RAII-обёртку `CFlyComPtr`: заодно устранена утечка 2..5 COM-ссылок на каждый
  запрос к брандмауэру.
- `client/Client.cpp:401` — при несовпадении keyprint TLS-соединение не закрывалось: сессия
  с недоверенным пиром оставалась открытой до авто-переподключения.

#### Продолжение сессии: память, безопасность, потоки

- `client/Util.cpp:1057` — буфер IDNA не оставался NUL-терминированным при длине
  хоста в ACP > 255 байт → чтение за пределами стекового буфера в
  `IDNA_convert_to_ACE()`. Хост приходит из URL хаба и из `Favorites.xml`.
- `client/SettingsManager.cpp` — настройки `*_COLUMNS_SORT` не проверялись и
  использовались как индекс колонки списка (значение обрезается до `uint8_t`) →
  выход за границу массива колонок. Добавлена проверка диапазона и защита в
  `windows/TypedListViewCtrl.h` (`setSortColumn`/`findColumn`/`getRealSortColumn`)
  и `windows/ExListViewCtrl.cpp` (`insert`).
- `client/FavoriteManager.cpp` — `HeaderSort` из `Favorites.xml` не проверялся
  (индекс колонки); разыменование `nullptr` в ветке ISP-синхронизации при
  `ISPDelete="1"`; утечка `RecentHubEntry` в `removeallRecent()`.
- `client/HashManager.cpp:644` — в fallback-ветке выделялся один буфер
  `g_HashBufferSize`, а `fastHash()` пишет во вторую половину → переполнение heap
  на 16 МБ. Буфер увеличен вдвое, добавлена проверка размера в `fastHash()`.
- `client/HashManager.cpp:84` — `blockSize` из NTFS-Alternate-Stream не проверялся →
  деление на ноль или гигантский `bad_alloc` в потоке хеширования.
- `client/SSLSocket.cpp:70,149` — при неудачном `SSL_new()` `checkSSL()` не бросал
  исключение → разыменование `nullptr` в `SSL_set_verify()`.
- `client/CFlylinkDBManager.cpp:4458` — размер blob'а дерева TTH обрезался до `int`
  (переполнение → запись NULL в БД), `getLeaves()[0]` — без проверки на пустоту.
- `client/SSL.h:73` — `scoped_handle::operator=(scoped_handle&&)` не освобождал
  прежний OpenSSL-ресурс.
- `client/DownloadManager.cpp:668` — `+ " Error = " = e.getError()`: присваивание
  вместо конкатенации; `:845` — отсутствующий `break` в `case SEV_RECOVERABLE`.
- `client/SettingsManager.cpp:1720` — переполнение `int` при проверке
  `COLOR_AVOIDING`; `client/SimpleXML.cpp:249` — «полусломанное» состояние объекта
  при исключении парсинга XML (итератор на освобождённом потомке).
- `client/CompatibilityManager.cpp` — `FreeLibrary()` после `GetModuleHandle()`
  (счётчик ссылок не увеличивался) и перебор дисков с `C:` при бите 0 = `A:`.
- `windows/SearchFrm.cpp:2994` — `wnds[-1]` (OOB) при Shift+Tab; `:3448` —
  пропущенная запятая в массиве разрешений.
- `windows/BarShader.cpp:520` — запись пикселя за правой границей DIB.
- `windows/TypedListViewCtrl.h:230` — `wcsncpy` без NUL-терминации в буфер
  `LVN_GETDISPINFO`.
- `windows/UsersFrame.cpp:307` — значение из конфига как индекс массива без проверки.
- `windows/PublicHubsFrm.cpp:385` — обрезание последнего символа строки и underflow
  при разборе ISP-списка; `windows/QueueFrame.cpp:1256` — `CheckMenuItem` без
  `MF_BYCOMMAND`.
- Потоки: `client/QueueManager.cpp:393` (`g_userQueueMap` без блокировки),
  `client/QueueItem.h` (`isWaiting`, `getDownloadsSegmentCount`),
  `client/QueueItem.cpp:329` (`isFinished`), `client/UploadManager.h:115`
  (`getUploadCount`), `client/CFlylinkDBManager.h:780` (`get_tth_cache_size`),
  `client/AdcHub.h:45` и `client/nmdchub.h:57` (`getUserCount`),
  `client/ShareManager.h:440` (размеры кэшей), `client/FlyFeatures/flyServer.cpp`
  (счётчики fly-server) — во всех местах размер контейнера читался без
  соответствующей блокировки.

#### Дымовой запуск (Release|x64, Windows)
- EXE запущен вручную: процесс стабильно живёт 20 с (32 потока, 119 МБ ОЗУ), новых
  дампов в `%LOCALAPPDATA%\CrashDumps` нет, клиент подключается к хабам
  (fly-server.ru, dchub.one, cifracom). В `Settings\Logs\System.log` — только
  безобидная запись об отсутствующей папке `Settings\Certificates\`; исключений,
  assert-ов и падений нет.

#### Продолжение сессии: клиент, окна, ресурсы

- `client/DownloadManager.cpp` — **удалённый DoS**: пир мог объявить дерево без leaf'ов,
  и цикл подбора размера блока крутился вечно (100 % CPU потока загрузки).
- `client/QueueManager.cpp` — `checkTarget()` читал `aTarget[1]`/`aTarget[2]` без проверки
  длины (пустой атрибут `Target` в файле очереди) → чтение за пределами строки.
- `client/UploadManager.cpp` — проверка сокета выполнялась после разыменования.
- `client/SettingsManager.cpp` — файл настроек заменялся неатомарно (delete + rename):
  падение оставляло клиент без настроек. Заменено на `MoveFileEx(MOVEFILE_REPLACE_EXISTING)`.
- `client/CFlylinkDBManager.cpp` — общая prepared-статмента без блокировки БД;
  `&p_resume[0]` на пустом векторе; имя таблицы в SQL конкатенацией; счётчик
  неотправленных статистик обнулялся при недоступном сервере.
- `client/CFlyThread.cpp` — handle потока терялся, если первая попытка создания потока
  не удалась, а вторая удалась → поток не присоединялся, handle утекал.
- `client/FlyFeatures/flyServer.h` — деструктор адаптера не присоединял поток запросов.
- `windows/flattabctrl.h` — `SwitchTo()` разыменовывал `m_active == nullptr`.
- `windows/DirectoryListingFrm.h` — `length() - 8` при коротком имени файла → underflow.
- `windows/MainFrm.cpp` — таймер окна уничтожался до подтверждения выхода; проверка
  `CB_ERR` сравнивалась с `uint32_t`; `_tcsncpy` без NUL в подсказке.
- `windows/DirectoryListingFrm.cpp` — пункт меню «избранные каталоги» индексировал
  чужой список; `dl->getUser()` мог быть `nullptr`.
- `windows/DCLSTPage.cpp` — индекс комбо не соответствовал значениям `DCLST_ACTION`.
- `windows/SearchFrm.h/.cpp` — гонка на `m_search` и потоки поиска, переживающие окно.
- `windows/ChatCtrl.cpp`, `windows/Players.cpp`, `windows/PopupManager.cpp`,
  `windows/TreePropertySheet.cpp` — утечки COM/GDI/модулей.
- `client/Text.h` — две перегрузки `tformat` заменены одной вариативной; опасные
  `buf.resize(_snwprintf(...))` заменены на `Text::tformat`.
- `client/Util.cpp` — `_snwprintf` писал строку в себя же (перекрывающиеся буферы).

#### Продолжение сессии: UI, протокол, потоки, рефакторинг

- `windows/FlyUpdateDlg.cpp` + `windows/AboutLogDlg.h` — **переполнение стека**:
  `EM_GETTEXTRANGE` пишет строку длины диапазона в буфер `LocalArray<TCHAR, MAX_PATH>`.
  В диалоге обновления текст приходит из скачанного по HTTP описания → длинная ссылка
  переполняет стек. Буфер выделяется по длине диапазона.
- `windows/PopupDlg.h` — кисть создавалась на каждое `WM_CTLCOLORSTATIC` (утечка GDI).
- `windows/SharePage.cpp` — сравнивался путь каталога вместо имени (`vName` не
  использовался) → переименование шары выполнялось всегда.
- `windows/FolderTree.cpp` — освобождённый буфер `NetShareEnum` не обнулялся → двойное
  освобождение.
- `windows/dclstGenDlg.cpp` — разыменование `_tth.get()` при нерассчитанном TTH.
- `windows/RangesPage.cpp` — `LB_GETTEXT` без терминатора → встроенный NUL в строке.
- `windows/MessagePanel.cpp` — `SHOW_EMOTIONS_BTN` проверялся дважды вместо
  `SHOW_MULTI_CHAT_BTN` → неверная ширина панели.
- `windows/EmoticonsDlg.cpp` — скрытый модальный диалог без эмотиконов → зависание клиента.
- `windows/SoundsPage.cpp` — `LVITEM` с `LVIF_TEXT` и `pszText == NULL` (запись по
  нулевому указателю) и `g_SoundsTable[GetSelectionMark()]` с индексом -1.
- `windows/PortalBrowser.cpp` — отрицательный код ошибки как индекс массива и двойной
  `FreeLibrary`.
- `windows/AdvancedPage.cpp` — результат `SetDlgItemText` присваивался строке → формат
  iTunes затирался.
- `windows/Players.cpp` — в «жанр» попадало название трека; `WideCharToMultiByte` в
  неинициализированный буфер; лишний `AddRef()` у COM-объекта.
- `windows/PropPageTextStyles.h/.cpp` — утечка GDI-кистей; имя шрифта писалось только в
  редактируемый стиль.
- `windows/JAControl.cpp` — часы делились на 360 вместо 3600.
- `windows/PrivateFrame.cpp` — ключ счётчика личных сообщений отличался от ключа
  увеличения/уменьшения → счётчик никогда не уменьшался и блокировал сообщения.
- `windows/PopupsPage.cpp` — выбранный в диалоге шрифт терялся (`LOGFONT` диалога — только
  входной параметр).
- `client/ConnectionManager.cpp` — **прослушивающий сокет пересоздавался каждые 250 мс**
  без `SO_REUSEADDR` → после отключения любого пира (порт в `TIME_WAIT`) `bind()` падал и
  слушатель не работал минутами. Пересоздание только после реальной ошибки.
- `client/CFlylinkDBManager.cpp` — инвертированный `memcmp` (данные возобновления торрента
  никогда не обновлялись) и 14 `bind(..., SQLITE_STATIC)` с `User::m_nick` → SQLite держит
  указатель на строку, которую меняет поток хаба → use-after-free. Заменено на
  `SQLITE_TRANSIENT`.
- `client/ClientManager.cpp` — `setErrors(0)` сбрасывало флаг «ошибка протокола» у всех
  файлов в очереди; порт из UDP-ответа обрезался до 16 бит; `dcassert` был инвертирован;
  сырой `Client*` использовался после освобождения блокировки списка клиентов (UAF) —
  добавлен `ClientManager::completeAutodetect()` под блокировкой.
- `client/OnlineUser.h`, `client/User.h` — ник пира менялся без блокировки, а геттер
  возвращал ссылку → use-after-free. Добавлены per-object мьютексы, геттеры возвращают
  копию; блокировка не удерживается при обращении к БД.
- `client/FlyFeatures/CProgressDlg.h` — рабочий поток переживал диалог (use-after-free) и
  терял handle. Добавлен heap-прокси прогресса с блокировкой и ожидание потока.
- `client/FlyFeatures/MiniHTML.h`, `client/FlyFeatures/PropertyItemImpl.h` — переполнения
  буферов, `ATLTRY`, проглатывавший `bad_alloc`, `_alloca` с длиной из удалённых данных.
- `client/CFlylinkDBManager.cpp` (`errorDB`) — модальный `MessageBox` под глобальной
  блокировкой БД: все операции с БД зависали до реакции пользователя.
- `client/StrUtil.h`, `client/TransferData.cpp`, `client/MerkleCheckOutputStream.h`,
  `client/Segment.h`, `client/HashValue.h`, `client/SettingsManager.cpp`,
  `client/MappingManager.cpp`, `client/WildcardsReg.cpp` — переполнение знакового типа,
  узкая строка в широком `%s`, деление на ноль, неверная семантика `contains()`,
  нетерминированная строка из реестра, потеря информации о порте, underflow в `substr`.
- **Рефакторинг**: четыре копии `registerXxxHandler()` в `windows/WinUtil.cpp` (~40 строк
  каждая) заменены одной общей функцией — именно из-за дублирования размер `REG_SZ`
  считался по-разному в копиях, и ошибка была исправлена только в одной.

#### Восстановление комментариев CP1251
- Коммит `32a9e4ed` («refactor: defensive _snprintf/strcpy/memcpy fixes») был записан
  инструментом, который читает файлы как UTF-8, а русские комментарии в исходниках
  хранятся в CP1251. Байты `0x80..0xFF` превратились в `U+FFFD` (EF BF BD) — в 7 файлах
  репозитория: `windows/MainFrm.cpp`, `client/ClientManager.cpp`, `client/OnlineUser.h`,
  `client/Socket.cpp`, `client/FinishedManager.cpp`, `client/idna/idna.cpp`,
  `client/ADLSearch.h`.
- Восстановлено скриптом `build-win/repair-cp1251.py`: строки сопоставляются по
  «скелету» (ASCII-часть + маркер не-ASCII-участка) с эталонными ревизиями
  (`32a9e4ed^`, `3f329713`, `58ebbbf8`) и оригинальные байты CP1251 возвращаются на место.
  Итог: **0 байт U+FFFD во всём репозитории**. Сборка после восстановления:
  Debug|x64 Rebuild — 0/0 (EXE=54883840), Release|x64 Rebuild — 0/0 (EXE=20748800).

#### Инструменты и документация
- `build-win/analyze.ps1` — прогон MSVC `/analyze` по решению с выгрузкой находок в
  `build-win/analysis/analyze_<name>_<config>.txt` (`file|line|rule|message`).
- `build-win/fix-todo-newlines.py` — восстановление переводов строк в `TODO.md`
  (файл был записан вообще без переводов строк).
- `build-win/update-todo.py`, `build-win/update-history.py` — обновление `TODO.md`/`HISTORY.md`.

## 2026-10-14
### ╨Ю╨▒╨╜╨╛╨▓╨╗╨╡╨╜╨╕╨╡ ╨▓╨╡╨╜╨┤╨╛╤А╨░ boost 1.88.0 -> 1.92.0
- `vendor-manifests/boost.txt` тАФ ╨┐╨╗╨╛╤Б╨║╨╕╨╣ ╤Б╨┐╨╕╤Б╨╛╨║ ╤Д╨░╨╣╨╗╨╛╨▓; boost ╨▓╨╡╨╜╨┤╨╛╤А╨╕╤В╤Б╤П ╨┐╨╛ ╨╝╨╛╨┤╤Г╨╗╤П╨╝: ╨║╨░╤В╨░╨╗╨╛╨│ `boost/boost/` ╤Б╨╛╨┤╨╡╤А╨╢╨╕╤В ╨┐╨╛╨╗╨╜╤Л╨╡ ╨┤╨╡╤А╨╡╨▓╤М╤П ╨▓╤Л╨▒╤А╨░╨╜╨╜╤Л╤Е ╨▒╨╕╨▒╨╗╨╕╨╛╤В╨╡╨║ (╨▓╤Б╨╡ ╤Д╨░╨╣╨╗╤Л ╨║╨░╨╢╨┤╨╛╨│╨╛ ╨╕╨╖ 67 ╨║╨░╤В╨░╨╗╨╛╨│╨╛╨▓ ╨▓╨╡╤А╤Е╨╜╨╡╨│╨╛ ╤Г╤А╨╛╨▓╨╜╤П, 228 ╨║╨╛╨╝╨┐╨╛╨╜╨╡╨╜╤В╨╛╨▓ ╤Б ╤Г╤З╤С╤В╨╛╨╝ top-level ╤Д╨░╨╣╨╗╨╛╨▓), ╨░ ╨╜╨╡ include-╨╖╨░╨╝╤Л╨║╨░╨╜╨╕╨╡. ╨Я╨╛╨┤╤В╨▓╨╡╤А╨╢╨┤╨╡╨╜╨╛: `boost/algorithm` repo=upstream=87; ╨╡╨┤╨╕╨╜╤Б╤В╨▓╨╡╨╜╨╜╤Л╨╡ ╤Д╨░╨╣╨╗╤Л ╤А╨╡╨┐╨╛╨╖╨╕╤В╨╛╤А╨╕╤П, ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╤Г╤О╤Й╨╕╨╡ ╨▓ 1.92 тАФ 98 ╤А╨╡╨░╨╗╤М╨╜╨╛ ╤Г╨┤╨░╨╗╤С╨╜╨╜╤Л╤Е upstream (regex/v4 тАФ 49, smart_ptr/detail тАФ 33, asio/detail/impl тАФ 6, atomic тАФ 4 ╨╕ ╨┤╤А.). ╨з╨░╤Б╤В╤М `libs/` тАФ ╨║╤Г╤А╨╕╤А╤Г╨╡╨╝╤Л╨╣ ╤Б╨┐╨╕╤Б╨╛╨║ 37 ╤Д╨░╨╣╨╗╨╛╨▓ (`chrono`, `filesystem`, `iostreams`, `system`, `thread/src`).
- ╨Э╨╛╨▓╤Л╨╣ ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В: 7713 ╨╖╨░╨┐╨╕╤Б╨╡╨╣ (7677 `boost/` + 36 `libs/`) = 6365 тИТ 98 (╤Г╨┤╨░╨╗╨╡╨╜╨╛ ╨▓ 1.92) + 1410 (╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╨╛ ╨▓ 1.92) + 36. ╨б╨│╨╡╨╜╨╡╤А╨╕╤А╨╛╨▓╨░╨╜ ╤Б╨┐╨╗╨╛╤И╨╜╤Л╨╝ ╨╛╨▒╤Е╨╛╨┤╨╛╨╝ upstream 1.92 ╨┐╨╛ ╤В╨╡╨╝ ╨╢╨╡ top-╨║╨╛╨╝╨┐╨╛╨╜╨╡╨╜╤В╨░╨╝; ╤Г╨┤╨░╨╗╨╡╨╜╤Л 99 ╤Г╤Б╤В╨░╤А╨╡╨▓╤И╨╕╤Е ╤Д╨░╨╣╨╗╨╛╨▓ (98 `boost/` + `libs/system/src/error_code.cpp`) ╨╕ 5 ╨┐╤Г╤Б╤В╤Л╤Е ╨║╨░╤В╨░╨╗╨╛╨│╨╛╨▓ (ASCII-╤Б╤В╤А╨╛╨║╨╕, LF, ╨╛╤В╤Б╨╛╤А╤В╨╕╤А╨╛╨▓╨░╨╜). ╨Я╤А╨╛╨▓╨╡╤А╨║╨░ ╨║╨╛╨╜╤Б╨╕╤Б╤В╨╡╨╜╤В╨╜╨╛╤Б╤В╨╕: 7713/7713 ╨┐╤А╨╕╤Б╤Г╤В╤Б╤В╨▓╤Г╤О╤В.
- Boost.System ╨▓ 1.92 ╤Б╤В╨░╨╗ header-only: `libs/system/src/` ╤Г╨┤╨░╨╗╤С╨╜ ╤Ж╨╡╨╗╨╕╨║╨╛╨╝. ╨Ш╨╖ ╨┐╤А╨╛╨╡╨║╤В╨╛╨▓ ╤Г╨▒╤А╨░╨╜╤Л ╤Б╤Б╤Л╨╗╨║╨╕ ╨╜╨░ ╨╕╤Б╤З╨╡╨╖╨╜╤Г╨▓╤И╨╕╨╣ `libs/system/src/error_code.cpp` (╨▒╤Л╨╗ ╤Б╨╛╨▓╨╝╨╡╤Б╤В╨╕╨╝╨╛╤Б╤В╨╜╨╛╨╣ ╨╖╨░╨│╨╗╤Г╤И╨║╨╛╨╣ `dummy_exported_function`, ╨╜╨╕╤З╨╡╨│╨╛ ╨╜╨╡ ╨▓╤Л╨╖╤Л╨▓╨░╨╡╤В): `boost-regex_2022.vcxproj` (+`.filters`), `MakeDefs.vcxproj` (+`.filters`, ╨░ ╤В╨░╨║╨╢╨╡ stale `local_free_on_destruction.hpp`, ╨║╨╛╤В╨╛╤А╨╛╨│╨╛ ╨▓ 1.88 ╤Г╨╢╨╡ ╨╜╨╡ ╨▒╤Л╨╗╨╛). ╨в╨╡ ╨╢╨╡ ╤Б╤Б╤Л╨╗╨║╨╕ ╤Г╨▒╤А╨░╨╜╤Л ╨▓ ╨╛╤В╨┤╨╡╨╗╤М╨╜╤Л╤Е ╤А╨╡╤И╨╡╨╜╨╕╤П╤Е `libtorrent/examples/client_test.vcxproj` ╨╕ `test/test-console.vcxproj` (+`.filters`). ╨Э╨╛╨▓╤Л╨╣ `libs/thread/src/tss_null.cpp` ╨╜╨╡ ╨▓╨╡╨╜╨┤╨╛╤А╨╕╤В╤Б╤П (Win32 ╤Б╨╛╨▒╨╕╤А╨░╨╡╤В `tss_dll.cpp`/`tss_pe.cpp`).
- `vendor-patches/boost.patch`: ╤Д╨╕╨║╤Б `std::strtoll`тЖТ`strtoll` ╨▓ `boost/asio/impl/config.hpp` ╨░╨║╤В╤Г╨░╨╗╨╡╨╜ ╨╕ ╨┤╨╗╤П 1.92 (2 ╨╝╨╡╤Б╤В╨░); ╤Е╤Г╨╜╨║ ╤Б ╤Г╨┤╨░╨╗╨╡╨╜╨╕╨╡╨╝ ╨┐╨╡╤А╨╡╨╜╨╛╤Б╨░ ╤Б╤В╤А╨╛╨║╨╕ ╨▓ `boost/detail/lightweight_test_report.hpp` ╤В╨╛╨╢╨╡ ╨┐╤А╨╕╨╝╨╡╨╜╤П╨╡╤В╤Б╤П. ╨Ю╨▒╨╜╨░╤А╤Г╨╢╨╡╨╜ ╨▒╨░╨│ ╨┐╨░╨╣╨┐╨╗╨░╨╣╨╜╨░: `git apply` ╨╖╨░╨┐╤Г╤Б╨║╨░╨╡╤В╤Б╤П ╤Б `core.autocrlf=false`, ╨░ ╤А╨░╨▒╨╛╤З╨░╤П ╨║╨╛╨┐╨╕╤П ╨┐╨░╤В╤З╨░ ╨╕╨╝╨╡╨╗╨░ CRLF-╨┐╨╡╤А╨╡╨▓╨╛╨┤╤Л ╤Б╤В╤А╨╛╨║ (╨▓ git-blob тАФ LF), ╨╕╨╖-╨╖╨░ ╤З╨╡╨│╨╛ ╨║╨╛╨╜╤В╨╡╨║╤Б╤В ╨╜╨╡ ╤Б╨╛╨▓╨┐╨░╨┤╨░╨╗. ╨Я╨░╤В╤З ╨╜╨╛╤А╨╝╨░╨╗╨╕╨╖╨╛╨▓╨░╨╜ ╨▓ LF; ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜ `.gitattributes` (`vendor-patches/*.patch text eol=lf`) ╨┤╨╗╤П ╨▓╨╛╤Б╨┐╤А╨╛╨╕╨╖╨▓╨╛╨┤╨╕╨╝╨╛╤Б╤В╨╕ ╨╜╨░ ╤Б╨▓╨╡╨╢╨╡╨╝ checkout.
- ╨Я╤А╨╛╨▓╨╡╤А╨║╨░ ╨┐╨░╨╣╨┐╨╗╨░╨╣╨╜╨░: `vendor-update.py --vendor boost --dry-run` тАФ add=1410 update=4283 unchanged=2020; ╤А╨╡╨░╨╗╤М╨╜╤Л╨╣ ╤Б╨╕╨╜╨║ (`--no-commit`) ╤Б╨║╨╛╨┐╨╕╤А╨╛╨▓╨░╨╗ ╤Д╨░╨╣╨╗╤Л ╨╕ ╨┐╤А╨╕╨╝╨╡╨╜╨╕╨╗ ╨┐╨░╤В╤З; ╨┐╨╛╨▓╤В╨╛╤А╨╜╤Л╨╣ dry-run тАФ add=0 update=2 delete=0 unchanged=7711 (╤Б╤В╨░╨▒╨╕╨╗╤М╨╜╨╛: ╤А╨╛╨▓╨╜╨╛ 2 ╨┐╨░╤В╤З╨╡╨╜╨╜╤Л╤Е ╤Д╨░╨╣╨╗╨░). ╨Т ╨┤╨╡╤А╨╡╨▓╨╡ `BOOST_VERSION 109200` / `BOOST_LIB_VERSION "1_92"`.
- ╨б╨▒╨╛╤А╨║╨░: Debug|x64 Rebuild тАФ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║, exit=0 (EXE=54560768); Release|x64 Rebuild тАФ 0/0, exit=0 (EXE=20656640). libtorrent 2.1.2 ╨╕╤Б╨┐╨╛╨╗╤М╨╖╤Г╨╡╤В ╤В╨╛╨╗╤М╨║╨╛ ╨┐╤Г╨▒╨╗╨╕╤З╨╜╤Л╨╣ API asio/beast (`make_work_guard`/`executor_work_guard`) ╨╕ ╤Г╨╢╨╡ ╨╕╨╝╨╡╨╡╤В guards `BOOST_VERSION >=`; ╨┐╤А╤П╨╝╨╛╨╣ ╨╖╨░╨▓╨╕╤Б╨╕╨╝╨╛╤Б╤В╨╕ ╨╛╤В ╤Г╨┤╨░╨╗╤С╨╜╨╜╤Л╤Е detail-╤Д╨░╨╣╨╗╨╛╨▓ ╨╜╨╡╤В, ╨╜╨╡╤Б╨╛╨▓╨╝╨╡╤Б╤В╨╕╨╝╨╛╤Б╤В╨╕ ╨╜╨╡ ╨▓╤Л╤П╨▓╨╗╨╡╨╜╨╛.
- ╨Ъ╨╛╨╝╨╝╨╕╤В ╨╜╨╡ ╤Б╨╛╨╖╨┤╨░╨▓╨░╨╗╤Б╤П (╨┐╤А╨░╨▓╨╕╨╗╨╛: ╤В╨╛╨╗╤М╨║╨╛ ╨┐╨╛ ╨╖╨░╨┐╤А╨╛╤Б╤Г). ╨а╨░╨▒╨╛╤З╨╡╨╡ ╨┤╨╡╤А╨╡╨▓╨╛: ╨╛╨▒╨╜╨╛╨▓╨╗╤С╨╜╨╜╤Л╨╣ boost (╨▓ ╤В.╤З. +1410 ╨╜╨╛╨▓╤Л╤Е ╤Д╨░╨╣╨╗╨╛╨▓ ╨║╨░╨║ untracked), ╨╜╨╛╨▓╤Л╨╣ `.gitattributes`, ╨┐╤А╨░╨▓╨║╨╕ vcxproj/filters, ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В╨░ ╨╕ ╨┐╨░╤В╤З╨░.

## 2026-10-13
### ╨Р╤Г╨┤╨╕╤В PCH ╨╕ ╨┤╤Г╨▒╨╗╨╕╤А╤Г╤О╤Й╨╕╤Е╤Б╤П ╨▓╨║╨╗╤О╤З╨╡╨╜╨╕╨╣ (Release|x64)
- ╨Я╤А╨╛╨▓╨╡╤А╨╡╨╜╨░ ╤Б╤Е╨╡╨╝╨░ ╨┐╤А╨╡╨┤╨║╨╛╨╝╨┐╨╕╨╗╤П╤Ж╨╕╨╕ ╨╖╨░╨│╨╛╨╗╨╛╨▓╨║╨╛╨▓ ╨▓╤Б╨╡╤Е 13 ╨┐╤А╨╛╨╡╨║╤В╨╛╨▓: PCH ╨╕╤Б╨┐╨╛╨╗╤М╨╖╤Г╨╡╤В╤Б╤П ╨╛╨┐╤В╨╕╨╝╨░╨╗╤М╨╜╨╛ ╨▓╨╡╨╖╨┤╨╡, ╨│╨┤╨╡ ╤Н╤В╨╛ ╨┤╨░╤С╤В ╨▓╤Л╨╕╨│╤А╤Л╤И: client (`stdinc.h`), flylinkdc (`windows/stdafx.h`, ╨║╨╛╤В╨╛╤А╤Л╨╣ ╤В╤П╨╜╨╡╤В `../client/stdinc.h`), openssl (`openssl_pch.h`), libtorrent (`libtorrent_pch.hpp`), ZenLib/MediaInfoLib (`PreComp.h`), leveldb (`stdinc.h`), GdiOle (`stdafx.h`), UnRAR (`rar.hpp`). ╨Ъ╨░╨╢╨┤╤Л╨╣ .cpp (204 ╨┐╤А╨╛╨▓╨╡╤А╨╡╨╜╨╜╤Л╤Е) ╨┐╨╛╨┤╤Е╨▓╨░╤В╤Л╨▓╨░╨╡╤В ╤Б╨▓╨╛╨╣ PCH ╨┐╨╡╤А╨▓╤Л╨╝ ╨▓╨║╨╗╤О╤З╨╡╨╜╨╕╨╡╨╝; ╨╕╤Б╨║╨╗╤О╤З╨╡╨╜╨╕╨╡ тАФ `client/XMLParser/xmlParser.cpp` (╨▓╨║╨╗╤О╤З╨░╨╡╤В `stdinc.h` ╨╜╨░ ╤Б╤В╤А╨╛╨║╨╡ 84, ╨┐╤А╨░╨▓╨╕╨╗╤М╨╜╨╛ ╨┤╨╗╤П ╤Б╨▓╨╛╨╡╨╣ ╨╡╨┤╨╕╨╜╨╕╤Ж╤Л).
- ╨г╨┤╨░╨╗╨╡╨╜╤Л ╤Д╨░╨║╤В╨╕╤З╨╡╤Б╨║╨╕╨╡ ╨┤╤Г╨▒╨╗╨╕╨║╨░╤В╤Л ╨▓╨║╨╗╤О╤З╨╡╨╜╨╕╨╣ ╨▓ `windows/MainFrm.cpp`: ╨┐╨╛╨▓╤В╨╛╤А╨╜╤Л╨╡ `#include "Resource.h"` ╨╕ `#include "PrivateFrame.h"`. ╨Ю╤Б╤В╨░╨╗╤М╨╜╤Л╨╡ ┬л╨┤╤Г╨▒╨╗╨╕┬╗ ╨▓ ╨┤╨╡╤А╨╡╨▓╨╡ (`sqlite3.c`/`shell.c`, zlib-ng `*_tpl.h`, libtorrent, mediainfolib, openssl, zenlib) тАФ ╤Н╤В╨╛ ╨╗╨╕╨▒╨╛ ╤А╨░╨╖╨╜╤Л╨╡ `#ifdef`-╨▓╨╡╤В╨║╨╕, ╨╗╨╕╨▒╨╛ upstream-╤В╤А╨╡╨▒╨╛╨▓╨░╨╜╨╕╤П, ╨▓ ╤Б╨║╨╛╨╝╨┐╨╕╨╗╨╕╤А╨╛╨▓╨░╨╜╨╜╨╛╨╝ ╨▓╨╕╨┤╨╡ ╨╜╨╡ ╨┐╨░╤А╤Б╤П╤В╤Б╤П ╨┐╨╛╨▓╤В╨╛╤А╨╜╨╛ (include-guards). ╨Я╤А╨░╨▓╨║╨░ ╨▓╨╜╨╡╤Б╨╡╨╜╨░ ╨▒╨░╨╣╤В╨╛╨▓╨╛-╨▒╨╡╨╖╨╛╨┐╨░╤Б╨╜╨╛: ╤А╨╡╨┤╨░╨║╤В╨╛╤А ╨┐╤А╨╕ ╨┐╨╡╤А╨▓╨╛╨╝ ╨┐╤А╨╛╤Е╨╛╨┤╨╡ ╨┐╨╡╤А╨╡╨║╨╛╨┤╨╕╤А╨╛╨▓╨░╨╗ ╤Д╨░╨╣╨╗ ╨╕╨╖ CP1251 ╨▓ UTF-8 (1238 U+FFFD); ╤Д╨░╨╣╨╗ ╨▓╨╛╤Б╤Б╤В╨░╨╜╨╛╨▓╨╗╨╡╨╜ ╨╕╨╖ HEAD ╨╕ ╨╛╤В╤А╨╡╨┤╨░╨║╤В╨╕╤А╨╛╨▓╨░╨╜ ╨╜╨░ ╤Г╤А╨╛╨▓╨╜╨╡ ╨▒╨░╨╣╤В, CP1251 ╤Б╨╛╤Е╤А╨░╨╜╨╡╨╜╨░ (diff: тИТ2 ╤Б╤В╤А╨╛╨║╨╕).
- ╨Т╤Л╨▓╨╛╨┤: ╨▓╤А╨╡╨╝╤П ClCompile (84.6 ╤Б ╤Б╤Г╨╝╨╝╨░╤А╨╜╨╛ ╨┐╨╛ 13 ╨┐╤А╨╛╨╡╨║╤В╨░╨╝ ╨┐╤А╨╕ `/MP`+`/m`) ╨╜╨╡ ╤П╨▓╨╗╤П╨╡╤В╤Б╤П ╤Г╨╖╨║╨╕╨╝ ╨╝╨╡╤Б╤В╨╛╨╝ ╨╕ ╨╜╨╡ ╨╝╨╛╨╢╨╡╤В ╨▒╤Л╤В╤М ╤Б╤Г╤Й╨╡╤Б╤В╨▓╨╡╨╜╨╜╨╛ ╤Б╨╛╨║╤А╨░╤Й╨╡╨╜╨╛ ╨╖╨░ ╤Б╤З╤С╤В PCH/╨╕╨╜╨║╨╗╤Г╨┤╨╛╨▓ тАФ ╤А╨░╤Б╤И╨╕╤А╨╡╨╜╨╕╨╡ PCH ╤Г╨╢╨╡ ╨┐╨╛╨║╤А╤Л╨▓╨░╨╡╤В ╨▓╤Б╨╡ ╤В╤П╨╢╤С╨╗╤Л╨╡ ╤Б╨╕╤Б╤В╨╡╨╝╨╜╤Л╨╡/╤Б╤В╨╛╤А╨╛╨╜╨╜╨╕╨╡ ╨╖╨░╨│╨╛╨╗╨╛╨▓╨║╨╕, ╨┤╤Г╨▒╨╗╨╡╨╣ ╨┐╤А╨╕ ╨║╨╛╨╝╨┐╨╕╨╗╤П╤Ж╨╕╨╕ ╨╜╨╡╤В. ╨Ф╨╛╨╝╨╕╨╜╨╕╤А╤Г╤О╤Й╨░╤П ╤Б╤В╨░╤В╤М╤П ╨┐╨╛╨╗╨╜╨╛╨╣ ╨┐╨╡╤А╨╡╤Б╨▒╨╛╤А╨║╨╕ тАФ LTCG-╨╗╨╕╨╜╨║╨╛╨▓╨║╨░ (Link ~92.6 ╤Б), ╨║╨╛╤В╨╛╤А╨░╤П ╤Г╨╢╨╡ ╨╕╤Б╤Б╨╗╨╡╨┤╨╛╨▓╨░╨╜╨░ ╨╛╤В╨┤╨╡╨╗╤М╨╜╨╛. ╨д╨╕╨╜╨░╨╗╤М╨╜╨░╤П ╨┐╤А╨╛╨▓╨╡╤А╨║╨░ ╨┐╨╛╤Б╨╗╨╡ ╨┐╤А╨░╨▓╨╛╨║: release ClCompile flylinkdc тАФ 0/0, exit=0 (╨╕╨╜╨║╤А╨╡╨╝╨╡╨╜╤В╨░╨╗╤М╨╜╨╛, 2.05 ╤Б).

### ╨г╤Б╨║╨╛╤А╨╡╨╜╨╕╨╡ ╤Б╨▒╨╛╤А╨║╨╕ MSVC (Release|x64): ╤Н╨║╤Б╨┐╨╡╤А╨╕╨╝╨╡╨╜╤В╤Л ╨┐╨╛ ╨┐╨░╤А╨░╨╗╨╗╨╡╨╗╨╕╨╖╨╝╤Г MSBuild/LTCG
- ╨ж╨╡╨╗╤М: ╤Б╨╛╨║╤А╨░╤В╨╕╤В╤М ╨▓╤А╨╡╨╝╤П ╨┐╨╛╨╗╨╜╨╛╨│╨╛ Release Rebuild solution (╨▒╨░╨╖╨░ ~2.2 ╨╝╨╕╨╜). ╨Ь╨╡╤В╨╛╨┤╨╕╨║╨░: ╨║╨░╨╢╨┤╤Л╨╣ ╨▓╨░╤А╨╕╨░╨╜╤В ╨╖╨░╨┐╤Г╤Б╨║╨░╨╗╤Б╤П ╤З╨╡╤А╨╡╨╖ `build-win/build-round.ps1` (`/m`, `/v:m`, `/clp:PerformanceSummary`), ╨╝╨╡╤В╤А╨╕╨║╨╕ ╨╖╨░╨┐╨╕╤Б╤Л╨▓╨░╨╗╨╕╤Б╤М ╨▓ `build-win/build-stats.csv`; ╨╛╤В╨║╨░╤В ╨┐╤А╨╕ ╤А╨╡╨│╤А╨╡╤Б╤Б╨╡.
- ╨Я╤А╨╛╤Д╨╕╨╗╤М ╤Г╨╖╨║╨╕╤Е ╨╝╨╡╤Б╤В ╨▒╨░╨╖╤Л (Release Rebuild): LTCG `Link` = 92.6 ╤Б (2 ╨▓╤Л╨╖╨╛╨▓╨░; "All 152382 functions were compiled because no usable IPDB/IOBJ" тАФ Rebuild ╤Г╨┤╨░╨╗╤П╨╡╤В IPDB, ╨┐╨╛╤Н╤В╨╛╨╝╤Г ╨╕╨╜╨║╤А╨╡╨╝╨╡╨╜╤В╨░╨╗╤М╨╜╨░╤П LTCG-╨║╨╛╨┤╨╛╨│╨╡╨╜╨╡╤А╨░╤Ж╨╕╤П ╨║╨░╨╢╨┤╤Л╨╣ ╤А╨░╨╖ ╨┐╨╛╨╗╨╜╨░╤П), `ClCompile` = 84.6 ╤Б (13 ╨▓╤Л╨╖╨╛╨▓╨╛╨▓), `Lib` = 16.5 ╤Б, `Midl` = 3.9 ╤Б. ╨е╨╛╤Б╤В: i7-11700KF, 8 ╤П╨┤╨╡╤А / 16 ╨┐╨╛╤В╨╛╨║╨╛╨▓.
- ╨а╨╡╨╖╤Г╨╗╤М╤В╨░╤В╤Л ╤Н╨║╤Б╨┐╨╡╤А╨╕╨╝╨╡╨╜╤В╨╛╨▓ (╨▓╤Б╨╡ W=0, E=0, exit=0, EXE 20656640 ╨▒ тАФ ╤Б╤А╨░╨▓╨╜╨╕╨╝╨╛ ╤Б ╨▒╨░╨╖╨╛╨╣ 2.16-2.21 ╨╝╨╕╨╜):
  - MTT (`UseMultiToolTask=true` + `EnforceProcessCountAcrossBuilds=true`): 2.66 ╨╝╨╕╨╜ тАФ ╨╝╨╡╨┤╨╗╨╡╨╜╨╜╨╡╨╡, ╨╛╤В╨║╨╗╨╛╨╜╨╡╨╜╨╛ ╨╕ ╨╛╤В╨║╨░╤З╨╡╨╜╨╛.
  - `EnableClServerMode=true`: 2.61 ╨╝╨╕╨╜ тАФ ╨╝╨╡╨┤╨╗╨╡╨╜╨╜╨╡╨╡, ╨╛╤В╨║╨╗╨╛╨╜╨╡╨╜╨╛.
  - `BuildPassReferences=true`: 2.68 ╨╝╨╕╨╜ тАФ ╨╝╨╡╨┤╨╗╨╡╨╜╨╜╨╡╨╡, ╨╛╤В╨║╨╗╨╛╨╜╨╡╨╜╨╛.
  - `/CGTHREADS:8` ╨▓ Release Link flylinkdc (LTCG-╨║╨╛╨┤╨╛╨│╨╡╨╜╨╡╤А╨░╤Ж╨╕╤П): 2.39 ╨╝╨╕╨╜; Link ╨▓╤Л╤А╨╛╤Б ╨┤╨╛ 105.7 ╤Б ╨┐╤А╨╛╤В╨╕╨▓ 92.6 ╤Б тАФ ╨┤╨╡╤Д╨╛╨╗╤В╨╜╤Л╨╡ 4 ╨┐╨╛╤В╨╛╨║╨░ ╨╛╨┐╤В╨╕╨╝╨░╨╗╤М╨╜╤Л, ╨╛╤В╨║╨╗╨╛╨╜╨╡╨╜╨╛ ╨╕ ╨╛╤В╨║╨░╤З╨╡╨╜╨╛.
  - ╨б╨╜╤П╤В╨╕╨╡ `<Profile>true</Profile>` ╨╕╨╖ Release Link flylinkdc (╤Д╨╗╨░╨│ `/PROFILE` ╨▓╨║╨╗╤О╤З╨░╨╡╤В `/DEBUG:FULL` ╨╕ `/INCREMENTAL:NO`): 2.14 ╨╝╨╕╨╜ тАФ ╨▒╨╡╨╖ ╨╖╨╜╨░╤З╨╕╨╝╨╛╨│╨╛ ╨▓╤Л╨╕╨│╤А╤Л╤И╨░ (Link 91.5 ╤Б vs 92.6 ╤Б), ╨╛╤В╨║╨╗╨╛╨╜╨╡╨╜╨╛ ╨╕ ╨╛╤В╨║╨░╤З╨╡╨╜╨╛, ╤З╤В╨╛╨▒╤Л ╨╜╨╡ ╨╝╨╡╨╜╤П╤В╤М ╤Б╨╡╨╝╨░╨╜╤В╨╕╨║╤Г ╨▒╨╕╨╜╨░╤А╨╜╨╕╨║╨░.
- ╨Т╤Л╨▓╨╛╨┤: ╤Б╤В╨░╨╜╨┤╨░╤А╤В╨╜╤Л╨╡ ╨╜╨░╤Б╤В╤А╨╛╨╣╨║╨╕ (`/m` + ╤Г╨╢╨╡ ╨▓╨║╨╗╤О╤З╤С╨╜╨╜╤Л╨╡ `/MP` ╨╕ `/LTCG:incremental`) ╨╛╨┐╤В╨╕╨╝╨░╨╗╤М╨╜╤Л ╨┤╨╗╤П ╤Н╤В╨╛╨│╨╛ ╨╜╨░╨▒╨╛╤А╨░ ╨┐╤А╨╛╨╡╨║╤В╨╛╨▓; ╤Г╨┐╤А╨░╨▓╨╗╤П╨╡╨╝╤Л╨╡ MSBuild/LTCG-╨┐╨░╤А╨░╨╗╨╗╨╡╨╗╨╕╨╖╨╝ ╨╜╨╡ ╨┤╨░╤С╤В ╤Г╤Б╨║╨╛╤А╨╡╨╜╨╕╨╣ (╨╝╨╡╤Е╨░╨╜╨╕╨╖╨╝╤Л ╨║╨╛╨╜╨║╤Г╤А╨╕╤А╤Г╤О╤В ╨╖╨░ ╤В╨╡ ╨╢╨╡ 8 ╤Д╨╕╨╖╨╕╤З╨╡╤Б╨║╨╕╤Е ╤П╨┤╨╡╤А, ╤З╤В╨╛ ╨╕ `/MP`). ╨Ю╤Б╨╜╨╛╨▓╨╜╨╛╨╣ ╨╛╤Б╤В╨░╨▓╤И╨╕╨╣╤Б╤П ╨▓╤Л╨╕╨│╤А╤Л╤И ╨▓╨╛╨╖╨╝╨╛╨╢╨╡╨╜ ╤В╨╛╨╗╤М╨║╨╛ ╨╖╨░ ╤Б╤З╤С╤В ╨╕╨╜╨║╤А╨╡╨╝╨╡╨╜╤В╨░╨╗╤М╨╜╨╛╨╣ ╤Ж╨╡╨╗╨╕ `Build` (╨╜╨╡ `Rebuild`), ╨│╨┤╨╡ IPDB LTCG ╨┐╨╡╤А╨╡╨╢╨╕╨▓╨░╨╡╤В ╨┐╨╡╤А╨╡╤Б╨▒╨╛╤А╨║╤Г.
- ╨Я╨╛╨┤╤В╨▓╨╡╤А╨╢╨┤╨╡╨╜╨╛ ╨╕╨╖╨╝╨╡╤А╨╡╨╜╨╕╨╡╨╝ (2026-10-13): ╨╕╨╜╨║╤А╨╡╨╝╨╡╨╜╤В╨░╨╗╤М╨╜╨░╤П ╤Ж╨╡╨╗╤М `Build` ╨▓╨╝╨╡╤Б╤В╨╛ `Rebuild` ╤Б╨╛╨║╤А╨░╤Й╨░╨╡╤В ╨┐╨╛╨╗╨╜╤Л╨╣ ╤Ж╨╕╨║╨╗ ╤Б ~2.2 ╨╝╨╕╨╜ ╨┤╨╛ 0.47 ╨╝╨╕╨╜ (╨┐╤А╨░╨▓╨║╨░ 1 ╤Д╨░╨╣╨╗╨░) ╨╕ ╨┤╨╛ 0.01 ╨╝╨╕╨╜ (no-op). ╨Ъ╨╗╤О╤З╨╡╨▓╨░╤П ╤Б╤В╤А╨╛╨║╨░ ╨╗╨╕╤Б╨░ LTCG-╨╗╨╕╨╜╨║╨╛╨▓╨║╨╕: ┬л1768 of 152382 functions (1.2%) were compiled, the rest were copied from previous compilation┬╗ тАФ ╨┐╤А╨╕ `Build` IPDB ╨┐╨╡╤А╨╡╨╢╨╕╨▓╨░╨╡╤В ╨┐╨╡╤А╨╡╤Б╨▒╨╛╤А╨║╤Г ╨╕ ╨║╨╛╨┤╨╛╨│╨╡╨╜╨╡╤А╨░╤Ж╨╕╤П ╨╕╨┤╤С╤В ╤В╨╛╨╗╤М╨║╨╛ ╨┐╨╛ ╨╕╨╖╨╝╨╡╨╜╨╕╨▓╤И╨╕╨╝╤Б╤П ╨╝╨╛╨┤╤Г╨╗╤П╨╝, ╤В╨╛╨│╨┤╨░ ╨║╨░╨║ `Rebuild` ╤Г╨┤╨░╨╗╤П╨╡╤В IPDB ╨╕ ╤Д╨╛╤А╤Б╨╕╤А╤Г╨╡╤В ╨┐╨╛╨╗╨╜╤Г╤О ╨║╨╛╨┤╨╛╨│╨╡╨╜╨╡╤А╨░╤Ж╨╕╤О (2002.C ╤Б Link ~92.6 ╤Б). ╨а╨╡╨║╨╛╨╝╨╡╨╜╨┤╨░╤Ж╨╕╤П: ╨┤╨╗╤П ╨┐╨╛╨▓╤Б╨╡╨┤╨╜╨╡╨▓╨╜╨╛╨╣ ╨╕╤В╨╡╤А╨░╤В╨╕╨▓╨╜╨╛╨╣ ╤А╨░╨╖╤А╨░╨▒╨╛╤В╨║╨╕ ╨╕╤Б╨┐╨╛╨╗╤М╨╖╨╛╨▓╨░╤В╤М ╤Ж╨╡╨╗╤М `Build`; `Rebuild` тАФ ╤В╨╛╨╗╤М╨║╨╛ ╨┤╨╗╤П ╤З╨╕╤Б╤В╤Л╤Е/╨║╨╛╨╜╤В╤А╨╛╨╗╤М╨╜╤Л╤Е ╨┐╤А╨╛╨▓╨╡╤А╨╛╨║.
- ╨д╨╕╨╜╨░╨╗╤М╨╜╨░╤П ╨║╨╛╨╜╤В╤А╨╛╨╗╤М╨╜╨░╤П ╤Б╨▒╨╛╤А╨║╨░ Release|x64 Rebuild: 2.14 ╨╝╨╕╨╜, 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║, exit=0.
### ╨г╨┤╨░╨╗╨╡╨╜╨╕╨╡ ╨╜╨╡╨╕╤Б╨┐╨╛╨╗╤М╨╖╤Г╨╡╨╝╨╛╨│╨╛ ╨▓╨╡╨╜╨┤╨╛╤А╨░ unrar
- ╨Я╤А╨╛╨▓╨╡╤А╨╡╨╜╨╛: ╨║╨░╤В╨░╨╗╨╛╨│ `unrar/` (153 ╤Д╨░╨╣╨╗╨░, ╨┐╤А╨╛╨╡╨║╤В `unrar/UnRAR.vcxproj`) ╨╜╨╡ ╨▓╤Е╨╛╨┤╨╕╤В ╨╜╨╕ ╨▓ ╨╛╨┤╨╜╨╛ ╤А╨╡╤И╨╡╨╜╨╕╨╡ (╤Б╨┐╨╕╤Б╨╛╨║ ╨┐╤А╨╛╨╡╨║╤В╨╛╨▓ `FlyLinkDC_2022.sln`: flylinkdc, bzip2, client, zlib-ng, GdiOle, boost, MediaInfoLib, ZenLib, openssl, libtorrent, lua, LevelDB, MakeDefs), ╨╜╨╡ ╨╗╨╕╨╜╨║╤Г╨╡╤В╤Б╤П ╨╜╨╕ ╨╛╨┤╨╜╨╕╨╝ ╨┐╤А╨╛╨╡╨║╤В╨╛╨╝ (`AdditionalDependencies`) ╨╕ ╨╜╨╡ ╨▓╤Л╨╖╤Л╨▓╨░╨╡╤В╤Б╤П ╨╕╨╖ ╨║╨╛╨┤╨░ (╨╜╨╡╤В `unrar.dll`/`RAROpenArchive`/`RAR_*` ╨▓ client/windows; ╤Б╨╛╨▓╨┐╨░╨┤╨╡╨╜╨╕╤П `LoadLibraryA` тАФ ╨╕╨╖ libtorrent `aux_/win_util.hpp`, `CMultiFileDialog` тАФ ╨╕╨╖ wtl `atldlgs.h`). ╨Ъ╨╛╨┤ ╨┐╨╛╨┤╨┤╨╡╤А╨╢╨║╨╕ RAR ╨▓ ╨┐╤А╨╕╨╗╨╛╨╢╨╡╨╜╨╕╨╕ ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╤Г╨╡╤В.
- ╨г╨┤╨░╨╗╨╡╨╜╨╛: ╨▓╨╡╤Б╤М ╨║╨░╤В╨░╨╗╨╛╨│ `unrar/`, `vendor-manifests/unrar.txt`, `vendor-patches/unrar.patch`, ╨╖╨░╨┐╨╕╤Б╤М `unrar` ╨╕╨╖ `vendor-update.py` (╨╛╤Б╤В╨░╨╗╨╛╤Б╤М 14 ╨▓╨╡╨╜╨┤╨╛╤А╨╛╨▓), ╨║╨╡╤И `build-win/vendor-cache/unrar-*.tar.gz`, ╨░╤А╤В╨╡╤Д╨░╨║╤В╤Л `vendor-patches/unrar.gen` ╨╕ `vendor-patches/base`. ╨б╨╕╨╜╤В╨░╨║╤Б╨╕╤Б ╤Б╨║╤А╨╕╨┐╤В╨░ ╨┐╤А╨╛╨▓╨╡╤А╨╡╨╜ (`ast.parse`), `--list` ╨║╨╛╤А╤А╨╡╨║╤В╨╡╨╜.
- ╨Я╤А╨╛╨▓╨╡╤А╨║╨░: Release|x64 Build тАФ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║, exit=0, EXE=20656640 (╨▒╨╡╨╖ ╨╕╨╖╨╝╨╡╨╜╨╡╨╜╨╕╨╣).

### ╨Ю╨▒╨╜╨╛╨▓╨╗╨╡╨╜╨╕╨╡ ╨▓╨╡╨╜╨┤╨╛╤А╨╜╤Л╤Е ╨▒╨╕╨▒╨╗╨╕╨╛╤В╨╡╨║: libtorrent 2.1.2 ╨╕ mediainfolib 26.10 (╤А╨╡╨▒╨░╨╖ ╤Д╨╛╤А╨║╨╛╨▓)
- libtorrent 2.1.0 -> 2.1.2. ╨С╨░╨╖╨░ ╤Д╨╛╤А╨║╨░ ╨╛╨┐╤А╨╡╨┤╨╡╨╗╨╡╨╜╨░ ╨║╨░╨║ upstream `e2b12e72` (RC_2_1, 2025-07-26) тАФ ╤А╨╡╨▒╨░╨╖ ╨┐╨╛ ╨╜╨╡╨╣ ╨┤╨░╨╗ ╨▓╤Б╨╡╨│╨╛ 2 ╨║╨╛╨╜╤Д╨╗╨╕╨║╤В╨░ (╨▓╨╝╨╡╤Б╤В╨╛ 27 ╨┐╤А╨╕ ╨╜╨╡╨▓╨╡╤А╨╜╨╛╨╣ ╨▒╨░╨╖╨╡): `src/http_parser.cpp` (╨║╨▓╨░╨╗╨╕╤Д╨╕╨║╨░╤Ж╨╕╤П 5 ╨▓╤Л╨╖╨╛╨▓╨╛╨▓ `libtorrent::read_until`) ╨╕ `src/identify_client.cpp` (╨┐╨╡╤А╨╡╨╜╨╛╤Б `-MG`/`Media Get` ╨▓ ╨╜╨░╤З╨░╨╗╨╛ ╤В╨░╨▒╨╗╨╕╤Ж╤Л `std::array<generic_map_entry, 37>`). ╨Я╨░╤В╤З ╨┐╨╡╤А╨╡╨│╨╡╨╜╨╡╤А╨╕╤А╨╛╨▓╨░╨╜ (`vendor-patches/libtorrent.patch`, 16081 ╨▒, 12 ╤Д╨░╨╣╨╗╨╛╨▓); verify 499/0 ╤А╨░╤Б╤Е╨╛╨╢╨┤╨╡╨╜╨╕╨╣.
- libtorrent 2.1.2 ╨┐╤А╨╕╨╜╤С╤Б ╨╜╨╛╨▓╤Л╨╣ disk-I/O ╨▒╤Н╨║╨╡╨╜╨┤ pread: 14 ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╨╛╨▓╨░╨▓╤И╨╕╤Е ╨▓ ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В╨╡ ╤Д╨░╨╣╨╗╨╛╨▓ (`src/{pread_disk_io,pread_storage,disk_cache,back_pressure,precomputed_block_hashes}.cpp`, `include/libtorrent/pread_disk_io.hpp`, `include/libtorrent/aux_/{pread_disk_job,pread_storage,disk_cache,back_pressure,precomputed_block_hashes,merge_block_requests,visit_block_iovecs}.hpp`, `include/libtorrent/random.hpp`) ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╤Л ╨▓ ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В (485->499), ╨┤╨╡╤А╨╡╨▓╨╛, `libtorrent_2022.vcxproj` (+8 ClInclude/+5 ClCompile) ╨╕ `.filters`. `vendor-update.py --vendor libtorrent` ╨▓╨╛╤Б╨┐╤А╨╛╨╕╨╖╨▓╨╛╨┤╨╕╤В: add=0 update=12 delete=0 unchanged=487.
- mediainfolib 25.07 -> 26.10. ╨С╨░╨╖╨░ ╤Д╨╛╤А╨║╨░ ╨╛╨┐╤А╨╡╨┤╨╡╨╗╨╡╨╜╨░ ╨║╨░╨║ ╤В╨╡╨│ v25.07 (2025-07-29, `History_DLL.txt` ╤Б╨╛╨▓╨┐╨░╨╗); ╤А╨╡╨▒╨░╨╖ 26.10 -> 17 ╨║╨╛╨╜╤Д╨╗╨╕╨║╤В╨╛╨▓, ╤А╨░╨╖╤А╨╡╤И╨╡╨╜╤Л ╨▓╤А╤Г╤З╨╜╤Г╤О best-effort:
  - ╨▓╨╖╤П╤В╤Л upstream: ╤З╨╕╤Б╤В╨║╨╕ ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣ (╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨░╤Ж╨╕╤П/╤Г╨┤╨░╨╗╨╡╨╜╨╕╨╡ ╨╜╨╡╨╕╤Б╨┐╨╛╨╗╤М╨╖╤Г╨╡╨╝╤Л╤Е ╨┐╨╡╤А╨╡╨╝╨╡╨╜╨╜╤Л╤Е ╨▓ File_Ac4/File_Dts/File_Usac/File_Pcm_Vob/File_DolbyE), ╨╜╨╛╨▓╤Л╨╡ ╤Б╨╕╨│╨╜╨░╤В╤Г╤А╤Л File__Analyze.h, File_Jpeg.h (+ File_Jpeg.cpp), ╤А╨╡╤Д╨░╨║╤В╨╛╤А╨╕╨╜╨│ File_Mk.cpp/File_Mk.h (unique_ptr/BlockAdditions), File_Mpeg_Descriptors.cpp, File_Avc.cpp, ╨░ ╤В╨░╨║╨╢╨╡ ╨║╤А╤Г╨┐╨╜╨╛╨╡ ╤А╨░╤Б╤И╨╕╤А╨╡╨╜╨╕╨╡ File_Av1.{cpp,h} (metadata_itu_t_t35_B5_5890, metadata_scalability, scalability_structure, metadata_timecode).
  - ╤Б╨╛╤Е╤А╨░╨╜╨╡╨╜╤Л ╨┐╤А╨░╨▓╨║╨╕ ╤Д╨╛╤А╨║╨░: zlib-ng (`zng_stream`/`zng_inflate`/`zng_inflateEnd` + guard `MEDIAINFO_ICC_YES`) ╨▓ File_Png.cpp; `zng_inflate` ╨▓ File_Mpeg4_Elements.cpp (+ upstream-╨║╨░╤Б╤В `(uInt)`); ╨┤╨╛╨┐╨╛╨╗╨╜╨╕╤В╨╡╨╗╤М╨╜╤Л╨╡ `#include` ╨▓ PreComp.h; ╨▓╤Л╤З╨╕╤В╨░╨╜╨╕╨╡ `Offset` ╨▓ File_Pac.cpp; ╤Д╨╛╤А╨║-╨║╨╗╨░╤Б╤Б `File__Base_Avc_Hevc` (File__Analyze.h, ╨╕╤Б╨┐╨╛╨╗╤М╨╖╤Г╨╡╤В╤Б╤П ╨▓ File_Avc.h/File_Hevc.h).
- mediainfolib 26.10 ╨┤╨╛╨▒╨░╨▓╨╕╨╗ 3 ╨╜╨╛╨▓╤Л╤Е ╨┐╨░╤А╤Б╨╡╤А╨░: `Source/MediaInfo/Image/File_AmigaIcon.{cpp,h}`, `Source/MediaInfo/Video/File_Apv.{cpp,h}`, `Source/MediaInfo/Video/File_Av2.{cpp,h}` тАФ ╨╜╨░ ╨╜╨╕╤Е ╤Б╤Б╤Л╨╗╨░╤О╤В╤Б╤П File_Ivf.cpp/File_Mk.cpp/File_Mpeg4_Elements.cpp/File__MultipleParsing.cpp/MediaInfo_File.cpp (╨╝╨░╨║╤А╨╛╤Б╤Л `MEDIAINFO_AV2_YES`/`APV_YES`/`AMIGAICON_YES` ╨▓╨║╨╗╤О╤З╨╡╨╜╤Л ╨┐╨╛ ╤Г╨╝╨╛╨╗╤З╨░╨╜╨╕╤О ╨▓ Setup.h 26.10). ╨д╨░╨╣╨╗╤Л ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╤Л ╨▓ ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В (509->515), ╨┤╨╡╤А╨╡╨▓╨╛, `MediaInfoLib_2022.vcxproj` (+3 ClInclude/+3 ClCompile) ╨╕ `.filters`. ╨Я╤А╨╛╨▓╨╡╤А╨╡╨╜╨╛: ╨▓╤Б╨╡ `#include "MediaInfo/..."` ╤А╨╡╨╖╨╛╨╗╨▓╤П╤В╤Б╤П (0 ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╤Г╤О╤Й╨╕╤Е). SHA1/SHA2/AES ╨╛╤В╨║╨╗╤О╤З╨╡╨╜╤Л (Setup.h -> `MEDIAINFO_SHA*_NO`/`MEDIAINFO_AES_NO`; ╨▓ vcxproj `MEDIAINFO_AES_NO`), libcurl ╨╛╤В╨║╨╗╤О╤З╤С╨╜ тАФ aes/sha/hmac-╨╖╨░╨│╨╛╨╗╨╛╨▓╨║╨╕ ╨╜╨╡ ╤В╤А╨╡╨▒╤Г╤О╤В╤Б╤П.
  - ╨Я╨╡╤А╨╡╨│╨╡╨╜╨╡╤А╨░╤Ж╨╕╤П: `vendor-patches/mediainfolib.patch` (172771 ╨▒, 110 ╤Д╨░╨╣╨╗╨╛╨▓; 6 ╨╜╨╛╨▓╤Л╤Е ╤Д╨░╨╣╨╗╨╛╨▓ ╨╕╨┤╨╡╨╜╤В╨╕╤З╨╜╤Л upstream ╨╕ ╨▓ ╨┐╨░╤В╤З ╨╜╨╡ ╨▓╤Е╨╛╨┤╤П╤В) тАФ ╨▓╤Л╨┐╨╛╨╗╨╜╨╡╨╜╨░ ╨┐╨╛╤Б╨╗╨╡ ╨▓╨╜╨╡╤Б╨╡╨╜╨╕╤П ╨┐╤А╨░╨▓╨╛╨║ ╤Б╨▒╨╛╤А╨║╨╕; verify 515/0; `vendor-update.py --vendor mediainfolib` -> add=0 update=110 delete=0 unchanged=405.
- ╨Ч╨░╨║╨╛╨╝╨╝╨╕╤З╨╡╨╜╨╛: libtorrent тАФ `59ea1ac3`, mediainfolib тАФ `9d541b1f`, ╨┐╤А╨░╨▓╨║╨╕ ╤Б╨▒╨╛╤А╨╛╤З╨╜╤Л╤Е ╨╛╤И╨╕╨▒╨╛╨║ mediainfolib 26.10 тАФ `47f48519`.
- ╨Ъ╨╛╨╜╤В╤А╨╛╨╗╤М╨╜╨░╤П ╤Б╨▒╨╛╤А╨║╨░ MSVC (VS 18 Insiders) Debug x64: ╨┐╨╛╨╗╨╜╨░╤П solution тАФ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║ (exe 54387200 ╨▒). ╨б╨▒╨╛╤А╨╛╤З╨╜╤Л╨╡ ╨╛╤И╨╕╨▒╨║╨╕ mediainfolib ╨╕ ╨╕╤Е ╨┐╤А╨░╨▓╨║╨╕: `File__Analyze.h` (╨▓╨╛╨╖╨▓╤А╨░╤Й╨╡╨╜╤Л ╤Д╨╛╤А╨║╨╛╨▓╤Л╨╡ reason-╤Б╤В╤А╨╛╨║╨╕ `Trusted_IsNot("RanOutOfData")`/`"SynchLost"` ╨┐╤А╨╕ upstream-╤Б╨╕╨│╨╜╨░╤В╤Г╤А╨╡ `SynchLost` ╨╕╨╖ 3 ╨░╤А╨│╤Г╨╝╨╡╨╜╤В╨╛╨▓), `Image/File_Png.cpp` (╤Г╨▒╤А╨░╨╜ ╨┤╤Г╨▒╨╗╨╕╤А╤Г╤О╤Й╨╕╨╣ ╨▓╨╜╤Г╤В╤А╨╡╨╜╨╜╨╕╨╣ guard `MEDIAINFO_ICC_YES`, ╨╛╤Б╤В╨░╨▓╨╗╨╡╨╜ ╨▓╨╜╨╡╤И╨╜╨╕╨╣ upstream-guard), `Multiple/File_Mk.cpp` (`to_string` -> `std::to_string`, 2 ╨╝╨╡╤Б╤В╨░), `Image/File_Jpeg.cpp` ╨╕ `Video/File_Av1.cpp` (`#define FMT_UNICODE 0` ╨┐╨╡╤А╨╡╨┤ `ThirdParty/fmt/format.h`). Release x64 (Build ╨╕ ╤З╨╕╤Б╤В╤Л╨╣ Rebuild solution) тАФ ╤В╨╛╨╢╨╡ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║ (exe 20661760 ╨▒).
- ╨Я╨╛╨▒╨╛╤З╨╜╨╛ ╨╕╤Б╨┐╤А╨░╨▓╨╗╨╡╨╜╨░ ╤Б╨▒╨╛╤А╨║╨░ phase D ╤В╤С╨╝╨╜╨╛╨╣ ╤В╨╡╨╝╤Л (`e543387e`): `client/FlyFeatures/PropertyList.h` (`Colors::getSysColor` -> `FlyTheme::getSysColor` + `#include "Colors.h"`, ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╣ `CBrush::CreateSolidBrush` ╨▓╨╝╨╡╤Б╤В╨╛ `CBrush(COLORREF)`) ╨╕ `windows/AppearancePage.cpp` (combo `AddString` ╤Б `const std::wstring` -> `.c_str()`). ╨Т `.gitignore` ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜ `vc17/` (╨░╤А╤В╨╡╤Д╨░╨║╤В╤Л MSBuild ╨▓╨╡╨╜╨┤╨╛╤А╨╛╨▓).

### ╨в╤С╨╝╨╜╤Л╨╣ ╤А╨╡╨╢╨╕╨╝ ╨╕╨╜╤В╨╡╤А╤Д╨╡╨╣╤Б╨░: ╨╝╨╡╨╜╤О ╨╕ ╨╛╨▒╤Й╨╕╨╡ ╨║╨╛╨╜╤В╤А╨╛╨╗╤Л (uxtheme)
- `WinUtil::initDarkMode()` тАФ ╤В╤С╨╝╨╜╤Л╨╡ ╨╝╨╡╨╜╤О: ╨┤╨╕╨╜╨░╨╝╨╕╤З╨╡╤Б╨║╨╕ ╨╖╨░╨│╤А╤Г╨╢╨░╨╡╤В ╨╕╨╖ `uxtheme.dll` ╨╜╨╡╨┤╨╛╨║╤Г╨╝╨╡╨╜╤В╨╕╤А╨╛╨▓╨░╨╜╨╜╤Л╨╡ `SetPreferredAppMode` (ordinal 135) ╨╕ `FlushMenuThemes` (ordinal 136); ╨▓╤Л╨┐╨╛╨╗╨╜╤П╨╡╤В╤Б╤П ╤В╨╛╨╗╤М╨║╨╛ ╨┐╤А╨╕ ╤В╤С╨╝╨╜╨╛╨╣ ╤В╨╡╨╝╨╡ ╨╕ Windows 10 build >= 17763 (╨╕╨╜╨░╤З╨╡ no-op).
- `WinUtil::applyDarkMode(HWND)` тАФ ╤В╤С╨╝╨╜╤Л╨╣ ╨╖╨░╨│╨╛╨╗╨╛╨▓╨╛╨║ ╨╛╨║╨╜╨░ (`DwmSetWindowAttribute`) + `AllowDarkModeForWindow` (ordinal 133) + ╤А╨╡╨║╤Г╤А╤Б╨╕╨▓╨╜╤Л╨╣ `SetWindowTheme(L"DarkMode_Explorer")` ╨┤╨╗╤П ╨╛╨▒╤Й╨╕╤Е ╨║╨╛╨╜╤В╤А╨╛╨╗╨╛╨▓ (listview/treeview/header/scrollbar/edit/combo/statusbar/tooltip) тАФ ╤В╤С╨╝╨╜╤Л╨╡ ╤Б╨║╤А╨╛╨╗╨╗╨▒╨░╤А╤Л ╨╕ ╨╖╨░╨│╨╛╨╗╨╛╨▓╨║╨╕ ╨║╨╛╨╗╨╛╨╜╨╛╨║; ╨┐╤А╨╕ ╤Б╨▓╨╡╤В╨╗╨╛╨╣ ╤В╨╡╨╝╨╡ ╤В╨╡╨╝╨░ ╨║╨╛╨╜╤В╤А╨╛╨╗╨╛╨▓ ╨▓╨╛╨╖╨▓╤А╨░╤Й╨░╨╡╤В╤Б╤П (`SetWindowTheme(..., nullptr, ...)`). `WinUtil::applyDarkModeToAllWindows()` ╨┐╤А╨╕╨╝╨╡╨╜╤П╨╡╤В ╨║╨╛ ╨▓╤Б╨╡╨╝ top-level ╨╛╨║╨╜╨░╨╝ ╨┐╤А╨╛╤Ж╨╡╤Б╤Б╨░ (`EnumWindows`).
- ╨в╨╛╤З╨║╨╕ ╨▓╤Л╨╖╨╛╨▓╨░: `MainFrame::OnCreate` (`initDarkMode` + `applyDarkMode`) ╨╕ `Colors::init()` (╨┐╨╡╤А╨╡╨┐╤А╨╕╨╝╨╡╨╜╨╡╨╜╨╕╨╡ ╨┐╤А╨╕ ╤Б╨╝╨╡╨╜╨╡ ╤В╨╡╨╝╤Л ╨╕ ╨║╨╛ ╨▓╤Б╨╡╨╝ ╨╛╤В╨║╤А╤Л╤В╤Л╨╝ ╨╛╨║╨╜╨░╨╝).
- ╨Т╤Б╨╡ ╨▓╤Л╨╖╨╛╨▓╤Л uxtheme ╨╖╨░╤Й╨╕╤Й╨╡╨╜╤Л ╨┐╤А╨╛╨▓╨╡╤А╨║╨╛╨╣ ╨▓╨╡╤А╤Б╨╕╨╕ ╨Ю╨б ╨╕ ╨┤╨╕╨╜╨░╨╝╨╕╤З╨╡╤Б╨║╨╛╨╣ ╨╖╨░╨│╤А╤Г╨╖╨║╨╛╨╣; ╨╜╨░ ╤Б╤В╨░╤А╤Л╤Е ╨Ю╨б ╨┐╨╛╨▓╨╡╨┤╨╡╨╜╨╕╨╡ ╨┐╤А╨╡╨╢╨╜╨╡╨╡ (╤В╨╛╨╗╤М╨║╨╛ ╤В╤С╨╝╨╜╤Л╨╣ ╨╖╨░╨│╨╛╨╗╨╛╨▓╨╛╨║).
- ╨в╤С╨╝╨╜╤Л╨╣ ╤А╨╡╨╢╨╕╨╝ ╨┐╤А╨╕╨╝╨╡╨╜╤П╨╡╤В╤Б╤П ╨╕ ╨║ ╨▓╨╜╨╛╨▓╤М ╨╛╤В╨║╤А╤Л╨▓╨░╨╡╨╝╤Л╨╝ MDI-╤Д╤А╨╡╨╣╨╝╨░╨╝: ╨▓ `MDITabChildWindowImpl::Create` (`windows/flattabctrl.h`) ╨┐╨╛╤Б╨╗╨╡ ╤Б╨╛╨╖╨┤╨░╨╜╨╕╤П ╨╛╨║╨╜╨░ (╨┤╨╛╤З╨╡╤А╨╜╨╕╨╡ ╨║╨╛╨╜╤В╤А╨╛╨╗╤Л ╤Г╨╢╨╡ ╤Б╤Г╤Й╨╡╤Б╤В╨▓╤Г╤О╤В) ╨▓╤Л╨╖╤Л╨▓╨░╨╡╤В╤Б╤П `WinUtil::applyDarkMode`.
- ╨а╨░╨╖╨┤╨╡╨╗╨╕╤В╨╡╨╗╨╕ ╤Б╨┐╨╗╨╕╤В╤В╨╡╤А╨╛╨▓ ╤В╨╡╨╝╨╕╨╖╨╕╤А╨╛╨▓╨░╨╜╤Л: ╨▓ `windows/SearchFrm.h` ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜ `CFlySplitterWindowT` (╨┐╨╡╤А╨╡╨╛╨┐╤А╨╡╨┤╨╡╨╗╤П╨╡╤В `DrawSplitterBar`/`DrawSplitterPane` ╤З╨╡╤А╨╡╨╖ `FlyTheme::getSysColor`), ╨┐╤А╨╕╨╝╨╡╨╜╤С╨╜ ╨║ `m_vSplit`/`m_hzSplit`.
- ╨Р╤Г╨┤╨╕╤В ╨╛╤В╤А╨╕╤Б╨╛╨▓╨║╨╕: ╨▓ ╨║╨╛╨┤╨╡ ╨┐╤А╨╕╨╗╨╛╨╢╨╡╨╜╨╕╤П ╨╜╨╡ ╨╛╤Б╤В╨░╨╗╨╛╤Б╤М ╨┐╤А╤П╨╝╤Л╤Е ╨▓╤Л╨╖╨╛╨▓╨╛╨▓ `::GetSysColor`/`FillRect(COLOR_*)` тАФ ╨▓╤Б╨╡ ╤З╨╡╤А╨╡╨╖ ╤Д╨░╤Б╨░╨┤ `Colors::getSysColor`/`FlyTheme::getSysColor`; owner-draw ╨╕ ╤В╨░╨▒-╨▒╨░╤А ╤В╨╡╨╝╨╕╨╖╨╕╤А╨╛╨▓╨░╨╜╤Л.
- ╨б╨▒╨╛╤А╨║╨░ MSVC Debug ╨╕ Release x64 ╨┐╨╛╤Б╨╗╨╡ ╨╕╨╖╨╝╨╡╨╜╨╡╨╜╨╕╨╣ тАФ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║.

### ╨Ю╨▒╨╜╨╛╨▓╨╗╨╡╨╜╨╕╨╡ zlib-ng: develop-╨┐╨╕╨╜ (2.3.90), ╨┐╨╡╤А╨╡╤Е╨╛╨┤ ╨╜╨░ ╨║╤Г╤А╨╕╤А╤Г╨╡╨╝╤Л╨╣ ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В
- zlib-ng ╨╛╨▒╨╜╨╛╨▓╨╗╤С╨╜ ╨┤╨╛ ╨┐╨╕╨╜╨░ `f18efb82` (╨▓╨╡╤А╤Б╨╕╤П 2.3.90). upstream ╤А╨╡╤Б╤В╤А╤Г╨║╤В╤Г╤А╨╕╤А╨╛╨▓╨░╨╗ ╨┤╨╡╤А╨╡╨▓╨╛:
  `zlib-ng.h`/`zconf-ng.h` ╤Б╤В╨░╨╗╨╕ ╨│╨╡╨╜╨╡╤А╨╕╤А╤Г╨╡╨╝╤Л╨╝╨╕ ╨╕╨╖ `*.h.in`, ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜
  `zlib_name_mangling-ng.h`; ╤Г╨┤╨░╨╗╨╡╨╜╤Л `crc32.h`, `crc32_fold*`, `insert_string_roll.c`,
  `insert_string_tpl.h`, `arch/generic/{adler32_fold_c,crc32_c,crc32_fold_c}.c`,
  `arch/x86/{chorba_sse2,chorba_sse41,crc32_vpclmulqdq}.c`. ╨Ф╨╛╨▒╨░╨▓╨╗╨╡╨╜╤Л
  `zconf-ng.h.in`/`zlib-ng.h.in`/`zlib_name_mangling-ng.h(.in)`, `gzread.c`,
  `zarch.h`, `zsanitizer.h`, `arch_natives.h`, `arch/shared/*`,
  `arch/x86/{adler32_avx2_vnni,crc32_chorba_sse2,crc32_chorba_sse41,
  crc32_vpclmulqdq_avx2,crc32_vpclmulqdq_avx512}.c`. ╨Ч╨░╨│╨╛╨╗╨╛╨▓╨║╨╕ ╤Б╨│╨╡╨╜╨╡╤А╨╕╤А╨╛╨▓╨░╨╜╤Л CMake
  (`-G "Visual Studio 18 2026" -DZLIB_COMPAT=OFF`) ╨╕ ╤Б╨╛╤Е╤А╨░╨╜╨╡╨╜╤Л ╨▓ LF.
- `zlib-ng_2022.vcxproj` (+`.filters`) ╨┐╨╡╤А╨╡╤Б╨╛╨▒╤А╨░╨╜ ╨┐╨╛╨┤ ╨╜╨╛╨▓╤Л╨╣ ╨╜╨░╨▒╨╛╤А ╨╕╤Б╤Е╨╛╨┤╨╜╨╕╨║╨╛╨▓
  (ClCompile 48, ClInclude 52).
- ╨Т╨▓╨╡╨┤╤С╨╜ ╨║╤Г╤А╨╕╤А╤Г╨╡╨╝╤Л╨╣ ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В `vendor-manifests/zlib-ng.txt` (╤В╨╛╨╗╤М╨║╨╛ library-╨╕╤Б╤Е╨╛╨┤╨╜╨╕╨║╨╕,
  ╨▒╨╡╨╖ test/tools/CMakeLists/╤З╤Г╨╢╨╕╤Е ╨░╤А╤Е╨╕╤В╨╡╨║╤В╤Г╤А); `vendor-update.py` ╨┤╨╗╤П zlib-ng ╨┐╨╡╤А╨╡╨▓╨╡╨┤╤С╨╜
  ╤Б `'tree': True` ╨╜╨░ `'select'`. ╨Т╨╛╤Б╨┐╤А╨╛╨╕╨╖╨▓╨╡╨┤╨╡╨╜╨╕╨╡: add=0 update=0 delete=0 unchanged=106.
- ╨б╨▒╨╛╤А╨║╨░ MSVC (VS 18 Insiders): Debug x64 Rebuild тАФ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║
  (exe 54457856); Release x64 Rebuild тАФ 0/0 (exe 20656640).

### ╨Ю╨▒╨╜╨╛╨▓╨╗╨╡╨╜╨╕╨╡ ╨▓╨╡╨╜╨┤╨╛╤А╨░ maxminddb 1.7.1 -> 1.14.1
- ╨Р╤Г╨┤╨╕╤В upstream-╤А╨╡╨╗╨╕╨╖╨╛╨▓: ╨▒╨╛╨╗╤М╤И╨╕╨╜╤Б╤В╨▓╨╛ ╨▓╨╡╨╜╨┤╨╛╤А╨╛╨▓ ╨░╨║╤В╤Г╨░╨╗╤М╨╜╤Л; ╨╡╨┤╨╕╨╜╤Б╤В╨▓╨╡╨╜╨╜╨╛╨╡ ╨┐╤А╨╕╨╝╨╡╨╜╤С╨╜╨╜╨╛╨╡
  ╨╛╨▒╨╜╨╛╨▓╨╗╨╡╨╜╨╕╨╡ тАФ maxminddb. boost 1.92 / lua 5.5 / unrar 7.x ╨┤╨╛╤Б╤В╤Г╨┐╨╜╤Л, ╨╜╨╛ ╨╛╤В╨╗╨╛╨╢╨╡╨╜╤Л (╨╝╨░╨╢╨╛╤А/╨║╤А╤Г╨┐╨╜╨╛).
- maxminddb 1.7.1 -> 1.14.1. upstream ╤Г╨╢╨╡ ╤Б╨╛╨┤╨╡╤А╨╢╨╕╤В ╨┐╨╛╤З╤В╨╕ ╨▓╨╡╤Б╤М ╤Д╨╛╤А╨║-╤Е╨░╤А╨┤╨╡╨╜╨╕╨╜╨│:
  `can_multiply` (╨╜╨╡-╤Б╤В╨░╤В╨╕╤З╨╡╤Б╨║╨╕╨╣ + ╨┤╨╡╨║╨╗╨░╤А╨░╤Ж╨╕╤П), `SSIZE_MAX`, `sa_family_t` = ADDRESS_FAMILY,
  ╨┐╤А╨╛╨▓╨╡╤А╨║╨╕ overflow (`data_section_size`, `uint64_t value`, `right_record_offset`), clang-pragma.
  ╨Я╨╛╤Н╤В╨╛╨╝╤Г ╨╜╨╛╨▓╤Л╨╣ ╨┐╨░╤В╤З ╤Б╨▓╤С╨╗╤Б╤П ╨║ ╨╝╨╕╨╜╨╕╨╝╤Г╨╝╤Г: `#pragma warning(push/disable:4201/pop)`
  ╨▓ `maxminddb.h` ╨┤╨╗╤П ╨░╨╜╨╛╨╜╨╕╨╝╨╜╨╛╨│╨╛ union (MSVC).
- upstream ╤Г╨┤╨░╨╗╨╕╨╗ `projects/VS12/maxminddb_config.h`; ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╣ `maxminddb/maxminddb_config.h`
  ╨▒╨╛╨╗╤М╤И╨╡ ╨╜╨╡ ╤Б╨╕╨╜╨║╨░╨╡╤В╤Б╤П (extra-╤Д╨░╨╣╨╗) ╨╕ ╨╖╨░╨┤╨░╤С╤В `MMDB_UINT128_IS_BYTE_ARRAY=1` ╨╕
  `PACKAGE_VERSION "1.14.1"` (╨▓ upstream ╨┐╨╛╤Б╨╗╨╡╨┤╨╜╨╕╨╣ ╨▒╨╡╤А╤С╤В╤Б╤П ╨╕╨╖ autoconf config.h). ╨Т `vendor-update.py` select
  ╨╛╨▒╨╜╨╛╨▓╨╗╤С╨╜ (╤Г╨▒╤А╨░╨╜ projects/VS12), URL -> 1.14.1, version-╨┐╤Г╤В╤М -> maxminddb_config.h.
- ╨б╨▒╨╛╤А╨║╨░ MSVC (VS 18 Insiders): Debug x64 Rebuild тАФ 0/0 (exe 54460416);
  Release x64 Rebuild тАФ 0/0 (exe 20656640). maxminddb ╨║╨╛╨╝╨┐╨╕╨╗╨╕╤А╤Г╨╡╤В╤Б╤П ╨▓ client_2022.vcxproj.

## 2026-10-12
### ╨Ю╨▒╨╜╨╛╨▓╨╗╨╡╨╜╨╕╨╡ ╨▓╨╡╨╜╨┤╨╛╤А╨╜╤Л╤Е ╨▒╨╕╨▒╨╗╨╕╨╛╤В╨╡╨║ ╨┤╨╛ ╨░╨║╤В╤Г╨░╨╗╤М╨╜╤Л╤Е ╨▓╨╡╤А╤Б╨╕╨╣ (vendor-update.py)
- ╨Ю╨▒╨╜╨╛╨▓╨╗╨╡╨╜╤Л ╨╕ ╨▓╤Л╨▓╨╡╤А╨╡╨╜╤Л 1:1 (upstream + ╨┐╨░╤В╤З == ╨┤╨╡╤А╨╡╨▓╨╛, 0 ╤А╨░╤Б╤Е╨╛╨╢╨┤╨╡╨╜╨╕╨╣): lua 5.4.6 -> 5.4.9 (╨┐╨░╤В╤З тАФ ╤В╨╛╨╗╤М╨║╨╛ ╨▓╨╛╤Б╤Б╤В╨░╨╜╨╛╨▓╨╗╨╡╨╜╨╕╨╡ $Id: ╨▓ lzio.c/lzio.h), unrar 6.23 -> 6.24 (unrarsrc-6.2.12; ╨┐╨░╤В╤З тАФ UnRAR.vcxproj, win32stm.cpp), jsoncpp 1.9.6 -> 1.9.8, snappy 1.2.0 -> 1.3.1.
- jsoncpp: ╨┐╨░╤В╤З ╤А╨╡╨╖╨║╨╛ ╤Б╨╛╨║╤А╨░╤Й╤С╨╜ тАФ ╨▒╨╛╨╗╤М╤И╨░╤П ╤З╨░╤Б╤В╤М ╤Б╤В╨░╤А╨╛╨│╨╛ ╨┐╨░╤В╤З╨░ ╨╛╨║╨░╨╖╨░╨╗╨░╤Б╤М upstream-╨┤╤А╨╡╨╣╤Д╨╛╨╝ ╨╝╨╡╨╢╨┤╤Г 1.9.6 ╨╕ ╨▒╨░╨╖╨╛╨╣ ╤Д╨╛╤А╨║╨░ (╨▓ 1.9.8 ╤Н╤В╨╕ ╨┐╤А╨░╨▓╨║╨╕ ╤Г╨╢╨╡ ╨╡╤Б╤В╤М); ╨╛╤Б╤В╨░╨╗╨╕╤Б╤М ╤А╨╡╨░╨╗╤М╨╜╤Л╨╡ ╨┐╤А╨░╨▓╨║╨╕ FlylinkDC: #include "stdinc.h", toStyledString(bool), ╨┐╤Г╨▒╨╗╨╕╤З╨╜╤Л╨╣ use_end_line_, #pragma warning(disable:4389) ╨▓╨╛╨║╤А╤Г╨│ InRange.
- snappy: ╨┐╨░╤В╤З ╤Г╨┤╨░╨╗╤С╨╜ ╤Ж╨╡╨╗╨╕╨║╨╛╨╝ тАФ upstream 1.3.1 ╤Б╨░╨╝ ╨┐╤А╨╡╨┤╨╛╤Б╤В╨░╨▓╨╗╤П╨╡╤В ╤В╨╡ ╨╢╨╡ overload-╤Л ╨▒╨╡╨╖ CompressionOptions, ╨║╨╛╤В╨╛╤А╤Л╨╡ ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╣ ╨┐╨░╤В╤З ╨┤╨╛╨▒╨░╨▓╨╗╤П╨╗ ╨▓╤А╤Г╤З╨╜╤Г╤О.
- ╨Ш╨╜╤Б╤В╤А╤Г╨╝╨╡╨╜╤В╤Л: genpatch.py (LF-╨╜╨╛╤А╨╝╨░╨╗╨╕╨╖╨░╤Ж╨╕╤П ╨╛╨▒╨╡╨╕╤Е ╤Б╤В╨╛╤А╨╛╨╜, ╨╝╨░╨┐╨┐╨╕╨╜╨│ ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В╨░ src->out) ╨╕ verify.py (upstream+╨┐╨░╤В╤З == ╨┤╨╡╤А╨╡╨▓╨╛); ╤А╨╡╨▒╨░╨╖ ╤Д╨╛╤А╨║╨╛╨▓ тАФ 3-way ╤З╨╡╤А╨╡╨╖ git merge-file.
- ╨Ю╤В╨╗╨╛╨╢╨╡╨╜╨╛ (╤Б╨╝. TODO.md): libtorrent 2.1.0 -> 2.1.2 (╤А╨╡╨░╨╗╤М╨╜╤Л╨╣ ╤Д╨╛╤А╨║, 196 ╤Д╨░╨╣╨╗╨╛╨▓, 27 ╨║╨╛╨╜╤Д╨╗╨╕╨║╤В╨╛╨▓ ╤А╨╡╨▒╨░╨╖╨░) ╨╕ mediainfolib 25.07 -> 26.10 (116 ╤Д╨░╨╣╨╗╨╛╨▓, 17 ╨║╨╛╨╜╤Д╨╗╨╕╨║╤В╨╛╨▓) тАФ ╨╜╤Г╨╢╨╡╨╜ ╤А╤Г╤З╨╜╨╛╨╣ ╨┐╨╛╤А╤В ╨╕ ╨║╨╛╨╜╤В╤А╨╛╨╗╤М╨╜╨░╤П ╤Б╨▒╨╛╤А╨║╨░ MSVC; ╨┤╨╡╤А╨╡╨▓╤М╤П ╨▓╨╛╤Б╤Б╤В╨░╨╜╨╛╨▓╨╗╨╡╨╜╤Л ╨║ ╤В╨╡╨║╤Г╤Й╨╕╨╝ ╨▓╨╡╤А╤Б╨╕╤П╨╝.
### ╨б╨║╤А╨╕╨┐╤В ╨╛╨▒╨╜╨╛╨▓╨╗╨╡╨╜╨╕╤П ╨▓╨╡╨╜╨┤╨╛╤А╨╜╤Л╤Е ╨▒╨╕╨▒╨╗╨╕╨╛╤В╨╡╨║ vendor-update.py
- ╨а╨╡╨░╨╗╨╕╨╖╨╛╨▓╨░╨╜ `vendor-update.py`: ╤Б╨║╨░╤З╨╕╨▓╨░╨╡╤В ╨▓╨╡╨╜╨┤╨╛╤А╨╜╤Л╨╡ ╨╕╤Б╤Е╨╛╨┤╨╜╨╕╨║╨╕ ╤Б upstream-URL, ╤Б╨╕╨╜╤Е╤А╨╛╨╜╨╕╨╖╨╕╤А╤Г╨╡╤В ╨╕╤Е ╨▓ ╨┤╨╡╤А╨╡╨▓╨╛ ╨┐╤А╨╛╨╡╨║╤В╨░, ╨╖╨░╨╜╨╛╨▓╨╛ ╨╜╨░╨║╨╗╨░╨┤╤Л╨▓╨░╨╡╤В ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╡ ╨┐╨░╤В╤З╨╕ ╨╕ ╨┤╨╡╨╗╨░╨╡╤В git-commit. ╨Ъ╨╛╨╜╤Д╨╕╨│ тАФ ╤В╨░╨▒╨╗╨╕╤Ж╨░ `VENDORS` (url/pin, ╨╗╨╛╨║╨░╨╗╤М╨╜╨░╤П ╨┤╨╕╤А╨╡╨║╤В╨╛╤А╨╕╤П, ╤А╨╡╨╢╨╕╨╝ ╨╕╨╝╨┐╨╛╤А╤В╨░ ╤Д╨░╨╣╨╗╨╛╨▓, ╤Б╨┐╨╕╤Б╨╛╨║ ╨┐╨░╤В╤З╨╡╨╣, ╨╝╨░╤А╨║╨╡╤А ╨▓╨╡╤А╤Б╨╕╨╕). ╨а╨╡╨╢╨╕╨╝╤Л: `--list`, `--dry-run`, `--no-commit`, `--vendor NAME`. ╨Р╤А╤В╨╡╤Д╨░╨║╤В╤Л ╨░╤А╤Е╨╕╨▓╨╕╤А╤Г╤О╤В╤Б╤П ╨▓ `build-win/vendor-cache` (╨▓ .gitignore).
- SQLite: `client/sqlite` ╨╛╨▒╨╜╨╛╨▓╨╗╤С╨╜ ╤Б 3.50.4 ╨┤╨╛ 3.54.0 (╨░╨╝╨╛╨╗╨│╨░╨╝╨░╤Ж╨╕╤П `sqlite-amalgamation-3540000.zip`), ╨╖╨░╨║╨╛╨╝╨╝╨╕╤З╨╡╨╜╨╛ `45872dc1`. ╨Ы╨╛╨║╨░╨╗╤М╨╜╤Л╨╡ ╨┐╨░╤В╤З╨╕ ╨┐╤А╨╛╨╡╨║╤В╨░ (╨▓ sqlite3.c: `#include "sqlite_fly.h"` ╨╕ `#pragma warning(disable: 4127/4244/4100)`; ╨▓ sqlite3.h: `#pragma once` ╨╕ `#include "sqlite_fly.h"`) ╨╛╨┐╨╕╤Б╨░╨╜╤Л ╨▓ ╨║╨╛╨╜╤Д╨╕╨│╨╡ ╨╕ ╨╖╨░╨╜╨╛╨▓╨╛ ╨┐╤А╨╕╨╝╨╡╨╜╨╡╨╜╤Л ╨║ ╨╜╨╛╨▓╨╛╨╣ ╨▓╨╡╤А╤Б╨╕╨╕.
- WTL: ╨▓╤Л╨▓╨╡╤А╨╡╨╜╨╛, ╤З╤В╨╛ ╨▓╨╡╤В╨║╨░ 10.0.10320 ╤Б 5 ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╝╨╕ ╨┐╨░╤В╤З╨░╨╝╨╕ (atlcrack.h тАФ ╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨░╤Ж╨╕╤П `m_bMsgHandled`; atldlgs.h тАФ default-╨░╤А╨│╤Г╨╝╨╡╨╜╤В `0U` ╤Г `CPropertyPageImpl`/`CPropertyPage`; atlmisc.h тАФ `_T("file://")`; atlribbon.h тАФ include ╤З╨╡╤А╨╡╨╖ ╨║╨░╨▓╤Л╤З╨║╨╕; atlsplit.h тАФ `m_nPropMax = 10000` ╨╕ ╤А╨░╨╖╨▒╨╕╨╡╨╜╨╕╨╡ ╤А╨░╤Б╤З╤С╤В╨░ ╨┐╨╛╨╖╨╕╤Ж╨╕╨╕) ╨┤╨░╤С╤В 1:1 ╨▓╨╛╤Б╨┐╤А╨╛╨╕╨╖╨▓╨╡╨┤╨╡╨╜╨╕╨╡ ╨┤╨╡╤А╨╡╨▓╨░, ╨║╨╛╨╝╨╝╨╕╤В ╨╜╨╡ ╤В╤А╨╡╨▒╤Г╨╡╤В╤Б╤П.
- zlib-ng: ╨┐╨╕╨╜╨╕╤А╨╛╨▓╨░╨╜ ╨╜╨░ develop HEAD `f18efb822a2fc24a1209a836d51bb217476fc08e` (╨▓ ╨║╨╛╨╜╤Д╨╕╨│╨╡, dry-run: 326 ╨╜╨╛╨▓╤Л╤Е / 84 ╨╕╨╖╨╝╨╡╨╜╤С╨╜╨╜╤Л╤Е / 14 ╤Г╨┤╨░╨╗╤С╨╜╨╜╤Л╤Е ╤Д╨░╨╣╨╗╨╛╨▓). ╨Ъ╨╛╨╝╨╝╨╕╤В ╨╛╤В╨╗╨╛╨╢╨╡╨╜: upstream ╨┐╨╡╤А╨╡╤Б╤В╤А╨╛╨╕╨╗ ╨┤╨╡╤А╨╡╨▓╨╛ (zlib-ng.h/zconf-ng.h ╤Б╤В╨░╨╗╨╕ ╨│╨╡╨╜╨╡╤А╨╕╤А╤Г╨╡╨╝╤Л╨╝╨╕ `.in`, ╨┐╨╡╤А╨╡╨╕╨╝╨╡╨╜╨╛╨▓╨░╨╜╤Л crc32.h/insert_string_roll.c ╨╕ ╨┤╤А.), ╤В╤А╨╡╨▒╤Г╨╡╤В╤Б╤П ╨┐╤А╨░╨▓╨║╨░ zlib-ng_2022.vcxproj ╨╕ ╨║╨╛╨╜╤В╤А╨╛╨╗╤М╨╜╨░╤П ╤Б╨▒╨╛╤А╨║╨░ тАФ ╤Б╨╝. TODO.md.
- ╨Т AGENTS.md ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╨╛ ╨┐╤А╨░╨▓╨╕╨╗╨╛ ╤Д╨╕╨║╤Б╨╕╤А╨╛╨▓╨░╤В╤М ╨╖╨░╨┤╨░╤З╨╕ ╨╕ ╨┐╨╗╨░╨╜ ╤Б╨╡╤Б╤Б╨╕╨╕ ╨▓ TODO.md ╨┤╨╗╤П ╨▓╨╛╤Б╤Б╤В╨░╨╜╨╛╨▓╨╗╨╡╨╜╨╕╤П ╨║╨╛╨╜╤В╨╡╨║╤Б╤В╨░ ╨┐╨╛╤Б╨╗╨╡ ╤А╨░╨╖╤А╤Л╨▓╨░ ╤Б╨╡╤Б╤Б╨╕╨╕.
### ╨в╤С╨╝╨╜╨░╤П ╤В╨╡╨╝╨░ ╨╕╨╜╤В╨╡╤А╤Д╨╡╨╣╤Б╨░ WTL (Light/Dark)
- ╨Ф╨╛╨▒╨░╨▓╨╗╨╡╨╜╨░ ╨╜╨░╤Б╤В╤А╨╛╨╣╨║╨░ `THEME` (`SettingsManager::IntSetting`) + enum `ThemeMode { THEME_LIGHT, THEME_DARK }` ╨╕ `static bool isDarkTheme()` (client/SettingsManager.h/.cpp). ╨в╨╡╨│ `"Theme"`, ╨┤╨╡╤Д╨╛╨╗╤В `THEME_LIGHT` ╨▓ `setDefaults()`, ╨╕╨╝╨┐╨╛╤А╤В/╤Н╨║╤Б╨┐╨╛╤А╤В ╨▓ dctheme (`importData`/`exportData("Theme", THEME)`).
- ╨в╤С╨╝╨╜╨░╤П ╨┐╨░╨╗╨╕╤В╤А╨░ ╨┐╨╡╤А╨╡╨╛╨┐╤А╨╡╨┤╨╡╨╗╤П╨╡╤В ╤В╨╛╨╗╤М╨║╨╛ ╨┤╨╡╤Д╨╛╨╗╤В╤Л: ╨▓ `SettingsManager::get(IntSetting)` ╨┐╤А╨╕ `!isSet[key]` ╨╕ ╨▓╨║╨╗╤О╤З╤С╨╜╨╜╨╛╨╣ ╤В╤С╨╝╨╜╨╛╨╣ ╤В╨╡╨╝╨╡ ╨┐╤А╨╕╨╝╨╡╨╜╤П╨╡╤В╤Б╤П `getDarkThemeColor(key, value)` (~70 ╤Ж╨▓╨╡╤В╨╛╨▓╤Л╤Е ╨║╨╗╤О╤З╨╡╨╣ ╤З╨░╤В╨░, ╤Б╨┐╨╕╤Б╨║╨╛╨▓, ╨┐╤А╨╛╨│╤А╨╡╤Б╤Б╨░, ╨┐╨╛╨┐╨░╨┐╨╛╨▓, ╤В╨░╨▒╨╛╨▓, userlist). ╨Я╨╛╨╗╤М╨╖╨╛╨▓╨░╤В╨╡╨╗╤М╤Б╨║╨╕╨╡ ╨║╨░╤Б╤В╨╛╨╝╨╕╨╖╨░╤Ж╨╕╨╕ ╤Б╨╛╤Е╤А╨░╨╜╤П╤О╤В╤Б╤П тАФ ╨┐╨╡╤А╨╡╨║╨╗╤О╤З╨╡╨╜╨╕╨╡ ╨╛╨▒╤А╨░╤В╨╜╨╛ ╨╜╨░ ╤Б╨▓╨╡╤В╨╗╤Г╤О ╨▓╨╛╨╖╨▓╤А╨░╤Й╨░╨╡╤В ╨╕╤Б╤Е╨╛╨┤╨╜╤Л╨╡ ╤Ж╨▓╨╡╤В╨░. ╨Ю╤В ╤А╨╡╨║╤Г╤А╤Б╨╕╨╕ ╨╖╨░╤Й╨╕╤Й╨░╨╡╤В ╨┐╤А╨╛╨▓╨╡╤А╨║╨░ `key != THEME`.
- `Colors::getSysColor(int)` (windows/WinUtil.cpp) тАФ ╤В╤С╨╝╨╜╨░╤П ╨┐╨░╨╗╨╕╤В╤А╨░ ╨┤╨╗╤П ╤Б╨╕╤Б╤В╨╡╨╝╨╜╤Л╤Е `COLOR_*` (╨╛╨║╨╜╨░/╤Д╨╛╨╜/╤В╨╡╨║╤Б╤В/╨▓╤Л╨┤╨╡╨╗╨╡╨╜╨╕╨╡/╤Б╨╡╤А╤Л╨╣), ╨╕╨╜╨░╤З╨╡ `::GetSysColor`.
- `WinUtil::applyDarkTitleBar(HWND)` тАФ ╤В╤С╨╝╨╜╤Л╨╣ ╨╖╨░╨│╨╛╨╗╨╛╨▓╨╛╨║ ╨╛╨║╨╜╨░ ╤З╨╡╤А╨╡╨╖ `dwmapi.dll`/`DwmSetWindowAttribute` (`DWMWA_USE_IMMERSIVE_DARK_MODE = 20`), ╨╖╨░╨│╤А╤Г╨╢╨░╨╡╤В╤Б╤П ╨┤╨╕╨╜╨░╨╝╨╕╤З╨╡╤Б╨║╨╕ (dwmapi.lib ╨╜╨╡ ╨╗╨╕╨╜╨║╤Г╨╡╤В╤Б╤П). ╨Т╤Л╨╖╤Л╨▓╨░╨╡╤В╤Б╤П ╨▓ `MainFrame::OnCreate` ╨╕ ╨┐╨╡╤А╨╡╨┐╤А╨╕╨╝╨╡╨╜╤П╨╡╤В╤Б╤П ╨▓ `Colors::init()`.
- `Colors::init()`: ╤Г╤Б╤В╤А╨░╨╜╨╡╨╜╨░ ╤Г╤В╨╡╤З╨║╨░ ╨║╨╕╤Б╤В╨╕ (╨╛╤Б╨▓╨╛╨▒╨╛╨╢╨┤╨╡╨╜╨╕╨╡ ╤Б╤В╨░╤А╨╛╨│╨╛ `g_bgBrush`), ╨▓ ╨║╨╛╨╜╤Ж╨╡ тАФ ╨┐╨╡╤А╨╡╨┐╤А╨╕╨╝╨╡╨╜╨╡╨╜╨╕╨╡ ╤В╤С╨╝╨╜╨╛╨│╨╛ ╨╖╨░╨│╨╛╨╗╨╛╨▓╨║╨░ ╨╕ `RedrawWindow(RDW_ALLCHILDREN)` ╨│╨╗╨░╨▓╨╜╨╛╨│╨╛ ╨╛╨║╨╜╨░ ╨┤╨╗╤П ╨╢╨╕╨▓╨╛╨│╨╛ ╨╛╨▒╨╜╨╛╨▓╨╗╨╡╨╜╨╕╤П ╨┐╤А╨╕ ╨┐╨╡╤А╨╡╨║╨╗╤О╤З╨╡╨╜╨╕╨╕ ╤В╨╡╨╝╤Л.
- ╨Т╤Л╨▒╨╛╤А ╤В╨╡╨╝╤Л ╨▓ ╨╜╨░╤Б╤В╤А╨╛╨╣╨║╨░╤Е: ╨║╨╛╨╝╨▒╨╛ `IDC_THEME_COMBO` ╨╜╨░ `AppearancePage` (╨┐╨╡╤А╨╡╨╕╤Б╨┐╨╛╨╗╤М╨╖╨╛╨▓╨░╨╜ ╨╝╤С╤А╤В╨▓╤Л╨╣ UI ╤В╨╡╨╝╨░-╨╝╨╡╨╜╨╡╨┤╨╢╨╡╤А╨░, `FLYLINKDC_USE_THEME_MANAGER` ╨▓╤Л╨║╨╗╤О╤З╨╡╨╜) тАФ `TSTRING(THEME_LIGHT)`/`TSTRING(THEME_DARK)`; ╨▓ `write()` ╨╖╨░╨┐╨╕╤Б╤М `THEME` + `Colors::init()`. ╨б╤В╤А╨╛╨║╨╕ `THEME_LIGHT/THEME_DARK` ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╤Л ╨▓ client/StringDefs.h.
- ╨Ф╨╕╨░╨╗╨╛╨│╨╕ ╨╜╨░╤Б╤В╤А╨╛╨╡╨║ ╨║╤А╨░╤Б╤П╤В╤Б╤П ╨▓ ╤В╤С╨╝╨╜╨╛╨╝ ╤А╨╡╨╢╨╕╨╝╨╡ ╨╜╨╡╨╖╨░╨▓╨╕╤Б╨╕╨╝╨╛ ╨╛╤В `SETTINGS_WINDOW_COLORIZE` (`PropPage::OnCtlColorDlg/OnCtlColorStatic`).
- ╨Ь╨╕╨│╤А╨░╤Ж╨╕╤П `GetSysColor` тЖТ `Colors::getSysColor` ╨▓ ╨▓╨╕╨┤╨╕╨╝╤Л╤Е ╨║╨╛╨╝╨┐╨╛╨╜╨╡╨╜╤В╨░╤Е: flattabctrl.h, TypedListViewCtrl.h, TransferView.cpp, SearchFrm.cpp (╨▓ ╤В.╤З. ╤Д╨╛╨╜ ╤Б╤В╨░╤В╨╕╨║╨╛╨▓), EmoticonsDlg.cpp, OperaColorsPage.cpp, PropPageTextStyles.cpp, PublicHubsFrm.cpp, WinUtil.h (╤З╨╡╤А╨╡╨┤╨╛╨▓╨░╨╜╨╕╨╡ ╤Б╤В╤А╨╛╨║), FlyFeatures/GradientLabel.h.
- ╨Т╨╛╤Б╤Б╤В╨░╨╜╨╛╨▓╨╗╨╡╨╜╨╕╨╡ ╨║╨╛╨┤╨╕╤А╨╛╨▓╨║╨╕ CP1251 ╨╖╨░╤В╤А╨╛╨╜╤Г╤В╤Л╤Е ╨╕╤Б╤Е╨╛╨┤╨╜╨╕╨║╨╛╨▓ ╨┐╨╛╤Б╨╗╨╡ ╨┐╨╡╤А╨╡╤Б╨╛╤Е╤А╨░╨╜╨╡╨╜╨╕╤П ╨▓ UTF-8 (U+FFFD) тАФ ╨┐╤А╨░╨▓╨║╨╕ ╨┐╤А╨╕╨╝╨╡╨╜╨╡╨╜╤Л ╨╖╨░╨╜╨╛╨▓╨╛ ╨▒╨░╨╣╤В-╨▒╨╡╨╖╨╛╨┐╨░╤Б╨╜╨╛ (╨┐╤А╨╛╨▓╨╡╤А╨╡╨╜╨╛: U+FFFD ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╤Г╨╡╤В, diff ╤Б╨╛╨┤╨╡╤А╨╢╨╕╤В ╤В╨╛╨╗╤М╨║╨╛ ╤Ж╨╡╨╗╨╡╨▓╤Л╨╡ ╨╕╨╖╨╝╨╡╨╜╨╡╨╜╨╕╤П).
- ╨Э╨╡ ╤В╤А╨╛╨╜╤Г╤В╨╛ (╨╛╤Б╨╛╨╖╨╜╨░╨╜╨╜╨╛): ╨▓╨╡╨╜╨┤╨╛╤А╨╜╤Л╨╣ `windows/grid/PropertyGrid.h`, `wtl_flylinkdc.h` (╤Ж╨╕╨║╨╗╨╕╤З╨╡╤Б╨║╨░╤П ╨╖╨░╨▓╨╕╤Б╨╕╨╝╨╛╤Б╤В╤М ╨╛╤В WinUtil.h), `DimEdit.h`, `client/FlyFeatures/MiniHTML.h|PropertyList.h|PropertyView.h` тАФ ╨╛╤В╨╝╨╡╤З╨╡╨╜╨╛ ╨▓ TODO.md (Phase D).

### ╨Т╨╡╨╜╨┤╨╛╤А╨╜╤Л╨╡ ╨▒╨╕╨▒╨╗╨╕╨╛╤В╨╡╨║╨╕ ╨▓ vendor-update.py: jsoncpp, maxminddb, boost, leveldb, ZenLib
- ╨б╨║╤А╨╕╨┐╤В ╤А╨░╤Б╤И╨╕╤А╨╡╨╜: ╤А╨╡╨╢╨╕╨╝ `select` (╨╝╨░╨┐╨┐╨╕╨╜╨│ `{src_rel: out_rel}`; ╤Б╤В╤А╨╛╨║╨░ тАФ ╤Д╨░╨╣╨╗-╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В ╤Б╨╛ ╤Б╨┐╨╕╤Б╨║╨╛╨╝ ╨┐╤Г╤В╨╡╨╣), ╤Е╤Г╨║ `generate` (╨║╨╛╨╝╨░╨╜╨┤╨░ ╨┐╨╡╤А╨╡╨┤ ╨▓╤Л╨▒╨╛╤А╨╛╨╝ ╤Д╨░╨╣╨╗╨╛╨▓ тАФ ╨┤╨╗╤П jsoncpp `amalgamate.py`), ╨┐╤А╨╕╨╝╨╡╨╜╨╡╨╜╨╕╨╡ ╨▓╨╜╨╡╤И╨╜╨╕╤Е unified-╨┤╨╕╤Д╨╛╨▓ `diff` ╤З╨╡╤А╨╡╨╖ `git apply -p1` ╨▓ ╨┤╨╕╤А╨╡╨║╤В╨╛╤А╨╕╨╕ ╨▓╨╡╨╜╨┤╨╛╤А╨░. ╨Ы╨╛╨║╨░╨╗╤М╨╜╤Л╨╡ ╨┐╨░╤В╤З╨╕ ╤Е╤А╨░╨╜╤П╤В╤Б╤П ╨▓ `vendor-patches/*.patch`, ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В╤Л ╨┐╨╛╨┤╨╝╨╜╨╛╨╢╨╡╤Б╤В╨▓ тАФ ╨▓ `vendor-manifests/*.txt`; ╨║╨╛╨╝╨╝╨╕╤В ╨▓╨║╨╗╤О╤З╨░╨╡╤В ╨║╨░╤В╨░╨╗╨╛╨│ ╨▓╨╡╨╜╨┤╨╛╤А╨░ + ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В + ╨┐╨░╤В╤З╨╕.
- ╨Ф╨╛╨▒╨░╨▓╨╗╨╡╨╜╤Л 5 ╨▓╨╡╨╜╨┤╨╛╤А╨╛╨▓; ╨┤╨╗╤П ╨║╨░╨╢╨┤╨╛╨│╨╛ 1:1 ╨▓╨╛╤Б╨┐╤А╨╛╨╕╨╖╨▓╨╡╨┤╨╡╨╜╨╕╨╡ ╤В╨╡╨║╤Г╤Й╨╡╨│╨╛ ╨┤╨╡╤А╨╡╨▓╨░ (upstream тЖТ select/generate тЖТ ╨┐╨░╤В╤З == ╨║╨░╤В╨░╨╗╨╛╨│ ╨▓ ╤А╨╡╨┐╨╛╨╖╨╕╤В╨╛╤А╨╕╨╕, 0 ╤А╨░╤Б╤Е╨╛╨╢╨┤╨╡╨╜╨╕╨╣):
  - jsoncpp тАФ ╨▒╨░╨╖╨░ 1.9.6, ╨░╨╝╨░╨╗╤М╨│╨░╨╝╨░╤Ж╨╕╤П `amalgamate.py`; `select` dist/jsoncpp.cppтЖТjsoncpp.cpp ╨╕ dist/json/json.hтЖТinclude/json/json.h; ╨┐╨░╤В╤З тАФ ╨┐╤А╨░╨▓╨║╨╕ FlylinkDC (╨▓╨╡╤А╤Б╨╕╨╣╨╜╨░╤П ╤Б╤В╤А╨╛╨║╨░ 1.9.7, `JSONCPP_USE_SECURE_MEMORY`, MSC-╤Б╨╛╨▓╨╝╨╡╤Б╤В╨╕╨╝╤Л╨╡ ╤И╨╕╨╝╤Л).
  - maxminddb 1.7.1 тАФ 6 ╤Д╨░╨╣╨╗╨╛╨▓; ╨┐╨░╤В╤З╨╕ (POSIX-╨╖╨░╨│╨╗╤Г╤И╨║╨░ ╨▓ data-pool.c, ╨┐╤А╨░╨│╨╝╤Л MSVC, guard `PACKAGE_VERSION` ╨▓ maxminddb.h); project-╤Д╨░╨╣╨╗╤Л `libmaxminddb.vcxproj*` ╨╛╤Б╤В╨░╤О╤В╤Б╤П ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╝╨╕.
  - boost 1.88 тАФ ╨┐╨╛╨┤╨╝╨╜╨╛╨╢╨╡╤Б╤В╨▓╨╛ `boost/` + `libs/{chrono,filesystem,iostreams,system,thread}` (╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В 6402 ╤Д╨░╨╣╨╗╨╛╨▓); ╨╡╨┤╨╕╨╜╤Б╤В╨▓╨╡╨╜╨╜╤Л╨╣ ╨┐╨░╤В╤З тАФ `boost/asio/impl/config.hpp`: `std::strtoll`тЖТ`strtoll` (+ ╨╝╨░╤А╨║╨╡╤А ╨║╨╛╨╜╤Ж╨░ ╤Б╤В╤А╨╛╨║╨╕ ╨▓ `lightweight_test_report.hpp`).
  - leveldb 1.23 тАФ ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В 100 ╤Д╨░╨╣╨╗╨╛╨▓ (upstream ╨╝╨╕╨╜╤Г╤Б ╤В╨╡╤Б╤В╤Л); 55 ╤Д╨░╨╣╨╗╨╛╨▓ ╤Б ╨┐╨░╤В╤З╨░╨╝╨╕ (`LEVELDB_VER "1.23"`, c.cc, env.h, cache.cc, env_windows.cc ╨╕ ╨┤╤А.).
  - ZenLib 0.4.41 тАФ ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В 59 ╤Д╨░╨╣╨╗╨╛╨▓ (`Source/` + History/License/ReadMe); 30 ╤Д╨░╨╣╨╗╨╛╨▓ ╤Б ╨┐╨░╤В╤З╨░╨╝╨╕ (Conf.h `ZENLIB_NO_WIN9X_SUPPORT`, CriticalSection/Thread, PreComp.h, Ztring*, int128* ╨╕ ╨┤╤А.).
- ╨Я╤А╨╛╨▓╨╡╤А╨║╨╕: ╨▓╤Б╨╡ 5 ╤Б╤Г╤Е╨╕╤Е ╨┐╤А╨╛╨│╨╛╨╜╨╛╨▓ `--dry-run` ╨┐╤А╨╛╤Е╨╛╨┤╤П╤В end-to-end (download тЖТ extract тЖТ generate тЖТ select тЖТ plan); `git apply` ╨▓╨╜╤Г╤В╤А╨╕ ╤А╨╡╨┐╨╛╨╖╨╕╤В╨╛╤А╨╕╤П ╨▓╨╛╤Б╨┐╤А╨╛╨╕╨╖╨▓╨╛╨┤╨╕╤В ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╡ ╤Д╨░╨╣╨╗╤Л ╨▒╨╡╨╖ ╤А╨░╤Б╤Е╨╛╨╢╨┤╨╡╨╜╨╕╨╣ (╤В╨╡╤Б╤В ╨▓ gitignored `build-win`). ╨Т╨╡╤А╤Б╨╕╨╕ ╨┤╨╡╤В╨╡╨║╤В╨╕╤А╤Г╤О╤В╤Б╤П ╨┐╨╛ ╨╝╨░╤А╨║╨╡╤А╨░╨╝ (json.h/configure-╨▓╨╡╤А╤Б╨╕╨╕/maxminddb.h/db.h/History.txt/version.hpp).
- ╨в╨╡╤Е╨╜╨╕╨║╨░: ╨┤╨╗╤П ╨▒╨╛╨╗╤М╤И╨╕╤Е ╤З╨╡╤А╨╡╨┤╤Г╤О╤Й╨╕╤Е╤Б╤П ╨┐╨░╤В╤З╨╡╨╣ ╨▓╤Л╨▒╤А╨░╨╜ ╨▓╨╜╨╡╤И╨╜╨╕╨╣ unified-diff ╨▓╨╝╨╡╤Б╤В╨╛ ╤Б╤В╤А╨╛╨║╨╛╨▓╤Л╤Е ╨╖╨░╨╝╨╡╨╜; ╨┐╨╛╨┤╨┤╨╡╤А╨╢╨░╨╜ ╤Б╨╕╨╜╤В╨╡╨╖ ┬л╨▒╨╡╨╖ ╨┐╨╡╤А╨╡╨▓╨╛╨┤╨░ ╤Б╤В╤А╨╛╨║╨╕ ╨▓ ╨║╨╛╨╜╤Ж╨╡ ╤Д╨░╨╣╨╗╨░┬╗ (`\ No newline at end of file`). ╨У╨╡╨╜╨╡╤А╨░╤В╨╛╤А `vendor-patches` ╨╕ ╨▓╨░╨╗╨╕╨┤╨░╤В╨╛╤А ╨┐╤А╨╕╨╝╨╡╨╜╤П╨╗╨╕╤Б╤М ╤А╨░╨╖╨╛╨▓╨╛ ╨╕╨╖ ╨▓╤А╨╡╨╝╨╡╨╜╨╜╤Л╤Е ╤Б╨║╤А╨╕╨┐╤В╨╛╨▓.

### ╨Т╨╡╨╜╨┤╨╛╤А╤Л ╨▓╤В╨╛╤А╨╛╨╣ ╨▓╨╛╨╗╨╜╤Л: bzip2, lua, unrar, libtorrent, mediainfolib, snappy, selene, openssl
- ╨Ч╨░╨▓╨╡╨┤╨╡╨╜╤Л 8 ╨▓╨╡╨╜╨┤╨╛╤А╨╛╨▓; ╨┤╨╗╤П ╨║╨░╨╢╨┤╨╛╨│╨╛ ╨┐╨╛╨┤╤В╨▓╨╡╤А╨╢╨┤╨╡╨╜╨╛ 1:1-╨▓╨╛╤Б╨┐╤А╨╛╨╕╨╖╨▓╨╡╨┤╨╡╨╜╨╕╨╡ ╤В╨╡╨║╤Г╤Й╨╡╨│╨╛ ╨┤╨╡╤А╨╡╨▓╨░ (╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В + ╨┐╨░╤В╤З == ╨║╨░╤В╨░╨╗╨╛╨│ ╨▓ ╤А╨╡╨┐╨╛╨╖╨╕╤В╨╛╤А╨╕╨╕, 0 ╤А╨░╤Б╤Е╨╛╨╢╨┤╨╡╨╜╨╕╨╣):
  - bzip2 1.0.8 (`files`, 10 ╤Д╨░╨╣╨╗╨╛╨▓; ╨┐╨░╤В╤З тАФ `nGroups`тЖТ`BZ_N_GROUPS` ╨▓ `compress.c`).
  - lua 5.4.6 (`select` ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В 59 ╤Д╨░╨╣╨╗╨╛╨▓ ╤Б ╨╝╨░╨┐╨┐╨╕╨╜╨│╨╛╨╝ `src/x x`; ╨┐╨░╤В╤З тАФ ╤Б╤В╤А╨╛╨║╨╕ `$Id:` ╨▓ `lzio.c/.h`).
  - unrar 6.23 (`select` 153 ╤Д╨░╨╣╨╗╨░; ╨┐╨░╤В╤З тАФ 1 ╤Д╨░╨╣╨╗ `UnRAR.vcxproj`). ╨Т╤Л╤П╤Б╨╜╨╡╨╜╨╛, ╤З╤В╨╛ ╤Г rarlab ╨╜╨╡╤Б╨╛╨│╨╗╨░╤Б╨╛╨▓╨░╨╜╨╜╨░╤П ╨╜╤Г╨╝╨╡╤А╨░╤Ж╨╕╤П: `unrarsrc-6.2.9.tar.gz` = 6.23 beta 1, `unrarsrc-6.2.10.tar.gz` = 6.23 final; `unrarsrc-6.2.3.tar.gz` = 6.20 beta 3 (╨╜╨╡ 6.23). ╨Т╨╡╤А╨╜╤Л╨╣ ╨░╤А╤Е╨╕╨▓ тАФ `unrarsrc-6.2.10`, ╨▓╨╡╤А╤Б╨╕╤П ╤З╨╕╤В╨░╨╡╤В╤Б╤П ╨║╨░╨║ 6.23 ╤Б ╨╛╨▒╨╡╨╕╤Е ╤Б╤В╨╛╤А╨╛╨╜.
  - libtorrent 2.1.0 (release tarball, `select` 485 ╤Д╨░╨╣╨╗╨╛╨▓; ╨┐╨░╤В╤З 196 ╤Д╨░╨╣╨╗╨╛╨▓ тАФ ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╡ ╨┐╤А╨░╨▓╨║╨╕ ╨┐╤А╨╛╨╡╨║╤В╨░, ╨╜╨░╨┐╤А. `config.hpp`, `aux_/export.hpp`, `alert.hpp`).
  - mediainfolib 25.07 (github tag v25.07, `select` 509 ╤Д╨░╨╣╨╗╨╛╨▓; ╨┐╨░╤В╤З 116 ╤Д╨░╨╣╨╗╨╛╨▓; ╨▓╨╡╤А╤Б╨╕╤П ╨╕╨╖ `History_DLL.txt`).
  - snappy 1.2.0 (`select` 9 ╤Д╨░╨╣╨╗╨╛╨▓; ╨┐╨░╤В╤З тАФ `snappy.cc`/`snappy.h`; ╨▓╨╡╤А╤Б╨╕╨╕ ╨╗╨╛╨║╨░╨╗╤М╨╜╨╛ ╨╜╨╡╤В, ╨║╨╗╤О╤З `version` ╨╛╨┐╤Г╤Й╨╡╨╜). ╨Ы╨╛╨║╨░╨╗╤М╨╜╤Л╨╡ `snappy-stubs-public-{linux,windows}.h` ╨╕ `Snappy.vcxproj` тАФ ╨┐╤А╨╛╨╡╨║╤В╨╜╤Л╨╡ ╤Д╨░╨╣╨╗╤Л (╨▓ upstream ╨╕╤Е ╨╜╨╡╤В). ╨Т ╤А╨╡╤И╨╡╨╜╨╕╨╕ `.sln` snappy ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╤Г╨╡╤В (╨╕╤Б╨┐╨╛╨╗╤М╨╖╤Г╨╡╤В╤Б╤П leveldb ╤В╨╛╨╗╤М╨║╨╛ ╨║╨░╨║ include-╨┐╤Г╤В╤М).
  - selene: ╨┐╨╕╨╜ ╨╜╨░ ╨║╨╛╨╝╨╝╨╕╤В `5cde61c6c021ad1c096b03cc41c7d2325e0ca4eb` (master; 24/26 ╤Д╨░╨╣╨╗╨╛╨▓ ╤Б╨╛╨▓╨┐╨░╨┤╨░╤О╤В, ╨┐╨░╤В╤З тАФ `Selector.h`/`State.h`).
  - openssl: ╨┐╨╕╨╜ ╨╜╨░ ╨║╨╛╨╝╨╝╨╕╤В ╨▓╨╡╤В╨║╨╕ OpenSSL_1_1_1-stable `b372b1f76450acdfed1e2301a39810146e28b02c` (`1.1.1x-dev`); `select` 953 ╤Д╨░╨╣╨╗╨░, ╨┐╨░╤В╤З 15 ╤Д╨░╨╣╨╗╨╛╨▓ (╨▓ ╨╛╤Б╨╜╨╛╨▓╨╜╨╛╨╝ ╤Б╨│╨╡╨╜╨╡╤А╨╕╤А╨╛╨▓╨░╨╜╨╜╨░╤П ╤В╨░╨▒╨╗╨╕╤Ж╨░ `crypto/ec/ecp_nistz256_table.c` ~1.25 ╨Ь╨С). ╨Я╤А╨╛╨╡╨║╤В╨╜╤Л╨╡/╤Б╨│╨╡╨╜╨╡╤А╨╕╤А╨╛╨▓╨░╨╜╨╜╤Л╨╡ ╤Д╨░╨╣╨╗╤Л тАФ ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╡-only: `build-for-windows/`, `vc17/`, `openssl_2022.vcxproj*`, `openssl_pch.*`, `crypto/buildinf.h`, `include/crypto/{bn_conf,dso_conf}.h`, `include/openssl/opensslconf.h`.
- ╨Ф╨╛╤А╨░╨▒╨╛╤В╨║╨╕ `vendor-update.py`:
  - ╨╝╨░╨╜╨╕╤Д╨╡╤Б╤В `select` ╤В╨╡╨┐╨╡╤А╤М ╨┤╨╛╨┐╤Г╤Б╨║╨░╨╡╤В ╨╛╨┐╤Ж╨╕╨╛╨╜╨░╨╗╤М╨╜╤Л╨╣ ╨▓╤В╨╛╤А╨╛╨╣ ╤Б╤В╨╛╨╗╨▒╨╡╤Ж `src_rel out_rel` (╨╛╨▒╤А╨░╤В╨╜╨╛ ╤Б╨╛╨▓╨╝╨╡╤Б╤В╨╕╨╝╨╛ ╤Б╨╛ ╤Б╨┐╨╕╤Б╨║╨╛╨╝ ╨╛╨┤╨╕╨╜╨╛╤З╨╜╤Л╤Е ╨┐╤Г╤В╨╡╨╣);
  - `read_version` ╤Б╨╛╨╡╨┤╨╕╨╜╤П╨╡╤В ╨╜╨╡╤Б╨║╨╛╨╗╤М╨║╨╛ ╨│╤А╤Г╨┐╨┐ ╤З╨╡╤А╨╡╨╖ `.` ╨╕ ╨╕╤Й╨╡╤В ╤Б `re.MULTILINE` (╨┤╨╗╤П ╨╝╨░╤А╨║╨╡╤А╨╛╨▓ ╨▓╨╕╨┤╨░ `^Version тАж`);
  - ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╨░ ╨╜╨╛╤А╨╝╨░╨╗╨╕╨╖╨░╤Ж╨╕╤П ╨┐╨╡╤А╨╡╨▓╨╛╨┤╨╛╨▓ ╤Б╤В╤А╨╛╨║ `normalize_lf()` ╤А╨░╤Б╨┐╨░╨║╨╛╨▓╨░╨╜╨╜╨╛╨│╨╛ upstream ╨▓ LF ╨┐╨╡╤А╨╡╨┤ ╨┐╨╗╨░╨╜╨╕╤А╨╛╨▓╨░╨╜╨╕╨╡╨╝/╨║╨╛╨┐╨╕╤А╨╛╨▓╨░╨╜╨╕╨╡╨╝ тАФ ╨╛╨▒╤П╨╖╨░╤В╨╡╨╗╤М╨╜╨╛ ╨┤╨╗╤П ╨▓╨╡╨╜╨┤╨╛╤А╨╛╨▓, ╨╛╤В╨┤╨░╤О╤Й╨╕╤Е CRLF (mediainfolib, snappy), ╨╕╨╜╨░╤З╨╡ ╨▒╨░╨╣╤В╨╛╨▓╨╛╨╡ ╤Б╤А╨░╨▓╨╜╨╡╨╜╨╕╨╡ ╨╕ `git apply` ╨╗╨╛╨╝╨░╤О╤В╤Б╤П;
  - ╨╕╤Б╨┐╤А╨░╨▓╨╗╨╡╨╜╨╛ ╨┐╤А╨╕╨╝╨╡╨╜╨╡╨╜╨╕╨╡ `diff`-╨┐╨░╤В╤З╨╡╨╣: `git apply` ╨╖╨░╨┐╤Г╤Б╨║╨░╨╡╤В╤Б╤П ╨╕╨╖ ╨║╨╛╤А╨╜╤П ╤А╨╡╨┐╨╛╨╖╨╕╤В╨╛╤А╨╕╤П ╤Б `--directory=<local>` ╨╕ `-c core.autocrlf=false -c core.safecrlf=false` (╨╕╨╜╨░╤З╨╡ ╨╕╨╖ ╨┐╨╛╨┤╨║╨░╤В╨░╨╗╨╛╨│╨░ ╤А╨╡╨╖╨╛╨╗╨▓╨╕╨╜╨│ ╨┐╤Г╤В╨╡╨╣ ╨╕╨┤╤С╤В ╨╛╤В ╨║╨╛╤А╨╜╤П ╤А╨╡╨┐╨╛ ╨╕ ╤Д╨░╨╣╨╗╤Л ╨╝╨╛╨╗╤З╨░ ╨┐╤А╨╛╨┐╤Г╤Б╨║╨░╤О╤В╤Б╤П).
- ╨Я╤А╨░╨▓╨╕╨╗╨╛ ╤А╨╡╨┐╨╛╨╖╨╕╤В╨╛╤А╨╕╤П: ╨║╨░╨╜╨╛╨╜╨╕╤З╨╡╤Б╨║╨╕╨╣ EOL тАФ LF (╨╕╨╜╨┤╨╡╨║╤Б ╤Е╤А╨░╨╜╨╕╤В LF ╨┐╤А╨╕ `core.autocrlf=true`). ╨Я╨╛╤Н╤В╨╛╨╝╤Г ╨╕ upstream, ╨╕ ╨╗╨╛╨║╨░╨╗╤М╨╜╨╛╨╡ ╨┤╨╡╤А╨╡╨▓╨╛ ╨┐╤А╨╕ ╨│╨╡╨╜╨╡╤А╨░╤Ж╨╕╨╕ ╨┐╨░╤В╤З╨░ ╨╜╨╛╤А╨╝╨░╨╗╨╕╨╖╤Г╤О╤В╤Б╤П ╨▓ LF (CRLFтЖТLF ╨┤╨╗╤П ╨╜╨╡-╨▒╨╕╨╜╨░╤А╨╜╤Л╤Е ╤Д╨░╨╣╨╗╨╛╨▓); ╨╕╤В╨╛╨│╨╛╨▓╤Л╨╣ ╨┐╨░╤В╤З EOL-╨╜╨╡╨╖╨░╨▓╨╕╤Б╨╕╨╝ ╨╕ ╤Б╨╛╨┤╨╡╤А╨╢╨╕╤В LF-╨║╨╛╨╜╤В╨╡╨║╤Б╤В. ╨н╤В╨╛ ╤Г╤Б╤В╤А╨░╨╜╨╕╨╗╨╛ ╨╛╤В╨║╨░╨╖ `git apply` ╨╜╨░ CRLF-╨┐╨░╤В╤З╨╡ unrar.
- ╨Ш╨┤╨╡╨╝╨┐╨╛╤В╨╡╨╜╤В╨╜╨╛╤Б╤В╤М ╨┐╤А╨╛╨▓╨╡╤А╤П╨╡╤В╤Б╤П ╤В╨░╨║: `vendor-update.py --vendor N --no-commit` тЖТ `git add N` тЖТ `git diff --cached --stat` (╨┤╨╛╨╗╨╢╨╡╨╜ ╨▒╤Л╤В╤М ╨┐╤Г╤Б╤В) тЖТ `git reset`. ╨Я╤А╨╛╨╝╨╡╨╢╤Г╤В╨╛╤З╨╜╤Л╨╣ `git status` ╨┐╨╛╨║╨░╨╖╤Л╨▓╨░╨╡╤В ╤Д╨░╨╣╨╗╤Л ╨║╨░╨║ Modified/┬лLF will be replaced by CRLF┬╗ тАФ ╤Н╤В╨╛ stat-╨░╤А╤В╨╡╤Д╨░╨║╤В `core.autocrlf=true` (╤А╨░╨▒╨╛╤З╨╕╨╣ LF ╨┐╤А╨╛╤В╨╕╨▓ ╨╛╨╢╨╕╨┤╨░╨╡╨╝╨╛╨│╨╛ CRLF), ╨▒╨╗╨╛╨▒ ╨┐╤А╨╕ `git add` ╨╜╨╡ ╨╝╨╡╨╜╤П╨╡╤В╤Б╤П. ╨Т╤Б╨╡ 8 ╨╜╨╛╨▓╤Л╤Е ╨▓╨╡╨╜╨┤╨╛╤А╨╛╨▓ (bzip2, lua, unrar, libtorrent, mediainfolib, snappy, selene, openssl) ╨┐╤А╨╛╤Е╨╛╨┤╤П╤В ╨┐╤А╨╛╨▓╨╡╤А╨║╤Г: 0 ╨╛╤И╨╕╨▒╨╛╨║ ╨┐╤А╨╕╨╝╨╡╨╜╨╡╨╜╨╕╤П ╨┐╨░╤В╤З╨░, ╨┐╤Г╤Б╤В╨╛╨╣ `diff --cached`.

### ╨д╨░╨╖╨░ D: ╨▓╤Л╨╜╨╛╤Б ╨┐╨░╨╗╨╕╤В╤А╤Л ╨▓ ╨╗╤С╨│╨║╨╕╨╣ ╨╖╨░╨│╨╛╨╗╨╛╨▓╨╛╨║ ╨╕ ╨║╨╛╨╜╤Б╨╕╤Б╤В╨╡╨╜╤В╨╜╨╛╤Б╤В╤М
- ╨Э╨╛╨▓╤Л╨╣ `windows/Colors.h`: header-only `FlyTheme::getSysColor(int)` тАФ ╤В╨╛╤З╨╜╨░╤П ╨║╨╛╨┐╨╕╤П ╨┐╨░╨╗╨╕╤В╤А╤Л ╨╕╨╖ `Colors::getSysColor`; ╨╖╨░╨▓╨╕╤Б╨╕╨╝╨╛╤Б╤В╨╕ ╤В╨╛╨╗╤М╨║╨╛ `<windows.h>` ╨╕ `../client/SettingsManager.h`. ╨а╨░╨╖╤А╤Л╨▓╨░╨╡╤В ╤Ж╨╕╨║╨╗╨╕╤З╨╡╤Б╨║╨╕╨╣ include WinUtil.h тЖР wtl_flylinkdc.h (╤Н╤В╨╛ ╨┐╨╛╨╖╨▓╨╛╨╗╤П╨╗╨╛ ╨▓╨╖╤П╤В╤М ╤Б╤Б╤Л╨╗╨║╨╕ `COLOR_HOTLIGHT` ╨▓ `wtl_flylinkdc.h:241`).
- `Colors::getSysColor` (windows/WinUtil.cpp, ~3858) ╤В╨╡╨┐╨╡╤А╤М ╨┤╨╡╨╗╨╡╨│╨╕╤А╤Г╨╡╤В ╨▓ `FlyTheme::getSysColor`.
- `wtl_flylinkdc.h:241`: ╤Ж╨▓╨╡╤В ╤Б╤Б╤Л╨╗╨╛╨║ `CFlyHyperLink` тАФ `FlyTheme::getSysColor(COLOR_HOTLIGHT)`.
- `flattabctrl.h:720`: ╤Д╨╛╨╜ ╨▓╨║╨╗╨░╨┤╨╛╨║ тАФ `CreateSolidBrush(Colors::getSysColor(COLOR_BTNFACE))` + ╨▓╨╛╤Б╤Б╤В╨░╨╜╨╛╨▓╨╗╨╡╨╜╨╕╨╡ ╨┐╤А╨╡╨╢╨╜╨╡╨╣ ╨║╨╕╤Б╤В╨╕ ╨╕ `DeleteObject`.
- `PopupDlg.h`: ╤Д╨╛╨╜ PopupWnd ╨╕╤Б╨┐╤А╨░╨▓╨╗╨╡╨╜ ╤Б `COLOR_INFOTEXT` (╤З╤С╤А╨╜╤Л╨╣, ╨▒╨░╨│) ╨╜╨░ `COLOR_INFOBK`, ╨║╨╕╤Б╤В╤М ╤В╨╡╨┐╨╡╤А╤М ╤Б╨╛╨▒╤Б╤В╨▓╨╡╨╜╨╜╨░╤П (`m_bgBrush`) ╤Б ╨╛╤З╨╕╤Б╤В╨║╨╛╨╣ ╨▓ ╨┤╨╡╤Б╤В╤А╤Г╨║╤В╨╛╤А╨╡.
- ╨Ь╤С╤А╤В╨▓╤Л╨╣/╨╜╨╡╨░╨║╤В╨╕╨▓╨╜╤Л╨╣ ╨║╨╛╨┤ ╨┐╤А╨╕╨▓╨╡╨┤╤С╨╜ ╨║ ╨┐╨░╨╗╨╕╤В╤А╨╡ ╨▒╨╡╨╖ ╨╕╨╖╨╝╨╡╨╜╨╡╨╜╨╕╤П ╨┐╨╛╨▓╨╡╨┤╨╡╨╜╨╕╤П: `windows/DimEdit.h` (╨▓╨▓╨╡╨┤╤С╨╜ include WinUtil.h; `COLOR_WINDOW`/`COLOR_BTNTEXT`), ╨▓╨╡╨╜╨┤╨╛╤А╨╜╤Л╨╣ `windows/grid/PropertyGrid.h` (`OnSettingChange`), `client/FlyFeatures/MiniHTML.h`, `PropertyList.h` (╨▓ ╤В.╤З. 2 `GetSysColorBrush(COLOR_3DFACE)` тЖТ `CBrush(...)`), `PropertyView.h`.
- ╨Ъ╨╛╨┤╨╕╤А╨╛╨▓╨║╨╕ ╨┐╤А╨╛╨▓╨╡╤А╨╡╨╜╤Л ╨▒╨░╨╣╤В-╨▒╨╡╨╖╨╛╨┐╨░╤Б╨╜╨╛: CP1251 ╤Б╨╛╤Е╤А╨░╨╜╨╡╨╜╨░ (non-ASCII ╨▒╨░╨╣╤В╤Л ╨▒╨╡╨╖ ╨╕╨╖╨╝╨╡╨╜╨╡╨╜╨╕╨╣), U+FFFD ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╤Г╨╡╤В, diff ╤Б╨╛╨┤╨╡╤А╨╢╨╕╤В ╤В╨╛╨╗╤М╨║╨╛ ╤Ж╨╡╨╗╨╡╨▓╤Л╨╡ ╨┐╤А╨░╨▓╨║╨╕.

## 2026-10-11
### Release|x64 warning-clean ╨╕ ╤З╨╕╤Б╤В╤Л╨╡ ╨║╨╛╨╝╨┐╨╕╨╗╤П╤В╨╛╤А╨╜╤Л╨╡ ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╤П Debug|x64
- Release|x64 ╤Б╨╛╨▒╤А╨░╨╜ ╨╕╨╖ FlylinkDC_2022.sln: 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣ ╨╕ 0 ╨╛╤И╨╕╨▒╨╛╨║; EXE ╨╗╨╕╨╜╨║╤Г╨╡╤В╤Б╤П, ╨╕╨╝╨┐╨╛╤А╤В╤Л тАФ ╤В╨╛╨╗╤М╨║╨╛ ╤Б╨╕╤Б╤В╨╡╨╝╨╜╤Л╨╡ DLL Windows, ╨┤╤Л╨╝╨╛╨▓╨╛╨╣ ╨╖╨░╨┐╤Г╤Б╨║ ╨╜╨░ Windows ╤Г╤Б╨┐╨╡╤И╨╡╨╜ (╨┐╤А╨╛╤Ж╨╡╤Б╤Б ╤Б╤В╨░╤А╤В╤Г╨╡╤В ╨╕ ╨╢╨╕╨▓╤С╤В).
- Debug|x64: 0 ╨╛╤И╨╕╨▒╨╛╨║ ╨╕ 0 ╨║╨╛╨╝╨┐╨╕╨╗╤П╤В╨╛╤А╨╜╤Л╤Е ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣ C4xxx; ╨╛╤Б╤В╨░╤О╤В╤Б╤П ╤В╨╛╨╗╤М╨║╨╛ ╤Б╤В╨░╤В╨╕╤З╨╡╤Б╨║╨╕╨╡ C26xx ╨╛╤В /analyze, ╨▓╨║╨╗╤О╤З╤С╨╜╨╜╨╛╨│╨╛ ╨▓ ╤Н╤В╨╛╨╣ ╨║╨╛╨╜╤Д╨╕╨│╤Г╤А╨░╤Ж╨╕╨╕.
- C2668 (╨┤╨▓╤Г╤Б╨╝╤Л╤Б╨╗╨╡╨╜╨╜╤Л╨╣ SET_SETTING): windows/TreePropertySheet.cpp тАФ `(INT_PTR)next` ╨╖╨░╨╝╨╡╨╜╨╡╨╜╨╛ ╨╜╨░ `static_cast<int>(ctrlTree.GetItemData(next))`.
- C4456 (╨╖╨░╤В╨╡╨╜╨╡╨╜╨╕╨╡ ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╤Е): ╨╝╨░╨║╤А╨╛╤Б╤Л ╨▒╨╗╨╛╨║╨╕╤А╨╛╨▓╨╛╨║ ╨▒╨╛╨╗╤М╤И╨╡ ╨╜╨╡ ╨┐╨╡╤А╨╡╨╕╤Б╨┐╨╛╨╗╤М╨╖╤Г╤О╤В ╨╕╨╝╤П `l_lock`; ╨▓ client/CFlyThread.h ╨╕ client/webrtc/.../rw_lock_wrapper.h ╨╕╨╝╨╡╨╜╨░ guard-╨┐╨╡╤А╨╡╨╝╨╡╨╜╨╜╤Л╤Е ╤Б╨┤╨╡╨╗╨░╨╜╤Л ╤Г╨╜╨╕╨║╨░╨╗╤М╨╜╤Л╨╝╨╕ ╤З╨╡╤А╨╡╨╖ `FLY_LOCK_CONCAT(l_fly_lock_, __COUNTER__)`.
- C4189 (╨┐╨╡╤А╨╡╨╝╨╡╨╜╨╜╤Л╨╡, ╨╜╤Г╨╢╨╜╤Л╨╡ ╤В╨╛╨╗╤М╨║╨╛ ╨▓ dcassert, ╨┐╤Г╤Б╤В╨╛╨╝ ╨▓ Release): ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╤Л `(void)var;` (File.cpp, HashManager.cpp, GdiOle/GDIImage.cpp, flyServer.cpp, DownloadManager.cpp, ConnectionManager.cpp, windows/flattabctrl.h, EmoticonsDlg.cpp, HIconWrapper.cpp, FlyFeatures/AutoUpdate.cpp, Util.cpp ╨╕ ╨┤╤А.).
- ╨Я╤А╨╛╤З╨╕╨╡ ╨║╨╛╨╝╨┐╨╕╨╗╤П╤В╨╛╤А╨╜╤Л╨╡ ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╤П: C4267/C4244/C4311 тАФ ╤П╨▓╨╜╤Л╨╡ static_cast (AdcHub.cpp, HashManager.cpp, SearchManager.cpp, ShareManager.cpp, AutoUpdate.cpp); C4702 тАФ ╤Г╨┤╨░╨╗╤С╨╜ ╨╜╨╡╨┤╨╛╤Б╤В╨╕╨╢╨╕╨╝╤Л╨╣ ╨║╨╛╨┤ (flyServer.cpp:getMediaInfo, flattabctrl.h::setColor); C4541 (typeid ╨┐╤А╨╕ /GR-) тАФ ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╣ `#pragma warning(disable:4541)` ╨▓ DownloadManager.cpp (Debug-only ╨┤╨╕╨░╨│╨╜╨╛╤Б╤В╨╕╨║╨░); C4066 тАФ ╨╝╨╜╨╛╨│╨╛╨▒╨░╨╣╤В╨╛╨▓╤Л╨╣ ╤Б╨╕╨╝╨▓╨╛╨╗╤М╨╜╤Л╨╣ ╨╗╨╕╤В╨╡╤А╨░╨╗ ╨╖╨░╨╝╨╡╨╜╤С╨╜ ╨╜╨░ `_T('\x2026')`.
- ╨Т╨╛╤Б╤Б╤В╨░╨╜╨╛╨▓╨╗╨╡╨╜╨░ ╨║╨╛╨┤╨╕╤А╨╛╨▓╨║╨░ ╨╕╤Б╤Е╨╛╨┤╨╜╨╕╨║╨╛╨▓ CP1251: ╤А╤Г╤Б╤Б╨║╨╕╨╡ ╨║╨╛╨╝╨╝╨╡╨╜╤В╨░╤А╨╕╨╕, ╤А╨░╨╜╨╡╨╡ ╨╖╨░╨╝╨╡╨╜╤С╨╜╨╜╤Л╨╡ ╨╜╨░ U+FFFD ╨┐╤А╨╕ ╨┐╨╡╤А╨╡╤Б╨╛╤Е╤А╨░╨╜╨╡╨╜╨╕╨╕ ╨▓ UTF-8, ╨▓╨╛╨╖╨▓╤А╨░╤Й╨╡╨╜╤Л ╨╕╨╖ git, ╤Ж╨╡╨╗╨╡╨▓╤Л╨╡ ╨┐╤А╨░╨▓╨║╨╕ ╨┐╤А╨╕╨╝╨╡╨╜╨╡╨╜╤Л ╨╖╨░╨╜╨╛╨▓╨╛ ╨▒╨╡╨╖ ╨┐╨╛╤В╨╡╤А╨╕ ╨║╨╛╨┤╨╕╤А╨╛╨▓╨║╨╕ (╨┐╤А╨╛╨▓╨╡╤А╨╡╨╜╨╛: U+FFFD ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╤Г╨╡╤В, diff ╤Б╨╛╨┤╨╡╤А╨╢╨╕╤В ╤В╨╛╨╗╤М╨║╨╛ ╤Ж╨╡╨╗╨╡╨▓╤Л╨╡ ╨╕╨╖╨╝╨╡╨╜╨╡╨╜╨╕╤П).
### ╨Ю╨│╤А╨░╨╜╨╕╤З╨╡╨╜╨╕╨╡ ╨░╨╜╨░╨╗╨╕╨╖╨░ ╤Б╨╛╨▒╤Б╤В╨▓╨╡╨╜╨╜╤Л╨╝ ╨║╨╛╨┤╨╛╨╝ ╨╕ ╨╕╤Б╨┐╤А╨░╨▓╨╗╨╡╨╜╨╕╨╡ ╤А╨╡╨░╨╗╤М╨╜╤Л╤Е ╨┤╨╡╤Д╨╡╨║╤В╨╛╨▓ /analyze
- ╨б╤В╨░╤В╨╕╤З╨╡╤Б╨║╨╕╨╣ ╨░╨╜╨░╨╗╨╕╨╖ (Debug|x64) ╨╛╨│╤А╨░╨╜╨╕╤З╨╡╨╜ ╤Б╨╛╨▒╤Б╤В╨▓╨╡╨╜╨╜╤Л╨╝ ╨║╨╛╨┤╨╛╨╝: ╨▓ flylinkdc_2022.vcxproj ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╤Л `ExternalIncludePath` (wtl, boost, openssl, zlib-ng, bzip2, leveldb, libtorrent, selene, lua, jsoncpp, mediainfolib, zenlib, maxminddb, client/webrtc) ╨╕ `<DisableAnalyzeExternal>true</DisableAnalyzeExternal>` (Debug|x64); ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╤П ╨░╨╜╨░╨╗╨╕╨╖╨░╤В╨╛╤А╨░ ╨┐╨╛ ╤Б╤В╨╛╤А╨╛╨╜╨╜╨╕╨╝ ╨╖╨░╨│╨╛╨╗╨╛╨▓╨║╨░╨╝ (╨▒╤Л╨╗╨╛ ~13500: wtl/boost/openssl/libtorrent/leveldb/jsoncpp) ╨┐╨╛╨╗╨╜╨╛╤Б╤В╤М╤О ╨╕╤Б╤З╨╡╨╖╨╗╨╕, ╨╛╤Б╤В╨░╨╗╨╕╤Б╤М ╤В╨╛╨╗╤М╨║╨╛ ╨┐╨╛ ╤Б╨▓╨╛╨╡╨╝╤Г ╨║╨╛╨┤╤Г.
- C6001 (╨╕╤Б╨┐╨╛╨╗╤М╨╖╨╛╨▓╨░╨╜╨╕╨╡ ╨╜╨╡╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨╕╤А╨╛╨▓╨░╨╜╨╜╤Л╤Е lLow/lHigh ╨┐╨╛╤Б╨╗╨╡ EM_GETSEL): client/FlyFeatures/PropertyItemEditors.h тАФ ╨╛╨▒╤К╤П╨▓╨╗╨╡╨╜╨╕╨╡ ╨┐╨╡╤А╨╡╨╜╨╡╤Б╨╡╨╜╨╛ ╨┤╨╛ switch ╤Б ╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨░╤Ж╨╕╨╡╨╣ `int lLow = 0, lHigh = 0;`.
- C6385 (╤З╤В╨╡╨╜╨╕╨╡ ╨╖╨░ ╨│╤А╨░╨╜╨╕╤Ж╨╡╨╣ `dDepths[5]` ╨▓ CBarShader::BuildModifiers): windows/BarShader.cpp тАФ ╨▓╤Л╤З╨╕╤Б╨╗╨╡╨╜╨╜╤Л╨╣ ╨╕╨╜╨┤╨╡╨║╤Б ╤Г╤А╨╛╨▓╨╜╤П ╨╖╨░╨╢╨░╤В ╨▓ ╨┤╨╕╨░╨┐╨░╨╖╨╛╨╜ [1..5] ╨┐╨╡╤А╨╡╨┤ ╨╛╨▒╤А╨░╤Й╨╡╨╜╨╕╨╡╨╝ ╨║ ╨╝╨░╤Б╤Б╨╕╨▓╤Г.
- C6308/C28182 (╤Г╤В╨╡╤З╨║╨░ ╨╕ ╤А╨░╨╖╤Л╨╝╨╡╨╜╨╛╨▓╨░╨╜╨╕╨╡ ╨┐╤А╨╕ realloc ╨▓ CShellContextMenu::SetPath): windows/ShellContextMenu.cpp тАФ ╤А╨╡╨╖╤Г╨╗╤М╤В╨░╤В realloc ╤Б╨╛╤Е╤А╨░╨╜╤П╨╡╤В╤Б╤П ╨▓╨╛ ╨▓╤А╨╡╨╝╨╡╨╜╨╜╤Г╤О ╨┐╨╡╤А╨╡╨╝╨╡╨╜╨╜╤Г╤О ╤Б ╨┐╤А╨╛╨▓╨╡╤А╨║╨╛╨╣, ╤А╨╡╨╖╤Г╨╗╤М╤В╨░╤В calloc ╤В╨░╨║╨╢╨╡ ╨┐╤А╨╛╨▓╨╡╤А╤П╨╡╤В╤Б╤П; ╨┐╤А╨╕ ╨╛╤И╨╕╨▒╨║╨╡ ╨║╨╛╤А╤А╨╡╨║╤В╨╜╨╛ ╨╛╤Б╨▓╨╛╨▒╨╛╨╢╨┤╨░╤О╤В╤Б╤П pidl ╨╕ COM-╨╕╨╜╤В╨╡╤А╤Д╨╡╨╣╤Б╤Л.
- C6387 (LoadLibrary ╨╝╨╛╨│ ╨▓╨╡╤А╨╜╤Г╤В╤М 0, ╨┤╨░╨╗╨╡╨╡ GetProcAddress): windows/ShellContextMenu.cpp, PopupManager.cpp, TreePropertySheet.cpp, WinUtil.cpp (LockWorkStation) тАФ ╨┤╨╡╤Б╨║╤А╨╕╨┐╤В╨╛╤А ╨╝╨╛╨┤╤Г╨╗╤П ╨┐╤А╨╛╨▓╨╡╤А╤П╨╡╤В╤Б╤П ╨┐╨╡╤А╨╡╨┤ GetProcAddress.
- C6387 ╨▓ windows/WinUtil.cpp: ╨┐╤А╨╛╨▓╨╡╤А╨║╨░ ╤А╨╡╨╖╤Г╨╗╤М╤В╨░╤В╨░ GlobalLock ╨┐╨╡╤А╨╡╨┤ wcscpy; ╨┐╤А╨╛╨▓╨╡╤А╨║╨░ fi.hIcon ╨┐╨╡╤А╨╡╨┤ DestroyIcon.
- C6053 (╨▓╨╛╨╖╨╝╨╛╨╢╨╜╨╛╨╡ ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╨╕╨╡ ╨╜╤Г╨╗╤М-╤В╨╡╤А╨╝╨╕╨╜╨░╤В╨╛╤А╨░ ╤Г _snprintf): client/Util.h (17 ╨╝╨╡╤Б╤В), client/CFlyMediaInfo.h, windows/HTMLColors.h тАФ ╨┐╨╡╤А╨╡╤Е╨╛╨┤ ╨╜╨░ ╨▒╨╡╨╖╨╛╨┐╨░╤Б╨╜╤Л╨╡ `_snprintf_s`/`_snwprintf_s` ╤Б `_TRUNCATE`.
- C6386 ╨▓ windows/PropertiesDlg.cpp: ╤З╨╕╤Б╨╗╨╛ ╤Б╤В╤А╨░╨╜╨╕╤Ж g_numPages ╤Б╨┤╨╡╨╗╨░╨╜╨╛ ╤Г╤Б╨╗╨╛╨▓╨╜╤Л╨╝ (37/38) ╨▓ ╤Б╨╛╨╛╤В╨▓╨╡╤В╤Б╤В╨▓╨╕╨╕ ╤Б `SSA_INCLUDE_FILE_SHARE_PAGE`, ╤Г╤Б╤В╤А╨░╨╜╤С╨╜ ╨╗╨░╤В╨╡╨╜╤В╨╜╤Л╨╣ ╨▓╤Л╤Е╨╛╨┤ ╨╖╨░ ╨│╤А╨░╨╜╨╕╤Ж╤Г ╨╝╨░╤Б╤Б╨╕╨▓╨░; ╨╛╤Б╤В╨░╨▓╤И╨╡╨╡╤Б╤П ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╡ ╨░╨╜╨░╨╗╨╕╨╖╨░╤В╨╛╤А╨░ ╨┤╨╗╤П `pages[n++]` тАФ ╨╗╨╛╨╢╨╜╨╛╨╡ (╤Н╨▓╤А╨╕╤Б╤В╨╕╨║╨░ ╨▓╤Б╨╡╨│╨┤╨░ ╤Б╨╛╨╛╨▒╤Й╨░╨╡╤В ╨┐╨╡╤А╨╡╨┐╨╛╨╗╨╜╨╡╨╜╨╕╨╡ ╨╜╨░ ╨╛╨┤╨╕╨╜ ╤Н╨╗╨╡╨╝╨╡╨╜╤В ╨╜╨╡╨╖╨░╨▓╨╕╤Б╨╕╨╝╨╛ ╨╛╤В ╤А╨░╨╖╨╝╨╡╤А╨░ ╨╝╨░╤Б╤Б╨╕╨▓╨░).
- ╨Э╨╡ ╤В╤А╨╛╨╜╤Г╤В╤Л (╨╗╨╛╨╢╨╜╤Л╨╡/╨▒╨╡╨╖╨▓╤А╨╡╨┤╨╜╤Л╨╡): C6387 ╨┤╨╗╤П ATL `_U_STRINGorID` ╨▓ ╤Б╤В╤А╨░╨╜╨╕╤Ж╨░╤Е ╨╜╨░╤Б╤В╤А╨╛╨╡╨║, C6387 ╨▓ ChatCtrl.cpp (GetWindowContext ╤Б NULL) ╨╕ MainFrm.cpp (SetMenu/MapWindowPoints), C6011 ╨▓ QueueFrame.cpp:1394 (`ii` ╨┐╤А╨╛╨▓╨╡╤А╨╡╨╜ ╨▓╤Л╤И╨╡).
- ╨Ъ╨╛╨╜╤В╤А╨╛╨╗╤М╨╜╨░╤П ╤Б╨▒╨╛╤А╨║╨░ ╨┐╨╛╤Б╨╗╨╡ ╨┐╤А╨░╨▓╨╛╨║: Release|x64 тАФ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║; Debug|x64 тАФ 0 ╨║╨╛╨╝╨┐╨╕╨╗╤П╤В╨╛╤А╨╜╤Л╤Е C4xxx/0 ╨╛╤И╨╕╨▒╨╛╨║; ╨┤╤Л╨╝╨╛╨▓╨╛╨╣ ╨╖╨░╨┐╤Г╤Б╨║ Release EXE ╤Г╤Б╨┐╨╡╤И╨╡╨╜.
### ╨б╨╜╨╕╨╢╨╡╨╜╨╕╨╡ ╤И╤Г╨╝╨░ ╤Б╤В╨░╤В╨╕╤З╨╡╤Б╨║╨╛╨│╨╛ ╨░╨╜╨░╨╗╨╕╨╖╨░╤В╨╛╤А╨░: 14456 тЖТ 98 ╨╕ ╨╕╤Б╨┐╤А╨░╨▓╨╗╨╡╨╜╨╕╨╡ ╤А╨╡╨░╨╗╤М╨╜╤Л╤Е ╨┤╨╡╤Д╨╡╨║╤В╨╛╨▓
- `CodeAnalysisRuleSet` ╨┐╨╡╤А╨╡╨║╨╗╤О╤З╤С╨╜ ╤Б `AllRules.ruleset` (╤Б `<IncludeAll>`) ╨╜╨░ `NativeRecommendedRules.ruleset` ╨┤╨╗╤П Debug|x64 ╨╕ Release|x64 ╨▓ flylinkdc_2022.vcxproj: ╤Г╤Б╤В╤А╨░╨╜╤С╨╜ ╨╝╨░╤Б╤Б╨╛╨▓╤Л╨╣ ╤Б╤В╨╕╨╗╨╡╨▓╨╛╨╣ ╤И╤Г╨╝ (C26440/26446/26447/26481/26482/26485/26493/26496 ╨╕ ╤В.╨┐.), ╨╜╨░╨▒╨╛╤А ╨╛╤Б╤В╨░╨▓╨╗╨╡╨╜╨╜╤Л╤Е ╨┐╤А╨░╨▓╨╕╨╗ тАФ NativeMinimumRules ╨┐╨╗╤О╤Б ╨║╤Г╤А╨╕╤А╨╛╨▓╨░╨╜╨╜╤Л╨╡ C6031/C6287/C26437/C26439/C26478/C26819 ╨╕ ╨┤╤А. ╨з╨╕╤Б╨╗╨╛ ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣ ╨░╨╜╨░╨╗╨╕╨╖╨░ ╨▓ Debug|x64 ╤Б╨╜╨╕╨╢╨╡╨╜╨╛ ╤Б ~14456 ╨┤╨╛ 273.
- C6287 (╨╕╨╖╨▒╤Л╤В╨╛╤З╨╜╨╛╨╡ ╤Б╤А╨░╨▓╨╜╨╡╨╜╨╕╨╡ ╤Б ╨║╨╛╨╜╤Б╤В╨░╨╜╤В╨╛╨╣): windows/HubFrame.cpp:2398 тАФ ╤Г╨┤╨░╨╗╨╡╨╜╨╛ `|| wp.showCmd == SW_MAXIMIZE` (╨┤╤Г╨▒╨╗╨╕╨║╨░╤В SW_SHOWMAXIMIZED, ╨╛╨▒╨╡ ╨║╨╛╨╜╤Б╤В╨░╨╜╤В╤Л ╤А╨░╨▓╨╜╤Л 3).
- C6031 (╨┐╤А╨╛╨╕╨│╨╜╨╛╤А╨╕╤А╨╛╨▓╨░╨╜╨╜╨╛╨╡ ╨▓╨╛╨╖╨▓╤А╨░╤Й╨░╨╡╨╝╨╛╨╡ ╨╖╨╜╨░╤З╨╡╨╜╨╕╨╡): ╤П╨▓╨╜╤Л╨╡ ╨┐╤А╨╕╨▓╨╡╨┤╨╡╨╜╨╕╤П `(void)` ╨▓ 7 ╨╝╨╡╤Б╤В╨░╤Е тАФ windows/ChatCtrl.cpp (StgCreateDocfileOnILockBytes), FolderTree.cpp (SHGetDesktopFolder, WNetCloseEnum), MainFrm.cpp (CoInitialize), Players.cpp (CoInitialize ├Ч2), ShellContextMenu.cpp (SHGetDesktopFolder).
- C6255 (`_alloca` ╨╝╨╛╨╢╨╡╤В ╨┐╨╡╤А╨╡╨┐╨╛╨╗╨╜╨╕╤В╤М ╤Б╤В╨╡╨║): ╨┐╨╛╨┤╨░╨▓╨╗╨╡╨╜╨╛ ╨╗╨╛╨║╨░╨╗╤М╨╜╨╛ ╨▓ client/FlyFeatures/GradientLabel.h, PropertyItemEditors.h, PropertyItemImpl.h ╤З╨╡╤А╨╡╨╖ `#pragma warning(push/pop)`.
- C26495 (╨╜╨╡╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨╕╤А╨╛╨▓╨░╨╜╨╜╤Л╨╡ ╤З╨╗╨╡╨╜╤Л): 71 ╨┐╤А╨░╨▓╨║╨░ ╨▓ 15 ╤Д╨░╨╣╨╗╨░╤Е тАФ ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╤Л NSDMI (client/ClientManager.h, CFlylinkDBManager.h, TigerHash.h, FlyFeatures/CProgressDlg.h, PropertyItemEditors.h; windows/UserlistColours.h, EmoticonsDlg.h, BarShader.h, OperaColorsPage.h, PropPageTextStyles.h, ChatCtrl.h, SearchFrm.h, MainFrm.h, FinishedFrameBase.h).
- C26819 (╨╜╨╡╨░╨╜╨╜╨╛╤В╨╕╤А╨╛╨▓╨░╨╜╨╜╤Л╨╣ fallthrough): 8 ╨╝╨╡╤Б╤В ╨┐╨╛╨╝╨╡╤З╨╡╨╜╤Л `[[fallthrough]];` (C++17) тАФ client/FlyFeatures/PropertyItemEditors.h, windows/BaseChatFrame.cpp, QueueFrame.cpp ├Ч2, ShellContextMenu.cpp, WaitingUsersFrame.cpp, TransferView.cpp ├Ч2; ╨╜╨░╨╝╨╡╤А╨╡╨╜╨╜╤Л╨╡ ╨┐╨╡╤А╨╡╤Е╨╛╨┤╤Л ╤Б╨╛╤Е╤А╨░╨╜╨╡╨╜╤Л.
- C26478 (std::move ╨╛╤В ╨║╨╛╨╜╤Б╤В╨░╨╜╤В╤Л) тАФ 86 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣ ╤Г╤Б╤В╤А╨░╨╜╨╡╨╜╤Л: ╨▓ ╨╝╨░╨║╤А╨╛╤Б╨╡ GETSET (client/BaseUtil.h) ╤Г╨▒╤А╨░╨╜ no-op `std::move` (ParameterType ╨┤╨╗╤П ╨║╨╗╨░╤Б╤Б╨╛╨▓╤Л╤Е ╤В╨╕╨┐╨╛╨▓ ╨▓╤Б╨╡╨│╨┤╨░ `const T&`), ╨░ ╤В╨░╨║╨╢╨╡ ╨▓ client/CFlySearchItemTTH.h ╨┤╨╗╤П ╨┐╨░╤А╨░╨╝╨╡╤В╤А╨╛╨▓-╨║╨╛╨╜╤Б╤В╨░╨╜╤В. ╨Я╨╛╨▓╨╡╨┤╨╡╨╜╨╕╨╡ ╨╜╨╡ ╨╕╨╖╨╝╨╡╨╜╨╕╨╗╨╛╤Б╤М (╨┐╨╡╤А╨╡╨╝╨╡╤Й╨╡╨╜╨╕╨╡ ╨╛╤В const ╨╕ ╤В╨░╨║ ╨▒╤Л╨╗╨╛ ╨║╨╛╨┐╨╕╤А╨╛╨▓╨░╨╜╨╕╨╡╨╝).
- C26439: ╨┐╨╡╤А╨╡╨╝╨╡╤Й╨░╤О╤Й╨╕╨╣ ╨║╨╛╨╜╤Б╤В╤А╤Г╨║╤В╨╛╤А CFlySearchItemTTH ╨╛╨▒╤К╤П╨▓╨╗╨╡╨╜ `noexcept`.
- ╨Ш╤В╨╛╨│╨╛╨▓╨░╤П ╨║╨╛╨╜╤В╤А╨╛╨╗╤М╨╜╨░╤П ╤Б╨▒╨╛╤А╨║╨░: Debug|x64 тАФ 98 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║ (╨╛╤Б╤В╨░╨╗╨╛╤Б╤М: C6387 42 тАФ ╨╗╨╛╨╢╨╜╤Л╨╡ ╤Б╤А╨░╨▒╨░╤В╤Л╨▓╨░╨╜╨╕╤П ATL/COM; C26495 28 тАФ `m_bMsgHandled` ╨╕╨╖ ╨╝╨░╨║╤А╨╛╤Б╨░ WTL DECLARE_MSG_MAP; C28251 18 тАФ ╨░╨╜╨╜╨╛╤В╨░╤Ж╨╕╨╕ ╤Б╨╕╤Б╤В╨╡╨╝╨╜╤Л╤Е/╤Б╤В╨╛╤А╨╛╨╜╨╜╨╕╤Е ╨╖╨░╨│╨╛╨╗╨╛╨▓╨║╨╛╨▓; C28159 7 тАФ ╤Б╨╛╨▓╨╡╤В╤Л ╨╖╨░╨╝╨╡╨╜╨╕╤В╤М GetTickCount/ExitWindowsEx; C6011/C26437/C6386 ╨┐╨╛ 1 тАФ ╨╗╨╛╨╢╨╜╤Л╨╡/╨╜╨░╨╝╨╡╤А╨╡╨╜╨╜╤Л╨╡); Release|x64 тАФ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║.
### ╨Р╨╜╨░╨╗╨╕╨╖ /analyze ╨┤╨╛╨▓╨╡╨┤╤С╨╜ ╨┤╨╛ ╨╜╤Г╨╗╤П: 98 тЖТ 0, ╨╗╨╛╨╢╨╜╤Л╨╡ ╤Б╤А╨░╨▒╨░╤В╤Л╨▓╨░╨╜╨╕╤П ╤Г╤Б╤В╤А╨░╨╜╨╡╨╜╤Л ╨▓ ╨║╨╛╤А╨╜╨╡
- WTL (╨▓╨╡╨╜╨┤╨╛╤А╨╜╤Л╨╣ ╨║╨╛╨┤ ╨▓ wtl/): `BOOL m_bMsgHandled` ╨▓ ╨╝╨░╨║╤А╨╛╤Б╨╡ `BEGIN_MSG_MAP_EX` (wtl/atlcrack.h) ╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨╕╤А╨╛╨▓╨░╨╜ ╨╖╨╜╨░╤З╨╡╨╜╨╕╨╡╨╝ `FALSE` тАФ ╤Г╤Б╤В╤А╨░╨╜╨╡╨╜╤Л 28 C26495 ┬л╨╜╨╡╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨╕╤А╨╛╨▓╨░╨╜╨╜╤Л╨╣ ╤З╨╗╨╡╨╜┬╗ (╤А╨╡╨░╨╗╤М╨╜╨░╤П ╨╛╤И╨╕╨▒╨║╨░: ╤З╤В╨╡╨╜╨╕╨╡ ╨╜╨╡╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨╕╤А╨╛╨▓╨░╨╜╨╜╨╛╨│╨╛ ╤Д╨╗╨░╨│╨░ ╨▓ ╨╛╨▒╤А╨░╨▒╨╛╤В╤З╨╕╨║╨░╤Е ╤Б╨╛╨╛╨▒╤Й╨╡╨╜╨╕╨╣).
- WTL (╨▓╨╡╨╜╨┤╨╛╤А╨╜╤Л╨╣ ╨║╨╛╨┤ ╨▓ wtl/atldlgs.h): default-╨░╤А╨│╤Г╨╝╨╡╨╜╤В `ATL::_U_STRINGorID title` ╤Г `CPropertyPageImpl` ╨╕ `CPropertyPage` ╨╖╨░╨╝╨╡╨╜╤С╨╜ ╤Б `(LPCTSTR)NULL` ╨╜╨░ `0U` тАФ ╤Г╤Б╤В╤А╨░╨╜╨╡╨╜╤Л 37 ╨╗╨╛╨╢╨╜╤Л╤Е C6387 (╨╜╤Г╨╗╤М ╨▓ ╨░╨┤╤А╨╡╤Б╨╛╨▓╨░╨╜╨╜╤Л╨╣ `_In_z_` LPCTSTR-╨┐╨╡╤А╨╡╨│╤А╤Г╨╖╨╡ `_U_STRINGorID`). ╨Я╨╛╨▓╨╡╨┤╨╡╨╜╨╕╨╡ ╨╕╨┤╨╡╨╜╤В╨╕╤З╨╜╨╛ (`MAKEINTRESOURCE(0) == NULL`), ╤В╨░╨║ ╨╢╨╡ ╨┐╨╛╤Б╤В╤Г╨┐╨░╨╡╤В ╨╕ ╤Б╨░╨╝ WTL ╨▓ ╨░╨╜╨░╨╗╨╛╨│╨╕╤З╨╜╤Л╤Е ╨╝╨╡╤Б╤В╨░╤Е (Menu/ClassName).
- ╨Ю╤Б╤В╨░╨▓╤И╨╕╨╡╤Б╤П ╨╗╨╛╨╢╨╜╤Л╨╡/╨╜╨░╨╝╨╡╤А╨╡╨╜╨╜╤Л╨╡ ╤Б╤А╨░╨▒╨░╤В╤Л╨▓╨░╨╜╨╕╤П ╨┐╨╛╨┤╨░╨▓╨╗╨╡╨╜╤Л ╤В╨╛╤З╨╡╤З╨╜╨╛: C6387 ╨▓ windows/ChatCtrl.cpp (`GetWindowContext` ╤Б NULL тАФ `#pragma warning(push/disable/pop)`) ╨╕ windows/MainFrm.cpp (SetMenu/MapWindowPoints тАФ `suppress`), C6011 ╨▓ windows/QueueFrame.cpp (`ii` ╨┐╤А╨╛╨▓╨╡╤А╨╡╨╜ ╨▓╤Л╤И╨╡), C6386 ╨▓ windows/PropertiesDlg.cpp (╤Н╨▓╤А╨╕╤Б╤В╨╕╨║╨░ ╨┐╨╡╤А╨╡╨┐╨╛╨╗╨╜╨╡╨╜╨╕╤П ╨╜╨░ ╨╛╨┤╨╕╨╜ ╤Н╨╗╨╡╨╝╨╡╨╜╤В), C26437 ╨▓ windows/PropPageTextStyles.cpp (╨╜╨░╨╝╨╡╤А╨╡╨╜╨╜╤Л╨╣ ╤Б╤А╨╡╨╖ `TextStyleSettings` тЖТ `CHARFORMAT2`, ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜ ╤П╨▓╨╜╤Л╨╣ `static_cast` ╨║ ╨▒╨░╨╖╨╛╨▓╨╛╨╣ ╤Б╤Б╤Л╨╗╨║╨╡).
- ╨Ф╨╛╨▒╨░╨▓╨╗╨╡╨╜ ╤Б╨╛╨▒╤Б╤В╨▓╨╡╨╜╨╜╤Л╨╣ ╨╜╨░╨▒╨╛╤А ╨┐╤А╨░╨▓╨╕╨╗ flylinkdc.ruleset: ╨▓╨║╨╗╤О╤З╨░╨╡╤В `NativeRecommendedRules` ╨╕ ╨╛╤В╨║╨╗╤О╤З╨░╨╡╤В ╤В╨╛╨╗╤М╨║╨╛ C28159 (╤Б╨╛╨▓╨╡╤В╤Л ╨╖╨░╨╝╨╡╨╜╨╕╤В╤М GetTickCount/ExitWindowsEx; ╨┤╨╡╨╗╤М╤В╤Л GetTickCount ╨║╨╛╤А╤А╨╡╨║╤В╨╜╤Л ╨┐╨╛ ╨╝╨╛╨┤╤Г╨╗╤О 2^32) ╨╕ C28251 (╨╜╨╡╤Б╨╛╨│╨╗╨░╤Б╨╛╨▓╨░╨╜╨╜╨╛╤Б╤В╤М SAL-╨░╨╜╨╜╨╛╤В╨░╤Ж╨╕╨╣ ╤Б╨╕╤Б╤В╨╡╨╝╨╜╤Л╤Е/MIDL-╨╖╨░╨│╨╛╨╗╨╛╨▓╨║╨╛╨▓ wmp.h/iTunesCOMInterface.h ╨╕ `_tWinMain`). `CodeAnalysisRuleSet` ╨▓ flylinkdc_2022.vcxproj ╨┐╨╡╤А╨╡╨▓╨╡╨┤╤С╨╜ ╨╜╨░ ╨╜╨╡╨│╨╛ (Debug|x64 ╨╕ Release|x64).
- ╨Ш╤В╨╛╨│╨╛╨▓╨░╤П ╨║╨╛╨╜╤В╤А╨╛╨╗╤М╨╜╨░╤П ╤Б╨▒╨╛╤А╨║╨░: Debug|x64 тАФ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║ ╨┐╤А╨╕ ╨▓╨║╨╗╤О╤З╤С╨╜╨╜╨╛╨╝ /analyze (╨┐╨╛╨┤╤В╨▓╨╡╤А╨╢╨┤╨╡╨╜╨╛ ╨┐╨╛ ╨║╨╛╨╝╨░╨╜╨┤╨╜╨╛╨╣ ╤Б╤В╤А╨╛╨║╨╡ CL: `/analyze:ruleset flylinkdc.ruleset`); Release|x64 тАФ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║. ╨Ъ╨╛╨┤╨╕╤А╨╛╨▓╨║╨╕ ╨╕╤Б╤Е╨╛╨┤╨╜╨╕╨║╨╛╨▓ (CP1251 ╨▒╨╡╨╖ BOM, .vcxproj UTF-8 ╤Б BOM) ╤Б╨╛╤Е╤А╨░╨╜╨╡╨╜╤Л, U+FFFD ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╤Г╨╡╤В, `git diff --check` ╤З╨╕╤Б╤В.

### C26494 (ES.20, ┬л╨▓╤Б╨╡╨│╨┤╨░ ╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨╕╤А╤Г╨╣ ╨╛╨▒╤К╨╡╨║╤В┬╗): ╨┐╤А╨░╨▓╨╕╨╗╨╛ ╨▓╨║╨╗╤О╤З╨╡╨╜╨╛ ╨╕ ╨┐╤А╨╕╨▓╨╡╨┤╨╡╨╜╨╛ ╨║ ╨╜╤Г╨╗╤О
- ╨Т flylinkdc.ruleset ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╨╛ `<Rule Id="C26494" Action="Warning" />` тАФ ╤В╤А╨╡╨▒╨╛╨▓╨░╨╜╨╕╨╡ ╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨╕╤А╨╛╨▓╨░╤В╤М ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╡ ╨┐╨╡╤А╨╡╨╝╨╡╨╜╨╜╤Л╨╡ ╨┐╤А╨╕ ╨╛╨▒╤К╤П╨▓╨╗╨╡╨╜╨╕╨╕ ╤В╨╡╨┐╨╡╤А╤М ╨┐╤А╨╛╨▓╨╡╤А╤П╨╡╤В╤Б╤П /analyze ╨╜╨░╤А╨░╨▓╨╜╨╡ ╤Б ╨╛╤Б╤В╨░╨╗╤М╨╜╤Л╨╝╨╕ ╤А╨╡╨║╨╛╨╝╨╡╨╜╨┤╨╛╨▓╨░╨╜╨╜╤Л╨╝╨╕ ╨┐╤А╨░╨▓╨╕╨╗╨░╨╝╨╕.
- ╨Ш╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨╕╤А╨╛╨▓╨░╨╜╤Л ╨▓╤Б╨╡ ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╨╡ ╨┐╨╡╤А╨╡╨╝╨╡╨╜╨╜╤Л╨╡, ╨╛╤В╨╝╨╡╤З╨╡╨╜╨╜╤Л╨╡ ╨┐╤А╨░╨▓╨╕╨╗╨╛╨╝ (77 ╤Б╤А╨░╨▒╨░╤В╤Л╨▓╨░╨╜╨╕╨╣, 69 ╤Г╨╜╨╕╨║╨░╨╗╤М╨╜╤Л╤Е ╨╝╨╡╤Б╤В) ╨▓ 31 ╤Д╨░╨╣╨╗╨╡: ╤П╨▓╨╜╤Л╨╡ (`= 0`, `= false`, `= nullptr`, `= {}`) ╨╕ ╤Б╨╡╨╝╨░╨╜╤В╨╕╤З╨╡╤Б╨║╨╕╨╡ ╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨░╤В╨╛╤А╤Л (enum: `QueueItem::DEFAULT`, `FavoriteManager::NOT_CHANGE`, `SettingsManager::INT_FIRST`; `TASK_TYPE next = TASK_TYPE();`).
- ╨а╨╡╨░╨╗╤М╨╜╤Л╤Е ╨┤╨╡╤Д╨╡╨║╤В╨╛╨▓ ┬л╨╕╤Б╨┐╨╛╨╗╤М╨╖╨╛╨▓╨░╨╜╨╕╨╡ ╨┤╨╛ ╨╕╨╜╨╕╤Ж╨╕╨░╨╗╨╕╨╖╨░╤Ж╨╕╨╕┬╗ ╨╜╨╡ ╨▒╤Л╨╗╨╛ (C6001 = 0), ╨┐╤А╨░╨▓╨╕╨╗╨╛ ╨▒╤Л╨╗╨╛ ╤З╨╕╤Б╤В╨╛ ╤Б╤В╨╕╨╗╨╡╨▓╤Л╨╝ (ES.20); ╨╡╨│╨╛ ╨▓╨║╨╗╤О╤З╨╡╨╜╨╕╨╡ ╨╖╨░╨║╤А╤Л╨▓╨░╨╡╤В ╨║╨╗╨░╤Б╤Б ╨╛╤И╨╕╨▒╨╛╨║ ╨╜╨░ ╨▒╤Г╨┤╤Г╤Й╨╡╨╡.
- ╨Ъ╨╛╨╜╤В╤А╨╛╨╗╤М╨╜╨░╤П ╤Б╨▒╨╛╤А╨║╨░: Debug|x64 тАФ 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║ ╨┐╤А╨╕ ╨░╨║╤В╨╕╨▓╨╜╨╛╨╝ C26494 (╨┐╤А╨╛╨┐╤Г╤Й╨╡╨╜╨╜╤Л╨╡ ╨╝╨╡╤Б╤В╨░, ╨▓╤Л╤П╨▓╨╗╨╡╨╜╨╜╤Л╨╡ ╤Б╨░╨╝╨╛╨╣ ╤Б╨▒╨╛╤А╨║╨╛╨╣, ╨╕╤Б╨┐╤А╨░╨▓╨╗╨╡╨╜╤Л: windows/ChatCtrl.cpp:1425 `OLEINPLACEFRAMEINFO frameInfo`, windows/WinUtil.cpp:3622 `HRESULT hRes`); Release|x64 тАФ 0/0. ╨Ъ╨╛╨┤╨╕╤А╨╛╨▓╨║╨╕ ╨╕ `git diff --check` ╤З╨╕╤Б╤В╤Л╨╡.

### ╨Ю╨┐╤В╨╕╨╝╨╕╨╖╨░╤Ж╨╕╤П ╨║╨╛╨┤╨╛╨│╨╡╨╜╨╡╤А╨░╤Ж╨╕╨╕: ╨▓╨║╨╗╤О╤З╤С╨╜ Whole Program Optimization (/GL + /LTCG) ╨┤╨╗╤П Release|x64
- ╨Я╤А╨╕╤З╨╕╨╜╨░: ╨▓╨╛ ╨▓╤Б╨╡╤Е ╨┐╤А╨╛╨╡╨║╤В╨░╤Е ╨╜╨░╨▒╨╛╤А ╨┐╤А╨░╨▓╨╕╨╗ ╨╖╨░╨┤╨░╨▓╨░╨╗ ╨┐╤А╨╛╨╡╨║╤В╨╜╤Л╨╣ `WholeProgramOptimization=true` (╨║╤А╨╛╨╝╨╡ flylinkdc) ╨╕ `LIB.LinkTimeCodeGeneration=true`, ╨╜╨╛ ╨▓ ╨║╨░╨╢╨┤╨╛╨╝ ItemDefinitionGroup `Release|x64` ╨║╨╛╨╝╨┐╨╕╨╗╤П╤В╨╛╤А╨╜╤Л╨╣ `ClCompile.WholeProgramOptimization` ╨▒╤Л╨╗ ╤П╨▓╨╜╨╛ `false` тАФ ╨╕╨╖-╨╖╨░ ╤Н╤В╨╛╨│╨╛ `/GL` ╨╜╨╡ ╨▓╤Л╨┤╨░╨▓╨░╨╗╤Б╤П, ╨╕ ╨╗╨╕╨╜╨║╨╛╨▓╨║╨░ ╤Б `/LTCG` ╤Д╨░╨║╤В╨╕╤З╨╡╤Б╨║╨╕ ╨▒╤Л╨╗╨░ no-op (╨┐╨╛╨┤╤В╨▓╨╡╤А╨╢╨┤╨╡╨╜╨╛: `/GL` ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╨╛╨▓╨░╨╗ ╨▓ CL-╨║╨╛╨╝╨░╨╜╨┤╨╜╨╛╨╣ ╤Б╤В╤А╨╛╨║╨╡ ╨▓╤Б╨╡╤Е 13 ╨┐╤А╨╛╨╡╨║╤В╨╛╨▓).
- ╨г╨▒╤А╨░╨╜╨╛ ╨┐╨╛╨┤╨░╨▓╨╗╨╡╨╜╨╕╨╡ `/GL`: `ClCompile.WholeProgramOptimization` ╨╕╨╖╨╝╨╡╨╜╤С╨╜ ╤Б `false` ╨╜╨░ `true` ╨▓ `Release|x64` ╨▓╤Б╨╡╤Е ╤Г╤З╨░╤Б╤В╨▓╤Г╤О╤Й╨╕╤Е ╨┐╤А╨╛╨╡╨║╤В╨╛╨▓ (client, bzip2, zlib-ng, GdiOle, boost, MediaInfoLib, ZenLib, openssl, libtorrent, lua, LevelDB); flylinkdc ╤В╨░╨║╨╢╨╡ ╨┐╨╛╨╗╤Г╤З╨╕╨╗ ╨┐╤А╨╛╨╡╨║╤В╨╜╤Л╨╣ `WholeProgramOptimization=true`. ╨б╨╗╤Г╨╢╨╡╨▒╨╜╤Л╨╣ ╨│╨╡╨╜╨╡╤А╨░╤В╨╛╤А MakeDefs ╨╛╤Б╤В╨░╨▓╨╗╨╡╨╜ ╨▒╨╡╨╖ `/GL`. ╨в╨╡╨┐╨╡╤А╤М `/GL` ╨┐╤А╨╕╤Б╤Г╤В╤Б╤В╨▓╤Г╨╡╤В ╨▓╨╛ ╨▓╤Б╨╡╤Е Release-╨╛╨▒╤К╨╡╨║╤В╨╜╤Л╤Е ╤Д╨░╨╣╨╗╨░╤Е, ╨░ ╨╗╨╕╨╜╨║╨╛╨▓╨║╨░ flylinkdc ╨▓╤Л╨┐╨╛╨╗╨╜╤П╨╡╤В╤Б╤П ╤Б `/LTCG:incremental` ╨╕ `/LTCGOUT`.
- ╨г╤Б╤В╤А╨░╨╜╤С╨╜ ╨║╨╛╨╜╤Д╨╗╨╕╨║╤В ╨╕╨╜╤Б╤В╤А╤Г╨╝╨╡╨╜╤В╨░╤А╨╕╨╡╨▓, ╨▓╤Л╤П╨▓╨╗╨╡╨╜╨╜╤Л╨╣ ╨╗╨╕╨╜╨║╨╛╨▓╨║╨╛╨╣ (C1047/LNK1257): ╨▓ ╤А╨░╨▒╨╛╤З╨╡╨╣ ╨║╨╛╨┐╨╕╨╕ `Release|x64` ╨┐╤А╨╛╨╡╨║╤В╨░ flylinkdc ╨▒╤Л╨╗ ╨╜╨░ v145 (MSVC 14.51.36231), ╨░ ╨▓╤Б╨╡ ╨▒╨╕╨▒╨╗╨╕╨╛╤В╨╡╨║╨╕ тАФ ╨╜╨░ v143 (MSVC 14.44.35207); ╨┐╤А╨╕ `/GL` ╤Б╨║╨▓╨╛╨╖╨╜╨░╤П ╨╛╨┐╤В╨╕╨╝╨╕╨╖╨░╤Ж╨╕╤П ╨╛╨▒╤К╨╡╨║╤В╨╛╨▓, ╤Б╨╛╨▒╤А╨░╨╜╨╜╤Л╤Е ╤А╨░╨╖╨╜╤Л╨╝╨╕ ╨▓╨╡╤А╤Б╨╕╤П╨╝╨╕ ╨║╨╛╨╝╨┐╨╕╨╗╤П╤В╨╛╤А╨░, ╨╜╨╡╨▓╨╛╨╖╨╝╨╛╨╢╨╜╨░. `Release|x64` flylinkdc ╨▓╨╛╨╖╨▓╤А╨░╤Й╤С╨╜ ╨║ v143 (╨║╨░╨║ ╨▓ HEAD), ╤З╤В╨╛╨▒╤Л ╨▓╨╡╤Б╤М Release-╨╜╨░╨▒╨╛╤А `/GL`-╨╛╨▒╤К╨╡╨║╤В╨╛╨▓ ╤Б╨╛╨▒╨╕╤А╨░╨╗╤Б╤П ╨╛╨┤╨╜╨╕╨╝ ╨║╨╛╨╝╨┐╨╕╨╗╤П╤В╨╛╤А╨╛╨╝ 14.44.35207. Debug ╨╜╨╡ ╨╕╨╖╨╝╨╡╨╜╤С╨╜.
- ╨а╨╡╨╖╤Г╨╗╤М╤В╨░╤В: Release|x64 тАФ EXE 20 198 400 ╨▒╨░╨╣╤В (╨▒╤Л╨╗╨╛ 19 981 824; +1.1% ╨╕╨╖-╨╖╨░ ╨░╨│╤А╨╡╤Б╤Б╨╕╨▓╨╜╨╛╨│╨╛ ╨╕╨╜╨╗╨░╨╣╨╜╨░ ╨┐╤А╨╕ LTCG), ╨┐╨╛╨╗╨╜╨░╤П ╨┐╨╡╤А╨╡╤Б╨▒╨╛╤А╨║╨░ 2.08 ╨╝╨╕╨╜ (╨▒╤Л╨╗╨╛ 2.33 ╨╝╨╕╨╜), 0 ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣/0 ╨╛╤И╨╕╨▒╨╛╨║; ╨╕╨╝╨┐╨╛╤А╤В╤Л тАФ ╤В╨╛╨╗╤М╨║╨╛ ╤Б╨╕╤Б╤В╨╡╨╝╨╜╤Л╨╡ DLL Windows; ╨┤╤Л╨╝╨╛╨▓╨╛╨╣ ╨╖╨░╨┐╤Г╤Б╨║ ╤Г╤Б╨┐╨╡╤И╨╡╨╜. Debug|x64 тАФ ╨▒╨╡╨╖ ╨╕╨╖╨╝╨╡╨╜╨╡╨╜╨╕╨╣ (WPO ╨▓ Debug ╨▓╤Л╨║╨╗╤О╤З╨╡╨╜): 0/0, C26494=0.
- ╨Я╨╛╨┤╤В╨▓╨╡╤А╨╢╨┤╨╡╨╜╨╛ ╨┐╨╛ `.tlog`: `/GL` ╨▓ CL-╨║╨╛╨╝╨░╨╜╨┤╨░╤Е client (104), flylinkdc (102), libtorrent (173), MediaInfoLib (250), openssl (678) ╨╕ ╨┤╤А.; `link.command` ╤Б╨╛╨┤╨╡╤А╨╢╨╕╤В `/LTCG:incremental` ╨╕ `/LTCGOUT`.

## 2026-10-10
### ╨б╨▒╨╛╤А╨║╨░ Release|x64 ╨▓ Visual Studio 18 Insiders (MSVC)
- ╨а╨╡╤И╨╡╨╜╨╕╨╡ FlylinkDC_2022.sln ╤Б╨╛╨▒╤А╨░╨╜╨╛ ╨╜╨░ ╤Г╨╖╨╗╨╡ ╤З╨╡╤А╨╡╨╖ MSBuild (VS 18 Insiders, MSVC 14.51.36231/v145 ╨╕ 14.44.35207/v143, Windows SDK 10.0.26100) ╨▓ ╨║╨╛╨╜╤Д╨╕╨│╤Г╤А╨░╤Ж╨╕╨╕ Release|x64; ╨║╨╛╨┤ ╨▓╨╛╨╖╨▓╤А╨░╤В╨░ 0.
- ╨Р╤А╤В╨╡╤Д╨░╨║╤В: compiled/flylinkdc_x64.exe (~19 ╨Ь╨С). ╨Я╤А╨╛╨▓╨╡╤А╨║╨░ `dumpbin /dependents` ╨┐╨╛╨║╨░╨╖╤Л╨▓╨░╨╡╤В ╤В╨╛╨╗╤М╨║╨╛ ╤Б╨╕╤Б╤В╨╡╨╝╨╜╤Л╨╡ DLL Windows (WS2_32, KERNEL32, USER32, GDI32, gdiplus, SHELL32 ╨╕ ╤В.╨┐.); ╤Б╤В╨╛╤А╨╛╨╜╨╜╨╕╤Е ╨╕ runtime-DLL (vcruntime/msvcp) ╨╜╨╡╤В тАФ ╤Б╤В╨░╤В╨╕╤З╨╡╤Б╨║╨░╤П ╨╗╨╕╨╜╨║╨╛╨▓╨║╨░.
- ╨Ф╤Л╨╝╨╛╨▓╨╛╨╣ ╨╖╨░╨┐╤Г╤Б╨║ EXE ╨╜╨░ Windows: ╨┐╤А╨╛╤Ж╨╡╤Б╤Б ╤Б╤В╨░╤А╤В╤Г╨╡╤В ╨╕ ╨╢╨╕╨▓╤С╤В, ╨┐╨░╨┤╨╡╨╜╨╕╤П ╨╜╨╡╤В.
- ╨б╨▒╨╛╤А╨║╨░ ╨╜╨╡ warning-clean ╨┐╤А╨╕ /W4: ~3000+ ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣ (╨▓ ╨╛╤Б╨╜╨╛╨▓╨╜╨╛╨╝ C4100, C4189, C4057; ╨╡╤Б╤В╤М C4244/C4267/C4311/C4302 тАФ ╤Г╤Б╨╡╤З╨╡╨╜╨╕╨╡ ╨╜╨░ x64). ╨Ф╨╕╨░╨│╨╜╨╛╤Б╤В╨╕╨║╨░: LNK4075 (/INCREMENTAL ╨╕╨│╨╜╨╛╤А╨╕╤А╤Г╨╡╤В╤Б╤П ╨╕╨╖-╨╖╨░ /LTCG), LNK4042 (winfirewall.obj ╨┤╨▓╨░╨╢╨┤╤Л ╨▓ client), MSB8012 (MakeDefs OutputFile ╨╜╨╡ ╤Б╨╛╨▓╨┐╨░╨┤╨░╨╡╤В ╤Б OutDir).
- CMake/minGW-╨┐╤Г╤В╤М (build-win.sh, build-with-mxe.sh) ╨┐╨╛-╨┐╤А╨╡╨╢╨╜╨╡╨╝╤Г ╨╜╨╡╤А╨░╨▒╨╛╤З╨╕╨╣: ╨╜╨╡╤В ╤Б╨╛╨▒╤А╨░╨╜╨╜╤Л╤Е MinGW-╨╖╨░╨▓╨╕╤Б╨╕╨╝╨╛╤Б╤В╨╡╨╣ ╨╕ WTL/ATL.
### ╨Ш╤Б╨┐╤А╨░╨▓╨╗╨╡╨╜╨╕╨╡ ╨┤╨╕╨░╨│╨╜╨╛╤Б╤В╨╕╨║╨╕ ╨╕ ╤Б╨╜╨╕╨╢╨╡╨╜╨╕╨╡ ╤И╤Г╨╝╨░ ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣
- LNK4075: ╨▓ flylinkdc_2022.vcxproj (Release|x64) LinkIncremental=false.
- LNK4042: ╨▓ client_2022.vcxproj ╨┤╨╗╤П client\webrtc\talk\base\winfirewall.cc ╨╖╨░╨┤╨░╨╜ ╨╛╤В╨┤╨╡╨╗╤М╨╜╤Л╨╣ ObjectFileName (winfirewall_webrtc.obj), ╤З╤В╨╛╨▒╤Л ╨╜╨╡ ╨║╨╛╨╜╤Д╨╗╨╕╨║╤В╨╛╨▓╨░╤В╤М ╤Б FlyFeatures\WinFirewall.cpp.
- MSB8012: ╨▓ MakeDefs\MakeDefs.vcxproj OutDir ╨┐╤А╨╕╨▓╨╡╨┤╤С╨╜ ╨║ $(SolutionDir)MakeDefs\ (╤Б╨╛╨▓╨┐╨░╨┤╨░╨╡╤В ╤Б Link.OutputFile, ╨║╨╛╤В╨╛╤А╤Л╨╣ ╨╕╤Б╨┐╨╛╨╗╤М╨╖╤Г╨╡╤В pre-build ╤И╨░╨│ client).
- ╨б╨╜╨╕╨╢╨╡╨╜╨╕╨╡ ╤И╤Г╨╝╨░: ╤Б╤В╨╛╤А╨╛╨╜╨╜╨╕╨╡ ╨┐╤А╨╛╨╡╨║╤В╤Л (openssl, MediaInfoLib, libtorrent, lua, LevelDB, zlib-ng, bzip2, boost-regex, ZenLib) ╨┐╨╡╤А╨╡╨▓╨╡╨┤╨╡╨╜╤Л ╨╜╨░ TurnOffAllWarnings; ╨┤╨╗╤П ╤Б╨▓╨╛╨╡╨│╨╛ ╨║╨╛╨┤╨░ ╨╛╤Б╤В╨░╨▓╨╗╨╡╨╜ /W4 ╨╕ ╨▓╨║╨╗╤О╤З╨╡╨╜╨╛ ╨╕╤Б╨║╨╗╤О╤З╨╡╨╜╨╕╨╡ ╨▓╨╜╨╡╤И╨╜╨╕╤Е ╨╖╨░╨│╨╛╨╗╨╛╨▓╨║╨╛╨▓ (/external:anglebrackets, ExternalWarningLevel=TurnOffAllWarnings) ╨▓ flylinkdc ╨╕ client.
- C4189 (╨┐╨╡╤А╨╡╨╝╨╡╨╜╨╜╤Л╨╡, ╨╕╤Б╨┐╨╛╨╗╤М╨╖╤Г╨╡╨╝╤Л╨╡ ╤В╨╛╨╗╤М╨║╨╛ ╨▓ dcassert, ╤З╤В╨╛ ╨▓ Release ╨┐╤Г╤Б╤В): ╨┤╨╛╨▒╨░╨▓╨╗╨╡╨╜╤Л ╨┐╨╛╨┤╨░╨▓╨╗╨╡╨╜╨╕╤П `(void)var;` ╨▓ ╨┐╤А╨╛╨▒╨╗╨╡╨╝╨╜╤Л╤Е ╨╝╨╡╤Б╤В╨░╤Е (Bitmap.cpp, main.cpp, WinUtil.h, flattabctrl.h, WinUtil.cpp, TypedListViewCtrl.h, Util.cpp, CFlylinkDBManager.h/.cpp, SharedFileStream.cpp, File.cpp, ConnectionManager.cpp, flyServer.cpp, AutoUpdate.cpp).
- ╨Я╨╛╨╗╨╜╨╛╤Б╤В╤М╤О ╤Г╨┤╨░╨╗╤С╨╜ Visual Leak Detector (VLD): include-╨┐╤Г╤В╨╕ ╨▓ zlib-ng_2022.vcxproj, ╨║╨╛╨┤/╨╝╨░╨║╤А╨╛╤Б╤Л ╨▓ DCPlusPlus.cpp, main.cpp, stdinc.h; ╨╛╤В╨╗╨░╨┤╨╛╤З╨╜╤Л╨╣ dcdebug ╨▓ HIconWrapper.cpp ╨╖╨░╨║╨╗╤О╤З╤С╨╜ ╨▓ #ifdef _DEBUG.
- ╨Ъ╨╛╨╜╤В╤А╨╛╨╗╤М╨╜╨░╤П ╤Б╨▒╨╛╤А╨║╨░ ╨┐╨╛╤Б╨╗╨╡ ╨┐╤А╨░╨▓╨╛╨║ (Release|x64, exit 0): ╨╛╤И╨╕╨▒╨╛╨║ ╨╕ ╨┤╨╕╨░╨│╨╜╨╛╤Б╤В╨╕╨║ LNK/MSB ╨╜╨╡╤В, ╨┐╤А╨╡╨┤╤Г╨┐╤А╨╡╨╢╨┤╨╡╨╜╨╕╨╣ ~60 (╨▓ ╨╛╤Б╨╜╨╛╨▓╨╜╨╛╨╝ C4456 тАФ ╨╖╨░╤В╨╡╨╜╨╡╨╜╨╕╨╡ ╨╗╨╛╨║╨░╨╗╤М╨╜╤Л╤Е ╨┐╨╡╤А╨╡╨╝╨╡╨╜╨╜╤Л╤Е ╨▓ ╤Б╨▓╨╛╤С╨╝ ╨║╨╛╨┤╨╡; ╨╛╤В╨┤╨╡╨╗╤М╨╜╨╛ C4302/C4311 тАФ ╤Г╤Б╨╡╤З╨╡╨╜╨╕╨╡ ╤Г╨║╨░╨╖╨░╤В╨╡╨╗╨╡╨╣ ╨┐╤А╨╕ ╨║╨░╤Б╤В ╨║ int/UINT ╨╜╨░ x64, ╨┐╨╛╤В╨╡╨╜╤Ж╨╕╨░╨╗╤М╨╜╤Л╨╡ ╨▒╨░╨│╨╕: WinUtil.cpp:3889, TreePropertySheet.cpp:459, PropertyList.h:858). ╨Ш╨╝╨┐╨╛╤А╤В╤Л EXE тАФ ╤В╨╛╨╗╤М╨║╨╛ ╤Б╨╕╤Б╤В╨╡╨╝╨╜╤Л╨╡ DLL; ╨┤╤Л╨╝╨╛╨▓╨╛╨╣ ╨╖╨░╨┐╤Г╤Б╨║ ╨╜╨░ Windows ╤Г╤Б╨┐╨╡╤И╨╡╨╜.

## 2026-09-17
### ╨б╨▒╨╛╤А╨╛╤З╨╜╨╛╨╡ ╨╛╨║╤А╤Г╨╢╨╡╨╜╨╕╨╡ Docker
- ╨Ф╨╛╨▒╨░╨▓╨╗╨╡╨╜ Dockerfile ╨╜╨░ ╨▒╨░╨╖╨╡ Ubuntu 26.04 ╤Б MinGW-w64, CMake, Ninja, Make, ╨╕╨╜╤Б╤В╤А╤Г╨╝╨╡╨╜╤В╨░╨╝╨╕ ╤Б╨▒╨╛╤А╨║╨╕ ╨╖╨░╨▓╨╕╤Б╨╕╨╝╨╛╤Б╤В╨╡╨╣ ╨╕ ShellCheck; ╨╛╨▒╤А╨░╨╖ ╤Г╤Б╨┐╨╡╤И╨╜╨╛ ╤Б╨╛╨▒╤А╨░╨╜.
- ╨Т AGENTS.md ╨╖╨░╨║╤А╨╡╨┐╨╗╨╡╨╜╤Л ╤Б╨▒╨╛╤А╨║╨░ ╨╕ ╨┐╤А╨╛╨▓╨╡╤А╨║╨╕ ╤В╨╛╨╗╤М╨║╨╛ ╨▓ Docker, ╨╖╨░╨┐╤А╨╡╤В ╤Г╤Б╤В╨░╨╜╨╛╨▓╨║╨╕ ╤Б╨▒╨╛╤А╨╛╤З╨╜╤Л╤Е ╨┐╨░╨║╨╡╤В╨╛╨▓ ╨╜╨░ ╤Е╨╛╤Б╤В, ╨║╨╛╨╝╨░╨╜╨┤╤Л ╨╖╨░╨┐╤Г╤Б╨║╨░ ╤Б UID/GID ╨┐╨╛╨╗╤М╨╖╨╛╨▓╨░╤В╨╡╨╗╤П ╨╕ ╤Б╨╛╤Е╤А╨░╨╜╨╡╨╜╨╕╨╡ ╨░╤А╤В╨╡╤Д╨░╨║╤В╨╛╨▓ ╨▓ build-win.
- ╨Ч╨░╤Д╨╕╨║╤Б╨╕╤А╨╛╨▓╨░╨╜╨░ ╤Ж╨╡╨╗╤М Windows x64 ╤Б╨╛ ╤Б╤В╨░╤В╨╕╤З╨╡╤Б╨║╨╕╨╝╨╕ ╤Б╤В╨╛╤А╨╛╨╜╨╜╨╕╨╝╨╕ ╨▒╨╕╨▒╨╗╨╕╨╛╤В╨╡╨║╨░╨╝╨╕ ╨╕ runtime ╨║╨╛╨╝╨┐╨╕╨╗╤П╤В╨╛╤А╨░; ╤В╤А╨╡╨▒╤Г╨╡╤В╤Б╤П ╨┐╤А╨╛╨▓╨╡╤А╨║╨░ ╨╕╨╝╨┐╨╛╤А╤В╨╛╨▓ EXE ╨╕ ╨╛╤В╨┤╨╡╨╗╤М╨╜╤Л╨╣ ╨╖╨░╨┐╤Г╤Б╨║ ╨╜╨░ Windows.
- build-win.sh ╨┐╨╡╤А╨╡╨▓╨╡╨┤╤С╨╜ ╨╜╨░ CMake -S/-B ╤Б ╨░╨▒╤Б╨╛╨╗╤О╤В╨╜╤Л╨╝╨╕ ╨┐╤Г╤В╤П╨╝╨╕, Release, BUILD_SHARED_LIBS=OFF, ╤Б╤В╤А╨╛╨│╨╛╨╣ ╨╛╨▒╤А╨░╨▒╨╛╤В╨║╨╛╨╣ ╨╛╤И╨╕╨▒╨╛╨║ ╨╕ ╨╜╨░╤Б╤В╤А╨╛╨╣╨║╨╛╨╣ ╨┐╨░╤А╨░╨╗╨╗╨╡╨╗╨╕╨╖╨╝╨░ ╤З╨╡╤А╨╡╨╖ JOBS; ShellCheck ╨▓ Docker ╨┐╤А╨╛╤Е╨╛╨┤╨╕╤В.
- ╨Я╤А╨╛╨▒╨╜╨░╤П ╤Б╨▒╨╛╤А╨║╨░ ╨▓ Docker ╨╛╤Б╤В╨░╨╜╨╛╨▓╨╕╨╗╨░╤Б╤М ╨┐╤А╨╕ ╨│╨╡╨╜╨╡╤А╨░╤Ж╨╕╨╕ CMake: ╨╜╨╡ ╨╜╨░╨╣╨┤╨╡╨╜╤Л Windows-╨▒╨╕╨▒╨╗╨╕╨╛╤В╨╡╨║╨╕ OpenSSL, zlib, bzip2, libtorrent, leveldb, Lua, jsoncpp, maxminddb, MediaInfo ╨╕ ZenLib. ╨Ш╤Е ╤Б╨▒╨╛╤А╨║╨░ ╨╕╨╖ ╨╕╤Б╤Е╨╛╨┤╨╜╨╕╨║╨╛╨▓ ╨┐╨╛╨║╨░ ╨╜╨╡ ╨╜╨░╤Б╤В╤А╨╛╨╡╨╜╨░; BUILD_SHARED_LIBS=OFF ╤Б╨░╨╝ ╨┐╨╛ ╤Б╨╡╨▒╨╡ ╨╜╨╡ ╨╛╨▒╨╡╤Б╨┐╨╡╤З╨╕╨▓╨░╨╡╤В ╤Б╤В╨░╤В╨╕╤З╨╡╤Б╨║╤Г╤О ╨╗╨╕╨╜╨║╨╛╨▓╨║╤Г runtime ╨╕ ╨▓╨╜╨╡╤И╨╜╨╕╤Е ╨▒╨╕╨▒╨╗╨╕╨╛╤В╨╡╨║.
- ╨Я╤А╨╛╨▓╨╡╤А╨║╨░ client/Util.h ╨║╨╛╨╝╨┐╨╕╨╗╤П╤В╨╛╤А╨╛╨╝ MinGW-w64 ╨▓ Docker ╨┐╨╛╨┤╤В╨▓╨╡╤А╨╢╨┤╨░╨╡╤В ╨╛╤В╤Б╤Г╤В╤Б╤В╨▓╨╕╨╡ atlcomtime.h; GUI ╤В╨░╨║╨╢╨╡ ╤В╤А╨╡╨▒╤Г╨╡╤В ATL. ╨б╨╛╨▓╨╝╨╡╤Б╤В╨╕╨╝╨╛╤Б╤В╤М ATL/MSVC ╨╛╤Б╤В╨░╤С╤В╤Б╤П ╨▒╨╗╨╛╨║╨╡╤А╨╛╨╝; ╨│╨╛╤В╨╛╨▓╤Л╨╣ EXE ╨╜╨╡ ╨┐╨╛╨╗╤Г╤З╨╡╨╜, ╨┐╤А╨╛╨▓╨╡╤А╨║╨░ ╨╕╨╝╨┐╨╛╤А╤В╨╛╨▓ ╨╕ ╨╖╨░╨┐╤Г╤Б╨║ ╨╜╨░ Windows ╨╜╨╡ ╨▓╤Л╨┐╨╛╨╗╨╜╨╡╨╜╤Л.

## 2026-03-14
### ╨Ф╨╛╨▒╨░╨▓╨╗╨╡╨╜╨░ ╨┐╨╛╨┤╨┤╨╡╤А╨╢╨║╨░ ╨║╤А╨╛╤Б╤Б-╨┐╨╗╨░╤В╤Д╨╛╤А╨╝╨╡╨╜╨╜╨╛╨╣ ╤Б╨▒╨╛╤А╨║╨╕
- ╨б╨╛╨╖╨┤╨░╨╜ CMakeLists.txt ╨┤╨╗╤П ╤Б╨▒╨╛╤А╨║╨╕ ╨┐╤А╨╛╨╡╨║╤В╨░ ╤Б ╨╕╤Б╨┐╨╛╨╗╤М╨╖╨╛╨▓╨░╨╜╨╕╨╡╨╝ CMake.
- ╨Ф╨╛╨▒╨░╨▓╨╗╨╡╨╜╨░ ╨▓╨╛╨╖╨╝╨╛╨╢╨╜╨╛╤Б╤В╤М ╨║╤А╨╛╤Б╤Б-╨║╨╛╨╝╨┐╨╕╨╗╤П╤Ж╨╕╨╕ ╨┐╨╛╨┤ Windows (x64) ╨╕╨╖-╨┐╨╛╨┤ Linux ╤Б ╨╕╤Б╨┐╨╛╨╗╤М╨╖╨╛╨▓╨░╨╜╨╕╨╡╨╝ mingw-w64.
- ╨Ш╨╜╤В╨╡╨│╤А╨░╤Ж╨╕╤П ╤Б ╤Б╤Г╤Й╨╡╤Б╤В╨▓╤Г╤О╤Й╨╕╨╝╨╕ ╨╖╨░╨▓╨╕╤Б╨╕╨╝╨╛╤Б╤В╤П╨╝╨╕ (Boost, OpenSSL, libtorrent, zlib, bzip2, leveldb, lua, jsoncpp, maxminddb, mediainfolib, Zenlib).
- ╨Ю╨▒╨╜╨╛╨▓╨╗╨╡╨╜╨░ ╨┤╨╛╨║╤Г╨╝╨╡╨╜╤В╨░╤Ж╨╕╤П ╨┐╨╛ ╤Б╨▒╨╛╤А╨║╨╡.

### ╨Ш╨╖╨╝╨╡╨╜╨╡╨╜╨╕╤П ╨▓ ╤Б╤В╤А╤Г╨║╤В╤Г╤А╨╡ ╨┐╤А╨╛╨╡╨║╤В╨░
- ╨д╨░╨╣╨╗╤Л Visual Studio (.vcxproj, .sln) ╨╛╤Б╤В╨░╤О╤В╤Б╤П ╨┤╨╗╤П ╤Б╨▒╨╛╤А╨║╨╕ ╨┐╨╛╨┤ Windows ╤Б MSVC.
- CMake ╨┐╨╛╨╖╨▓╨╛╨╗╤П╨╡╤В ╨░╨╗╤М╤В╨╡╤А╨╜╨░╤В╨╕╨▓╨╜╤Г╤О ╤Б╨▒╨╛╤А╨║╤Г ╨▒╨╡╨╖ Visual C++.

## ╨Я╤А╨╡╨┤╤Л╨┤╤Г╤Й╨╕╨╡ ╨╕╨╖╨╝╨╡╨╜╨╡╨╜╨╕╤П
(╤Б╨╝. ╨╕╤Б╤В╨╛╤А╨╕╤О ╨║╨╛╨╝╨╝╨╕╤В╨╛╨▓ ╤А╨╡╨┐╨╛╨╖╨╕╤В╨╛╤А╨╕╤П)

## 2026-10-16
### Фиксы _snprintf (защита от усечения без NUL)
 - client/FinishedManager.cpp: добавлена явная NUL-терминация буфера после _snprintf (предотвращает heap over-read при усечении).
 - client/ClientManager.cpp: NUL-терминация buf после _snprintf в checkCheating.
 - client/Socket.cpp: NUL-терминация tmp в SocketException::errorToString.
 - client/UploadManager.cpp: NUL-терминация трёх буферов (bufNewLeacherShare/bufUploadUserShare/bufShareDelta) после _snprintf.
 - windows/MainFrm.cpp: NUL-терминация l_buf после _snprintf.
 - client/CFlylinkDBManager.cpp, client/CFlyProfiler.cpp, client/MD5Calc.cpp, client/TraceManager.cpp, client/Util.cpp, windows/QueueFrame.cpp, windows/SearchFrm.cpp: замена sprintf на _snprintf + NUL-терминация там, где это минимально и безопасно.
 - client/XMLParser/xmlParser.cpp: sprintf -> _snprintf с защитой NUL.
 - client/idna/idna.cpp: sprintf -> _snprintf/sprintf_s с дополнительными проверками границ.
 - client/FlyFeatures/flyServer.cpp: отладочный sprintf -> _snprintf.

### Сканы и мелкие правки
 - Продолжён скан потенциально небезопасных паттернов (size()-N, memcpy/strcpy, sprintf/_snprintf) в client/ и windows/; большинство кандидатов либо безопасны, либо уже огорожены. Фиксились только реальные риски с сохранением поведения (W=0,E=0).
 - client/ShareManager.cpp, client/FlyFeatures/VideoPreview.cpp, windows/wtlbuilder/GDIUtil.cpp — выявлены только закомментированные/мёртвые sprintf или безопасные места; вмешательства минимальны.

#### Контрольная сборка (финал)
- Debug|x64 Rebuild — 0 предупреждений / 0 ошибок (EXE=54883840).
- Release|x64 Rebuild — 0 предупреждений / 0 ошибок (EXE=20748800).
- Итог: исправлено 53 дефекта в собственном коде; количество находок /analyze в собственном коде сократилось с 49 до 26.
- Отдельно: русские комментарии в исходниках хранятся в CP1251 — инструмент, который читат файл как UTF-8, портит комментарии
  (uild-win/repair-cp1251.py — восстановлено оригинальные байты из git show HEAD:<file>).

#### Отложено (требует архитектурной переработки, описано в TODO.md)
- `Identity::setNick()` без блокировки + `getNick()` возвращает ссылку (UAF).
- Модальный `MessageBox` и HTTP-POST под глобальной блокировкой БД.
- Сканирование ФС под эксклюзивной блокировкой шары.
- Сырой `Client*` после освобождения блокировки списка клиентов.

#### Контрольная сборка (финальная)
- [x] **Финальная контрольная сборка** (2026-10-20 02:31-02:36):
  Debug|x64 Rebuild — 0 предупреждений / 0 ошибок (EXE=54908928);
  Release|x64 Rebuild — 0 предупреждений / 0 ошибок (EXE=20761600).
- [x] **Финальный дымовой запуск** (Release|x64): процесс жив 30 с, 32 потока, 124 МБ ОЗУ,
  подключение к хабам, проброс портов через UPnP, новых дампов нет, в `System.log` нет
  исключений и assert-ов.
- [x] **В репозитории не осталось ни одного повреждённого байта U+FFFD** (проверены все
  отслеживаемые файлы).

#### Исправление разбора чисел и тесты

- client/Util.h — Util::toInt()/	oInt64() использовали toi()/_atoi64(): значение вне диапазона типа — это неопределённое поведение (переполнение знакового типа). Теперь значение насыщается на границах типа (модульные тесты: uild-win/check-strutil.cpp, uild-win/check-tformat.cpp).
- При разработке обнурён впервые значения насыщались на ноль (знак возведение минуса и даше не поверка) — исправление пойманено пойманено возвращается в записи (внешенний код — теперь ведёт себя насыщение вместо занятия всего на ноль).
- Проверено, что вез есть работает: после добавления вендора весь сильно собран в репозитории после удаления старых файлов проверены на свежение.


## 2026-10-21 (dark theme, continued)
- windows/FlyThemeDlg.h: apply dark theme using real dialog HWND (WM_CTLCOLOR/SHOW/ACTIVATE), reapply on theme change.
- windows/Colors.h: WM_CTLCOLOR* uses OPAQUE background (no transparent static text bleed).
- windows/FlyThemeControls.h: handle msctls_statusbar32 (subclass owner-drawn dark status bar).
- windows/MainFrm.cpp/BaseChatFrame/PublicHubs/Queue/Search/Spy/WaitingUsers/CDMDebug/DirectoryListing/FlySQLExplorer: apply/subclass dark status bars; quick search bar kept themed.
- windows/PublicHubsFrm.cpp: WM_CTLCOLOR uses dark handler in dark theme.
- windows/WinUtil.cpp: redraw all top-level windows after live dark-mode apply.
- Build not run in this environment (no Docker, no MSBuild in PATH); follow-up: Debug|x64+Release|x64 Rebuild in Docker/VS.


## 2026-10-21 (dark theme, final audit)
- Restored CP1251 Russian comments in windows/BaseChatFrame.cpp/.h, windows/MainFrm.cpp/.h, windows/PublicHubsFrm.cpp, windows/TreePropertySheet.cpp, windows/WinUtil.cpp after editor encoding corruption (0 U+FFFD remaining).
- windows/MainFrm.cpp: restored updateQuickSearches() call before QuickSearchBoxContainer.SubclassWindow().
- windows/TreePropertySheet.cpp: onTreeCustomDraw uses COLOR_HIGHLIGHTTEXT/COLOR_HIGHLIGHT for selected items, dialog colors otherwise.
- windows/FlyThemeDlg.h: apply the theme in onInitDialog() to the parent of the focused control (wParam is not the dialog); apply the dark title bar too.
- windows/Colors.h: added FlyTheme::applyDarkTitleBar(); windows/WinUtil.cpp reuses it.
- windows/FlyThemeControls.h: do not owner-draw buttons with BS_BITMAP/BS_ICON (keeps their images).
- Build not run in this environment (no Docker, no MSBuild in PATH); follow-up: Debug|x64+Release|x64 Rebuild and smoke run on Windows 10/11.
- windows/FlyThemeControls.h: tooltips use the dark tip background/text; the status-bar tooltips of MainFrm/BaseChatFrame are themed after creation.

## 2026-12-20 (dark theme, branch dark-theme)
- windows/InputBox.cpp: theme-aware owner window background and WM_CTLCOLOR* in the dark theme, dark title bar, dark mode for child controls; the no-op WM_CTLCOLORSTATIC send is removed.
- windows/flattabctrl.h: MDI child frames paint their client area with the dark dialog brush in the dark theme.
- windows/SearchFrm.cpp: owner-drawn status-bar progress and its text use FlyTheme colors.
- client/FlyFeatures/GradientLabel.h: dark-theme gradient start/stop colors; the inactive color keeps the previous value in the light theme.
- windows/DimEdit.h: placeholder text uses the theme-aware COLOR_GRAYTEXT by default.
- Build/check not run in this environment (no Docker, no MSBuild in PATH); follow-up: Debug|x64+Release|x64 Rebuild and smoke run.

## 2026-12-20 (dark theme, round 3)
- windows/InputBox.cpp: WM_ERASEBKGND now delegates to DefWindowProc in the light theme; the window class uses COLOR_WINDOW brush again. The dark theme still fills the client area with FlyTheme::getDialogBrush(). This fixes the light-theme regression introduced by the earlier owner-background patch.

## 2026-12-20 (dark theme, round 4)
- windows/WaitingUsersFrame.cpp: owner-drawn transfer progress uses the dark-theme 3D shadow as its empty bar and the themed PROGRESS_COMPRESS_COLOR for the filled part; the original colors are kept in the light theme.
- windows/SearchFrm.cpp: the FlyServer info color switch uses SETTING(ERROR_COLOR) instead of hardcoded red.
- windows/flattabctrl.h: the unread-message counter uses SETTING(ERROR_COLOR) instead of hardcoded red.
- audited the remaining active RGB() literals in windows/: setTabColor() callers are no-ops in the current flattabctrl implementation, folder-tree color fields are unused, and the remaining literals belong to color pickers/defaults or dedicated graphics utilities.
- Build/check not run in this environment (no Docker, no MSBuild in PATH); follow-up: Debug|x64+Release|x64 Rebuild and smoke run.
## 2026-12-20 (dark theme + vendor, autonomous)
- Toolchain: switched to C++23 (`CMakeLists.txt` CMAKE_CXX_STANDARD=23, all vcxproj LanguageStandard=stdcpp23). No build verification.
- windows/SearchFrm.cpp, HubFrame.cpp, PublicHubsFrm.cpp, BaseChatFrame.cpp, CDMDebugFrame.cpp, TextFrame.h, NotepadFrame.h, ADLSearchFrame.h: in dark mode WM_CTLCOLOR* handlers use FlyTheme::handleCtlColor() for consistent dark background/text (including edit/filter controls); missing Colors.h includes added.
- client/sqlite: synced to SQLite 3.55.0 amalgamation via vendor-update.py (local sqlite_fly.h/pragma patches reapplied). vendor-update.py sqlite URL updated to 3.55.0.
- vendor check (dry-run): openssl remains pinned to 1.1.1x-dev (upstream latest is 3.x/4.1.x, major API/manifest jump; not bumped without Windows build validation); other vendored libs have no new pinned/tag releases in current manifests.
- client/ADLSearch.cpp, Client.cpp, ConnectionManager.cpp, DownloadManager.cpp: small C++ modernization (range-for / local refs) with no behavior change.
- Build/check not run: Docker/MSBuild unavailable in this environment; needs Windows rebuild (Debug|x64 + Release|x64) and smoke run.

## 2026-05-13 - Vendor libs sync (MediaInfoLib/ZenLib + others)

- Updated vendored libraries via `python vendor-update.py --no-commit ...` (Windows host, no Docker/build verification).
- `zenlib` (v0.4.41 pin): synced files from manifest and reapplied `vendor-patches/zenlib.patch` (30 files updated).
- `mediainfolib` (v26.10 pin): synced files from manifest and reapplied `vendor-patches/mediainfolib.patch` (110 files updated).
- Other vendors synced the same way: `wtl`, `zlib-ng`, `jsoncpp`, `maxminddb`, `boost`, `leveldb`, `bzip2`, `lua`, `libtorrent`, `snappy`, `sentry-native`, `selene` (mostly no version bump; local patches/manifests reapplied where configured).
- `openssl` was NOT updated here (separate OpenSSL 3.0.19 migration in progress; current pin remains 1.1.1x-dev).
- Verification not run: no Docker/MSBuild in this environment; no Windows rebuild/smoke test.
- Committed and pushed all current workspace changes for continuation on another machine (no Docker/MSBuild verification).

- Follow-up: `sqlite` vendored files synced to 3.55.0 amalgamation (3550000); `vendor-update.py` URL aligned to 3550000.
- Checked upstream versions: libtorrent 2.1.3, boost 1.93.0, lua 5.5.1, sentry-native 0.17.8, ZenLib 0.4.42, MediaInfoLib 26.12 available. Auto-bump not applied where local patches/manifests break (libtorrent 2.1.3 patch conflict; ZenLib 0.4.42 patch conflict; MediaInfoLib 26.12 removes tinyxml2/needs manifest+vcxproj update; boost/lua/sentry major jumps need validation). Kept tree in patched/synced state.


## 2026-12-21 (wxWidgets migration, branch wxWidget)

- Created branch `wxWidget` for WTL -> wxWidgets migration; stashed unrelated dark-theme WTL changes as `stash@{0}: On wxwidget: wip-dark-theme-uncommitted` (`AGENTS.md`, `windows/InputBox.cpp`, `windows/MainFrm.cpp`, `windows/OMenu.cpp`).
- Cleaned `AGENTS.md` (removed Docker/Ubuntu build rule); kept HISTORY/TODO and C++ naming rules (`m_`, `g_`, `p_`, `l_`).
- Built wxWidgets master as static x64 libs (v143, `/MT`) from `F:\src-git\wxWidgets` into `lib/vc_x64_lib` (no samples/tests/demos).
- Added standalone wx scaffold: `flylinkdc_wx.vcxproj`, `windows/wxwidgets.props`, `windows/wxFlylinkApp.*`, `windows/wxMainFrame.*` (AUI shell with menus/toolbar/status bar, transfers/log panes, start page).
- Added wx UI stubs/frames: `windows/wxHubFrame.*` (hub tab with chat/input/filter/users list), `windows/wxFavHubsFrame.*`, `windows/wxSearchFrame.*`; wired Quick Connect, Settings placeholder, Queue/FavHubs/Search actions.
- Verified: `MSBuild flylinkdc_wx.vcxproj /m /p:Configuration=Release /p:Platform=x64 /v:minimal` builds `compiled/FlylinkDC_wx_x64.exe`; smoke launch returned `running=True`.
- Core integration attempt (linking existing `client.lib` / calling dcpp startup) is blocked by ABI/dependency mismatch: missing `maxminddb` link input (symbols inside `client.lib`), `boost__type_index__abi` RTTI mismatch (`/GR-` core vs wx exe), unresolved GUI globals/symbols (`g_RAM_*`, `ToolbarManager::load/save`, `g_DisableTestPort`, `g_is_auto_open_queue`). Standalone scaffold restored to buildable state.

- Added more wx stub frames/panes and wired them into the AUI shell: `wxQueueFrame`, `wxTransfersPane`, `wxUsersFrame`, `wxFinishedFrame` (downloads/uploads), `wxADLSearchFrame`, `wxTextFrame` (Notepad/Stats); `wxMainFrame` now opens these from menus/toolbar.
- Re-verified standalone wx scaffold builds and smoke-runs after each step: `compiled/FlylinkDC_wx_x64.exe` (`MSBuild flylinkdc_wx.vcxproj /m /p:Configuration=Release /p:Platform=x64 /v:minimal`, `running=True`).
- Investigated core-link path: maxmind symbols are inside `vc17/x64/Release/client/client.lib` (no separate maxminddb.lib produced), but linking `client.lib` still fails due ABI/UI boundary (`boost__type_index__abi` RTTI mismatch and unresolved `g_RAM_*`/`g_DisableTestPort`/`g_is_auto_open_queue`/`ToolbarManager::load/save` from WTL/WinMain code). Kept scaffold standalone/buildable.
- Added `wxSettingsDialog` (tree+pages), `wxPMFrame` (stub), quick-search field in toolbar (opens search tab), refresh action, transfers pane toggle, UI timer/status polish, About dialog.
- Updated `wxSearchFrame` to accept initial query; `wxHubFrame` now opens a PM stub tab on user double-click.
- Verified build+smoke-run after changes: `MSBuild flylinkdc_wx.vcxproj /m /p:Configuration=Release /p:Platform=x64 /v:minimal` -> `compiled/FlylinkDC_wx_x64.exe`.
- Core integration still blocked (ABI/symbol boundary with existing `client.lib`); wx scaffold remains standalone and buildable.

- Added `wxPublicHubsFrame` and `wxWaitingUsersFrame` stubs and wired them into menus.
- Added tray icon (`wxFlylinkTaskBarIcon`) with restore/exit and left-double-click toggle; integrated into `wxMainFrame` lifecycle.
- Fixed `wxWaitingUsersFrame` missing include; rebuilt successfully after each step.
- Favorite Hubs stub now opens a hub tab on Connect/double-click (uses selected address row).
- Added `wxPublicHubsFrame`/`wxWaitingUsersFrame`/tray/PM wiring and kept scaffold building.
- Added `wxHashProgressFrame` stub and menu command.
- Added singleton page activation helper in `wxMainFrame` (prevents duplicate core tool windows).
- Verified build after refactor.
- Added `flylinkdc_wx_core.vcxproj` (experimental): links wx UI with existing `client.lib`/deps using `/GR` and `windows/wxCoreBridgeStubs.cpp` for WTL/GUI globals (`g_RAM_*`, `g_is_auto_open_queue`, `g_DisableTestPort`, `ToolbarManager::load/save`). Builds `compiled/FlylinkDC_wx_core_x64.exe` and smoke-runs.
- `dcpp::startup/shutdown` not wired yet in core-linked exe (needs safe GUI callback/init bridge); standalone `flylinkdc_wx.vcxproj` kept green.

- Built experimental `flylinkdc_wx_core.vcxproj`: wx UI linked with existing `client.lib`/deps (`/MT`, `/GR-`, v143) using `windows/wxCoreBridgeStubs.cpp` and `windows/wxFlylinkAppCore.cpp`; produces `compiled/FlylinkDC_wx_core_x64.exe`, smoke-run OK.
- `wxFlylinkAppCore.cpp` supports optional `--init-core` to call `dcpp::startup/preparingCoreToShutdown/shutdown` (default off for safety).
- Standalone `flylinkdc_wx.vcxproj` still builds; WTL project untouched.
- Remaining blockers: remove `/FORCE:MULTIPLE`, validate real core init/resources, continue real WTL->wx port (MainFrame/Hub/Queue/Search/Settings).
## 2026-12-27 - Release|x64 rebuild (MSBuild) - exe flylinkdc_x64.exe
- Build via MSBuild (vcvars64 + MSBuild.exe) of FlyLinkDC_2022.sln (Release|x64): all projects (boost, bzip2, client, zlib-ng, GdiOle, MediaInfoLib, ZenLib, openssl, libtorrent, lua, LevelDB, sentry-native, flylinkdc, MakeDefs) built; exit code 0; only warnings (C5054, C4456, C4756).
- exe compiled\flylinkdc_x64.exe created (22093824 bytes, PE/MZ header); ignored by .gitignore (case-insensitive match with compiled/FlyLinkDC_x64.exe), so not committed.
- Working tree changes committed: line-ending normalization (LF->CRLF), untracked vendor files, deletions (sentry-native transports, xbox toolchains).
## 2026-12-28 - httplib 0.72.0 как замена Windows HTTP-клиента + шаги порки platform-слоя ядра

- Адаптирован `httplib` (cpp-httplib 0.72.0, MIT, Yuji Hirose) для замены WinInet: `httplib/httplib.h`, `httplib/httplib.cc` компилируются на GCC 13 (`-std=c++17 -DCPPHTTPLIB_OPENSSL_SUPPORT`, установлены `openssl-devel zlib-devel`).
- Добавлен адаптер `client/FlyHttp.h/.cpp`: разбор URL (http/https, IPv6, порт), User-Agent, таймауты (connect/io), proxy, `Cache-Control`, redirect, TLS-проверка сертификата, GET/POST с потоковым приёмом тела, отмена по `ChunkCallback` (`isUserCancel!`), кастомные ответные заголовки.
- `CFlyHTTPDownloader` (`client/Util.h/.cpp`) использует `FlyHttp` при `#ifdef FLYLINKDC_USE_HTTPLIB`; WinInet-ветка остаётся fallback. `<wininet.h>` убран из `client/Util.h`, `CustomMenuManager.cpp`, `RSSManager.cpp` в httplib-сборке (на Windows остаётся под `#ifndef FLYLINKDC_USE_HTTPLIB`).
- `CFlyServerJSON::postQuery` (`client/FlyFeatures/flyServer.cpp`) на `FlyHttp` при `FLYLINKDC_USE_HTTPLIB`; decode (zlib/gzip/plain) вынесен в `decodeFlyServerResponse`.
- Подключено к сборкам: `client_2022.vcxproj` (+ `.filters`) — `httplib/httplib.cc`, `client/FlyHttp.cpp`, `CPPHTTPLIB_OPENSSL_SUPPORT`; `wx-linux/CMakeLists.txt` — цель `flyhttp` (lib) + `flyhttp_test` (`OpenSSL::SSL`, `Threads::Threads`). На Windows `FLYLINKDC_USE_HTTPLIB` остаётся отключённым до проверки MSVC.
- Тест адаптатора на Linux против локального HTTP-сервера (`build-wx/flyhttp_test`): GET, POST, кастомные заголовки, таймаут, отмена, неверный URL — все PASS.
- Решено: для файловых операций в POSIX-порке ядра использовать `std::filesystem` (вместо Win32 API); Windows-пути остаются без изменений.
- Заменены вхождения `__int64`/`unsigned __int64` на `int64_t`/`uint64_t` во core-файлах
- `client/w.h` (POSIX): добавлены шимы для `File.h` (`GENERIC_READ/WRITE`, `FILE_ATTRIBUTE_DIRECTORY`, `FILETIME`, `WIN32_FIND_DATA`); `client/Util.h` wstring-версии `ReplaceAll*` переписаны без `std::replace` (значение типа `wchar_t` невозможно).
- `client/File.h/.cpp`: POSIX-реализация (std::filesystem + POSIX fd) под `#ifndef _WIN32`; Win32-ветка сохранена. Упрощённые TODO: точный wildcard/таймстампы/симлинки/FileFindIter.
- `client/Text.cpp`: POSIX-ветки `acpToWide/wideToAcp/utf8ToWide/wideToUtf8` (UTF-8) без Win32 API.
- Доп. Win32-include под `#ifdef _WIN32`: `idna/punycode.{h,cpp}`, `HashManager.cpp` (winioctl), `WildcardsReg.h`, `cperformance.h`, `debug.cpp`, `CompatibilityManager.cpp` (ImageHlp/psapi/iphlpapi/direct), `WinFirewall.cpp`. `compiler_flylinkdc.h` сделан безопасным для GCC.
- `client/Socket.cpp`: _snprintf/SD_BOTH/getDefaultGateWay POSIX-stub.
- Probe (g++ -fsyntax-only): `File.cpp` компилируется на Linux (0 ошибок).
- `client/FsUtils.h/.cpp`: Win32-часть под `#ifdef _WIN32`, POSIX-заглушка для компиляции.
- `client/Util.h`: `SysPaths` enum сделан общим для всех платформ.
- `client/Util.cpp`: частичный POSIX-port (`initialize` seed/locale/sys paths, `getModuleFileName` через /proc/self/exe) под `#ifdef _WIN32`/`#else`; полная компиляция Util.cpp на Linux ещё не завершена.
- `client/CFlyThread.h`: `m_stateCv` mutable (фикс const-correctness для `is_active()` на POSIX).
- Probe (g++ -std=c++17 -fsyntax-only, Linux): проходят `BaseUtil.cpp`, `TimerManager.cpp`, `Text.cpp`, `File.cpp`, `Socket.cpp`, `Exception.cpp`, `CFlyThread.cpp`, `SimpleXML.cpp`; `Util.cpp` пока даёт множественные Win32-ошибки (ожидаемо). (CFlylinkDBManager, ShareManager, HashManager, util_flylinkdc.h, CFlyMediaInfo, XMLParser, QueueManager, flyServer и др.).
- Аудит (subagent) оставшихся Win32-зависимостей в `client/`: незащищённые Windows include (`idna/punycode.{h,cpp}`, `HashManager.cpp` <winioctl.h>, `CompatibilityManager.cpp` (ImageHlp/psapi/iphlpapi/direct), `FlyFeatures/CProgressDlg.h`, `FlyFeatures/WinFirewall.cpp`, `WildcardsReg.h`, `cperformance.h`, `debug.cpp`) и API-вызовы (FindFirstFileEx/RegOpenKeyEx/SHGetFolderPath/InternetOpen/GetModuleFileName/GetProcessMemoryInfo и др.); порядок работ: Util.h wininet -> httplib, file I/O -> std::filesystem, registry -> конфиг.
- Порка platform-слоя `client/` (первые шаги, Windows-пути не изменены): `client/w.h` (#ifdef _WIN32 + POSIX-слой: псевдотипы, `WINAPI`, `GetTickCount`, `GetLastError`, `InterlockedExchange`, макросы `_stricmp/_strnicmp`, `NUMBERFMT`, `MAX_PATH`, `INFINITE`, `_TRUNCATE`, `_snprintf_s`), `client/Text.h` (`#include <tchar.h>` под `_WIN32`, `_T('\x85')` -> `_T('\u2026')`), `client/CFlyThread.h/.cpp` + `client/Semaphore.h` (POSIX — `std::thread`/`std::mutex` вместо Win32 API), `client/Socket.h/.cpp` (POSIX-слой socket, `setBlocking` через `fcntl`), исправлены MSVC-специфичные токены `##(` в `client/OnlineUser.h`/`client/ClientManager.h`, backslash-include в `client/sqlite/sqlite3x.hpp`, `..\boost\boost\logic\tribool.hpp` -> `<boost/logic/tribool.hpp>` (Socket.h, MappingManager.h, SettingsManager.h), `what() const noexcept` в `client/Exception.h`.

## 2026-12-27 (macOS build attempt, branch wxWidget)

- Переключено на ветку `wxWidget` (локальная ветка отслеживает `origin/wxWidget`).
- Проверена среда macOS arm64 (macports установлен, cmake есть, wxWidgets не установлен).
- Попытка конфигурации CMake (`cmake -S . -B /tmp/flylinkdc-wx-build`) на macOS: CMakeLists.txt ориентирован на Windows (жёсткие пути mingw, Windows-дефайны/библиотеки, нет macOS/wx target) — конфигурация не проходит (не найдены LEVELDB_LIBRARY/LIBTORRENT_LIBRARY/MEDIAINFO_LIBRARY/ZEN_LIBRARY/ZLIB_LIBRARY).
- Минимальная правка переносимости точки входа wx: `windows/wxFlylinkApp.cpp` и `windows/wxFlylinkAppCore.cpp` — `WinMain`/winsock2 обёрнуты в `#ifdef _WIN32`, на не-Windows используется `wxIMPLEMENT_APP(...)`.
- Для сборки на Mac через MacPorts требуется установка wxWidgets (см. команды в сессии); полноценная сборка клиента/GUI на macOS дополнительно блокируется Windows-зависимым кодом (`client/stdinc.h`, WinAPI) и Windows-ориентированным CMake.
- Добавлен минимальный macOS smoke-app `windows/wxMacSmoke.cpp` (без client/WinAPI). Успешно собран arm64 бинарник: `/tmp/flylinkdc-wx-mac/FlylinkDC_wx_mac_smoke` (Mach-O 64-bit arm64, wxWidgets 3.2.12 из MacPorts).
- По решению пользователя для сокетов использовать `sockpp` (https://github.com/pavel-pimenov/sockpp.git). Вендорен `sockpp/` из upstream commit `b614a77` (без `.git`).
- Начат кроссплатформенный минимальный клиент (macOS/Linux, без MediaInfoLib): `windows/wxMiniMain.cpp` (wxWidgets GUI). Сеть хаба — через vendored `sockpp` (NMDC: $Lock/$Key/$ValidateNick/Hello/chat). Торренты — через system `libtorrent-rasterbar` (MacPorts) при наличии; опционально по `FLYLINKDC_WITH_LIBTORRENT`.
- CMakeLists.txt: добавлен macOS/Linux branch (wx-config, sockpp static, pkg-config libtorrent-rasterbar, target `flylinkdc_mini` + `flylinkdc_wx_mac_smoke`).
- Проверка на macOS arm64: `cmake --build ... --target flylinkdc_mini` успешно; бинарник `/tmp/flylinkdc-cmake-mac2/flylinkdc_mini` (Mach-O arm64), линкуется с wxWidgets 3.2.12, libtorrent-rasterbar 2.1.3, OpenSSL 3.
- Добавлен `docs/BUILD_MINI_MAC_LINUX.md` с командами зависимостей/сборки (MacPorts + Linux).
- Чистая пересборка на macOS arm64 после установки зависимостей: `flylinkdc_wx_mac_smoke` и `flylinkdc_mini` собраны успешно (Mach-O arm64).
- `wxMiniMain.cpp`: добавлены ADC (auto-detect, ISID/HSUP/BINF/BMSG/STA/RES), NMDC улучшения ($BadNick/$GetPass/$HubTopic/$SR), поиск по хабу (NMDC passive / ADC BSCH), поле пароля, сохранение/загрузка настроек (wxStandardPaths), выбор .torrent через диалог, меню File/Save settings. Пересборка `flylinkdc_mini` успешна.
- `wxMiniMain.cpp`: добавлен список пользователей (NMDC $NickList/$MyINFO/$Quit/$Hello, ADC BINF/IQUI, SID->nick map), отображение ников в ADC-чате, панель результатов поиска (SR/RES). Сборка `flylinkdc_mini` успешна.
- `wxMiniMain.cpp`: рефакторинг на вкладки хабов (`wxNotebook` + `MiniHubPanel`), несколько одновременных подключений; PM по двойному клику пользователя (NMDC $To:, ADC DMSG/EMSG); обработка входящих ADC DMSG/EMSG; настраиваемый путь сохранения торрентов; конфиг хранит несколько хабов (hub0/nick0/password0...). Сборка `flylinkdc_mini` успешна.
- `wxMiniMain.cpp`: избранные/сохранённые хабы с автоподключением (autoconnectN), rename tab / connect all / disconnect all; результаты поиска в таблице (wxListCtrl, NMDC/ADC базовый парсинг), двойной клик копирует строку результата; очистка результатов при новом поиске. Сборка `flylinkdc_mini` успешна.
- `wxMiniMain.cpp`: менеджер хабов (диалог: список/удаление/toggle autoconnect/connect), автоподключение по флагу autoconnectN, обновление названия вкладки по NMDC $HubName.
- Портируемость (фундамент): `client/w.h` и `client/stdinc.h` получили POSIX-ветки (#ifdef _WIN32) — базовые typedef/stubs и strcasecmp/wcscasecmp вместо _stricmp/_wcsicmp; Windows-ветка сохранена. Это подготовка к компиляции legacy client на macOS/Linux (полный порт ещё не завершён).
- Probe-компиляция legacy `client/Text.cpp` на macOS/clang: после правок `compiler_flylinkdc.h` (stdint/guard BOOST_USE_WINDOWS_H) и `compiler.h` (accept clang) следующий блокер — `client/Util.h` тянет `wininet.h` (Windows-only). Зафиксировано как следующий шаг портирования core.

## 2026-12-28 - Слияние `origin/wxWidget` (Linux core POSIX port, 7 коммитов до `27786d25`) с локальными macOS-изменениями
- Выполнен `git pull --ff-only` (`7b6f1f4a` -> `27786d25`) с предварительным `git stash` локальных незакоммиченных правок и последующим `git stash pop` (бэкап патча сохранён во временной папке вне репозитория). Untracked-файлы (`sockpp/`, `docs/BUILD_MINI_MAC_LINUX.md`, `windows/wxMiniMain.cpp`, `windows/wxMacSmoke.cpp`) не пересекались с входящими и не затрагивались.
- Входящие изменения: `httplib` 0.72.0 + `client/FlyHttp.{h,cpp}`, `wx-linux/CMakeLists.txt` + `flylinkdc_core` (POSIX-порт ядра `client/`: `File`, `Text`, `Socket`, `CFlyThread`, `Semaphore`, `w.h` и др.), правки регистрозависимых include и `__int64` -> `int64_t`, `windows/wx*.cpp` отвязаны от `stdinc.h`/`windows.h` (часть).
- Разрешены конфликты слияния локальных macOS-правок с Linux-правками (сохранена работоспособность обеих ветвей):
  - `client/w.h`: объединён единый POSIX-слой (один набор typedef/using, `TCHAR = wchar_t` для совместимости с `tstring`/`UNICODE`, `GetTickCount` на `steady_clock`, `Sleep` через `nanosleep`, `InterlockedExchange`, `_stricmp`/`_wcsicmp` и прочие шимы Linux-слоя, добавлены `<cstdio>`, `<cstdlib>`, `<cwchar>`, `<functional>` для надёжной компиляции на clang/macOS). Устранены дубли классов `CFlyTickDelta`/`CFlySafeGuard`, функций `GetTickCount`/`Sleep` и макросов `WM_SPEAKER*`. Windows-ветка (`_WIN32`) не изменена.
  - `client/stdinc.h`: взята версия upstream — `stricmp`/`strnicmp` остаются на исходном месте через `_stricmp`/`_strnicmp`/`_wcsicmp`/`_wcsnicmp` (POSIX-маппинг в `w.h`), без переноса include-блоков и дублирования веток.
  - `windows/wxFlylinkApp.cpp`: `#include <windows.h>` сохранён внутри `#ifdef _WIN32` (как и в `wxFlylinkAppCore.cpp` — guard для winsock2/`WinMain`/`wxIMPLEMENT_APP`).
  - `HISTORY.md`, `TODO.md`: сохранены и Linux-, и macOS-записи.
- Автослияние без конфликтов (проверено семантически): `client/compiler.h` (добавлена ветка `__clang__`), `client/compiler_flylinkdc.h` (`int8_t`..`uint64_t` через `<cstdint>` кроме MSVC, `BOOST_USE_WINDOWS_H` под `_WIN32`), корневой `CMakeLists.txt` (локальная ветка минимальных целей `flylinkdc_mini`/`flylinkdc_wx_mac_smoke` завершается `return()` и не пересекается с `wx-linux/CMakeLists.txt`), `windows/wxFlylinkAppCore.cpp`.
- Проверка на macOS arm64 после слияния: CMake-цели `flylinkdc_wx_mac_smoke` и `flylinkdc_mini` успешно пересобраны (Mach-O arm64); syntax-only probe на Apple clang (`-std=c++17 -DUNICODE -D_UNICODE -DFLYLINKDC_USE_HTTPLIB` и флагами `flylinkdc_core`) для `w.h` (standalone), `client/BaseUtil.cpp`, `client/Text.cpp`, `client/SimpleXML.cpp` — **PASS** (0 ошибок; `Text.cpp` теперь проходит и на macOS благодаря httplib-ветке `Util.h` из Linux-порта). Сборка `wx-linux/CMakeLists.txt` (`flylinkdc_core` / `flylinkdc_wx`) на macOS не проверялась (требует Linux-окружения; цель рассчитана на Linux).
