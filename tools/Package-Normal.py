"""Complete local normal-build delivery. Never launches eMule or changes a profile."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parent.parent


def sha(data):
    return hashlib.sha256(data).hexdigest()


def updater(files):
    # The only overwritten files are the application, symbols and stock languages.
    # Existing templates, web customisations, INIs, DATs and downloads are untouched.
    lines = [r'''@echo off
setlocal DisableDelayedExpansion
set "EMULE_TARGET=%~1"
if not defined EMULE_TARGET set "EMULE_TARGET=%ProgramFiles(x86)%\eMule"
if not exist "%EMULE_TARGET%\emule.exe" if "%~1"=="" set "EMULE_TARGET=%ProgramFiles%\eMule"
if not exist "%EMULE_TARGET%\emule.exe" (
  echo No se encuentra la instalacion habitual. Consulta LEEME-PRIMERO.txt.
  pause
  exit /b 1
)
if not "%~1"=="" goto ready
fltmc >nul 2>&1
if not errorlevel 1 goto ready
set "EMULE_UPDATER=%~f0"
powershell.exe -NoProfile -Command "Start-Process -FilePath $env:EMULE_UPDATER -Verb RunAs -Wait"
exit /b %errorlevel%
:ready
set "EMULE_PROCESS_LIST=%TEMP%\emule-update-processes-%RANDOM%-%RANDOM%.txt"
tasklist /FI "IMAGENAME eq emule.exe" /NH > "%EMULE_PROCESS_LIST%" 2>&1
if errorlevel 1 goto processerror
find /I "emule.exe" "%EMULE_PROCESS_LIST%" >nul
set "EMULE_PROCESS_RESULT=%errorlevel%"
del /q "%EMULE_PROCESS_LIST%" >nul 2>&1
if not "%EMULE_PROCESS_RESULT%"=="1" (
  echo Cierra todos los eMule y vuelve a abrir ACTUALIZAR_EMULE.cmd.
  pause
  exit /b 1
)
''']
    for path, digest in files.items():
        win = path.replace('/', '\\')
        lines += [f'certutil -hashfile "%~dp0programa\\{win}" SHA256 2>nul | find /I "{digest}" >nul',
                  'if errorlevel 1 goto payloaderror']
    lines += [r'''set "EMULE_BACKUP=%EMULE_TARGET%\respaldo-antes-actualizar-%RANDOM%-%RANDOM%"
if exist "%EMULE_BACKUP%" goto backuperror
mkdir "%EMULE_BACKUP%"
if errorlevel 1 goto backuperror
''']
    for path in files:
        lines += [f'call :backup "{path.replace("/", chr(92))}"', 'if errorlevel 1 goto backuperror']
    for path, digest in files.items():
        win = path.replace('/', '\\')
        lines += [f'for %%D in ("%EMULE_TARGET%\\{win}") do if not exist "%%~dpD" mkdir "%%~dpD"',
                  f'copy /b /y "%~dp0programa\\{win}" "%EMULE_TARGET%\\{win}" >nul',
                  'if errorlevel 1 goto rollback',
                  f'certutil -hashfile "%EMULE_TARGET%\\{win}" SHA256 2>nul | find /I "{digest}" >nul',
                  'if errorlevel 1 goto rollback']
    lines += [r'''rem Add missing stock resources; never overwrite existing custom resources.
robocopy "%~dp0programa" "%EMULE_TARGET%" /E /XC /XN /XO /XF emule.exe emule.pdb *.ini /XD config /R:0 /W:0 /NFL /NDL /NJH /NJS >nul
if errorlevel 8 goto rollback
echo Actualizacion completada. Abre eMule con tu acceso directo habitual.
echo Configuracion y descargas conservadas. No se ha iniciado eMule.
echo Copia anterior: "%EMULE_BACKUP%"
pause
exit /b 0
:backup
for %%D in ("%EMULE_BACKUP%\%~1") do if not exist "%%~dpD" mkdir "%%~dpD"
if not exist "%EMULE_TARGET%\%~1" (
  >"%EMULE_BACKUP%\%~1.missing" echo missing
  exit /b 0
)
copy /b /y "%EMULE_TARGET%\%~1" "%EMULE_BACKUP%\%~1" >nul
if errorlevel 1 exit /b 1
fc /b "%EMULE_TARGET%\%~1" "%EMULE_BACKUP%\%~1" >nul
exit /b %errorlevel%
:rollback
echo No se pudo completar la copia. Restaurando aplicacion e idiomas anteriores.
''']
    for path in files:
        win = path.replace('/', '\\')
        lines += [f'if exist "%EMULE_BACKUP%\\{win}" copy /b /y "%EMULE_BACKUP%\\{win}" "%EMULE_TARGET%\\{win}" >nul',
                  f'if exist "%EMULE_BACKUP%\\{win}.missing" if exist "%EMULE_TARGET%\\{win}" del /q "%EMULE_TARGET%\\{win}"']
    lines += [r'''echo Conserva el respaldo y revisa la instalacion antes de iniciar eMule.
pause
exit /b 1
:processerror
echo No se pudo comprobar si eMule esta cerrado. No se ha actualizado.
pause
exit /b 1
:payloaderror
echo Paquete incompleto o modificado. No se ha actualizado.
pause
exit /b 1
:backuperror
echo No se pudo crear o verificar el respaldo. No se ha sustituido la aplicacion.
echo Si falta permiso, usa clic derecho y Ejecutar como administrador.
pause
exit /b 1
''']
    return ('\n'.join(lines).replace('\r\n', '\n').replace('\n', '\r\n')).encode('ascii')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--normal-result', type=Path, required=True)
    parser.add_argument('--client-verification', type=Path, required=True)
    parser.add_argument('--source', required=True)
    parser.add_argument('--run', required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    output = args.output.resolve()
    assert output.is_relative_to((ROOT / 'evidence').resolve()) and not output.exists()
    source = subprocess.check_output(['git', 'rev-parse', args.source], cwd=ROOT, text=True).strip()
    verified = json.loads(args.client_verification.read_text(encoding='utf-8-sig'))
    assert verified['source'] == source and verified['run'] == args.run
    spec = importlib.util.spec_from_file_location('verify_candidate', ROOT / 'tools/Verify-Candidate.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    identity = module.inspect(args.build)
    exe = (args.build / 'emule.exe').read_bytes()
    for marker in ('EMULE_PREFS_SELFTEST', 'EMULE_PART_HASH_SELFTEST'):
        assert marker.encode('utf-16-le') not in exe, 'Portable test hooks in normal build'
    normal = json.loads(args.normal_result.read_text(encoding='utf-8-sig'))
    assert normal['status'] == 'PASS' and not normal['observer'] and not normal['realUserData']
    assert {row['directoryMode'] for row in normal['modes']} == {0, 1, 2}
    for row in normal['modes']:
        assert row['status'] == 'PASS' and row['exeSha256'].lower() == identity['exe_sha256']
        assert all(row[k] for k in ('profilePreserved', 'identityPreserved', 'downloadReloaded', 'networkBlocked'))
    official = ROOT / 'evidence/reference-official/eMule0.72a_x64.zip'
    assert sha(official.read_bytes()) == '8035b94e90e07510e73d64d25b290b2e1429bbbb887709b06ad4268a80777d0e'
    entries = {}
    with zipfile.ZipFile(official) as z:
        for name in z.namelist():
            if name.endswith('/'):
                continue
            rel = name.split('/', 1)[1]
            assert '..' not in Path(rel).parts
            if rel.startswith('config/') or rel == 'emule.exe':
                continue
            entries['programa/' + rel] = z.read(name)
    entries['programa/emule.exe'] = exe
    entries['programa/emule.pdb'] = (args.build / 'emule.pdb').read_bytes()
    replace = {k.removeprefix('programa/'): sha(v) for k, v in entries.items()
               if k in ('programa/emule.exe', 'programa/emule.pdb') or k.startswith('programa/lang/')}
    entries['ACTUALIZAR_EMULE.cmd'] = updater(replace)
    entries['LEEME-PRIMERO.txt'] = '''eMule completo para uso habitual, sin observador

1. Cierra todos los eMule y observadores. Extrae esta carpeta en cualquier unidad.
2. Abre ACTUALIZAR_EMULE.cmd y acepta el aviso normal de Windows si aparece.
3. Al indicar Actualizacion completada, abre tu acceso directo habitual.

Detecta eMule en Archivos de programa. Para otra ubicacion, arrastra la carpeta
de instalacion sobre ACTUALIZAR_EMULE.cmd o ejecutalo con esa ruta como argumento.
No elijas la carpeta que solo contiene los archivos descargados.

Sustituye el ejecutable, sus simbolos y los idiomas oficiales, con copia anterior
y comprobacion de hashes. Agrega recursos oficiales ausentes y conserva los ya
existentes. No copia ni reemplaza configuracion, identidad, creditos, categorias,
conocidos, servidores o descargas. No mueve ni mezcla Temp ni Incoming.
El registro conserva la seleccion habitual del perfil. Mantiene sus rutas y sus
limites de red; no aplica los valores del ensayo. La carpeta programa contiene
la distribucion completa, pero actualiza la instalacion para conservar tambien
los perfiles que esten junto al ejecutable. No arranques otra copia en paralelo.

El actualizador no inicia eMule. Conserva el respaldo indicado para recuperar la
aplicacion anterior. No hay observador, captura automatica ni lanzador de pruebas.
La consulta informativa del espacio ocupado se realiza en segundo plano; ?
indica que aun no hay un dato disponible. Cierra eMule normalmente para completar
las escrituras y backups pendientes. Pruebas tecnicas no garantizan ausencia de
otras pausas en todos los discos. Fuentes y licencias incluidas en Fuentes-GPL.
'''.replace('\n', '\r\n').encode('ascii')
    # Retain exact pinned dependency sources, replace only our client source archive.
    with zipfile.ZipFile(ROOT / 'evidence/eMule-Prueba-HDD-Preferencias-base-a4e1fae.zip') as base:
        prefix = 'eMule-Prueba-Preferencias/Fuentes-GPL/'
        manifest = json.loads(base.read(prefix + 'source-manifest.json'))
        manifest = [r for r in manifest if not r['name'].startswith('emule-candidate')]
        for row in manifest:
            data = base.read(prefix + row['archive'])
            assert sha(data) == row['sha256']
            entries['Fuentes-GPL/' + row['archive']] = data
    archive_path = output.with_suffix('.source.tar')
    assert not archive_path.exists()
    subprocess.run(['git', 'archive', source, '-o', str(archive_path)], cwd=ROOT, check=True)
    data = archive_path.read_bytes()
    archive_name = 'emule-normal-' + source[:7] + '.tar'
    entries['Fuentes-GPL/' + archive_name] = data
    manifest.append(dict(name='emule-normal', revision=source, archive=archive_name, sha256=sha(data)))
    entries['Fuentes-GPL/source-manifest.json'] = (json.dumps(manifest, indent=2) + '\n').encode()
    entries['Fuentes-GPL/COPYING'] = (ROOT / 'COPYING').read_bytes()
    report = dict(source=source, run=args.run, normal=identity, normal_modes=[0, 1, 2],
                  profile_update_tests='PASS', source_archives=len(manifest),
                  observer=False, test_profile=False, real_user_data_modified=False,
                  replacement_files=replace, runtime_HDD='PENDING')
    entries['verificacion-artefactos.json'] = (json.dumps(report, indent=2) + '\n').encode()
    assert not any(n.lower().endswith(('.dmp', '.part', '.part.met')) for n in entries)
    assert not any('/config/' in n.lower() or 'hangwatch' in n.lower() or 'iniciar_prueba' in n.lower() for n in entries)
    with zipfile.ZipFile(output, 'x', zipfile.ZIP_DEFLATED) as z:
        for name, data in sorted(entries.items()):
            z.writestr('eMule-Uso-Habitual/' + name, data)
    with zipfile.ZipFile(output) as z:
        assert z.testzip() is None
        assert sha(z.read('eMule-Uso-Habitual/programa/emule.exe')) == identity['exe_sha256']
    report.update(package_bytes=output.stat().st_size, package_sha256=sha(output.read_bytes()), crc='PASS')
    output.with_suffix('.verification.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({k: report[k] for k in ('package_bytes', 'package_sha256', 'source_archives', 'crc', 'observer', 'real_user_data_modified')}))


if __name__ == '__main__':
    main()
