#!/usr/bin/env python3
"""
flipperfm_mint.py — Адаптивный многопоточный конвертер аудио для Flipper Zero (fmtx)
Оптимизирован под Linux Mint и прошивку fmtx Hi-Fi 25 кГц:
  - Режим по умолчанию 25k (Hi-Fi 25 кГц): полоса 130–3600 Гц, громкость -14..-15 LUFS,
    пики -1.5..-2.0 dBFS, 64 kbps CBR 32 kHz mono MPEG-1 Layer III (без удушения динамики и ВЧ)
  - Запасной режим --mode 12k для узких каналов 12.5 кГц (300–3000 Гц, -17..-18.5 LUFS)
  - 2-проходный анализ каждого трека (громкость, динамика LRA, яркость ВЧ)
  - Чистый MPEG-1 Layer III (без Xing/reservoir/ID3) для стабильной работы fmtx
  - Транслитерация и очистка имён файлов под FAT32 Флиппера (с защитой от коллизий)
  - Полная проверка каждого готового MP3 по кадрам перед удалением исходника из input
"""

import argparse
import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

AUDIO_EXTS = {".mp3", ".m4a", ".opus", ".ogg", ".wav", ".flac", ".aac", ".webm", ".mp4", ".wma"}

TRANSLIT_MAP = {
    "а": "a", "б": "b", "в": "v", "г": "g", "д": "d", "е": "e", "ё": "e",
    "ж": "zh", "з": "z", "и": "i", "й": "y", "к": "k", "л": "l", "м": "m",
    "н": "n", "о": "o", "п": "p", "р": "r", "с": "s", "т": "t", "у": "u",
    "ф": "f", "х": "h", "ц": "ts", "ч": "ch", "ш": "sh", "щ": "sch",
    "ъ": "", "ы": "y", "ь": "", "э": "e", "ю": "yu", "я": "ya",
}


def sanitize_filename(stem: str, keep_cyrillic: bool = False, max_len: int = 52) -> str:
    stem = stem.replace("—", "-").replace("–", "-").replace("−", "-")
    if not keep_cyrillic:
        out_chars = []
        for ch in stem:
            low = ch.lower()
            if low in TRANSLIT_MAP:
                rep = TRANSLIT_MAP[low]
                out_chars.append(rep.capitalize() if ch.isupper() and rep else rep)
            else:
                out_chars.append(ch)
        name = "".join(out_chars)
        name = re.sub(r"[^A-Za-z0-9 _\-\(\)\[\]]+", "", name)
    else:
        name = re.sub(r'[<>:"/\\|?*\x00-\x1f]+', "", stem)

    name = re.sub(r"\s+", " ", name).strip(" .-_")
    if not name:
        name = "track"
    if len(name) > max_len:
        name = name[:max_len].rstrip(" .-_")
    return name or "track"


def run_cmd(cmd: list[str]) -> subprocess.CompletedProcess:
    return subprocess.run(
        cmd,
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        encoding="utf-8",
        errors="replace",
    )


def measure_volumedetect(src: Path, af: str) -> tuple[float | None, float | None]:
    res = run_cmd([
        "ffmpeg", "-nostdin", "-hide_banner", "-i", str(src),
        "-vn", "-sn", "-dn", "-af", f"{af},volumedetect",
        "-f", "null", "-",
    ])
    mean_m = re.search(r"mean_volume:\s*(-?[0-9.]+)\s*dB", res.stderr)
    max_m = re.search(r"max_volume:\s*(-?[0-9.]+)\s*dB", res.stderr)
    mean_v = float(mean_m.group(1)) if mean_m else None
    max_v = float(max_m.group(1)) if max_m else None
    return mean_v, max_v


