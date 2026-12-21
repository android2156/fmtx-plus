#!/usr/bin/env python3
"""
fmtx_convert.py — Cross-platform (Windows / Linux / macOS) adaptive audio converter
for Flipper Zero FMTX Plus (Hi-Fi 25 kHz / 16 kHz DSP).

Workflow:
  1. Place this script in a folder with your music (or run it from that folder).
  2. Lists all audio files found in the current directory and asks to press 1 (start) or 0 (exit).
  3. Converts every track using 2-pass loudness normalization + adaptive EQ + frame-level verification
     into clean 32 kHz Mono 64 kbps CBR MPEG-1 Layer III (no Xing/reservoir/ID3).
  4. Moves original files safely into ./Music-Backup/ (created automatically)
     and writes ready-to-play .mp3 files into the current folder.
"""

import argparse
import concurrent.futures
import json
import multiprocessing
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

AUDIO_EXTS = {
    ".mp3", ".m4a", ".opus", ".ogg", ".wav",
    ".flac", ".aac", ".webm", ".mp4", ".wma",
}

BACKUP_DIR_NAME = "Music-Backup"

TRANSLIT_MAP = {
    "а": "a", "б": "b", "в": "v", "г": "g", "д": "d", "е": "e", "ё": "e",
    "ж": "zh", "з": "z", "и": "i", "й": "y", "к": "k", "л": "l", "м": "m",
    "н": "n", "о": "o", "п": "p", "р": "r", "с": "s", "т": "t", "у": "u",
    "ф": "f", "х": "h", "ц": "ts", "ч": "ch", "ш": "sh", "щ": "sch",
    "ъ": "", "ы": "y", "ь": "", "э": "e", "ю": "yu", "я": "ya",
}


def sanitize_filename(stem: str, keep_unicode: bool = False, max_len: int = 52) -> str:
    stem = stem.replace("—", "-").replace("–", "-").replace("−", "-")
    if not keep_unicode:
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
    kwargs: dict = {
        "stdin": subprocess.DEVNULL,
        "stdout": subprocess.PIPE,
        "stderr": subprocess.PIPE,
        "text": True,
        "encoding": "utf-8",
        "errors": "replace",
    }
    if os.name == "nt":
        kwargs["creationflags"] = getattr(subprocess, "CREATE_NO_WINDOW", 0)
    return subprocess.run(cmd, **kwargs)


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


def measure_loudnorm(
    src: Path, pre_af: str, target_i: float, target_tp: float, target_lra: float
) -> dict | None:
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
        return False, "output file was not created", None, None, None
    size = mp3_path.stat().st_size
    if size <= 1024:
        return False, f"output file too small ({size} B)", None, None, None

    probe = run_cmd([
        "ffprobe", "-v", "error",
        "-select_streams", "a:0",
        "-show_entries", "stream=codec_name,sample_rate,channels:format=duration",
        "-of", "json",
        str(mp3_path),
    ])
    if probe.returncode != 0:
        return False, "ffprobe failed to read output file", None, None, None
    try:
        info = json.loads(probe.stdout)
        stream = info["streams"][0]
        dur = float(info["format"]["duration"])
        if stream.get("codec_name") != "mp3":
            return False, f"unexpected codec ({stream.get('codec_name')})", None, None, None
        if int(stream.get("channels", 0)) != 1:
            return False, "output is not mono", None, None, None
        if dur < 0.5:
            return False, f"duration too short ({dur:.2f} s)", None, None, None
    except Exception as e:
        return False, f"metadata verification error: {e}", None, None, None

    dec = run_cmd([
        "ffmpeg", "-nostdin", "-v", "error", "-i", str(mp3_path),
        "-f", "null", "-",
    ])
    if dec.returncode != 0 or dec.stderr.strip():
        err_line = dec.stderr.strip().splitlines()[0] if dec.stderr.strip() else "decoder error"
        return False, f"corrupted MP3 stream: {err_line}", None, None, dur

    mean_v, max_v = measure_volumedetect(mp3_path, "anull")
    return True, "ok", mean_v, max_v, dur


def unique_backup_path(backup_dir: Path, filename: str) -> Path:
    dest = backup_dir / filename
    if not dest.exists():
        return dest
    stem = Path(filename).stem
    ext = Path(filename).suffix
    n = 2
    while True:
        cand = backup_dir / f"{stem}_{n}{ext}"
        if not cand.exists():
            return cand
        n += 1


