"""Lista los presets de un SF2/SF3 (bank, preset, nombre) y tipos de muestra."""
import struct, sys
from collections import Counter

def chunks(data, off, end):
    while off + 8 <= end:
        cid = data[off:off+4]; size = struct.unpack_from('<I', data, off+4)[0]
        yield cid, off+8, size
        off += 8 + size + (size & 1)

def parse(path):
    data = open(path, 'rb').read()
    assert data[:4] == b'RIFF' and data[8:12] == b'sfbk'
    out = {}
    for cid, off, size in chunks(data, 12, len(data)):
        if cid == b'LIST':
            kind = data[off:off+4]; out[kind] = (off+4, off+size)
            for sid, soff, ssize in chunks(data, off+4, off+size):
                out[kind + b'/' + sid] = (soff, ssize)
    return data, out

if __name__ == '__main__':
    data, c = parse(sys.argv[1])
    o, s = c[b'pdta/phdr']
    n = s // 38
    for i in range(n - 1):
        name, prog, bank = struct.unpack_from('<20sHH', data, o + i*38)
        print(bank, prog, name.split(b'\0')[0].decode('latin-1'))
    o, s = c[b'pdta/shdr']
    types = Counter(struct.unpack_from('<H', data, o + i*46 + 44)[0] for i in range(s//46 - 1))
    print('sampleTypes', types, 'samples', s//46 - 1)
    print([k for k in c])