def measure_loudnorm(src: Path, pre_af: str, target_i: float, target_tp: float, target_lra: float) -> dict | None:
    af = f"{pre_af},loudnorm=I={target_i}:TP={target_tp}:LRA={target_lra}:print_format=json"
    res = run_cmd([
        "ffmpeg", "-nostdin", "-hide_banner", "-i", str(src),
        "-vn", "-sn", "-dn", "-af", af,
        "-f", "null", "-",
    ])
    if res.returncode != 0:
        return None
    matches = re.findall(r"\{[^{}]*\"input_i\"[^{}]*\}", res.stderr, flags=re.DOTALL)
    if not matches:
        return None
    try:
        data = json.loads(matches[-1])
        for k in ("input_i", "input_tp", "input_lra", "input_thresh", "target_offset"):
            val = float(data[k])
            if not (-99.0 <= val <= 99.0):
                return None
        return data
    except Exception:
        return None


def verify_output_mp3(mp3_path: Path) -> tuple[bool, str, float | None, float | None, float | None]:
    if not mp3_path.exists():
        return False, "файл не создан", None, None, None
    size = mp3_path.stat().st_size
    if size <= 1024:
        return False, f"слишком маленький размер ({size} Б)", None, None, None

    probe = run_cmd([
        "ffprobe", "-v", "error",
        "-select_streams", "a:0",
        "-show_entries", "stream=codec_name,sample_rate,channels:format=duration",
        "-of", "json",
        str(mp3_path),
    ])
    if probe.returncode != 0:
        return False, "ffprobe не смог прочитать файл", None, None, None
    try:
        info = json.loads(probe.stdout)
        stream = info["streams"][0]
        dur = float(info["format"]["duration"])
        if stream.get("codec_name") != "mp3":
            return False, f"не mp3 ({stream.get('codec_name')})", None, None, None
        if int(stream.get("channels", 0)) != 1:
            return False, "не моно", None, None, None
        if dur < 0.5:
            return False, f"слишком короткий ({dur:.2f} с)", None, None, None
    except Exception as e:
        return False, f"ошибка метаданных: {e}", None, None, None

    dec = run_cmd([
        "ffmpeg", "-nostdin", "-v", "error", "-i", str(mp3_path),
        "-f", "null", "-",
    ])
    if dec.returncode != 0 or dec.stderr.strip():
        err_line = dec.stderr.strip().splitlines()[0] if dec.stderr.strip() else "ошибка декодера"
        return False, f"битый поток MP3: {err_line}", None, None, dur

    mean_v, max_v = measure_volumedetect(mp3_path, "anull")
    return True, "ok", mean_v, max_v, dur


