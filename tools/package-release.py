"""Bundle the committed sketch and the four verified ESP32-S3 flash segments."""
import argparse
import hashlib
import io
from pathlib import Path
import re
import struct
import subprocess
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
SKETCH = 'JC4827W543-traffic-jam'
KERNELS = {'tj_street', 'tj_blend565', 'tj_orbit', 'tj_siren', 'tj_step',
           'tj_reserve', 'tj_turn', 'tj_sprite', 'tj_copy'}


def git(*args):
    return subprocess.check_output(['git', *args], cwd=ROOT)


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def segments(build, version):
    def artifact(suffix):
        return (build / (SKETCH + '.ino.' + suffix)).read_bytes()

    symbols = set(re.findall(rb'^\s*0x[\da-f]+\s+(tj_\w+)\s*$', artifact('map'), re.M))
    symbols = {s.decode() for s in symbols}
    require(KERNELS <= symbols and not {'tj_bench', 'tj_selftest'} & symbols,
            'Missing production kernels or unexpected test symbols')
    app = artifact('bin')
    marker = ('Traffic Jam | v' + version + ' | test=%d').encode()
    # This archive and its installation notes identify the capacitive board.
    require(b'[board] JC4827W543C flash=' in app,
            'Expected the GT911 capacitive midtown build')
    require(marker in app and b'BEGIN build=' not in app and b'guide-practice' not in app,
            'Expected the matching midtown play build')
    table = artifact('partitions.bin')
    slots = []
    for pos in range(0, len(table) - 31, 32):
        magic, kind, _, start, size = struct.unpack_from('<HBBII', table, pos)
        if magic != 0x50AA:
            break
        if kind == 0:
            slots.append((start, size))
    require(slots and slots[0][0] == 0x10000 and len(app) <= slots[0][1],
            'Unexpected app partition or image too large')
    merged = artifact('merged.bin')
    ota = (build / 'boot_app0.bin').read_bytes()
    require(len(ota) == 8192 and ota[:4] == b'\x01\x00\x00\x00',
            'Missing boot_app0 data')
    files = {}
    for name, data, start, end in [
        ('bootloader.bin', artifact('bootloader.bin'), 0, 0x8000),
        ('partitions.bin', table, 0x8000, 0x9000),
        ('boot_app0.bin', ota, 0xe000, 0x10000),
        ('traffic-jam.bin', app, 0x10000, 0x10000 + slots[0][1]),
    ]:
        require(data and start + len(data) <= end and
                merged[start:start + len(data)] == data, 'Invalid flash segment ' + name)
        files['firmware/' + name] = data
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path, help='New ZIP file')
    parser.add_argument('--build', type=Path, default=ROOT / 'build' / 'build_midtown')
    args = parser.parse_args()
    require(not git('status', '--porcelain', '--untracked-files=normal', '--', 'src', 'tools', 'docs',
                    SKETCH + '.ino', 'sketch.yaml', 'RELEASE.md', 'README.md', 'PLAN.md'),
            'Commit source changes before packaging')
    commit = git('rev-parse', 'HEAD').decode().strip()
    version = re.search(r'#define TJ_VERSION "([\d.]+)"',
                        git('show', commit + ':src/Version.h').decode()).group(1)
    files = segments(args.build, version)
    with ZipFile(io.BytesIO(git('archive', '--format=zip', commit))) as source:
        for path in source.namelist():
            if path.endswith('/') or (not path.startswith(('src/', 'tools/', 'docs/'))
                    and path not in {SKETCH + '.ino', 'README.md', 'PLAN.md', 'sketch.yaml',
                                     'RELEASE.md', 'LICENSE', 'LICENSE.md', 'THIRD_PARTY.md', '.gitignore'}):
                continue
            data = source.read(path)
            if path.startswith('src/'):
                # Arduino CLI adds the source location before the original text.
                built = (args.build / 'sketch' / path).read_bytes()
                if built.startswith(b'#line 1 '):
                    built = built.partition(b'\n')[2]
                require(built.replace(b'\r\n', b'\n') == data.replace(b'\r\n', b'\n'),
                        'Build is out of date for ' + path)
            files[SKETCH + '/' + path] = data
    files['RELEASE.md'] = files[SKETCH + '/RELEASE.md']
    files['BUILD.txt'] = f'Traffic Jam {version}\nCommit {commit}\nProfile midtown\n'.encode()
    manifest = ''.join(f'{hashlib.sha256(data).hexdigest()}  {name}\n'
                       for name, data in sorted(files.items()))
    files['SHA256SUMS.txt'] = manifest.encode()
    with ZipFile(args.output, 'x', compression=ZIP_DEFLATED, compresslevel=9) as bundle:
        for name, data in sorted(files.items()):
            bundle.writestr(name, data)
    with ZipFile(args.output) as bundle:
        require(set(bundle.namelist()) == set(files) and
                all(bundle.read(name) == data for name, data in files.items()),
                'Archive verification failed')
    print(f'Verified {len(files)} files for {version} at {commit}')
    print(hashlib.sha256(args.output.read_bytes()).hexdigest(), args.output)


if __name__ == '__main__':
    main()
