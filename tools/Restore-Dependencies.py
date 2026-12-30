"""Restore pinned sources, preserving eMule's tracked TLS port. Never execute them."""
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tarfile
import urllib.request

ROOT = Path(__file__).resolve().parent.parent
LOCK = json.loads((ROOT / 'tools/dependencies.lock.json').read_text(encoding='utf-8-sig'))
CACHE = ROOT / 'evidence/dependency-pins'

def git(path, *args):
    result = subprocess.run(['git', '-c', 'core.longpaths=true', '-C', str(path), *args],
                            capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError(result.stderr[-1800:])
    return result.stdout.strip()

def configure_id3lib(destination):
    # MSVC v141 implements standard for-loop scopes. Keep xkeycheck enabled;
    # remove the obsolete config setting instead of permitting keyword macros.
    text = (destination / 'config.h.win32').read_text(encoding='ascii')
    setting = '#define CXX_HAS_BUGGY_FOR_LOOPS 1'
    if text.count(setting) != 1:
        raise RuntimeError('Unexpected id3lib Win32 configuration')
    text = text.replace(setting, '/* CXX_HAS_BUGGY_FOR_LOOPS: not applicable to MSVC v141 */')
    (destination / 'config.h').write_text(text, encoding='ascii')

def restore(dep):
    identity = dep.get('commit', dep.get('sha256'))
    destination = ROOT / dep['destination']
    marker = destination / '.emule-dependency-pin'
    if marker.exists():
        if marker.read_text().strip() != identity:
            raise RuntimeError(f'{destination}: pin differs; preserve and inspect manually')
        if dep['name'] == 'id3lib':
            configure_id3lib(destination)
        print(f"PRESENT {dep['name']} {identity}")
        return
    native_port = ROOT / 'mbedtls/tf-psa-crypto/include/mbedtls/threading_alt.h'
    port_bytes = native_port.read_bytes()
    if destination.exists():
        files = [p for p in destination.rglob('*') if p.is_file()]
        if dep['name'] != 'mbedtls' or files != [native_port]:
            raise RuntimeError(f'{destination}: existing files without matching marker; refusing overwrite')
    if 'repository' in dep:
        source = CACHE / dep['name']
        if not source.exists():
            result = subprocess.run(['git', '-c', 'core.longpaths=true', '-c', 'advice.detachedHead=false',
                'clone', '--quiet', '--depth', '1', '--branch', dep['ref'], dep['repository'], str(source)],
                capture_output=True, text=True)
            if result.returncode:
                raise RuntimeError(result.stderr[-1800:])
        if git(source, 'rev-parse', 'HEAD') != dep['commit']:
            raise RuntimeError(f'{source}: tag/commit mismatch')
        if dep.get('recursive'):
            git(source, 'submodule', 'update', '--init', '--recursive', '--depth', '1')
            for path, commit in LOCK['mbedtls_submodules'].items():
                if git(source / path, 'rev-parse', 'HEAD') != commit:
                    raise RuntimeError(f'TLS submodule mismatch: {path}')
        source = source / dep['subdirectory']
    else:
        archive = CACHE / 'id3lib-3.8.3.tar.gz'
        if not archive.exists():
            urllib.request.urlretrieve(dep['url'], archive)
        if hashlib.sha256(archive.read_bytes()).hexdigest() != dep['sha256']:
            raise RuntimeError('id3lib archive checksum mismatch; no extraction')
        source = CACHE / dep['archive_root']
        if not source.exists():
            with tarfile.open(archive) as stream:
                stream.extractall(CACHE, filter='data')
    shutil.copytree(source, destination, dirs_exist_ok=True, symlinks=True,
                    ignore=shutil.ignore_patterns('.git'))
    if dep['name'] == 'mbedtls':
        native_port.write_bytes(port_bytes)
        # Required by the existing nine-callback TLSthreading API, not a feature change.
        config = destination / 'tf-psa-crypto/include/psa/crypto_config.h'
        text = config.read_text(encoding='utf-8')
        for definition in ('MBEDTLS_THREADING_C', 'MBEDTLS_THREADING_ALT'):
            old = f'//#define {definition}\n'
            if text.count(old) != 1:
                raise RuntimeError(f'Unexpected TLS configuration: {definition}')
            text = text.replace(old, f'#define {definition}\n')
        config.write_text(text, encoding='utf-8')
    if dep['name'] == 'id3lib':
        configure_id3lib(destination)
    marker.write_text(identity + '\n')
    print(f"RESTORED {dep['name']} {dep['version']} {identity}")

if __name__ == '__main__':
    CACHE.mkdir(parents=True, exist_ok=True)
    for dependency in LOCK['dependencies']:
        restore(dependency)