def process_one(args_tuple: tuple[Path, Path, bool, int, str]) -> dict:
    src, out_path, keep_input, worker_idx, mode = args_tuple
    tmp_path = out_path.parent / f".converting_{os.getpid()}_{worker_idx}.mp3"

    try:
        # 1. Анализ спектрального баланса (СЧ 250-1500 Гц vs верхняя середина 1600-3400 Гц)
        low_mean, _ = measure_volumedetect(src, "highpass=f=250:poles=2,lowpass=f=1500:poles=2")
        high_mean, _ = measure_volumedetect(src, "highpass=f=1600:poles=2,lowpass=f=3400:poles=2")

        if low_mean is None or high_mean is None:
            return {"src": src.name, "ok": False, "msg": "не удалось проанализировать аудио (файл битый?)"}

        hi_diff = high_mean - low_mean

        if mode == "12k":
            bitrate = "48k"
            peak_guard_db = -3.2
            peak_target_db = -3.8
            target_lra = 6.0
            if hi_diff > -4.0:
                profile, eq_gain, target_i, target_tp, lim_val = "12K-HARSH", -4.5, -18.5, -4.5, 0.595
            elif hi_diff > -7.0:
                profile, eq_gain, target_i, target_tp, lim_val = "12K-BRIGHT", -2.5, -17.5, -4.2, 0.616
            else:
                profile, eq_gain, target_i, target_tp, lim_val = "12K-NORM", -1.0, -17.0, -4.0, 0.630
            pre_af = f"highpass=f=300:poles=2,lowpass=f=3000:poles=2,equalizer=f=2400:t=q:w=1.0:g={eq_gain}"
        else:
            # Режим 25k (Hi-Fi 25 кГц): полная полоса 130–3600 Гц, сочная громкость без пережатия, 64 kbps CBR
            bitrate = "64k"
            peak_guard_db = -0.8
            peak_target_db = -1.5
            target_lra = 7.5
            if hi_diff > -3.5:
                profile, eq_gain, target_i, target_tp, lim_val = "25K-HARSH", -2.0, -15.0, -2.0, 0.794
            elif hi_diff > -6.5:
                profile, eq_gain, target_i, target_tp, lim_val = "25K-BRIGHT", -1.0, -14.5, -1.8, 0.812
            else:
                profile, eq_gain, target_i, target_tp, lim_val = "25K-NORM", 0.0, -14.0, -1.5, 0.841

            pre_af = "highpass=f=130:poles=2,lowpass=f=3600:poles=2"
            if eq_gain < 0.0:
                pre_af += f",equalizer=f=2600:t=q:w=1.1:g={eq_gain}"

        # 2. Первый проход loudnorm для анализа динамики (LRA)
        ln = measure_loudnorm(src, pre_af, target_i, target_tp, target_lra)
        if ln is None:
            return {"src": src.name, "ok": False, "msg": "ошибка 1-го прохода loudnorm"}

        lra_val = float(ln["input_lra"])
        if lra_val > (9.0 if mode == "12k" else 11.0):
            profile += "+DYN"
            pre_af += ",acompressor=threshold=-20dB:ratio=2.5:attack=12:release=140:makeup=1.5"
            ln2 = measure_loudnorm(src, pre_af, target_i, target_tp, target_lra)
            if ln2 is not None:
                ln = ln2

        # 3. Кодирование: 2-проходный линейный loudnorm + мягкий лимитер
        # MPEG-1 Layer III (32000 Hz = ровно 4x от 8000 Hz DSP в fmtx, mono, CBR, без Xing/reservoir/ID3)
        extra_trim_db = 0.0
        final_mean = None
        final_max = None
        final_dur = None

        for attempt in range(2):
            trim_filter = f",volume={extra_trim_db}dB" if extra_trim_db < 0 else ""
            full_af = (
                f"{pre_af},"
                f"loudnorm=I={target_i}:TP={target_tp}:LRA={target_lra}"
                f":measured_I={ln['input_i']}:measured_LRA={ln['input_lra']}"
                f":measured_TP={ln['input_tp']}:measured_thresh={ln['input_thresh']}"
                f":offset={ln['target_offset']}:linear=true"
                f"{trim_filter},"
                f"alimiter=limit={lim_val}:attack=4:release=50:level=disabled"
            )

            enc = run_cmd([
                "ffmpeg", "-nostdin", "-hide_banner", "-loglevel", "error", "-y",
                "-i", str(src),
                "-vn", "-sn", "-dn",
                "-af", full_af,
                "-ac", "1", "-ar", "32000",
                "-c:a", "libmp3lame", "-b:a", bitrate,
                "-write_xing", "0", "-reservoir", "0",
                "-map_metadata", "-1", "-id3v2_version", "0",
                str(tmp_path),
            ])
            if enc.returncode != 0:
                tmp_path.unlink(missing_ok=True)
                return {"src": src.name, "ok": False, "msg": f"ошибка ffmpeg: {enc.stderr.strip()}"}

            ok, reason, mean_v, max_v, dur = verify_output_mp3(tmp_path)
            if not ok:
                tmp_path.unlink(missing_ok=True)
                return {"src": src.name, "ok": False, "msg": reason}

            final_mean, final_max, final_dur = mean_v, max_v, dur

            if max_v is not None and max_v > peak_guard_db and attempt == 0:
                extra_trim_db = round(peak_target_db - max_v, 1)
                continue
            break

        shutil.move(str(tmp_path), str(out_path))
        if not out_path.exists() or out_path.stat().st_size <= 1024:
            return {"src": src.name, "ok": False, "msg": "не удалось сохранить итоговый файл"}

        out_size_kb = out_path.stat().st_size / 1024.0
        if not keep_input:
            src.unlink(missing_ok=True)

        return {
            "src": src.name,
            "out": out_path.name,
            "ok": True,
            "profile": profile,
            "hi_diff": hi_diff,
            "mean_db": final_mean,
            "max_db": final_max,
            "dur": final_dur,
            "size_kb": out_size_kb,
        }
    except Exception as e:
        tmp_path.unlink(missing_ok=True)
        return {"src": src.name, "ok": False, "msg": f"исключение: {e}"}
    finally:
        tmp_path.unlink(missing_ok=True)


