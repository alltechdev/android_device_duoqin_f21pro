#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Install the F21 platform sources from the Android workspace root."""

import argparse
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

DEVICE = Path(__file__).resolve().parent
HOSTAPD = 'external/wpa_supplicant_8/hostapd/Android.bp.in'


def git(root, *args):
    return subprocess.check_output(['git', '-C', root, *args])


def contents(path):
    if path.resolve() != path or path.is_symlink():
        raise ValueError(f'Refusing symlink at {path}')
    if path.exists():
        if not path.is_file():
            raise ValueError(f'Expected a file at {path}')
        return path.read_bytes()
    return None


def sources(previous=None):
    if git(DEVICE, 'diff', '--name-only', 'HEAD', '--', 'platform'):
        raise ValueError('Commit or restore changes under platform/ first')
    origins = (DEVICE / 'platform/ORIGINS.md').read_text(encoding='utf-8')
    projects = {}
    for name, revision in re.findall(
            r'^\| (?:LineageOS|AOSP) (\S+) \| ([0-9a-f]{40}) \|', origins, re.M):
        if name == 'Launcher3':
            name = 'packages/apps/Launcher3'
        projects[name] = (revision, {})

    paths = git(DEVICE, 'ls-tree', '-r', '--name-only', 'HEAD:platform')
    updates = {}
    if previous is not None:
        # Only update files from a known installation of this device tree.
        if not re.fullmatch(r'[0-9a-f]{7,40}', previous):
            raise ValueError('Expected a previous device commit ID')
        old = git(DEVICE, 'rev-parse', '--verify', previous + '^{commit}').decode().strip()
        git(DEVICE, 'merge-base', '--is-ancestor', old, 'HEAD')
        if git(DEVICE, 'ls-tree', '-r', '--name-only', old + ':platform') != paths:
            raise ValueError('Platform file list changed. Start from clean checkouts.')
        changed = git(DEVICE, 'diff', '--name-only', old + ':platform', 'HEAD:platform')
        for rel in changed.decode().splitlines():
            if '/' in rel:
                updates[rel] = git(DEVICE, 'show', old + ':platform/' + rel)

    accepted = {}
    for path in paths.decode().splitlines():
        if '/' not in path:  # Notices and attribution
            continue
        project, = [p for p in projects if path.startswith(p + '/')]
        rel = path[len(project) + 1:]
        if path == HOSTAPD:
            rel = rel[:-3]
        data = contents(DEVICE / 'platform' / path)
        if data is None or rel in projects[project][1]:
            raise ValueError(f'Missing or duplicate source for {path}')
        projects[project][1][rel] = data
        if path in updates:
            accepted.setdefault(project, {})[rel] = updates[path]
    if not projects or any(not files for _, files in projects.values()):
        raise ValueError('Incomplete platform source inventory')
    return projects, accepted


def matches_revision(root, revision, head, files, previous):
    if head == revision:
        return True
    # Some Android workspaces commit the platform overlay locally. Accept
    # one child of the pinned base only when every change is ours.
    if git(root, 'rev-parse', head + '^@').splitlines() != [revision.encode()]:
        return False
    changes = git(root, 'diff-tree', '-r', '--no-renames', '--name-only', '-z',
                  revision, head).decode().split('\0')[:-1]
    if not changes or not set(changes).issubset(files):
        return False
    for rel in changes:
        entry = git(root, 'ls-tree', head, '--', rel)
        if not entry.startswith(b'100644 blob '):
            return False
        blob = git(root, 'cat-file', 'blob', head + ':' + rel)
        if blob != files[rel] and blob != previous.get(rel):
            return False
    return True


def preflight(projects, accepted):
    changes = []
    for name, (revision, files) in projects.items():
        root = Path.cwd() / name
        checkout, head = git(root, 'rev-parse', '--show-toplevel', 'HEAD').decode().splitlines()
        previous = accepted.get(name, {})
        if str(root) != checkout or not matches_revision(root, revision, head, files, previous):
            raise ValueError(f'Expected {name} at {revision}')
        staged = git(root, 'diff', '--cached', '--name-only', 'HEAD', '--', *files)
        if staged:
            raise ValueError(f'Staged changes in {name}: {staged.decode().strip()}')
        tracked = git(root, 'ls-tree', '-r', '--name-only', 'HEAD', '--', *files)
        existing = set(tracked.decode().splitlines())
        for rel, data in files.items():
            path = root / rel
            current = contents(path)
            if current == data:
                continue
            original = git(root, 'show', 'HEAD:' + rel) if rel in existing else None
            if current != original and current != previous.get(rel, original):
                raise ValueError(f'Local change at {name}/{rel}')
            changes.append((path, current, data))
    return changes


def install(path, original, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = tempfile.NamedTemporaryFile(dir=path.parent, delete=False)
    temporary = Path(tmp.name)
    try:
        with tmp:
            tmp.write(data)
        if contents(path) != original:
            raise ValueError(f'File changed during install: {path}')
        temporary.chmod(0o644 if original is None else path.stat().st_mode & 0o777)
        if original is None:
            os.link(temporary, path)
        else:
            temporary.replace(path)
    finally:
        temporary.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='verify installation without writing')
    parser.add_argument('--update-from', metavar='COMMIT',
                        help='also accept unmodified platform files from this older device commit')
    args = parser.parse_args()
    projects, accepted = sources(args.update_from)
    pending = preflight(projects, accepted)
    if args.check and pending:
        sys.exit(f'{len(pending)} files pending, starting with {pending[0][0]}')
    for change in pending:
        install(*change)
    if pending and preflight(projects, accepted):
        sys.exit('Platform verification failed')
    total = sum(len(files) for _, files in projects.values())
    print(f'{len(pending)} updated, {total} verified across {len(projects)} projects')


if __name__ == '__main__':
    try:
        main()
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
