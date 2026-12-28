# FlylinkDC mini (macOS / Linux)

Минимальный кроссплатформенный клиент (wxWidgets + sockpp + libtorrent-rasterbar).
Поддерживает: подключение к NMDC/ADC hub (авто-детект, чат), поиск по хабу (базовый), добавление magnet/.torrent и скачивание.
MediaInfoLib отключена.

## Зависимости (MacPorts, macOS)

```bash
sudo port install wxWidgets-3.2 libtorrent-rasterbar boost191 openssl3 pkgconfig cmake
```

Проверка wx-config:

```bash
/opt/local/Library/Frameworks/wxWidgets.framework/Versions/wxWidgets/3.1/bin/wx-config --version
```

## Зависимости (Debian/Ubuntu Linux)

```bash
sudo apt install build-essential cmake pkg-config libwxgtk3.2-dev libtorrent-rasterbar-dev libboost-dev libssl-dev
```

## Сборка

```bash
mkdir -p build-mini && cd build-mini
cmake <path-to-flylinkdc-r6xx> -DCMAKE_BUILD_TYPE=Release
cmake --build . --target flylinkdc_mini -j$(sysctl -n hw.ncpu 2>/dev/null || nproc)
./flylinkdc_mini
```

## Примечания

- Цель `flylinkdc_mini` — минимальный порт (NMDC чат + торрент-загрузка), не полный Windows/DC++ core.
- Сеть хаба использует vendored `sockpp` (`sockpp/`).
- Торренты используют system `libtorrent-rasterbar` (определяется через `pkg-config`).
- MediaInfoLib в этом таргете отключена.
