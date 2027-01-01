#!/usr/bin/env python3
"""Compare st3-clone rendered audio against ST3.EXE in DOSBox (SB Pro, GUS, OPL2).

Stdlib-only Python 3 harness. Never commits or redistributes proprietary ST3 files.
"""
import argparse
import math
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import wave

sys.dont_write_bytecode = True

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(SCRIPT_DIR)
sys.path.insert(0, SCRIPT_DIR)


def find_ci_file(directory, target_lower):
    if not os.path.isdir(directory):
        return None
    for name in os.listdir(directory):
        full = os.path.join(directory, name)
        if os.path.isfile(full) and name.lower() == target_lower:
            return full
    return None


def discover_s3m_files(directory):
    if not os.path.isdir(directory):
        return []
    files = []
    for name in os.listdir(directory):
        full = os.path.join(directory, name)
        if os.path.isfile(full) and name.lower().endswith(".s3m"):
            files.append(full)
    files.sort(key=lambda p: os.path.basename(p).lower())
    return files


def check_st3_compat(s3m_path):
    """Return None if s3m_path fits ST3.21 limits, else a short reason string."""
    with open(s3m_path, "rb") as f:
        hdr = f.read(96)
    if len(hdr) < 96:
        return f"short header ({len(hdr)}B)"
    if hdr[44:48] != b"SCRM":
        return "missing SCRM signature"
    ordnum, insnum, patnum = struct.unpack_from("<HHH", hdr, 32)
    if ordnum > 256:
        return f"ordnum={ordnum}>256"
    if insnum > 99:
        return f"insnum={insnum}>99"
    if patnum > 100:
        return f"patnum={patnum}>100"
    return None


def align16(n):
    return (n + 15) & ~15


def build_single_ins_s3m(out_s3m_path, title_bytes, ins_block, pcm_bytes, channels, events):
    """Build a minimal playable 1-pattern, 1-instrument S3M."""
    pat = bytearray()
    for row in range(64):
        for ch in range(32):
            ev = events.get((row, ch))
            if ev is None:
                continue
            note, ins, vol = ev
            mask = ch | 0x20
            if vol is not None:
                mask |= 0x40
            pat.append(mask)
            pat.append(note)
            pat.append(ins)
            if vol is not None:
                pat.append(vol)
        pat.append(0x00)
    pat_block = struct.pack("<H", len(pat) + 2) + bytes(pat)

    hdr_size = 96
    ord_num = 2
    ins_num = 1
    pat_num = 1
    pp_ins_off = hdr_size + ord_num
    pp_pat_off = pp_ins_off + ins_num * 2
    ins_off = align16(pp_pat_off + pat_num * 2)
    pat_off = align16(ins_off + 80)
    smp_off = align16(pat_off + len(pat_block)) if pcm_bytes else 0
    total = (smp_off + len(pcm_bytes)) if pcm_bytes else (pat_off + len(pat_block))

    buf = bytearray(total)
    buf[0:min(len(title_bytes), 28)] = title_bytes[:28]
    buf[28] = 0x1A
    buf[29] = 16
    struct.pack_into("<HHH", buf, 32, ord_num, ins_num, pat_num)
    struct.pack_into("<HHH", buf, 38, 0, 0x1320, 2)
    buf[44:48] = b"SCRM"
    buf[48] = 64
    buf[49] = 6
    buf[50] = 125
    buf[51] = 0x80 | 48
    buf[52] = 16
    buf[53] = 0
    for ch in range(32):
        buf[64 + ch] = channels.get(ch, 255)
    buf[hdr_size] = 0
    buf[hdr_size + 1] = 255
    struct.pack_into("<H", buf, pp_ins_off, ins_off >> 4)
    struct.pack_into("<H", buf, pp_pat_off, pat_off >> 4)

    ib = bytearray(ins_block)
    if pcm_bytes:
        memseg = smp_off >> 4
        ib[13] = (memseg >> 16) & 0xFF
        struct.pack_into("<H", ib, 14, memseg & 0xFFFF)
        buf[smp_off:smp_off + len(pcm_bytes)] = pcm_bytes
    buf[ins_off:ins_off + 80] = ib
    buf[pat_off:pat_off + len(pat_block)] = pat_block

    with open(out_s3m_path, "wb") as f:
        f.write(buf)


