# FMTX Plus — Hi-Fi 25 kHz FM Transmitter for Flipper Zero

[**English**](#english) · [**Русский**](#русский)

An upgraded fork of [yo3gnd/fmtx](https://github.com/yo3gnd/fmtx) engineered to squeeze clean, punchy **25 kHz Wide FM** broadcast audio out of Flipper Zero's internal or external CC1101 (e.g., EBYTE E07-433M20S) — complete with independent Ext/Int crystal calibration, continuous carrier between tracks, shuffle, seek, startup Bluetooth safeguard, and a cross-platform audio preparation tool.

## English

> \[!WARNING\]
> **Disconnect Flipper Zero from your phone (turn off Bluetooth) before transmitting!**
> While Flipper Zero is connected to a phone over Bluetooth (Flipper Mobile App / BLE), RF transmission in `fmtx-plus` will not start. Turn off Bluetooth on Flipper (or disconnect the phone), then start playback again.

> \[!IMPORTANT\]
> **Convert ALL your tracks with `tools/fmtx_convert.py` before copying them to your Flipper Zero!**
> Raw MP3 files (VBR, Xing headers, ID3 tags, 44.1/48 kHz stereo, inconsistent loudness) will sound quiet, distorted, or trigger decoder errors on Flipper Zero.
> Put `fmtx_convert.py` into your music folder, run `python fmtx_convert.py` (Windows / Linux / macOS, requires `ffmpeg`), and press **`1`** — originals are safely moved to `Music-Backup/`, and Flipper-ready 32 kHz mono CBR MP3s are written right into the same folder.

### Upstream `yo3gnd/fmtx` vs `fmtx-plus`

| Feature | Original `yo3gnd/fmtx` | `fmtx-plus` | 
| ----- | ----- | ----- | 
| **RF GFSK bitrate** | 48 kbit/s | **96 kbit/s** (`MDMCFG4=0x6B`, `MDMCFG3=0xE4`, exact `125 µs / 12 bit` timing) | 
| **Sigma-Delta modulator** | 1st-order | **2nd-order Error-Feedback (EF2) + Linear Interpolation (LERP)** (\~+13.5 dB SNR) | 
| **DSP sample rate** | 8 kHz | **16 kHz** (exact 2:1 from 32 kHz MP3, +6 dB highs @ 3.2–3.5 kHz, zero aliasing) | 
| **USB Audio mode** | 8 kHz (`48k / 6`) | **16 kHz** (`48k / 3`) | 
| **FM deviation & band** | Narrow 12.5 kHz | **Wide 25 kHz** (`DEVIATN=0x15`, ±5.16 kHz FSK / ±3.22 kHz peak audio, 150–3600 Hz) | 
| **Silence & dynamics** | Basic compressor | **16 kHz pre-emphasis**, scaled compressor + **soft noise gate** for clean pauses | 
| **Crystal calibration** | None | **Independent `FIX Ext Offset` & `FIX Int Offset`** (±50 kHz, 100 Hz step, `config.bin` v4) | 
| **Track transitions** | Carrier drop / OTG reset | **Continuous carrier** between tracks & during seek (no squelch clicks) | 
| **Playback features** | Single file | **Folder autoplay, Shuffle (`[RND]`), Single-track repeat, `±5s` seek, `error_streak` guard** | 
| **Bluetooth TX safeguard** | None | **Startup BT Warning** (`OK` for session, Hold `<` 3s to disable permanently, Settings toggle) | 
| **Audio prep tool** | Manual ffmpeg | **Included cross-platform `tools/fmtx_convert.py`** (2-pass loudnorm + adaptive EQ) | 

### Key Features & Controls

* **Audio & RF Stack (25 kHz Wide):** Designed for handhelds and receivers set to **Wide (25 kHz)** FM (e.g., Quansheng UV-K5, TYT MD-390, SDRs).

* **Independent Ext / Int Frequency Offset:** Cheap external CC1101 / EBYTE modules often drift several kHz off-frequency. Open **Settings → `FIX Ext Offset`** or **`FIX Int Offset`** to tune in 100 Hz steps up to `±50 kHz` without touching the other radio.

* **Startup Bluetooth Warning:** Shown on launch to prevent silent TX failures when a phone is connected over BLE:

  * **`OK` (short press):** Acknowledge for the current session only (won't pop up again until next launch)

  * **`<` (hold 3 seconds):** Permanently disable the warning with a live progress bar (saved in `apps_data/fmtx/bt-warn.bin`, survives reboots without touching `config.bin`)

  * **`Back`:** Exit app cleanly

  * **Settings → `BT Warning`:** `On` / `Off` toggle to re-enable or disable anytime

* **Player Controls:**

  * **`<` / `>` (short press):** Previous / Next track

  * **`<` / `>` (hold):** Seek `-5s` / `+5s` without dropping the carrier or resetting OTG power

  * **`Up` (hold):** Toggle single-track repeat

  * **Settings → Shuffle:** `Off` / `On` (displays `[RND]` on the player screen)

### Installation

1. Download the prebuilt `fmtx.fap` from [Releases](https://github.com/android2156/fmtx-plus/releases) (built for Target 7, FAP API `88.19` — compatible with Unleashed `unl-094-e` / `unlshd-098` (API `88.39`), Momentum, and Official Firmware `88.19+`).

2. Copy `fmtx.fap` to your Flipper Zero SD card: `/ext/apps/Sub-GHz/fmtx.fap`.

3. Prepare your music folder with `tools/fmtx_convert.py` and copy the resulting `.mp3` files to `/ext/music/` (or any folder on SD).

### Preparing Music (`tools/fmtx_convert.py`)

Requires Python 3.10+ and `ffmpeg` in `PATH`:

* **Windows:** `winget install Gyan.FFmpeg` (then restart terminal)

* **Linux (Debian / Ubuntu / Mint):** `sudo apt update && sudo apt install -y ffmpeg`

* **macOS:** `brew install ffmpeg`

Usage:

```
# Place fmtx_convert.py in your music folder (or pass folder path)
python fmtx_convert.py

# Optional: narrow 12.5 kHz profile
python fmtx_convert.py --mode 12k

```

The script lists all detected audio files (`.mp3`, `.opus`, `.flac`, `.wav`, `.m4a`, `.ogg`, etc.), asks you to press **`1`** to start or **`0`** to exit, verifies every output MP3 frame-by-frame, moves originals into `Music-Backup/`, and saves clean Flipper-ready MP3s into the same folder.

### Building from Source

```
git clone https://github.com/android2156/fmtx-plus.git
cd fmtx-plus
ufbt

```

Compiled binary will appear at `dist/fmtx.fap`.

## Русский

> \[!WARNING\]
> **Отключите Flipper Zero от телефона (выключите Bluetooth) перед запуском передачи!**
> Если Флиппер подключён к телефону по Bluetooth (Flipper Mobile App / BLE), передача в `fmtx-plus` не запустится. Выключите Bluetooth на Флиппере (быстрее всего через Quick Settings по `Up`) или разорвите связь с телефоном — после этого передача стартует нормально.

> \[!IMPORTANT\]
> **Обязательно прогоняйте ВСЕ треки через `tools/fmtx_convert.py` перед заливкой на Flipper Zero!**
> Обычные MP3 (VBR, заголовки Xing, теги ID3, стерео 44.1/48 кГц, разная громкость) будут звучать тихо, с перегрузом или вызывать ошибки декодера на Флиппере.
> Положите `fmtx_convert.py` в папку с музыкой, запустите `python fmtx_convert.py` (Windows / Linux / macOS, нужен `ffmpeg`) и нажмите **`1`** — оригиналы безопасно переедут в `Music-Backup/`, а готовые для эфира MP3 (32 кГц моно CBR) появятся в этой же папке.

### Сравнение: оригинал `yo3gnd/fmtx` vs `fmtx-plus`

| Параметр | Оригинал `yo3gnd/fmtx` | `fmtx-plus` | 
| ----- | ----- | ----- | 
| **Битрейт RF (GFSK)** | 48 кбит/с | **96 кбит/с** (`MDMCFG4=0x6B`, `MDMCFG3=0xE4`, точная сетка `125 мкс / 12 бит`) | 
| **Sigma-Delta модулятор** | 1-го порядка | **2-го порядка (EF2) + линейная интерполяция (LERP)** (\~+13.5 дБ к SNR) | 
| **Частота DSP** | 8 кГц | **16 кГц** (ровно 2:1 из 32 кГц MP3, +6 дБ верхов на 3.2–3.5 кГц, без алиасинга) | 
| **USB-аудио** | 8 кГц (`48k / 6`) | **16 кГц** (`48k / 3`) | 
| **Полоса и девиация** | Узкая 12.5 кГц | **Wide 25 кГц** (`DEVIATN=0x15`, ±5.16 кГц FSK / ±3.22 кГц пик аудио, 150–3600 Гц) | 
| **Паузы и динамика** | Базовый компрессор | **Pre-emphasis под 16 кГц**, адаптированный компрессор + **мягкий noise gate** | 
| **Калибровка кварца** | Нет | **Независимые `FIX Ext Offset` и `FIX Int Offset`** (±50 кГц, шаг 100 Гц, `config.bin` v4) | 
| **Смена треков** | Сброс несущей / OTG | **Непрерывная несущая** между треками и при перемотке (шумодав не хлопает) | 
| **Функции плеера** | Один файл | **Автопереход по папке, Shuffle (`[RND]`), повтор трека, перемотка `±5s`, защита от битых файлов** | 
| **Защита от активного BT** | Нет | **Стартовая плашка BT Warning** (`OK` на сеанс, удержание `<` 3с отключает навсегда, тумблер в Settings) | 
| **Подготовка треков** | Вручную | **Кроссплатформенный `tools/fmtx_convert.py`** (2-проходный loudnorm + адаптивный EQ) | 

### Основные возможности и управление

* **Звук под Wide 25 кГц:** Заточено под приёмники и рации в широкой полосе **Wide (25 kHz)** (Quansheng UV-K5, TYT MD-390, SDR и т.д.).

* **Независимая калибровка Ext / Int:** У внешних модулей CC1101 / EBYTE часто уплывает кварц на несколько кГц. В **Settings → `FIX Ext Offset`** и **`FIX Int Offset`** частота корректируется с шагом 100 Гц в пределах `±50 кГц` раздельно для внешнего и внутреннего передатчика.

* **Стартовое предупреждение о Bluetooth:** Показывается при запуске, чтобы напоминать отключить Флиппер от телефона перед передачей:

  * **`OK` (короткое нажатие):** подтвердить на текущий сеанс (в этом запуске больше не появится, при следующем запуске покажется снова)

  * **`<` (удержание 3 секунды):** отключить плашку навсегда с живым прогресс-баром (сохраняется в `apps_data/fmtx/bt-warn.bin`, переживает перезагрузку и не трогает `config.bin`)

  * **`Back`:** чистый выход из приложения

  * **Settings → `BT Warning`:** переключатель `On` / `Off`, чтобы вернуть или отключить плашку в любой момент

* **Управление в плеере:**

  * **`<` / `>` (короткое нажатие):** предыдущий / следующий трек

  * **`<` / `>` (удержание):** перемотка `-5s` / `+5s` без сброса несущей и перезагрузки OTG

  * **`Up` (удержание):** повтор текущего трека

  * **Settings → Shuffle:** случайный порядок треков (`[RND]` на экране)

### Установка

1. Скачай готовый `fmtx.fap` из раздела [Releases](https://github.com/android2156/fmtx-plus/releases) (собран под Target 7, FAP API `88.19` — совместим с Unleashed, включая `unl-094-e` и `unlshd-098` / API `88.39`, Momentum и Official Firmware `88.19+`).

2. Скопируй `fmtx.fap` на SD-карту Флиппера: `/ext/apps/Sub-GHz/fmtx.fap`.

3. Прогони свою папку с музыкой через `tools/fmtx_convert.py` и скопируй готовые `.mp3` на SD-карту.

### Подготовка музыки (`tools/fmtx_convert.py`)

Нужен Python 3.10+ и `ffmpeg` в `PATH`:

* **Windows:** `winget install Gyan.FFmpeg` (после установки перезапусти терминал)

* **Linux (Debian / Ubuntu / Mint):** `sudo apt update && sudo apt install -y ffmpeg`

* **macOS:** `brew install ffmpeg`

Запуск:

```
# Положи fmtx_convert.py в папку с музыкой (или передай путь к папке аргументом)
python fmtx_convert.py

# Запасной профиль под узкий канал 12.5 кГц
python fmtx_convert.py --mode 12k

```

Скрипт покажет список всех найденных аудиофайлов (`.mp3`, `.opus`, `.flac`, `.wav`, `.m4a`, `.ogg` и др.), попросит нажать **`1`** для старта или **`0`** для выхода, покадрово проверит каждый готовый MP3, перенесёт оригиналы в `Music-Backup/` и сохранит готовые файлы прямо в папку запуска.

### Сборка из исходников

```
git clone https://github.com/android2156/fmtx-plus.git
cd fmtx-plus
ufbt

```

Готовый `.fap` появится в `dist/fmtx.fap`.

## Credits & License

* Based on the original [yo3gnd/fmtx](https://github.com/yo3gnd/fmtx) project.

* Co-authored by: Gemini Neon, Qwen4-MAX