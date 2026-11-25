import struct, os
out='tests/corpus'
os.makedirs(out, exist_ok=True)

def write_s3m(path, name=b'TEST', ords=b'\x00\xff', pat=b'', ins=b''):
    # minimal S3M: header 96 bytes + orders + ins paraptrs + pat paraptrs + data blocks
    ord_num=len(ords)
    ins_num=1 if ins else 0
    pat_num=1 if pat else 0
    hdr=bytearray(96)
    hdr[0:len(name)] = name[:28]
    hdr[28]=0x1a; hdr[29]=16
    struct.pack_into('<H',hdr,0x20,ord_num)
    struct.pack_into('<H',hdr,0x22,ins_num)
    struct.pack_into('<H',hdr,0x24,pat_num)
    struct.pack_into('<H',hdr,0x28,0)
    struct.pack_into('<H',hdr,0x2a,0x1300)
    struct.pack_into('<H',hdr,0x2e,0x02) # SCRM? ffv; signature at 0x2c
    hdr[0x2c:0x30]=b'SCRM'
    hdr[0x30]=64; hdr[0x31]=6; hdr[0x32]=125; hdr[0x33]=0x10
    hdr[0x34]=16; hdr[0x35]=252
    for i in range(32): hdr[0x40+i]=255
    body=bytearray()
    body += ords
    ins_para=0
    pat_para=0
    next_para=(96+len(body)+ins_num*2+pat_num*2+15)//16
    ins_block=b''
    if ins_num:
        ins_para=next_para
        ins_block=ins
        while len(ins_block)%16!=0: ins_block += b'\x00'
        next_para += len(ins_block)//16
    pat_block=b''
    if pat_num:
        pat_para=next_para
        pat_block=struct.pack('<H',len(pat)) + pat
        while len(pat_block)%16!=0: pat_block += b'\x00'
    ptrs=bytearray()
    if ins_num: ptrs += struct.pack('<H',ins_para)
    if pat_num: ptrs += struct.pack('<H',pat_para)
    file=bytearray(hdr) + body + ptrs
    while len(file)%16!=0: file += b'\x00'
    file += ins_block
    file += pat_block
    with open(path,'wb') as f: f.write(file)

# empty/minimal
write_s3m(os.path.join(out,'empty.s3m'), ords=b'\xff')
# one note pattern
pat=b'\x20\x30\x01\x40\x10\x00' # ch0 mask note+ins+vol, note C-4? 0x30? sem=0 oct=3 maybe; vol 16, end row
pat += b'\x00'
write_s3m(os.path.join(out,'note.s3m'), ords=b'\x00\xff', pat=pat)
# adlib-ish ins header (80 bytes) not fully valid but exercises parser
ins=bytearray(80)
ins[0]=2
ins[0x30:0x34]=b'ADL'
write_s3m(os.path.join(out,'adlib.s3m'), ords=b'\x00\xff', ins=bytes(ins))
print('ok')
