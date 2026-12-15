#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Build Traditional T9 Lite from an immutable upstream release before running Soong."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
TOP = HERE.parents[3]
PIN = '06b127ed31d97370ccb5733039cdc67505dc8b5a'
URL = 'https://github.com/sspanak/tt9.git'


def build(source):
    if not source.exists():
        subprocess.run(['git', 'clone', '--filter=blob:none', '--single-branch', '--branch',
                        'v65.0', URL, str(source)], check=True)

    def git(*args):
        return subprocess.check_output(['git', *args], cwd=source, text=True).strip()

    # TT9 computes the release and version code from tag and commit counts.
    if (git('rev-parse', 'HEAD') != PIN or git('rev-list', '--count', 'HEAD') != '1671'
            or len(git('tag','--list','v[0-9]*').splitlines()) != 65):
        raise ValueError('Expected v65.0 with full history and its 65 version tags')
    env = os.environ.copy()
    env['JAVA_HOME'] = str(TOP/'prebuilts/jdk/jdk21/linux-x86')
    env.setdefault('ANDROID_HOME', str(Path.home()/'Android/Sdk'))
    with tempfile.TemporaryDirectory(dir=source.parent) as tmp:
        checkout = Path(tmp)/'tt9'
        git('worktree', 'add', '--detach', str(checkout), PIN)
        try:
            subprocess.run(['bash', 'gradlew', '--no-daemon', '--max-workers=4',
                            '-Dorg.gradle.jvmargs=-Xmx20g -Dfile.encoding=UTF-8',
                            ':app:assembleLiteRelease'], check=True, cwd=checkout, env=env)
            out = checkout/'app/build/outputs/apk/lite/release'
            info = json.loads((out/'output-metadata.json').read_bytes())
            entry, = info['elements']
            if (info['applicationId'], info['variantName'], entry['versionCode'],
                entry['versionName']) != ('io.github.sspanak.tt9','liteRelease',1671,'65.0'):
                raise ValueError('TT9 build identity')
            apk = out/'tt9-v65.0.apk'
            shutil.copyfile(apk, HERE/'TT9.apk.tmp')
            (HERE/'TT9.apk.tmp').replace(HERE/'TT9.apk')
            print(hashlib.sha256(apk.read_bytes()).hexdigest(), 'TT9.apk')
        finally:
            git('worktree','remove','--force',str(checkout))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, default=TOP/'.repo/f21-tt9-v65')
    build(parser.parse_args().source.resolve())
