"""Read EasyEDA Pro V2 schematic geometry without opening a project."""
import json
from collections import defaultdict
from zipfile import ZipFile


def records(data):
    return [json.loads(line) for line in data.splitlines() if line.strip()]


def encode(rows):
    return ''.join(json.dumps(row, ensure_ascii=False, separators=(',', ':')) + '\n'
                   for row in rows).encode('utf-8')


class Archive:
    def __init__(self, path):
        with ZipFile(path) as archive:
            self.files = {name: archive.read(name) for name in archive.namelist()
                          if not name.endswith('/')}
        self.project = json.loads(self.files['project.json'])
        self.symbols = {}

    def sheets(self):
        for group, schematic in self.project['schematics'].items():
            for page in schematic['sheets']:
                path = f"SHEET/{group}/{page['id']}.esch"
                yield schematic['name'], page, path, Sheet(self, records(self.files[path]))

    def symbol(self, uuid):
        if uuid not in self.symbols:
            parts = defaultdict(list)
            attrs = defaultdict(dict)
            for row in records(self.files[f'SYMBOL/{uuid}.esym']):
                if row[0] == 'PART':
                    part = row[1]
                elif row[0] == 'PIN':
                    parts[part].append(row)
                elif row[0] == 'ATTR':
                    attrs[row[2]][row[3]] = row[4]
            self.symbols[uuid] = parts, attrs
        return self.symbols[uuid]


class Sheet:
    def __init__(self, archive, rows):
        self.archive = archive
        self.rows = rows

    @property
    def attrs(self):
        result = defaultdict(dict)
        for row in self.rows:
            if row[0] == 'ATTR':
                result[row[2]][row[3]] = row
        return result

    @property
    def components(self):
        return {row[1]: row for row in self.rows if row[0] == 'COMPONENT'}

    def pins(self):
        attrs = self.attrs
        for cid, row in self.components.items():
            props = attrs[cid]
            if 'Designator' not in props:
                continue
            ref = props['Designator'][4]
            uuid = props['Symbol'][4] if 'Symbol' in props else (
                self.archive.project['devices'][props['Device'][4]]['attributes']['Symbol'])
            parts, pin_attrs = self.archive.symbol(uuid)
            for pin in parts[row[2]]:
                x, y = pin[4:6]
                if row[6]:
                    x = -x
                angle = row[5] % 360
                for _ in range(angle // 90):
                    x, y = -y, x
                p = pin_attrs[pin[1]]
                yield cid, ref, str(p['NUMBER']), p.get('NAME', ''), (row[3]+x, row[4]+y)

    def wire_at(self, point):
        x, y = point
        for row in self.rows:
            if row[0] != 'WIRE':
                continue
            if any(min(a,c) <= x <= max(a,c) and min(b,d) <= y <= max(b,d)
                   and (x-a)*(d-b) == (y-b)*(c-a)
                   for line in row[2] for a,b,c,d in zip(line[::2], line[1::2], line[2::2], line[3::2])):
                yield row

    def pin_networks(self):
        attrs = self.attrs
        for cid, ref, number, name, point in self.pins():
            nets = sorted({attrs[w[1]]['NET'][4] for w in self.wire_at(point) if 'NET' in attrs[w[1]]})
            yield cid, ref, number, name, point, nets
