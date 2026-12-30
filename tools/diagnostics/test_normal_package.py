"""Exercise the normal updater against owned files only; never execute eMule."""
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import subprocess

if os.environ.get('GITHUB_ACTIONS') != 'true' or os.environ.get('RUNNER_ENVIRONMENT') != 'github-hosted':
    raise SystemExit('Hosted ephemeral runner only; a real open eMule must never be closed for this test.')
repo = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('normal_package', repo / 'tools/Package-Normal.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
root = repo / 'evidence/normal-update-fixture'
root.mkdir(exist_ok=False)
payload = {'lang/es_ES_T.dll': b'NEW-SPANISH', 'lang/de_DE.dll': b'NEW-GERMAN',
           'emule.exe': b'NEW-NOT-EXECUTED', 'emule.pdb': b'NEW-SYMBOLS', 'emule.portable': b'LocalProfile=1\r\n'}
for name, data in payload.items():
    file = root / 'programa' / name
    file.parent.mkdir(parents=True, exist_ok=True)
    file.write_bytes(data)
(root / 'programa/webserver').mkdir()
(root / 'programa/webserver/custom.css').write_bytes(b'STOCK')
(root / 'programa/webserver/new.css').write_bytes(b'MISSING-RESOURCE')
cmd = root / 'ACTUALIZAR_EMULE.cmd'
cmd.write_bytes(module.updater({name: hashlib.sha256(data).hexdigest() for name, data in payload.items()}))
results = []
for case in ('success', 'corrupt', 'rollback'):
    dest = root / ('existing installation ' + case)
    dest.mkdir()
    originals = {name: b'OLD-' + data for name, data in payload.items() if name != 'emule.portable'}
    originals.update({'config/preferences.ini': b'PRIVATE-CONFIG', 'config/preferences.dat': b'IDENTITY',
                      'config/clients.met': b'CREDITS', 'Temp/001.part': b'PARTIAL-DATA',
                      'Temp/001.part.met': b'METADATA', 'Incoming/complete.bin': b'COMPLETED',
                      'webserver/custom.css': b'CUSTOM-WEB'})
    originals.update({name: b'OLD-OBSERVATION-TOOL' for name in module.RETIRED})
    for name, data in originals.items():
        file = dest / name
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_bytes(data)
    if case == 'corrupt':
        (root / 'programa/emule.exe').write_bytes(b'WRONG-HASH')
    if case == 'rollback':
        (dest / 'lang/de_DE.dll').chmod(0o444)
    # Success exercises the user's default-target file; failures exercise an
    # explicit path, all with spaces and without touching a real installation.
    arguments = ['cmd.exe', '/d', '/c', 'call', str(cmd)]
    if case == 'success':
        (root / 'INSTALACION.txt').write_bytes((str(dest) + '\r\n').encode('ascii'))
    else:
        arguments.append(str(dest))
    result = subprocess.run(arguments, input=b'\r\n' * 10,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60)
    (root / (case + '.log')).write_bytes(result.stdout)
    assert result.returncode == (0 if case == 'success' else 1), (case, result.returncode)
    for name, original in originals.items():
        if case == 'success' and name in module.RETIRED:
            assert not (dest / name).exists(), (case, name)
            continue
        expected = payload[name] if case == 'success' and name in payload else original
        assert (dest / name).read_bytes() == expected, (case, name)
    if case == 'success':
        backups = list(dest.glob('respaldo-antes-actualizar-*'))
        assert len(backups) == 1
        for name in payload:
            if name in originals:
                assert (backups[0] / name).read_bytes() == originals[name]
            else:
                assert (backups[0] / (name + '.missing')).exists()
        assert (dest / 'emule.portable').read_bytes() == payload['emule.portable']
        for name in module.RETIRED:
            assert (backups[0] / name).read_bytes() == originals[name]
        assert (dest / 'webserver/new.css').read_bytes() == b'MISSING-RESOURCE'
    if case == 'corrupt':
        (root / 'programa/emule.exe').write_bytes(payload['emule.exe'])
    if case == 'rollback':
        (dest / 'lang/de_DE.dll').chmod(0o666)
        assert not (dest / 'emule.portable').exists()
    results.append(dict(case=case, exit=result.returncode, profile_downloads_untouched=True))
(root / 'result.json').write_text(json.dumps(dict(status='PASS', cases=results,
                                                real_installation_modified=False), indent=2), encoding='utf-8')
print('PASS updater: replacement+backup, invalid hash rejection, rollback; profile/credits/downloads/custom resources preserved; no application executed.')