def main() -> int:
    parser = argparse.ArgumentParser(description="Адаптивная перекодировка треков для Flipper Zero fmtx")
    parser.add_argument("--dir", default=str(Path.home() / "flipperfm"), help="Базовая папка (по умолчанию ~/flipperfm)")
    parser.add_argument("--mode", choices=("25k", "12k"), default="25k", help="Профиль: 25k (Hi-Fi 25 кГц, по умолч.) или 12k (узкий)")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 4, help="Число потоков")
    parser.add_argument("--keep-cyrillic", action="store_true", help="Не переводить имена файлов в латиницу")
    parser.add_argument("--keep-input", action="store_true", help="Не удалять исходники из input после успеха")
    args = parser.parse_args()

    if not shutil.which("ffmpeg") or not shutil.which("ffprobe"):
        print("[ERR] Не найден ffmpeg/ffprobe. Установи: sudo apt update && sudo apt install -y ffmpeg")
        return 1

    base_dir = Path(args.dir).expanduser().resolve()
    in_dir = base_dir / "input"
    out_dir = base_dir / "output"
    in_dir.mkdir(parents=True, exist_ok=True)
    out_dir.mkdir(parents=True, exist_ok=True)

    files = sorted(
        p for p in in_dir.iterdir()
        if p.is_file() and p.suffix.lower() in AUDIO_EXTS and not p.name.startswith(".")
    )

    if not files:
        print(f"Папка input пуста: {in_dir}")
        return 0

    used_names: set[str] = set()
    tasks = []
    for idx, src in enumerate(files):
        base = sanitize_filename(src.stem, keep_cyrillic=args.keep_cyrillic)
        candidate = base
        suffix_num = 2
        while candidate.lower() in used_names:
            candidate = f"{base[:48]}_{suffix_num}"
            suffix_num += 1
        used_names.add(candidate.lower())
        tasks.append((src, out_dir / f"{candidate}.mp3", args.keep_input, idx, args.mode))

    fmt_desc = "32kHz Mono 64kbps CBR (130-3600Hz, Hi-Fi 25k)" if args.mode == "25k" else "32kHz Mono 48kbps CBR (300-3000Hz, 12.5k)"
    print(f"[*] Треков: {len(files)} | Потоков: {args.jobs} | Режим: {args.mode} | {fmt_desc}")

    ok_list = []
    err_list = []

    with concurrent.futures.ProcessPoolExecutor(max_workers=args.jobs) as pool:
        for res in pool.map(process_one, tasks):
            if res["ok"]:
                ok_list.append(res)
                print(
                    f"  [OK] [{res['profile']:14s}] {res['out']} "
                    f"({res['size_kb']:.0f} KB | mean {res['mean_db']:.1f} dB | peak {res['max_db']:.1f} dB)"
                )
            else:
                err_list.append(res)
                print(f"  [ERR] {res['src']} -> {res['msg']} (оставлен в input)")

    report_path = base_dir / "report.txt"
    with report_path.open("w", encoding="utf-8") as rep:
        rep.write(f"Режим: {args.mode} | Успешно: {len(ok_list)} | Ошибок: {len(err_list)}\n\n")
        for r in ok_list:
            rep.write(
                f"OK  | {r['profile']:14s} | mean={r['mean_db']:5.1f}dB peak={r['max_db']:5.1f}dB "
                f"| {r['size_kb']:6.0f}KB | {r['src']} -> {r['out']}\n"
            )
        for r in err_list:
            rep.write(f"ERR | {r['src']} | {r['msg']}\n")

    print(f"\nГотово! Успешно: {len(ok_list)} | Ошибок: {len(err_list)}")
    print(f"Отчёт сохранён: {report_path}")
    return 0 if not err_list else 2


if __name__ == "__main__":
    sys.exit(main())