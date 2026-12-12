"""Package verified x64 artifacts locally. Never launches eMule or writes to K:."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import shutil
import subprocess
import zipfile
import re

ROOT = Path(__file__).resolve().parent.parent
OFFICIAL_SHA = '8035b94e90e07510e73d64d25b290b2e1429bbbb887709b06ad4268a80777d0e'
ALLOWED = {'emule': {'Port', 'UDPPort', 'MinUpload', 'MaxUpload', 'MaxDownload',
    'DownloadCapacity', 'UploadCapacity', 'UploadCapacityNew', 'MaxConnections',
    'MaxConnectionsPerFiveSeconds', 'FileBufferSizePref', 'FileBufferSize',
    'FileBufferTimeLimit', 'CheckDiskspace', 'MinFreeDiskSpace', 'CommitFiles',
    'SparsePartFiles', 'AllocateFullFile'}, 'upnp': {'EnableUPnP'}}

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidate', type=Path, required=True)
    parser.add_argument('--verification', type=Path, required=True)
    parser.add_argument('--numeric-preferences', type=Path, required=True)
    parser.add_argument('--runtime-evidence', type=Path, required=True)
    parser.add_argument('--source-delivery', type=Path, required=True)
    parser.add_argument('--source-revision', required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--folder-name', default='eMule-Prueba')
    args = parser.parse_args()
    if not re.fullmatch(r'[A-Za-z0-9_-]+', args.folder_name):
        raise ValueError('Portable folder must be a plain directory name')
    output = args.output.resolve()
    if not output.is_relative_to((ROOT / 'evidence').resolve()):
        raise ValueError('Package output must stay inside workspace evidence, never K:')
    staging = output.with_suffix('')
    if output.exists() or staging.exists():
        raise FileExistsError('Preserve the existing package and staging directory')
    report = json.loads(args.verification.read_text(encoding='utf-8-sig'))
    variant = report['variants']['candidate']
    for file, key in [('emule.exe', 'exe_sha256'), ('emule.pdb', 'pdb_sha256')]:
        if sha(args.candidate / file) != variant[key]:
            raise ValueError('Candidate differs from the verified EXE/PDB')
    numeric = json.loads(args.numeric_preferences.read_text(encoding='utf-8-sig'))
    for section, entries in numeric.items():
        if section not in ALLOWED or set(entries) - ALLOWED[section]:
            raise ValueError('Unexpected preference: only numeric non-private settings are accepted')
        if any(type(value) is not int or not -1 <= value <= 0xffffffff for value in entries.values()):
            raise ValueError('Preference value is not a bounded integer')
    official = ROOT / 'evidence/reference-official/eMule0.72a_x64.zip'
    if sha(official) != OFFICIAL_SHA:
        raise ValueError('Official distribution ZIP checksum differs')
    base = staging / args.folder_name
    base.mkdir(parents=True)
    with zipfile.ZipFile(official) as archive:
        for info in archive.infolist():
            parts = PurePosixPath(info.filename.replace('\\', '/')).parts
            if not parts or parts[0] != 'eMule0.72a' or '..' in parts:
                raise ValueError('Unexpected distribution archive path')
            path = base.joinpath(*parts[1:])
            if not path.resolve().is_relative_to(base.resolve()):
                raise ValueError('Archive path escaped staging')
            if info.is_dir():
                path.mkdir(parents=True, exist_ok=True)
            elif path.name.lower() not in {'emule.exe', 'preferences.ini'}:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(archive.read(info))
    for file in ('emule.exe', 'emule.pdb'):
        shutil.copy2(args.candidate / file, base / file)
    for directory in ('Temp', 'Incoming', 'config', 'Fuentes-GPL'):
        (base / directory).mkdir(exist_ok=True)
    # Forced directory mode keeps defaults beside EXE even with a nested unzip.
    settings = {'AppVersion': '0.72a', 'Nick': 'eMule-Prueba-HDD',
        'Autoconnect': 0, 'AutoStart': 0, 'AutoTakeED2KLinks': 0,
        'Splashscreen': 0, 'ConfirmExit': 1, 'UpdateNotifyTestClient': 0,
        'NetworkKademlia': 1, 'NetworkED2K': 1, 'Port': 55862, 'UDPPort': 55872,
        'MaxDownload': -1, 'MaxUpload': 100, 'OpenPortsOnStartUp': 0}
    settings.update(numeric.get('emule', {}))
    upnp = {'EnableUPnP': 0}
    upnp.update(numeric.get('upnp', {}))
    ini = '[eMule]\r\n' + ''.join(f'{key}={value}\r\n' for key, value in settings.items())
    ini += '[UPnP]\r\n' + ''.join(f'{key}={value}\r\n' for key, value in upnp.items())
    (base / 'config/preferences.ini').write_bytes(ini.encode('ascii'))
    (base / 'INICIAR_PRUEBA.cmd').write_bytes(
        b'@echo off\r\nsetlocal\r\n'
        b'if /I not "%~d0"=="K:" (\r\n'
        b'  echo Copia esta carpeta completa a la unidad K: para probar el WD.\r\n'
        b'  pause\r\n  exit /b 1\r\n)\r\n'
        b'tasklist /FI "IMAGENAME eq emule.exe" /NH 2>nul | find /I "emule.exe" >nul\r\n'
        b'if not errorlevel 1 (\r\n'
        b'  echo Cierra eMule antes de abrir la copia de prueba.\r\n'
        b'  pause\r\n  exit /b 1\r\n)\r\n'
        b'set EMULE_IO_DIAG=1\r\n'
        b'start "" /D "%~dp0" "%~dp0emule.exe"\r\nexit /b\r\n')
    readme = '''eMule completo de prueba - tamaño y metadatos en segundo plano

1. Cierra tu eMule habitual para dejar libres sus puertos.
2. Extrae la carpeta eMule-Prueba del ZIP directamente en K:\\.
3. Abre K:\\eMule-Prueba\\INICIAR_PRUEBA.cmd y conecta desde eMule normalmente.

No hace falta otra cuenta Windows ni cambiar el registro manualmente.
El propio emule.exe de este paquete siempre usa su configuración portable.
Temp e Incoming se crean junto al EXE, en la carpeta nueva de la unidad K:.
Tu K:\\emule\\temp queda separado. Añade descargas nuevas para la prueba.
Se han conservado únicamente ajustes numéricos de conexión/búfer, sin identidad,
contraseñas, amigos, créditos ni descargas anteriores.

Prueba varias descargas durante unos minutos, con una carga parecida a la que
provocaba el bloqueo. Indica si la ventana sigue respondiendo y si las descargas
progresan. No hace falta usar un depurador para esta primera comprobación.

    Esta versión consulta, amplía y valida el tamaño en segundo plano durante las descargas.
    Confirma cada ampliación antes de enviar datos a la zona nueva y conserva
    la comprobación de sobrelongitud, con corrección solo sin escrituras pendientes.
    Guarda .part.met y sus backups en segundo plano mediante snapshots.
    Una descarga nueva espera su primer guardado antes de empezar a transferir.
    Los errores se muestran en eMule y permiten reintentar con Reanudar.
    El cierre espera a que terminen los guardados: deja que finalice normalmente.
    Conserva el máximo de 32 escrituras enviadas pendientes de finalizar.
Conserva la ampliación normal y la sincronización periódica en segundo plano.
Los datos restantes permanecen en eMule con su protección de memoria.
El guardado de Preferencias/estadísticas conserva su ruta; todavía puede esperar.
    La preasignación completa opcional también se realiza en el trabajador.
    La carga inicial/importación mantiene una barrera de validación explícita;
    todavía quedan otras rutas de disco síncronas.
La prueba en tu HDD determinará
si elimina tus bloqueos o si necesitamos una captura adicional.

El CMD solo activa el registrador de diagnóstico en memoria y abre emule.exe.
También puedes abrir emule.exe directamente; el modo portable sigue activo.
La prueba no cambia el inicio automático, las asociaciones ni la selección
de directorios de tu instalación habitual. Al terminar puedes cerrar esta copia
y volver a abrir tu eMule habitual. Conserva la carpeta si necesitas reanudar
las descargas de prueba; no mezcles sus archivos con K:\\emule\\temp.

Fuentes y licencias GPL completas en Fuentes-GPL; binario/PDB y hashes en
verificacion-artefactos.json. Evidencia técnica en evidencia-tecnica.
'''
    readme = readme.replace('eMule-Prueba', args.folder_name)
    (base / 'LEEME-PRIMERO.txt').write_text(readme, encoding='utf-8')
    (base / 'verificacion-artefactos.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    shutil.copytree(args.runtime_evidence, base / 'evidencia-tecnica')
    manifest = json.loads((args.source_delivery / 'source-manifest.json').read_text(encoding='utf-8-sig'))
    kept = [row for row in manifest if not row['name'].startswith(('emule-candidate', 'emule-checks'))]
    sources = base / 'Fuentes-GPL'
    for row in kept:
        source = args.source_delivery / 'source' / row['archive']
        if sha(source) != row['sha256']:
            raise ValueError('Preserved dependency source checksum differs')
        shutil.copy2(source, sources / row['archive'])
    own = sources / f'emule-candidate-{args.source_revision[:7]}.tar'
    subprocess.run(['git', '-C', str(ROOT), 'archive', args.source_revision, '-o', str(own)], check=True)
    kept.append({'name': own.stem, 'revision': args.source_revision, 'archive': own.name, 'sha256': sha(own)})
    upstream = ROOT / 'evidence/eMule0.72a-Sources.zip'
    if sha(upstream) != '7457d2b9b11c7800b79f29579854492ab04888ec55c37d78494cf7900f100f9a':
        raise ValueError('Official complete sources checksum differs')
    shutil.copy2(upstream, sources / upstream.name)
    kept.append({'name': 'official-complete-sources', 'archive': upstream.name, 'sha256': sha(upstream)})
    (sources / 'source-manifest.json').write_text(json.dumps(kept, indent=2), encoding='utf-8')
    shutil.copy2(ROOT / 'COPYING', sources / 'COPYING')
    shutil.copy2(ROOT / 'tools/dependencies.lock.json', sources / 'dependencies.lock.json')
    with zipfile.ZipFile(output, 'x', zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for path in sorted(staging.rglob('*')):
            if path.is_file():
                archive.write(path, path.relative_to(staging).as_posix())
        for directory in ('Temp', 'Incoming'):
            archive.writestr(f'{args.folder_name}/{directory}/', b'')
    with zipfile.ZipFile(output) as archive:
        if archive.testzip() is not None:
            raise ValueError('ZIP CRC verification failed')
        for file, key in [('emule.exe', 'exe_sha256'), ('emule.pdb', 'pdb_sha256')]:
            if hashlib.sha256(archive.read(args.folder_name + '/' + file)).hexdigest() != variant[key]:
                raise ValueError('Packaged binary checksum differs')
        for row in kept:
            if hashlib.sha256(archive.read(args.folder_name + '/Fuentes-GPL/' + row['archive'])).hexdigest() != row['sha256']:
                raise ValueError('Packaged source checksum differs')
        if archive.read(args.folder_name + '/config/preferences.ini') != ini.encode('ascii'):
            raise ValueError('Packaged configuration differs')
    result = {'package': str(output), 'bytes': output.stat().st_size, 'sha256': sha(output),
        'source_archives': len(kept), 'crc': 'PASS', 'user_hdd_touched': False}
    output.with_suffix('.verification.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
    print(json.dumps(result))

if __name__ == '__main__':
    main()
