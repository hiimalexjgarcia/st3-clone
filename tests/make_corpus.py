import math
import os
import struct

out = 'tests/corpus'
os.makedirs(out, exist_ok=True)


def pad16(data: bytes) -> bytes:
    rem = len(data) % 16
    return data if rem == 0 else data + b'\x00' * (16 - rem)


def write_s3m(path, name=b'TEST', ords=b'\xff\xff', pat=b'', ins=b'', sample=b'', enable_ch0=False):
    ord_num = len(ords)
    ins_num = 1 if ins else 0
    pat_num = 1 if pat else 0

    hdr = bytearray(0x60)
    hdr[0:min(len(name), 28)] = name[:28]
    hdr[0x1C] = 0x1A
    hdr[0x1D] = 16
    struct.pack_into('<H', hdr, 0x20, ord_num)
    struct.pack_into('<H', hdr, 0x22, ins_num)
    struct.pack_into('<H', hdr, 0x24, pat_num)
    struct.pack_into('<H', hdr, 0x26, 0)       # flags
    struct.pack_into('<H', hdr, 0x28, 0x1320)  # cwtv
    struct.pack_into('<H', hdr, 0x2A, 2)       # ffv (unsigned PCM)
    hdr[0x2C:0x30] = b'SCRM'
    hdr[0x30] = 64    # globalvol
    hdr[0x31] = 6     # initspeed
    hdr[0x32] = 125   # inittempo
    hdr[0x33] = 0x30  # mastermul
    hdr[0x34] = 16    # ultraclick
    hdr[0x35] = 0     # defaultpan252 (no 32-byte pan table)
    for i in range(32):
        hdr[0x40 + i] = 255
    if enable_ch0:
        hdr[0x40] = 0

    body = bytes(ords)
    next_para = (len(hdr) + len(body) + ins_num * 2 + pat_num * 2 + 15) // 16

    ins_para = 0
    ins_block = b''
    sample_block = b''
    if ins_num:
        ins_buf = bytearray(ins)
        ins_para = next_para
        ins_block = pad16(bytes(ins_buf))
        next_para += len(ins_block) // 16
        if sample and ins_buf[0] == 1:
            sample_para = next_para
            ins_buf[0x0D] = (sample_para >> 16) & 0xFF
            struct.pack_into('<H', ins_buf, 0x0E, sample_para & 0xFFFF)
            ins_block = pad16(bytes(ins_buf))
            sample_block = pad16(sample)
            next_para += len(sample_block) // 16

    pat_para = 0
    pat_block = b''
    if pat_num:
        pat_para = next_para
        pat_block = pad16(struct.pack('<H', len(pat) + 2) + pat)

    ptrs = bytearray()
    if ins_num:
        ptrs += struct.pack('<H', ins_para)
    if pat_num:
        ptrs += struct.pack('<H', pat_para)

    file_data = pad16(bytes(hdr) + body + bytes(ptrs)) + ins_block + sample_block + pat_block
    with open(path, 'wb') as f:
        f.write(file_data)


# empty/minimal
write_s3m(os.path.join(out, 'empty.s3m'), ords=b'\xff\xff')

# looping 64-byte 8-bit unsigned sine PCM note fixture
sine_pcm = bytes(int(128 + 100 * math.sin(2.0 * math.pi * i / 64.0)) for i in range(64))
pcm_ins = bytearray(80)
pcm_ins[0x00] = 1
struct.pack_into('<I', pcm_ins, 0x10, len(sine_pcm))
struct.pack_into('<I', pcm_ins, 0x14, 0)
struct.pack_into('<I', pcm_ins, 0x18, len(sine_pcm))
pcm_ins[0x1C] = 64
pcm_ins[0x1F] = 1  # loop enabled
struct.pack_into('<I', pcm_ins, 0x20, 8363)
pcm_ins[0x30:0x34] = b'Sine'
pcm_ins[0x4C:0x50] = b'SCRS'
note_pat = b'\x60\x40\x01\x40' + b'\x00' * 64
write_s3m(
    os.path.join(out, 'note.s3m'),
    ords=b'\x00\xff',
    pat=note_pat,
    ins=bytes(pcm_ins),
    sample=sine_pcm,
    enable_ch0=True,
)

# AdLib instrument + empty 64-row pattern fixture
adlib_ins = bytearray(80)
adlib_ins[0x00] = 2
adlib_ins[0x1C] = 64
struct.pack_into('<I', adlib_ins, 0x20, 8363)
adlib_ins[0x30:0x33] = b'ADL'
adlib_ins[0x4C:0x50] = b'SCRI'
write_s3m(
    os.path.join(out, 'adlib.s3m'),
    ords=b'\x00\xff',
    pat=b'\x00' * 64,
    ins=bytes(adlib_ins),
)