def build_example_smp_s3m(smp_path, out_s3m_path):
    """Wrap an ST3 SCRS .SMP file into a stereo rhythmic test S3M."""
    raw = open(smp_path, "rb").read()
    if len(raw) < 80 or raw[76:80] != b"SCRS":
        raise ValueError(f"{smp_path}: not a valid ST3 SCRS instrument")
    length = struct.unpack_from("<I", raw, 16)[0]
    lbeg = struct.unpack_from("<I", raw, 20)[0]
    lend = struct.unpack_from("<I", raw, 24)[0]
    vol = min(raw[28], 64)
    flags = raw[31] & 0x01
    c2spd = struct.unpack_from("<I", raw, 32)[0]
    name = raw[48:76]
    pcm = raw[80:80 + length]
    if len(pcm) < length:
        pcm = pcm + b"\x80" * (length - len(pcm))
    if lbeg > length:
        lbeg = 0
    if lend > length:
        lend = length

    ib = bytearray(80)
    ib[0] = 1
    ib[1:13] = b"EXAMPLE.SMP\x00"
    struct.pack_into("<III", ib, 16, length, lbeg, lend)
    ib[28] = vol
    ib[31] = flags
    struct.pack_into("<I", ib, 32, c2spd if c2spd >= 1000 else 8363)
    ib[48:76] = name
    ib[76:80] = b"SCRS"

    events = {}
    notes = [(0, 0x40), (8, 0x44), (16, 0x47), (24, 0x50), (32, 0x40), (40, 0x47), (48, 0x44), (56, 0x40)]
    for row, note in notes:
        events[(row, 0)] = (note, 1, vol)
        events[(row, 1)] = (note, 1, vol)
        events[(row + 5, 0)] = (0xFE, 0, None)
        events[(row + 5, 1)] = (0xFE, 0, None)
    build_single_ins_s3m(out_s3m_path, b"EXAMPLE.SMP Parity Test", ib, pcm, {0: 0, 1: 8}, events)


def build_adlib_melody_s3m(out_s3m_path):
    """Build a valid melodic OPL2/AdLib rhythmic test S3M."""
    ib = bytearray(80)
    ib[0] = 2  # AdLib melody
    ib[1:13] = b"FMLEAD.S3I\x00\x00"
    ib[16:28] = bytes([0x21, 0x21, 0x10, 0x00, 0xF4, 0xF4, 0x24, 0x24, 0x00, 0x00, 0x02, 0x00])
    ib[28] = 64
    struct.pack_into("<I", ib, 32, 8363)
    ib[48:58] = b"FM Melody\x00"
    ib[76:80] = b"SCRI"

    events = {}
    notes = [(0, 0x40), (8, 0x44), (16, 0x47), (24, 0x50), (32, 0x47), (40, 0x44), (48, 0x40), (56, 0x40)]
    for row, note in notes:
        events[(row, 0)] = (note, 1, 64)
        events[(row + 5, 0)] = (0xFE, 0, None)
    build_single_ins_s3m(out_s3m_path, b"AdLib OPL2 Parity Test", ib, b"", {0: 16}, events)


def read_wav_stereo_i16(path):
    with wave.open(path, "rb") as w:
        ch = w.getnchannels()
        sw = w.getsampwidth()
        sr = w.getframerate()
        nframes = w.getnframes()
        raw = w.readframes(nframes)
    if sw != 2:
        raise ValueError(f"{path}: expected 16-bit PCM, got {sw*8}-bit")
    total_samples = len(raw) // 2
    vals = struct.unpack(f"<{total_samples}h", raw[:total_samples * 2])
    if ch == 2:
        left = [float(v) for v in vals[0::2]]
        right = [float(v) for v in vals[1::2]]
    elif ch == 1:
        left = [float(v) for v in vals]
        right = list(left)
    else:
        raise ValueError(f"{path}: unsupported channel count {ch}")
    return sr, left, right


def dc_block(xs, r=0.995):
    if not xs:
        return []
    out = [0.0] * len(xs)
    prev_x = xs[0]
    prev_y = 0.0
    for i, x in enumerate(xs):
        y = x - prev_x + r * prev_y
        out[i] = y
        prev_x = x
        prev_y = y
    return out


def resample_linear(xs, src_sr, dst_sr):
    if src_sr == dst_sr or not xs:
        return xs
    out_len = int(len(xs) * dst_sr / src_sr)
    out = [0.0] * out_len
    scale = src_sr / dst_sr
    max_i = len(xs) - 1
    for i in range(out_len):
        pos = i * scale
        idx = int(pos)
        if idx >= max_i:
            out[i] = xs[max_i]
        else:
            frac = pos - idx
            out[i] = xs[idx] * (1.0 - frac) + xs[idx + 1] * frac
    return out


