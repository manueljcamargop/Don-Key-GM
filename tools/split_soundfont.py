#!/usr/bin/env python3
"""Divide un SoundFont General MIDI (SF2 o SF3) en un archivo pequeño por sonido.

Don-Key GM toca un solo sonido a la vez: así sólo carga en memoria las muestras
del sonido elegido (unos pocos MB) en lugar del banco completo.

Uso:
    python3 -I tools/split_soundfont.py soundfont-src/MuseScore_General.sf3 Resources/Sounds

Genera <salida>/<banco>-<programa>.sf3 y <salida>/catalog.json (familias y nombres).
Cada archivo conserva el bloque INFO original (autoría y copyright del banco).
"""
import json
import os
import struct
import sys

# --- Familias General MIDI (programas de 8 en 8) -------------------------------
GM_FAMILIES = [
    "Pianos", "Percusión cromática", "Órganos", "Guitarras",
    "Bajos", "Cuerdas", "Ensambles", "Metales",
    "Lengüetas", "Flautas y vientos", "Synth Lead", "Synth Pad",
    "Synth FX", "Étnicos", "Percusivos", "Efectos de sonido",
]
DRUM_FAMILY = "Baterías"
# Kits de batería GS (banco 128). Las variantes numeradas y las de marcha se omiten.
DRUM_KITS = [0, 8, 16, 24, 25, 32, 40, 48]

PHDR, BAG, MOD, GEN, INST, SHDR = 38, 4, 10, 4, 22, 46
GEN_FILTER_FC, GEN_MODENV_TO_FC, GEN_KEY_RANGE, GEN_VEL_RANGE = 8, 11, 43, 44
FILTER_DEFAULTS = {GEN_FILTER_FC: 13500, GEN_MODENV_TO_FC: 0}
BAKE_VELOCITY = 100   # velocidad típica para fijar las modulaciones de filtro
# Sonidos (banco, programa) cuyo brillo depende de moduladores de filtro y que sin ellos
# suenan apagados en TinySoundFont. Los demás se dejan exactamente como en el banco.
BAKE_PRESETS = {(0, 0), (0, 1)}


def source_value(src, key, vel):
    """Valor (0..1 o -1..1) de una fuente de modulador SF2.01; None si depende de un CC."""
    index, is_cc = src & 0x7F, src & 0x80
    if is_cc:
        return None
    if index == 0:
        return 1.0
    if index == 2:
        x = vel / 127.0
    elif index == 3:
        x = key / 127.0
    else:
        return None
    if (src >> 8) & 1:
        x = 1.0 - x
    curve = src >> 10
    if curve == 1:
        x = x * x            # cóncava (aproximación)
    elif curve == 2:
        x = 1.0 - (1.0 - x) * (1.0 - x)   # convexa
    elif curve == 3:
        x = 1.0 if x >= 0.5 else 0.0
    if (src >> 9) & 1:
        x = 2.0 * x - 1.0
    return x


