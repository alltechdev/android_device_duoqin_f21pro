#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Include the stock companion classes referenced by the local IMS candidate."""
from pathlib import Path
import re
import shutil
import sys

DESCRIPTOR = re.compile(r'L([a-zA-Z0-9_$/-]+);')


def collect(app, jars):
    sources = {}
    for root in jars:
        for path in root.rglob('*.smali'):
            name = path.relative_to(root).with_suffix('').as_posix()
            if name in sources:
                raise ValueError('ambiguous companion ' + name)
            sources[name] = path
    pending = list(app.rglob('*.smali'))
    selected = set()
    while pending:
        for name in DESCRIPTOR.findall(pending.pop().read_text()):
            if name in sources and name not in selected:
                selected.add(name)
                pending.append(sources[name])
    for name in sorted(selected):
        target = app / (name + '.smali')
        if target.exists():
            raise ValueError('duplicate app class ' + name)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(sources[name], target)
    return len(selected), len(sources)


if __name__ == '__main__':
    used, total = collect(Path(sys.argv[1]), [Path(arg) for arg in sys.argv[2:]])
    if not used:
        raise ValueError('empty companion set')
    print(f'Bundled {used} of {total} classes by static descriptor references')