def frame_rms(left, right, sr, win_ms=20):
    win = max(1, (sr * win_ms) // 1000)
    n = min(len(left), len(right))
    env = []
    for i in range(0, n - win + 1, win):
        s = 0.0
        for j in range(i, i + win):
            s += 0.5 * (left[j] * left[j] + right[j] * right[j])
        env.append(math.sqrt(s / win))
    return env, win


def first_onset_sample(left, right, sr):
    env10, win10 = frame_rms(left, right, sr, win_ms=10)
    if not env10:
        return -1
    thresh = max(150.0, 0.04 * max(env10))
    for i, e in enumerate(env10):
        if e > thresh:
            return i * win10
    return -1


def dbfs(val):
    if val <= 1e-6:
        return -96.0
    return 20.0 * math.log10(val / 32768.0)


def rms_of(xs):
    if not xs:
        return 0.0
    s = 0.0
    for v in xs:
        s += v * v
    return math.sqrt(s / len(xs))


def pearson(a, b):
    n = min(len(a), len(b))
    if n < 2:
        return 0.0
    ma = sum(a[:n]) / n
    mb = sum(b[:n]) / n
    num = da = db = 0.0
    for i in range(n):
        xa = a[i] - ma
        xb = b[i] - mb
        num += xa * xb
        da += xa * xa
        db += xb * xb
    den = math.sqrt(da * db)
    if den <= 1e-9:
        return 0.0
    return num / den


def zcr(left, right):
    n = min(len(left), len(right))
    if n < 2:
        return 0.0
    crossings = 0
    prev = left[0] + right[0]
    for i in range(1, n):
        cur = left[i] + right[i]
        if (cur >= 0.0 > prev) or (cur < 0.0 <= prev):
            crossings += 1
        prev = cur
    return crossings / (n - 1)


def compare_wavs(ref_wav, clone_wav):
    rsr, rl, rr = read_wav_stereo_i16(ref_wav)
    csr, cl, cr = read_wav_stereo_i16(clone_wav)
    if rsr != csr:
        rl = resample_linear(rl, rsr, csr)
        rr = resample_linear(rr, rsr, csr)
        sr = csr
    else:
        sr = rsr

    rl, rr = dc_block(rl), dc_block(rr)
    cl, cr = dc_block(cl), dc_block(cr)

    ro = first_onset_sample(rl, rr, sr)
    co = first_onset_sample(cl, cr, sr)
    if ro < 0 and co < 0:
        peak_ref_all = max(max((abs(v) for v in rl), default=0.0), max((abs(v) for v in rr), default=0.0))
        peak_clone_all = max(max((abs(v) for v in cl), default=0.0), max((abs(v) for v in cr), default=0.0))
        return {
            "ok": True,
            "silent": True,
            "peak_ref_db": dbfs(peak_ref_all),
            "peak_clone_db": dbfs(peak_clone_all),
            "reason": "both silent",
        }
    if ro < 0 or co < 0:
        return {"ok": False, "reason": f"silent audio (ref_onset={ro}, clone_onset={co})"}

    rl, rr = rl[ro:], rr[ro:]
    cl, cr = cl[co:], cr[co:]
    rl_on, rr_on, cl_on, cr_on = rl, rr, cl, cr

    env_r, win20 = frame_rms(rl, rr, sr, win_ms=20)
    env_c, _ = frame_rms(cl, cr, sr, win_ms=20)
    min_ovl_frames = int(2.0 / 0.02)
    max_lag = int(1.5 / 0.02)

    best_lag = 0
    best_corr = -2.0
    for lag in range(-max_lag, max_lag + 1):
        if lag >= 0:
            er = env_r[lag:]
            ec = env_c
        else:
            er = env_r
            ec = env_c[-lag:]
        ovl = min(len(er), len(ec), int(3.0 / 0.02))
        if ovl < min_ovl_frames:
            continue
        c = pearson(er[:ovl], ec[:ovl])
        if c > best_corr:
            best_corr = c
            best_lag = lag

    if best_lag >= 0:
        rl, rr = rl[best_lag * win20:], rr[best_lag * win20:]
    else:
        cl, cr = cl[(-best_lag) * win20:], cr[(-best_lag) * win20:]

    win = min(len(rl), len(cl), int(sr * 3.0))
    if win < int(sr * 2.0):
        return {"ok": False, "reason": f"short overlap ({win / sr:.2f}s)"}

    rl, rr = rl[:win], rr[:win]
    cl, cr = cl[:win], cr[:win]

    peak_ref = max(max(abs(v) for v in rl), max(abs(v) for v in rr))
    peak_clone = max(max(abs(v) for v in cl), max(abs(v) for v in cr))
    rms_rl, rms_rr = rms_of(rl), rms_of(rr)
    rms_cl, rms_cr = rms_of(cl), rms_of(cr)
    rms_ref = math.sqrt(0.5 * (rms_rl * rms_rl + rms_rr * rms_rr))
    rms_clone = math.sqrt(0.5 * (rms_cl * rms_cl + rms_cr * rms_cr))
    rms_delta_db = dbfs(rms_clone) - dbfs(rms_ref)

    lr_ref_db = 20.0 * math.log10((rms_rl + 1.0) / (rms_rr + 1.0))
    lr_clone_db = 20.0 * math.log10((rms_cl + 1.0) / (rms_cr + 1.0))
    lr_delta_db = abs(lr_clone_db - lr_ref_db)

    er_f, _ = frame_rms(rl, rr, sr, win_ms=20)
    ec_f, _ = frame_rms(cl, cr, sr, win_ms=20)
    env_corr = pearson(er_f, ec_f)
    er200, _ = frame_rms(rl, rr, sr, win_ms=200)
    ec200, _ = frame_rms(cl, cr, sr, win_ms=200)
    env200_corr = pearson(er200, ec200)
    win0 = min(len(rl_on), len(cl_on), int(sr * 4.0))
    if win0 >= int(sr * 2.0):
        er200_0, _ = frame_rms(rl_on[:win0], rr_on[:win0], sr, win_ms=200)
        ec200_0, _ = frame_rms(cl_on[:win0], cr_on[:win0], sr, win_ms=200)
        env200_corr = max(env200_corr, pearson(er200_0, ec200_0))
    zcr_ref = zcr(rl, rr)
    zcr_clone = zcr(cl, cr)
    zcr_rel = abs(zcr_clone - zcr_ref) / max(zcr_ref, 1e-6)

    ok = (env_corr >= 0.60 or (env200_corr >= 0.75 and abs(rms_delta_db) <= 3.0)) and (abs(rms_delta_db) <= 10.0)
    return {
        "ok": ok,
        "dur_s": win / sr,
        "lag_ms": best_lag * 20,
        "peak_ref_db": dbfs(peak_ref),
        "peak_clone_db": dbfs(peak_clone),
        "rms_delta_db": rms_delta_db,
        "lr_delta_db": lr_delta_db,
        "env_corr": env_corr,
        "env200_corr": env200_corr,
        "zcr_ref": zcr_ref,
        "zcr_clone": zcr_clone,
        "zcr_rel": zcr_rel,
        "reason": "ok" if ok else f"threshold miss (env_corr={env_corr:.2f}, env200={env200_corr:.2f}, rms_d={rms_delta_db:+.1f}dB)",
    }


def capture_st3_wav(st3_exe, s3m_path, mode, seconds, out_wav):
    import xsend

    stage = tempfile.mkdtemp(prefix="st3-parity-stage-")
    cap_dir = os.path.join(stage, "cap")
    os.makedirs(cap_dir)
    shutil.copy2(st3_exe, os.path.join(stage, "ST3.EXE"))
    shutil.copy2(s3m_path, os.path.join(stage, "TEST.S3M"))

    conf = os.path.join(stage, "dosbox.conf")
    if mode == "gus":
        sound_cfg = """[sblaster]
sbtype=none
oplmode=none
[gus]
gus=true
gusrate=44100
gusbase=240
gusirq=5
gusdma=3
"""
        st3_args = "-s2 -x"
    else:
        sound_cfg = """[sblaster]
sbtype=sbpro2
oplmode=opl2
oplrate=44100
[gus]
gus=false
"""
        st3_args = "-s5 -x"

    with open(conf, "w") as f:
        f.write(f"""[dosbox]
captures={cap_dir}
[mixer]
nosound=false
rate=44100
{sound_cfg}""")

    disp_num = 90
    while os.path.exists(f"/tmp/.X{disp_num}-lock"):
        disp_num += 1
    disp = f":{disp_num}"

    env = os.environ.copy()
    env["DISPLAY"] = disp
    env["SDL_AUDIODRIVER"] = "dummy"

    xvfb = subprocess.Popen(
        ["Xvfb", disp, "-screen", "0", "800x600x24", "-nolisten", "tcp"],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
    )
    dbx = None
    try:
        time.sleep(0.4)
        dbx = subprocess.Popen(
            ["dosbox", "-conf", conf,
             "-c", f"mount c {stage}",
             "-c", "c:",
             "-c", f"ST3.EXE {st3_args}"],
            env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        )
        time.sleep(4.5)

        def send(key, *mods, after=0.4):
            xsend.send_combo(disp, key, mods, delay=0.04, target="dosbox")
            time.sleep(after)

        size_bytes = os.path.getsize(s3m_path)
        if mode == "gus":
            load_wait = max(1.2, 1.0 + size_bytes / (256.0 * 1024.0))
        else:
            load_wait = max(1.0, 0.8 + size_bytes / (512.0 * 1024.0))

        send("F1", after=0.7)
        send("L", "CTRL", after=0.7)
        send("DOWN", after=0.35)
        send("ENTER", after=load_wait)
        # Switch to InfoPage stopped, then arm capture and start playback ONCE via Shift+F5
        send("F5", after=0.35)
        send("F8", after=0.3)
        send("F6", "CTRL", after=0.2)
        send("F5", "SHIFT", after=float(seconds))
        send("F6", "CTRL", after=0.35)
        send("F8", after=0.25)
        time.sleep(0.25)

        wavs = sorted(n for n in os.listdir(cap_dir) if n.lower().endswith(".wav"))
        if not wavs:
            raise RuntimeError(f"No WAV captured by DOSBox in {cap_dir}")
        shutil.copy2(os.path.join(cap_dir, wavs[0]), out_wav)
    finally:
        if dbx is not None and dbx.poll() is None:
            dbx.terminate()
            try:
                dbx.wait(timeout=2)
            except subprocess.TimeoutExpired:
                dbx.kill()
        xvfb.terminate()
        try:
            xvfb.wait(timeout=2)
        except subprocess.TimeoutExpired:
            xvfb.kill()
        shutil.rmtree(stage, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser(description="Compare st3-clone audio vs ST3.EXE in DOSBox.")
    ap.add_argument("--check", action="store_true", help="Verify prerequisites only.")
    ap.add_argument("--case", default="all",
                    choices=["all", "armani-sbpro", "armani-gus", "adlib", "effects", "example-smp", "modules", "full"])
    ap.add_argument("--modules-dir", default=os.path.join(ROOT_DIR, "reference", "modules"))
    ap.add_argument("--module", action="append", default=None,
                    help="Single S3M module path to test directly (repeatable).")
    ap.add_argument("--soundcard", default="both", choices=["both", "sbpro", "gus"],
                    help="Soundcard(s) to test for --module and --case modules/full.")
    ap.add_argument("--seconds", type=int, default=6)
    ap.add_argument("--out-dir", default="")
    ap.add_argument("--keep-wavs", action="store_true")
    ap.add_argument("--st3-bin", default=os.path.join(ROOT_DIR, "build", "st3-clone"))
    ap.add_argument("--ref-dir", default=os.path.join(ROOT_DIR, "reference", "scrmt321"))
    args = ap.parse_args()

    missing = []
    for tool in ("dosbox", "Xvfb"):
        if shutil.which(tool) is None:
            missing.append(tool)
    if not os.path.isfile(os.path.join(SCRIPT_DIR, "xsend.py")):
        missing.append("scripts/xsend.py")
    st3_exe = find_ci_file(args.ref_dir, "st3.exe")
    if not st3_exe:
        missing.append(f"{args.ref_dir}/ST3.EXE")
    if not os.path.isfile(args.st3_bin):
        missing.append(args.st3_bin)

    if args.check:
        if missing:
            print("missing:", ", ".join(missing), file=sys.stderr)
            return 1
        print(f"ok: dosbox, Xvfb, xsend.py, {st3_exe}, and {args.st3_bin} found")
        return 0

    if missing:
        print("missing:", ", ".join(missing), file=sys.stderr)
        return 1

    armani = find_ci_file(args.ref_dir, "armani.s3m")
    example_smp = find_ci_file(args.ref_dir, "example.smp")
    effects_s3m = os.path.join(ROOT_DIR, "tests", "corpus", "effects.s3m")

    out_dir = args.out_dir or tempfile.mkdtemp(prefix="st3-parity-wavs-")
    os.makedirs(out_dir, exist_ok=True)
    own_out = not args.out_dir

    sc_list = ("sbpro", "gus") if args.soundcard == "both" else (args.soundcard,)
    cases = []
    if args.module:
        for mod_path in args.module:
            if not os.path.isfile(mod_path):
                print(f"missing module: {mod_path}", file=sys.stderr)
                if own_out and not args.keep_wavs:
                    shutil.rmtree(out_dir, ignore_errors=True)
                return 1
            base = os.path.basename(mod_path)
            reason = check_st3_compat(mod_path)
            if reason is not None:
                print(f"SKIP {base}: out-of-spec for ST3.21 ({reason})")
                continue
            stem = os.path.splitext(base)[0]
            for sc in sc_list:
                cases.append((f"{stem}-{sc}", mod_path, sc))
    else:
        include_core = args.case in ("all", "full")
        if (include_core or args.case == "armani-sbpro") and armani:
            cases.append(("armani-sbpro", armani, "sbpro"))
        if (include_core or args.case == "armani-gus") and armani:
            cases.append(("armani-gus", armani, "gus"))
        if include_core or args.case == "adlib":
            adlib_mel = os.path.join(out_dir, "adlib_melody.s3m")
            build_adlib_melody_s3m(adlib_mel)
            cases.append(("adlib", adlib_mel, "sbpro"))
        if (include_core or args.case == "effects") and os.path.isfile(effects_s3m):
            cases.append(("effects", effects_s3m, "sbpro"))
        if (include_core or args.case == "example-smp") and example_smp:
            wrapped = os.path.join(out_dir, "example_smp.s3m")
            build_example_smp_s3m(example_smp, wrapped)
            cases.append(("example-smp", wrapped, "sbpro"))
        if args.case in ("modules", "full"):
            for mod_path in discover_s3m_files(args.modules_dir):
                base = os.path.basename(mod_path)
                reason = check_st3_compat(mod_path)
                if reason is not None:
                    print(f"SKIP {base}: out-of-spec for ST3.21 ({reason})")
                    continue
                stem = os.path.splitext(base)[0]
                for sc in sc_list:
                    cases.append((f"{stem}-{sc}", mod_path, sc))

    if not cases:
        print("no matching cases available", file=sys.stderr)
        if own_out and not args.keep_wavs:
            shutil.rmtree(out_dir, ignore_errors=True)
        return 1

    print(f"{'Case':<26} {'Dur':>5} {'Lag':>6} {'RefPk':>7} {'ClnPk':>7} {'RMS d':>7} {'LR d':>6} {'EnvCorr':>8} {'ZCR rel':>8}  Status")
    print("-" * 101)
    all_ok = True
    try:
        for name, s3m, sc in cases:
            ref_wav = os.path.join(out_dir, f"{name}_dosbox.wav")
            clone_wav = os.path.join(out_dir, f"{name}_clone.wav")
            capture_st3_wav(st3_exe, s3m, sc, args.seconds, ref_wav)
            subprocess.run(
                [args.st3_bin, s3m, "--render-wav", clone_wav,
                 "--wav-seconds", str(args.seconds), "--wav-rate", "44100",
                 "--soundcard", sc],
                check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
            )
            res = compare_wavs(ref_wav, clone_wav)
            if res.get("silent"):
                print(f"{name:<26} {'-':>5} {'-':>6} {res['peak_ref_db']:>6.1f}d {res['peak_clone_db']:>6.1f}d "
                      f"{'-':>7} {'-':>6} {'-':>8} {'-':>8}  PASS (both silent)")
                continue
            if not res["ok"]:
                all_ok = False
                if "dur_s" not in res:
                    print(f"{name:<26} {'-':>5} {'-':>6} {'-':>7} {'-':>7} {'-':>7} {'-':>6} {'-':>8} {'-':>8}  FAIL ({res['reason']})")
                    continue
            if res["ok"] and res["env_corr"] < 0.60:
                status = f"PASS (200ms={res['env200_corr']:.3f})"
            elif res["ok"]:
                status = "PASS"
            else:
                status = f"FAIL ({res['reason']})"
            print(f"{name:<26} {res['dur_s']:>4.2f}s {res['lag_ms']:>+4d}ms {res['peak_ref_db']:>6.1f}d {res['peak_clone_db']:>6.1f}d "
                  f"{res['rms_delta_db']:>+6.1f}d {res['lr_delta_db']:>5.1f}d {res['env_corr']:>8.3f} {res['zcr_rel']:>8.3f}  {status}")
    finally:
        if own_out and not args.keep_wavs:
            shutil.rmtree(out_dir, ignore_errors=True)
        elif args.keep_wavs:
            print(f"Kept WAVs in {out_dir}")

    return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
