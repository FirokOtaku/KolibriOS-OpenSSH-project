#!/usr/bin/env python3
"""Convert a fasm 'format PE DLL at 0' Kolibri library into the COFF-style
Kolibri DLL layout (.flat code+data, EXPORTS symbol), using a second build
at image base 0x10000 to locate absolute addresses."""
import struct, sys

DELTA = 0x10000

def parse(fn):
    d = open(fn, 'rb').read()
    pe = struct.unpack('<I', d[0x3c:0x40])[0]
    assert d[pe:pe+4] == b'PE\0\0'
    nsec = struct.unpack('<H', d[pe+6:pe+8])[0]
    optsz = struct.unpack('<H', d[pe+20:pe+22])[0]
    ib = struct.unpack('<I', d[pe+24+28:pe+24+32])[0]
    nrva = struct.unpack('<I', d[pe+24+92:pe+24+96])[0]
    exp_rva, exp_sz = struct.unpack('<II', d[pe+24+96:pe+24+104])
    sh = pe + 24 + optsz
    secs = []
    for i in range(nsec):
        s = d[sh+i*40:sh+i*40+40]
        name = s[:8].rstrip(b'\0').decode()
        vs, va, rs, rp = struct.unpack('<IIII', s[8:24])
        secs.append(dict(name=name, vs=vs, va=va, rs=rs, rp=rp))
    return d, ib, exp_rva, secs

def build_image(d, secs):
    # image indexed by RVA; start at lowest section VA
    base = min(s['va'] for s in secs)
    end = max(s['va'] + max(s['vs'], s['rs']) for s in secs)
    img = bytearray(end - base)
    for s in secs:
        off = s['va'] - base
        img[off:off+s['rs']] = d[s['rp']:s['rp']+s['rs']]
    return base, img

def main(f0, f1, out):
    d0, ib0, exp0, s0 = parse(f0)
    d1, ib1, exp1, s1 = parse(f1)
    assert ib0 == 0 and ib1 != 0
    DELTA_ = ib1 - ib0
    b0, img0 = build_image(d0, s0)
    b1, img1 = build_image(d1, s1)
    assert b0 == b1
    relocs = []
    i = 0
    n = len(img0)
    while i <= n - 4:
        v0 = struct.unpack('<I', img0[i:i+4])[0]
        v1 = struct.unpack('<I', img1[i:i+4])[0]
        if v0 != v1 and ((v1 - v0) & 0xffffffff) != DELTA_:
            # byte-wise scan landed inside the fixup recorded just before
            dd = (v1 - v0) & 0xffffffff
            assert any(dd == ((DELTA_ << (8 * k)) & 0xffffffff) for k in (1, 2, 3)), (hex(i), hex(v0), hex(v1))
            i += 1
        elif v0 != v1:
            relocs.append(i + b0)  # RVA of the fixup
            i += 4
        else:
            i += 1
    # locate export directory (RVA) -> offset in flat
    # parse PE export dir to find the Kolibri-style table start? We rebuild simple table.
    def rva2off(rva):
        return rva - b0
    ed = rva2off(exp0)
    flags, ts, maj, minr, name_rva, base_ord, naddr, nname, addr_rva, names_rva, ord_rva = struct.unpack('<IIHHIIIIIII', img0[ed:ed+40])
    # Build Kolibri export table: pairs (name_rva, addr_rva) terminated by 0,0.
    entries = []
    for k in range(nname):
        nrva = struct.unpack('<I', img0[rva2off(names_rva)+4*k:rva2off(names_rva)+4*k+4])[0]
        ordinal = struct.unpack('<H', img0[rva2off(ord_rva)+2*k:rva2off(ord_rva)+2*k+2])[0]
        arva = struct.unpack('<I', img0[rva2off(addr_rva)+4*ordinal:rva2off(addr_rva)+4*ordinal+4])[0]
        entries.append((nrva, arva))
    table = bytearray()
    table_rva = b0 + len(img0)
    table_rva = (table_rva + 3) & ~3
    pad = table_rva - (b0 + len(img0))
    img0 += b'\0' * pad
    trelocs = []
    for nrva, arva in entries:
        trelocs.append(table_rva + len(table))
        trelocs.append(table_rva + len(table) + 4)
        table += struct.pack('<II', nrva, arva)
    table += struct.pack('<II', 0, 0)
    img0 += table
    # RVAs are relative to image base, flat image starts at RVA b0: rebase stored pointers
    img0 = bytearray(img0)
    for r in relocs + trelocs:
        o = r - b0
        v = struct.unpack('<I', img0[o:o+4])[0]
        img0[o:o+4] = struct.pack('<I', (v - b0) & 0xffffffff)
    flat = bytes(img0)
    # all addresses in image are RVAs; flat starts at RVA b0 -> offsets = rva - b0
    flat_size = len(flat)
    # COFF header
    nsec = 2
    hdr = struct.pack('<HHIIIHH', 0x014c, nsec, 0, 0, 0, 0, 0x0184)
    # placeholder, fill later
    sec_flat_raw = 20 + 40*nsec
    reloc_off = sec_flat_raw + flat_size
    allrel = sorted(relocs + trelocs)
    reloc_bytes = b''.join(struct.pack('<IIH', r - b0, 1, 6) for r in allrel)  # symbol .flat (index 1), dir32
    sym_off = reloc_off + len(reloc_bytes)
    def sec_hdr(name, vsize, rawsize, rawptr, relptr, nrel, chars):
        return name.ljust(8, b'\0') + struct.pack('<IIIIIIHHI', vsize, 0, rawsize, rawptr, relptr, 0, nrel, 0, chars)
    sections = sec_hdr(b'.flat', 0, flat_size, sec_flat_raw, reloc_off, len(allrel), 0x40500020)
    sections += sec_hdr(b'.data', 0, 0, 0, 0, 0, 0xc05000c0)
    hdr = struct.pack('<HHIIIHH', 0x014c, nsec, 0, sym_off, 3, 0, 0x0184)
    def sym(name, val, sec, typ, cls):
        return name.ljust(8, b'\0') + struct.pack('<IhHBB', val, sec, typ, cls, 0)
    syms = sym(b'EXPORTS', table_rva - b0, 1, 0, 2) + sym(b'.flat', 0, 1, 0, 3) + sym(b'.data', 0, 2, 0, 3)
    strtab = struct.pack('<I', 4)
    out_data = hdr + sections + flat + reloc_bytes + syms + strtab
    open(out, 'wb').write(out_data)
    print('flat size', flat_size, 'relocs', len(allrel), 'exports', len(entries), 'exports at', hex(table_rva - b0))

main(sys.argv[1], sys.argv[2], sys.argv[3])
