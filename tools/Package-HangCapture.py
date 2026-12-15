"""Add the externally tested watcher to the preserved, verified portable client."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parent.parent
BASE_SHA = '56a64dd2bd7186d0b82f660d4e4cb940cfebc60b549fc2915cf6d14d36f7b573'
EXE_SHA = '3f14c7333c559d24ccbc3aa196f7c8c2c7235adfa26b97b49843ba0d3b7e3dbf'
PDB_SHA = '8d6c972294c6f0a9bfa13c1ff9b01601813cfaeb283c2b2020124181c7cb2c3a'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--revision', required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--overlay-output', type=Path)
    parser.add_argument('--base-package', type=Path)
    parser.add_argument('--base-report', type=Path)
    parser.add_argument('--client-verification', type=Path)
    parser.add_argument('--folder-name', default='eMule-Prueba-Captura')
    parser.add_argument('--base-folder', default='eMule-Prueba-Tamano')
    args = parser.parse_args()
    import re
    assert all(re.fullmatch(r'[A-Za-z0-9_-]+', name) for name in (args.folder_name, args.base_folder))
    exe_sha, pdb_sha, client_source = EXE_SHA, PDB_SHA, '3024ad1ea4b3211ae8838964674a385d0f3c1612'
    if args.client_verification:
        verified = json.loads(args.client_verification.read_text(encoding='utf-8-sig'))
        exe_sha, pdb_sha = verified['variants']['candidate']['exe_sha256'], verified['variants']['candidate']['pdb_sha256']
        client_source = verified['source']
    revision = subprocess.check_output(['git', 'rev-parse', args.revision], cwd=ROOT, text=True).strip()
    source = subprocess.check_output(['git', 'show', revision + ':tools/diagnostics/HangCapture.cpp'], cwd=ROOT)
    identity = json.loads((args.build / 'build-identity.json').read_text(encoding='utf-8-sig'))
    helper = (args.build / 'EmuleHangWatch.exe').read_bytes()
    symbols = (args.build / 'EmuleHangWatch.pdb').read_bytes()
    assert exe_sha.encode('ascii') in source, 'Watcher must pin the verified client'
    assert identity['source_sha256'].lower() == sha(source), 'Build source differs from committed source'
    assert identity['exe_sha256'].lower() == sha(helper) and identity['pdb_sha256'].lower() == sha(symbols), 'Helper artifact identity'
    summary = json.loads((args.build / 'synthetic-summary.json').read_text(encoding='utf-8'))
    assert summary['status'] == 'PASS' and len(summary['cases']) == 11
    output = args.output.resolve()
    assert output.is_relative_to((ROOT / 'evidence').resolve()) and not output.exists()
    source_tar = output.with_suffix('.watcher-source.tar')
    assert not source_tar.exists()
    subprocess.run(['git', 'archive', revision, '-o', str(source_tar), 'COPYING',
                    'tools/diagnostics/HangCapture.cpp', 'tools/diagnostics/Test-HangCapture.ps1',
                    'tools/diagnostics/verify_hang_capture.py', 'tools/Package-HangCapture.py',
                    '.github/workflows/hang-capture.yml', 'docs/STALL_CAPTURE.md', 'docs/CAPTURE_WINDOW_RECOVERY.md', 'docs/ASYNC_PART_HASH_CANDIDATE.md', 'docs/ASYNC_PREFERENCES_CANDIDATE.md', 'tools/Verify-Candidate.py'], cwd=ROOT, check=True)
    base = args.base_package or ROOT / 'evidence/eMule-Prueba-HDD-Tamano-3024ad1.zip'
    base_sha = json.loads(args.base_report.read_text(encoding='utf-8-sig'))['sha256'] if args.base_report else BASE_SHA
    assert sha(base.read_bytes()) == base_sha
    folder = args.folder_name + '/'
    entries = {}
    with zipfile.ZipFile(base) as archive:
        assert archive.testzip() is None
        for name in archive.namelist():
            assert name.startswith(args.base_folder + '/') and '..' not in Path(name).parts
            if not name.endswith('/'):
                entries[name.split('/', 1)[1]] = archive.read(name)
    official_entries = set(entries)
    assert sha(entries['emule.exe']) == exe_sha and sha(entries['emule.pdb']) == pdb_sha
    entries['herramientas/EmuleHangWatch.exe'] = helper
    entries['herramientas/EmuleHangWatch.pdb'] = symbols
    launcher = r'''@echo off
setlocal
if /I not "%~d0"=="K:" (
  echo Extrae la carpeta completa en K: para probar el HDD.
  pause
  exit /b 1
)
set EMULE_IO_DIAG=1
start "" /D "%~dp0" "%~dp0herramientas\EmuleHangWatch.exe" --bootstrap "%~dp0emule.exe"
exit /b
'''
    entries['INICIAR_CAPTURA.cmd'] = launcher.replace('\n', '\r\n').encode('ascii')
    entries['INICIAR_PRUEBA.cmd'] = b'@echo off\r\ncall "%~dp0INICIAR_CAPTURA.cmd"\r\n'
    readme = r'''eMule completo - captura automatica de pausas

1. Cierra cualquier eMule abierto.
2. Extrae eMule-Prueba-Captura en K:\. Conserva las carpetas anteriores.
3. Abre INICIAR_CAPTURA.cmd. Conecta en eMule y prueba descargas nuevas.

Deja abierta la ventana de vigilancia. No necesitas crear cuentas ni instalar nada.
Cuando aparezca la pausa, se intentara capturar automaticamente. Prueba tambien
si vuelve al tamano normal cuando se recupera.

Para acabar, pulsa FINALIZAR PRUEBA Y CERRAR EMULE en el observador.
Confirma el cierre en eMule y espera normalmente. No fuerces el cierre.
El boton VER CAPTURAS EN C: abre los diagnosticos de esta sesion.
Estan en %LOCALAPPDATA%\eMule-HangCapture, en el NVMe, separados de K:.
Comunica la carpeta de la sesion y lo observado; no hace falta otro dump manual.
No se envia ningun archivo automaticamente. Los dumps pueden contener datos privados.

Se conserva el mismo cliente Tamano 3024ad1: esta entrega recoge evidencia,
no declara corregida la congelacion ni el escalado. Temp, Incoming y configuracion
de prueba quedan en esta carpeta de K:. No se importan tus descargas habituales.

Maximo dos intentos por sesion, uno por pausa; la siguiente se habilita tras tres respuestas GUI correctas.
 hasta 768 MiB por dump (alternativa reducida 64 MiB),
4 GiB entre sesiones y reserva de 2 GiB libres en C:. Historial GUI: dos CSV de
4 MiB. Sesion hasta ocho horas. No borra automaticamente las capturas anteriores.
Si no hay espacio/cuota, conserva los resultados y detiene nuevas capturas.
Cerrar solo el observador deja eMule funcionando sin vigilancia.
Abrir emule.exe directamente no activa la captura automatica.

Fuentes y licencia GPL incluidas. Contrato y limites: evidencia-tecnica\STALL_CAPTURE.md.
'''
    if args.client_verification:
        readme = readme.replace('Se conserva el mismo cliente Tamano 3024ad1: esta entrega recoge evidencia,\nno declara corregida la congelacion ni el escalado.',
            'Este candidato guarda Preferencias y verifica partes en segundo plano,\nconservando MD4/AICH, ICH, recuperacion, errores y cierre seguro.')
    readme = readme.replace('eMule-Prueba-Captura', args.folder_name)
    entries['LEEME-PRIMERO.txt'] = readme.replace('\n', '\r\n').encode('ascii')
    contract = (ROOT / 'docs/STALL_CAPTURE.md').read_text(encoding='utf-8')
    # Keep the contract independent of the delivery hash (which depends on this ZIP).
    if '## Evidencia local y entrega' in contract:
        start = contract.index('## Evidencia local y entrega')
        end = contract.index('## Referencias de API', start)
        contract = contract[:start] + contract[end:]
    if args.client_verification:
        contract = contract.replace('3024ad1', client_source[:7]).replace('(Tamaño)', '(Verificacion)')
    entries['evidencia-tecnica/STALL_CAPTURE.md'] = contract.encode('utf-8')
    entries['evidencia-tecnica/CAPTURE_WINDOW_RECOVERY.md'] = (ROOT / 'docs/CAPTURE_WINDOW_RECOVERY.md').read_bytes()
    entries['evidencia-tecnica/ASYNC_PREFERENCES_CANDIDATE.md'] = (ROOT / 'docs/ASYNC_PREFERENCES_CANDIDATE.md').read_bytes()
    entries['evidencia-tecnica/ASYNC_PART_HASH_CANDIDATE.md'] = (ROOT / 'docs/ASYNC_PART_HASH_CANDIDATE.md').read_bytes()
    entries['evidencia-tecnica/hang-capture-synthetic.json'] = (args.build / 'synthetic-summary.json').read_bytes()
    tarname = 'hang-capture-' + revision[:7] + '.tar'
    entries['Fuentes-GPL/' + tarname] = source_tar.read_bytes()
    manifest = json.loads(entries['Fuentes-GPL/source-manifest.json'])
    manifest.append({'name': 'external-hang-capture', 'revision': revision, 'archive': tarname,
                     'sha256': sha(entries['Fuentes-GPL/' + tarname])})
    entries['Fuentes-GPL/source-manifest.json'] = (json.dumps(manifest, indent=2) + '\n').encode()
    report = {'client_source': client_source,
              'client_exe_sha256': exe_sha, 'client_pdb_sha256': pdb_sha,
              'watcher_source': revision, 'watcher_exe_sha256': sha(helper),
              'watcher_pdb_sha256': sha(symbols), 'synthetic_tests': 'PASS',
              'source_archives': len(manifest), 'user_hdd_touched': False,
              'contains_dumps_or_screenshots': False}
    entries['evidencia-tecnica/capture-package.json'] = (json.dumps(report, indent=2) + '\n').encode()
    for name in entries:
        assert Path(name).suffix.lower() != '.dmp', name
        if Path(name).suffix.lower() in ('.png', '.jpg', '.jpeg'):
            assert name in official_entries, 'Only immutable assets from the pinned base ZIP are allowed'
    with zipfile.ZipFile(output, 'x', zipfile.ZIP_DEFLATED) as archive:
        for name, data in sorted(entries.items()):
            archive.writestr(folder + name, data)
    with zipfile.ZipFile(output) as archive:
        assert archive.testzip() is None
        for row in manifest:
            assert sha(archive.read(folder + 'Fuentes-GPL/' + row['archive'])) == row['sha256']
        assert sha(archive.read(folder + 'emule.exe')) == exe_sha
        assert sha(archive.read(folder + 'emule.pdb')) == pdb_sha
    report.update(package_bytes=output.stat().st_size, package_sha256=sha(output.read_bytes()), crc='PASS')
    output.with_suffix('.verification.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    if args.overlay_output:
        overlay = args.overlay_output.resolve()
        assert overlay.is_relative_to((ROOT / 'evidence').resolve()) and not overlay.exists()
        allowed = ['herramientas/EmuleHangWatch.exe', 'herramientas/EmuleHangWatch.pdb',
                   'INICIAR_CAPTURA.cmd', 'INICIAR_PRUEBA.cmd', 'evidencia-tecnica/STALL_CAPTURE.md',
                   'evidencia-tecnica/CAPTURE_WINDOW_RECOVERY.md',
                   'evidencia-tecnica/hang-capture-synthetic.json', 'evidencia-tecnica/capture-package.json',
                   'Fuentes-GPL/' + tarname, 'Fuentes-GPL/COPYING']
        update = dict((name, entries[name]) for name in allowed)
        update['Fuentes-GPL/observador-actualizado-manifest.json'] = (json.dumps(manifest[-1:], indent=2) + '\n').encode()
        update['LEEME-ACTUALIZAR.txt'] = ("Cierra eMule y la ventana de vigilancia.\r\n"
            "Extrae eMule-Prueba-Captura sobre tu carpeta K:\\eMule-Prueba-Captura existente.\r\n"
            "Acepta sustituir las herramientas y los lanzadores. Esta actualizacion no incluye\r\n"
            "emule.exe, configuracion, Temp ni Incoming: conserva tu prueba y sus descargas.\r\n"
            "Vuelve a iniciar INICIAR_CAPTURA.cmd. Al acabar, Finalizar prueba y cerrar eMule.\r\n"
            "Ver capturas en C: abre la sesion que debes comunicar.\r\n").encode('ascii')
        assert all(not name.endswith(('.ini', '.part', '.part.met')) and not name.startswith(('config/', 'Temp/', 'Incoming/')) for name in update)
        with zipfile.ZipFile(overlay, 'x', zipfile.ZIP_DEFLATED) as archive:
            for name, data in sorted(update.items()):
                archive.writestr(folder + name, data)
        with zipfile.ZipFile(overlay) as archive:
            assert archive.testzip() is None
            assert sha(archive.read(folder + 'herramientas/EmuleHangWatch.exe')) == sha(helper)
            assert folder + 'emule.exe' not in archive.namelist()
        overlay.with_suffix('.verification.json').write_text(json.dumps({
            'bytes': overlay.stat().st_size, 'sha256': sha(overlay.read_bytes()),
            'watcher_sha256': sha(helper), 'crc': 'PASS', 'preserves_client_and_downloads': True,
            'files': sorted(update)}, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
