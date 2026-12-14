#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Rebuild the local unsigned IMS input from the F21 USA 6.1.3 ext4 system image."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_STORED

from companions import collect
from ims_fixups import adapt

HERE = Path(__file__).resolve().parent
INPUTS = ('priv-app/ImsService/ImsService.apk', 'framework/mediatek-common.jar',
          'framework/mediatek-ims-base.jar', 'framework/mediatek-ims-common.jar')


def extract(image, stock):
    pins = {
        'ImsService.apk': 'bd36df2afd1caefa588c8c493198c55920a8dc8f6b1cafd0f662d6d5d4e3440e',
        'mediatek-common.jar': 'e02fa87f15345b5b5be677bb6cd5af26d7db4e05702b725859d77de8aec95786',
        'mediatek-ims-base.jar': '2cb7bb93a96ad72ebc19e8819cab2d81f76197cd0c5dd9b5475b292cac143af4',
        'mediatek-ims-common.jar': 'a675681af545ff66516ce44e7e784e2f8d506d3aafe5ccd8cbc80d953718d2e6',
    }
    stock.mkdir()
    for name in INPUTS:
        data = subprocess.check_output(['debugfs', '-R', 'cat /system/' + name, image])
        path = stock / Path(name).name
        if hashlib.sha256(data).hexdigest() != pins[path.name]:
            raise ValueError('unexpected stock input ' + name)
        path.write_bytes(data)


def package(source, target):
    # apktool order and ZIP timestamps depend on the build host.
    with ZipFile(source) as apk, ZipFile(target, 'x') as result:
        if len(apk.namelist()) != len(set(apk.namelist())):
            raise ValueError('duplicate APK member')
        for name in sorted(apk.namelist()):
            entry = ZipInfo(name)
            entry.compress_type = ZIP_STORED
            result.writestr(entry, apk.read(name))


def build(work, top):
    tools = top / 'prebuilts'
    jdk = tools / 'jdk/jdk21/linux-x86/bin'
    apktool = [jdk / 'java', '-jar', tools / 'extract-tools/common/apktool/apktool.jar']
    stock = work / 'stock'
    decoded = work / 'decoded'
    for name in INPUTS:
        source = stock / Path(name).name
        dest = decoded if source.suffix == '.apk' else work / source.stem
        subprocess.run([*apktool, 'd', '-r', source, '-o', dest], check=True)
    adapt(decoded)
    count, _ = collect(decoded / 'smali', [work / Path(n).stem / 'smali' for n in INPUTS[1:]])
    if count != 40:
        raise ValueError('unexpected companion class count')
    classes = work / 'classes'
    dex = work / 'dex'
    dex.mkdir()
    subprocess.run([jdk / 'javac', '--release', '8', '-d', classes,
                    '-cp', tools / 'sdk/36/public/android.jar',
                    *sorted((HERE / 'compile-only').glob('*.java')), HERE / 'DataAssist.java',
                    HERE / 'RadioMetrics.java', HERE / 'RadioMetricsTest.java'], check=True)
    subprocess.run([jdk / 'java', '-cp', classes, 'org.lineageos.f21.ims.RadioMetricsTest'],
                   check=True)
    subprocess.run([jdk / 'java', '-cp', tools / 'r8/r8.jar', 'com.android.tools.r8.D8',
                    '--min-api', '30', '--lib', tools / 'sdk/36/public/android.jar', '--output',
                    dex, classes / 'org/lineageos/f21/ims/RadioMetrics.class',
                    *sorted((classes / 'org/lineageos/f21/ims').glob('DataAssist*.class'))], check=True)
    app = work / 'local.apk'
    subprocess.run([*apktool, 'b', decoded, '-o', app], check=True)
    with ZipFile(app, 'a') as apk, ZipFile(stock / 'ImsService.apk') as original:
        for entry in ('AndroidManifest.xml', 'resources.arsc'):
            if original.read(entry) != apk.read(entry):
                raise ValueError('unexpected change to ' + entry)
        apk.write(dex / 'classes.dex', 'classes2.dex')
    return app


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('lineage', type=Path)
    parser.add_argument('image', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    os.umask(0o077)
    with tempfile.TemporaryDirectory(dir=args.output.parent) as directory:
        work = Path(directory).resolve()
        extract(args.image.resolve(), work / 'stock')
        apk = build(work, args.lineage.resolve())
        result = work / 'F21ImsService.apk'
        unaligned = work / 'unaligned.apk'
        package(apk, unaligned)
        align = args.lineage.resolve() / 'prebuilts/build-tools/linux-x86/bin/zipalign'
        subprocess.run([align, '4', unaligned, result], check=True)
        subprocess.run([align, '-c', '4', result], check=True)
        os.link(result, args.output)
        print(hashlib.sha256(result.read_bytes()).hexdigest(), args.output)


if __name__ == '__main__':
    main()
