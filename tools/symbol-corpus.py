#!/usr/bin/env python3
"""Generate deterministic C17 ELF/DWARF sizing inputs; compile them separately."""
import argparse
import hashlib
import json
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, help='new output directory')
    parser.add_argument('--units', type=int, default=4)
    parser.add_argument('--records', type=int, default=256,
                        help='function/global pairs per compilation unit')
    parser.add_argument('--name-bytes', type=int, default=300,
                        help='shared identifier prefix length')
    options = parser.parse_args()
    if not (1 <= options.units <= 64 and 1 <= options.records <= 4096 and
            options.units * options.records <= 16384 and 1 <= options.name_bytes <= 4096):
        parser.error('require 1..64 units, 1..4096 pairs/unit, at most 16384 pairs and 1..4096 prefix bytes')
    estimate = options.units * options.records * (options.name_bytes * 5 + 512)
    if estimate > 256 * 1024 * 1024:
        parser.error('estimated generated source exceeds 256 MiB')
    if options.directory.exists():
        parser.error('output directory must not already exist')
    options.directory.mkdir(parents=True)
    prefix = 's' * options.name_bytes
    sources = {}
    for unit in range(options.units):
        lines = ['/* Deterministic symbol sizing fixture; never executed. */',
                 'static volatile unsigned duplicate_counter;']
        if unit == 0:
            lines += ['void sizing_entry(void);', 'void sizing_entry(void)', '{', '    for (;;) {}', '}']
        for record in range(options.records):
            name = f'{prefix}_u{unit:04d}_r{record:06d}'
            lines += [f'unsigned {name}_data = {record};',
                      f'unsigned {name}_function(unsigned value);',
                      f'unsigned {name}_function(unsigned value)', '{',
                      f'    return value + {name}_data + duplicate_counter;', '}']
        data = ('\n'.join(lines) + '\n').encode('ascii')
        name = f'unit_{unit:04d}.c'
        (options.directory / name).write_bytes(data)
        sources[name] = hashlib.sha256(data).hexdigest()
    manifest = {'units': options.units, 'pairs_per_unit': options.records,
                'name_prefix_bytes': options.name_bytes, 'sha256': sources}
    (options.directory / 'corpus.json').write_text(json.dumps(manifest, indent=2) + '\n')
    print(json.dumps(manifest, indent=2))


if __name__ == '__main__':
    main()
