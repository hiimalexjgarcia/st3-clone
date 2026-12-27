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
print('ok')