def bake_filter_mods(gens, mods, preset_level=False):
    """TinySoundFont ignora los moduladores SF2.01. Algunos sonidos (los pianos de
    MuseScore_General) cierran el filtro y lo abren con moduladores de velocidad y de
    nota: aquí se suman a los generadores de filtro evaluados en el centro de la zona."""
    lo, hi, vlo, vhi = 0, 127, 0, 127
    for oper, amount in gens:
        if oper == GEN_KEY_RANGE:
            lo, hi = amount & 0xFF, amount >> 8
        if oper == GEN_VEL_RANGE:
            vlo, vhi = amount & 0xFF, amount >> 8
    key = (lo + hi) // 2
    # Con capas de velocidad se usa el centro de cada capa (exacto por capa).
    vel = (vlo + vhi) // 2 if (vlo, vhi) != (0, 127) else BAKE_VELOCITY
    add = {}
    for m in mods:
        src, dest, amount, amt_src, _ = struct.unpack('<HHhHH', m)
        if dest not in FILTER_DEFAULTS or amount == 0:
            continue
        x = source_value(src, key, vel)
        y = source_value(amt_src, key, vel) if amt_src else 1.0
        if x is None or y is None:
            continue
        add[dest] = add.get(dest, 0.0) + amount * x * y
    if not add:
        return gens
    out, seen = [], set()
    for oper, amount in gens:
        if oper in add:
            signed = amount - 0x10000 if amount >= 0x8000 else amount
            amount = int(round(signed + add[oper])) & 0xFFFF
            seen.add(oper)
        out.append((oper, amount))
    for oper, extra in add.items():
        if oper not in seen:
            base = 0 if preset_level else FILTER_DEFAULTS[oper]   # en presets los generadores son sumandos
            out.insert(0, (oper, int(round(base + extra)) & 0xFFFF))
    if preset_level:
        return out
    # Limita el corte del filtro al rango válido (1500..13500 cents).
    return [(o, max(1500, min(13500, a - 0x10000 if a >= 0x8000 else a)) & 0xFFFF) if o == GEN_FILTER_FC else (o, a)
            for o, a in out]
GEN_INSTRUMENT, GEN_SAMPLE_ID = 41, 53


def iter_chunks(data, off, end):
    while off + 8 <= end:
        cid = data[off:off + 4]
        size = struct.unpack_from('<I', data, off + 4)[0]
        yield cid, off + 8, size
        off += 8 + size + (size & 1)