def process_one(args_tuple: tuple[Path, Path, Path, int, str]) -> dict:
    src, out_path, backup_dir, worker_idx, mode = args_tuple
    tmp_path = out_path.parent / f".converting_{os.getpid()}_{worker_idx}.mp3"

    try:
        # 1. Spectral balance analysis (mid 250-1500 Hz vs upper-mid 1600-3400 Hz)
        low_mean, _ = measure_volumedetect(src, "highpass=f=250:poles=2,lowpass=f=1500:poles=2")
        high_mean, _ = measure_volumedetect(src, "highpass=f=1600:poles=2,lowpass=f=3400:poles=2")

        if low_mean is None or high_mean is None:
            return {"src": src.name, "ok": False, "msg": "failed to analyze audio (corrupted file?)"}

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
            # 25k Hi-Fi Clean profile (v2.1):
            # - Clean 140-3600 Hz FM passband (stays inside radio IF filter, no bass mud or >3.6 kHz swirl)
            # - No mid-scoop or bass boost; only subtle +1.2 dB vocal presence @ 2200 Hz on normal tracks
            # - Open dynamics (LRA 9.0, gentler +DYN > 13.0) so tracks stay lively without sounding flat
            bitrate = "64k"
            peak_guard_db = -0.8
            peak_target_db = -1.5
            target_lra = 9.0
            if hi_diff > -3.5:
                profile, eq_freq, eq_q, eq_gain, target_i, target_tp, lim_val = (
                    "25K-HARSH", 2600, 1.1, -1.5, -15.0, -2.0, 0.794
                )
            elif hi_diff > -6.5:
                profile, eq_freq, eq_q, eq_gain, target_i, target_tp, lim_val = (
                    "25K-BRIGHT", 2600, 1.1, 0.0, -14.5, -1.8, 0.812
                )
            else:
                profile, eq_freq, eq_q, eq_gain, target_i, target_tp, lim_val = (
                    "25K-NORM", 2200, 0.8, 1.2, -14.0, -1.5, 0.841
                )

            pre_af = "highpass=f=140:poles=2,lowpass=f=3600:poles=2"
            if eq_gain != 0.0:
                pre_af += f",equalizer=f={eq_freq}:t=q:w={eq_q}:g={eq_gain}"

        # 2. First-pass loudnorm measurement (dynamics / LRA)
        ln = measure_loudnorm(src, pre_af, target_i, target_tp, target_lra)
        if ln is None:
            return {"src": src.name, "ok": False, "msg": "1st-pass loudnorm measurement failed"}

        lra_val = float(ln["input_lra"])
        if lra_val > (9.0 if mode == "12k" else 13.0):
            profile += "+DYN"
            if mode == "12k":
                pre_af += ",acompressor=threshold=-20dB:ratio=2.5:attack=12:release=140:makeup=1.5"
            else:
                pre_af += ",acompressor=threshold=-21dB:ratio=2.0:attack=15:release=160:makeup=1.0"
            ln2 = measure_loudnorm(src, pre_af, target_i, target_tp, target_lra)
            if ln2 is not None:
                ln = ln2

        # 3. Second-pass linear loudnorm + soft limiter -> clean 32 kHz Mono CBR MPEG-1 Layer III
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
                return {"src": src.name, "ok": False, "msg": f"ffmpeg error: {enc.stderr.strip()}"}

            ok, reason, mean_v, max_v, dur = verify_output_mp3(tmp_path)
            if not ok:
                tmp_path.unlink(missing_ok=True)
                return {"src": src.name, "ok": False, "msg": reason}

            final_mean, final_max, final_dur = mean_v, max_v, dur

            if max_v is not None and max_v > peak_guard_db and attempt == 0:
                extra_trim_db = round(peak_target_db - max_v, 1)
                continue
            break

        # 4. Move original into Music-Backup BEFORE moving converted file into place
        backup_dest = unique_backup_path(backup_dir, src.name)
        shutil.move(str(src), str(backup_dest))

        try:
            shutil.move(str(tmp_path), str(out_path))
        except Exception:
            # Rollback backup if moving output fails
            if not src.exists() and backup_dest.exists():
                shutil.move(str(backup_dest), str(src))
            raise

        if not out_path.exists() or out_path.stat().st_size <= 1024:
            return {"src": src.name, "ok": False, "msg": "failed to write final output file"}

        out_size_kb = out_path.stat().st_size / 1024.0
        return {
            "src": src.name,
            "out": out_path.name,
            "backup": backup_dest.name,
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
        return {"src": src.name, "ok": False, "msg": f"exception: {e}"}
    finally:
        tmp_path.unlink(missing_ok=True)


def prompt_start() -> bool:
    while True:
        try:
            choice = input("\nPress 1 to start conversion, 0 to exit: ").strip()
        except (EOFError, KeyboardInterrupt):
            print("\nCancelled.")
            return False
        if choice == "1":
            return True
        if choice == "0":
            print("Exited. No files were modified.")
            return False
        print("Invalid input. Please enter 1 to start or 0 to exit.")


def pause_on_windows() -> None:
    if os.name == "nt" and sys.stdin.isatty():
        try:
            input("\nPress Enter to close...")
        except (EOFError, KeyboardInterrupt):
            pass


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Cross-platform audio converter for Flipper Zero FMTX Plus (Hi-Fi 25 kHz / 16 kHz DSP)"
    )
    parser.add_argument(
        "dir",
        nargs="?",
        default=None,
        help="Target folder with audio files (defaults to current working directory)",
    )
    parser.add_argument(
        "--mode",
        choices=("25k", "12k"),
        default="25k",
        help="Audio profile: 25k (Hi-Fi 25 kHz Wide, default) or 12k (12.5 kHz Narrow)",
    )
    parser.add_argument(
        "--jobs",
        type=int,
        default=max(1, os.cpu_count() or 4),
        help="Number of parallel worker processes",
    )
    parser.add_argument(
        "--keep-unicode",
        action="store_true",
        help="Keep original Unicode characters in output filenames instead of transliterating to ASCII",
    )
    parser.add_argument(
        "-y", "--yes",
        action="store_true",
        help="Skip interactive confirmation prompt",
    )
    args = parser.parse_args()

    if not shutil.which("ffmpeg") or not shutil.which("ffprobe"):
        print("[ERROR] ffmpeg / ffprobe not found in PATH.")
        if os.name == "nt":
            print("  Install on Windows: winget install Gyan.FFmpeg  (then restart terminal)")
        else:
            print("  Install on Linux:   sudo apt update && sudo apt install -y ffmpeg")
            print("  Install on macOS:   brew install ffmpeg")
        pause_on_windows()
        return 1

    work_dir = Path(args.dir).expanduser().resolve() if args.dir else Path.cwd().resolve()
    if not work_dir.is_dir():
        print(f"[ERROR] Folder does not exist: {work_dir}")
        pause_on_windows()
        return 1

    files = sorted(
        p for p in work_dir.iterdir()
        if p.is_file()
        and p.suffix.lower() in AUDIO_EXTS
        and not p.name.startswith(".")
    )

    fmt_desc = (
        "32 kHz Mono 64 kbps CBR (130-3600 Hz, Hi-Fi 25 kHz)"
        if args.mode == "25k"
        else "32 kHz Mono 48 kbps CBR (300-3000 Hz, Narrow 12.5 kHz)"
    )

    print("=" * 68)
    print("  Flipper Zero FMTX Plus — Audio Converter")
    print("=" * 68)
    print(f"  Folder:  {work_dir}")
    print(f"  Backup:  {work_dir / BACKUP_DIR_NAME}")
    print(f"  Mode:    {args.mode} | {fmt_desc}")
    print(f"  Workers: {args.jobs}")
    print("=" * 68)

    if not files:
        print("\nNo audio files found in this folder.")
        print(f"Supported formats: {', '.join(sorted(AUDIO_EXTS))}")
        pause_on_windows()
        return 0

    print(f"\nFound {len(files)} audio file(s):\n")
    for idx, p in enumerate(files, 1):
        size_mb = p.stat().st_size / (1024 * 1024)
        print(f"  {idx:3d}. {p.name} ({size_mb:.2f} MB)")

    print(f"\nOriginals will be moved to '{BACKUP_DIR_NAME}/'.")
    print("Converted Flipper-ready .mp3 files will be saved in this folder.")

    if not args.yes and not prompt_start():
        pause_on_windows()
        return 0

    backup_dir = work_dir / BACKUP_DIR_NAME
    backup_dir.mkdir(parents=True, exist_ok=True)

    used_names: set[str] = set()
    tasks = []
    for idx, src in enumerate(files):
        base = sanitize_filename(src.stem, keep_unicode=args.keep_unicode)
        candidate = base
        suffix_num = 2
        while candidate.lower() in used_names:
            candidate = f"{base[:48]}_{suffix_num}"
            suffix_num += 1
        used_names.add(candidate.lower())
        tasks.append((src, work_dir / f"{candidate}.mp3", backup_dir, idx, args.mode))

    print(f"\n[*] Converting {len(files)} track(s)...\n")

    ok_list = []
    err_list = []

    with concurrent.futures.ProcessPoolExecutor(max_workers=args.jobs) as pool:
        for res in pool.map(process_one, tasks):
            if res["ok"]:
                ok_list.append(res)
                print(
                    f"  [OK]  [{res['profile']:14s}] {res['out']} "
                    f"({res['size_kb']:.0f} KB | mean {res['mean_db']:.1f} dB | peak {res['max_db']:.1f} dB)"
                )
            else:
                err_list.append(res)
                print(f"  [ERR] {res['src']} -> {res['msg']} (left untouched)")

    print("\n" + "=" * 68)
    print(f"  Done! Converted: {len(ok_list)} | Failed: {len(err_list)}")
    print(f"  Originals backed up to: {backup_dir}")
    print("=" * 68)

    pause_on_windows()
    return 0 if not err_list else 2


if __name__ == "__main__":
    multiprocessing.freeze_support()
    sys.exit(main())