def encode_pat(events):
    """events: dict[(row, ch)] -> (note, ins, vol, cmd, info)"""
    buf = bytearray()
    for row in range(64):
        for ch in range(32):
            ev = events.get((row, ch))
            if ev is None:
                continue
            note, ins, vol, cmd, info = ev
            mask = ch
            if note is not None or ins is not None:
                mask |= 0x20
            if vol is not None:
                mask |= 0x40
            if cmd is not None or info is not None:
                mask |= 0x80
            buf.append(mask)
            if mask & 0x20:
                buf.append(0xFF if note is None else note)
                buf.append(0 if ins is None else ins)
            if mask & 0x40:
                buf.append(vol)
            if mask & 0x80:
                buf.append(0 if cmd is None else cmd)
                buf.append(0 if info is None else info)
        buf.append(0)
    return bytes(buf)


def write_s3m_multi(path, name, ords, pats, instruments, samples, enable_chs):
    ord_num = len(ords)
    ins_num = len(instruments)
    pat_num = len(pats)

    hdr = bytearray(0x60)
    hdr[0:min(len(name), 28)] = name[:28]
    hdr[0x1C] = 0x1A
    hdr[0x1D] = 16
    struct.pack_into('<H', hdr, 0x20, ord_num)
    struct.pack_into('<H', hdr, 0x22, ins_num)
    struct.pack_into('<H', hdr, 0x24, pat_num)
    struct.pack_into('<H', hdr, 0x26, 0)
    struct.pack_into('<H', hdr, 0x28, 0x1320)
    struct.pack_into('<H', hdr, 0x2A, 2)
    hdr[0x2C:0x30] = b'SCRM'
    hdr[0x30] = 64
    hdr[0x31] = 6
    hdr[0x32] = 125
    hdr[0x33] = 0x30
    hdr[0x34] = 16
    hdr[0x35] = 0
    for i in range(32):
        hdr[0x40 + i] = 255
    for ch, hw in enable_chs:
        hdr[0x40 + ch] = hw

    body = bytes(ords)
    next_para = (len(hdr) + len(body) + ins_num * 2 + pat_num * 2 + 15) // 16

    ins_paras = []
    ins_blocks = bytearray()
    smp_blocks = bytearray()
    for raw_ins, smp in zip(instruments, samples):
        ib = bytearray(raw_ins)
        ins_paras.append(next_para)
        next_para += len(pad16(bytes(ib))) // 16
        if smp and ib[0] == 1:
            sp = next_para
            ib[0x0D] = (sp >> 16) & 0xFF
            struct.pack_into('<H', ib, 0x0E, sp & 0xFFFF)
            sb = pad16(smp)
            smp_blocks += sb
            next_para += len(sb) // 16
        ins_blocks += pad16(bytes(ib))

    pat_paras = []
    pat_blocks = bytearray()
    for pat in pats:
        pat_paras.append(next_para)
        pb = pad16(struct.pack('<H', len(pat) + 2) + pat)
        pat_blocks += pb
        next_para += len(pb) // 16

    ptrs = bytearray()
    for p in ins_paras:
        ptrs += struct.pack('<H', p)
    for p in pat_paras:
        ptrs += struct.pack('<H', p)

    file_data = pad16(bytes(hdr) + body + bytes(ptrs)) + bytes(ins_blocks) + bytes(smp_blocks) + bytes(pat_blocks)
    with open(path, 'wb') as f:
        f.write(file_data)


# Effects parity fixture: looping PCM + melodic AdLib, 2 patterns exercising Axx/Txx/Vxx/SDx/D0x/Cxx
adlib_lead = bytearray(80)
adlib_lead[0x00] = 2
adlib_lead[0x10:0x1C] = bytes([0x01, 0x01, 0x10, 0x00, 0xF1, 0xF2, 0x22, 0x35, 0x00, 0x00, 0x04, 0x00])
adlib_lead[0x1C] = 64
struct.pack_into('<I', adlib_lead, 0x20, 8363)
adlib_lead[0x30:0x34] = b'Lead'
adlib_lead[0x4C:0x50] = b'SCRI'

fx_pat0 = encode_pat({
    (0, 0): (0x40, 1, 64, 19, 0xD2),   # C-4 PCM with SD2 delay
    (0, 1): (None, None, None, 1, 4),  # A04 speed
    (0, 2): (None, None, None, 20, 140),  # T8C (140 BPM)
    (2, 0): (None, None, None, 4, 0x04),  # D04 volslide down
    (4, 3): (0x47, 2, 48, 22, 0x30),   # G-4 AdLib + V30
    (8, 1): (None, None, None, 3, 0x08),  # C08 BCD break to row 8
})
fx_pat1 = encode_pat({
    (8, 0): (0x4C, 1, 56, 19, 0xC2),   # C-5 PCM with SC2 note cut
    (8, 3): (0x40, 2, 48, 22, 0x40),   # C-4 AdLib + V40
})
write_s3m_multi(
    os.path.join(out, 'effects.s3m'),
    b'EFFECTS',
    b'\x00\x01\xff',
    [fx_pat0, fx_pat1],
    [bytes(pcm_ins), bytes(adlib_lead)],
    [sine_pcm, b''],
    [(0, 0), (1, 1), (2, 2), (3, 16)],
)
print('ok')