def records(data, chunk, size):
    off, length = chunk
    return [data[off + i * size: off + (i + 1) * size] for i in range(length // size)]


def chunk(cid, payload):
    out = cid + struct.pack('<I', len(payload)) + payload
    return out + (b'\0' if len(payload) & 1 else b'')


def list_chunk(kind, payload):
    return chunk(b'LIST', kind + payload)


class SoundFont:
    def __init__(self, path):
        self.data = open(path, 'rb').read()
        d = self.data
        if d[:4] != b'RIFF' or d[8:12] != b'sfbk':
            raise SystemExit('No es un SoundFont: ' + path)
        self.lists, sub = {}, {}
        for cid, off, size in iter_chunks(d, 12, len(d)):
            if cid == b'LIST':
                kind = d[off:off + 4]
                self.lists[kind] = d[off + 4: off + size]
                for sid, soff, ssize in iter_chunks(d, off + 4, off + size):
                    sub[kind + b'/' + sid] = (soff, ssize)
        self.smpl = sub[b'sdta/smpl']
        self.phdr = records(d, sub[b'pdta/phdr'], PHDR)
        self.pbag = records(d, sub[b'pdta/pbag'], BAG)
        self.pmod = records(d, sub[b'pdta/pmod'], MOD)
        self.pgen = records(d, sub[b'pdta/pgen'], GEN)
        self.inst = records(d, sub[b'pdta/inst'], INST)
        self.ibag = records(d, sub[b'pdta/ibag'], BAG)
        self.imod = records(d, sub[b'pdta/imod'], MOD)
        self.igen = records(d, sub[b'pdta/igen'], GEN)
        self.shdr = records(d, sub[b'pdta/shdr'], SHDR)

    def presets(self):
        for i, rec in enumerate(self.phdr[:-1]):
            name, prog, bank = struct.unpack_from('<20sHH', rec)
            yield i, bank, prog, name.split(b'\0')[0].decode('latin-1').strip()

    @staticmethod
    def bag_range(bags, index):
        return struct.unpack_from('<HH', bags[index]), struct.unpack_from('<HH', bags[index + 1])

    def extract(self, preset_index, bake=False):
        """Devuelve el SF (bytes) con un solo preset y sólo sus muestras."""
        new_pbag, new_pmod, new_pgen = [], [], []
        new_inst, new_ibag, new_imod, new_igen = [], [], [], []
        inst_map, sample_map, sample_order = {}, {}, []

        def use_sample(old):
            if old not in sample_map:
                sample_map[old] = len(sample_order)
                sample_order.append(old)
                link_type = struct.unpack_from('<H', self.shdr[old], 44)[0] & 0x0F
                link = struct.unpack_from('<H', self.shdr[old], 42)[0]
                if link_type in (2, 4, 8) and link < len(self.shdr) - 1:
                    use_sample(link)
            return sample_map[old]

        def use_instrument(old):
            if old in inst_map:
                return inst_map[old]
            inst_map[old] = len(new_inst)
            bag_start = struct.unpack_from('<H', self.inst[old], 20)[0]
            bag_end = struct.unpack_from('<H', self.inst[old + 1], 20)[0]
            new_inst.append(self.inst[old][:20] + struct.pack('<H', len(new_ibag)))
            global_mods = []
            for b in range(bag_start, bag_end):
                (g0, m0), (g1, m1) = self.bag_range(self.ibag, b)
                new_ibag.append(struct.pack('<HH', len(new_igen), len(new_imod)))
                new_imod.extend(self.imod[m0:m1])
                gens = [struct.unpack_from('<HH', self.igen[g]) for g in range(g0, g1)]
                is_global = not gens or gens[-1][0] != GEN_SAMPLE_ID
                if is_global and b == bag_start:
                    global_mods = list(self.imod[m0:m1])
                elif not is_global and bake:
                    gens = bake_filter_mods(gens, global_mods + list(self.imod[m0:m1]))
                for oper, amount in gens:
                    if oper == GEN_SAMPLE_ID:
                        amount = use_sample(amount)
                    new_igen.append(struct.pack('<HH', oper, amount))
            return inst_map[old]

        rec = self.phdr[preset_index]
        bag_start = struct.unpack_from('<H', rec, 24)[0]
        bag_end = struct.unpack_from('<H', self.phdr[preset_index + 1], 24)[0]
        preset_global_mods = []
        for b in range(bag_start, bag_end):
            (g0, m0), (g1, m1) = self.bag_range(self.pbag, b)
            new_pbag.append(struct.pack('<HH', len(new_pgen), len(new_pmod)))
            new_pmod.extend(self.pmod[m0:m1])
            gens = [struct.unpack_from('<HH', self.pgen[g]) for g in range(g0, g1)]
            is_global = not gens or gens[-1][0] != GEN_INSTRUMENT
            if is_global and b == bag_start:
                preset_global_mods = list(self.pmod[m0:m1])
            elif not is_global and bake:
                gens = bake_filter_mods(gens, preset_global_mods + list(self.pmod[m0:m1]), preset_level=True)
            for oper, amount in gens:
                if oper == GEN_INSTRUMENT:
                    amount = use_instrument(amount)
                new_pgen.append(struct.pack('<HH', oper, amount))

        # Muestras: en SF3 start/end son bytes del bloque Ogg y los loops son
        # relativos al inicio de la muestra; en SF2 todo está en muestras de 16 bits.
        smpl_off, _ = self.smpl
        smpl_data = bytearray()
        new_shdr = []
        for old in sample_order:
            s = self.shdr[old]
            name = s[:20]
            start, end, loop_s, loop_e, rate = struct.unpack_from('<5I', s, 20)
            pitch, corr, link, stype = struct.unpack_from('<BbHH', s, 40)
            compressed = bool(stype & 0x10)
            if compressed:
                blob = self.data[smpl_off + start: smpl_off + end]
                new_start = len(smpl_data)
                smpl_data += blob
                new_end = len(smpl_data)
                new_ls, new_le = loop_s, loop_e
            else:
                first, last = start, max(end, loop_e)
                blob = self.data[smpl_off + first * 2: smpl_off + last * 2]
                base = len(smpl_data) // 2
                smpl_data += blob + b'\0' * 92   # 46 muestras de silencio (norma SF2)
                new_start, new_end = base, base + (end - first)
                new_ls, new_le = base + (loop_s - first), base + (loop_e - first)
            new_link = sample_map.get(link, 0)
            new_shdr.append(name + struct.pack('<5IBbHH', new_start, new_end, new_ls, new_le,
                                               rate, pitch, corr, new_link, stype))

        # Tamaño par: algunos lectores (TinySoundFont) no saltan el byte de relleno RIFF.
        if len(smpl_data) & 1:
            smpl_data += b'\0'

        # Registros terminales.
        new_phdr = [rec[:24] + struct.pack('<H', 0) + rec[26:],
                    b'EOP'.ljust(20, b'\0') + struct.pack('<HHHIII', 0, 0, len(new_pbag), 0, 0, 0)]
        new_pbag.append(struct.pack('<HH', len(new_pgen), len(new_pmod)))
        new_pmod.append(b'\0' * MOD)
        new_pgen.append(b'\0' * GEN)
        new_inst.append(b'EOI'.ljust(20, b'\0') + struct.pack('<H', len(new_ibag)))
        new_ibag.append(struct.pack('<HH', len(new_igen), len(new_imod)))
        new_imod.append(b'\0' * MOD)
        new_igen.append(b'\0' * GEN)
        new_shdr.append(b'EOS'.ljust(20, b'\0') + b'\0' * 26)

        pdta = b''.join(chunk(cid, b''.join(recs)) for cid, recs in [
            (b'phdr', new_phdr), (b'pbag', new_pbag), (b'pmod', new_pmod), (b'pgen', new_pgen),
            (b'inst', new_inst), (b'ibag', new_ibag), (b'imod', new_imod), (b'igen', new_igen),
            (b'shdr', new_shdr)])
        body = (b'sfbk' + list_chunk(b'INFO', self.lists[b'INFO'])
                + list_chunk(b'sdta', chunk(b'smpl', bytes(smpl_data)))
                + list_chunk(b'pdta', pdta))
        return b'RIFF' + struct.pack('<I', len(body)) + body


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    src, out_dir = sys.argv[1], sys.argv[2]
    sf = SoundFont(src)
    ext = os.path.splitext(src)[1].lower()
    os.makedirs(out_dir, exist_ok=True)
    for f in os.listdir(out_dir):
        if f.endswith(('.sf2', '.sf3')):
            os.remove(os.path.join(out_dir, f))

    by_key = {(bank, prog): (i, name) for i, bank, prog, name in sf.presets()}
    families = [{"name": n, "sounds": []} for n in GM_FAMILIES] + [{"name": DRUM_FAMILY, "sounds": []}]
    total = 0

    def emit(bank, prog, family):
        nonlocal total
        if (bank, prog) not in by_key:
            print(f'Aviso: falta el preset {bank}:{prog}', file=sys.stderr)
            return
        index, name = by_key[(bank, prog)]
        data = sf.extract(index, bake=(bank, prog) in BAKE_PRESETS)
        fname = f'{bank:03d}-{prog:03d}{ext}'
        with open(os.path.join(out_dir, fname), 'wb') as fh:
            fh.write(data)
        total += len(data)
        families[family]["sounds"].append({"name": name, "bank": bank, "program": prog, "file": fname})

    for prog in range(128):
        emit(0, prog, prog // 8)
    for prog in DRUM_KITS:
        emit(128, prog, len(GM_FAMILIES))

    catalog = {"source": os.path.basename(src), "families": families}
    with open(os.path.join(out_dir, 'catalog.json'), 'w', encoding='utf-8') as fh:
        json.dump(catalog, fh, ensure_ascii=False, indent=1)
    count = sum(len(f["sounds"]) for f in families)
    print(f'{count} sonidos, {total / 1e6:.1f} MB en {out_dir}')


if __name__ == '__main__':
    main()
