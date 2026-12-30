"""Check CI EXE/PDB identity and bind the candidate to its actual smoke results."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import uuid


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def pe_identity(data):
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    assert data[pe:pe + 4] == b'PE\0\0'
    sections, optional_size = struct.unpack_from('<H', data, pe + 6)[0], struct.unpack_from('<H', data, pe + 20)[0]
    optional = pe + 24
    assert struct.unpack_from('<H', data, optional)[0] == 0x20b, 'Expected x64 PE'
    debug_rva, debug_size = struct.unpack_from('<II', data, optional + 112 + 6 * 8)

    def file_offset(rva):
        for i in range(sections):
            off = optional + optional_size + i * 40
            virtual_size, address, raw_size, raw_at = struct.unpack_from('<IIII', data, off + 8)
            if address <= rva < address + max(virtual_size, raw_size):
                assert rva - address < raw_size
                return raw_at + rva - address
        raise ValueError('Unmapped RVA')

    at = file_offset(debug_rva)
    for off in range(at, at + debug_size, 28):
        kind, size, _, raw = struct.unpack_from('<IIII', data, off + 12)
        if kind == 2 and data[raw:raw + 4] == b'RSDS':
            assert size >= 24 and raw + size <= len(data)
            return str(uuid.UUID(bytes_le=data[raw + 4:raw + 20])), struct.unpack_from('<I', data, raw + 20)[0]
    raise ValueError('No CodeView identity')


def pdb_identity(data):
    assert data.startswith(b'Microsoft C/C++ MSF 7.00')
    block_size, _, _, directory_bytes, _, block_map = struct.unpack_from('<6I', data, 32)
    assert 512 <= block_size <= 65536
    count = (directory_bytes + block_size - 1) // block_size
    blocks = struct.unpack_from('<' + 'I' * count, data, block_map * block_size)
    directory = b''.join(data[b * block_size:(b + 1) * block_size] for b in blocks)[:directory_bytes]
    streams = struct.unpack_from('<I', directory)[0]
    sizes = struct.unpack_from('<' + 'I' * streams, directory, 4)
    at = 4 + 4 * streams
    for i, size in enumerate(sizes):
        n = 0 if size == 0xffffffff else (size + block_size - 1) // block_size
        blocks = struct.unpack_from('<' + 'I' * n, directory, at)
        at += n * 4
        if i == 1:
            info = b''.join(data[b * block_size:(b + 1) * block_size] for b in blocks)[:size]
            return str(uuid.UUID(bytes_le=info[12:28])), struct.unpack_from('<I', info, 8)[0]
    raise ValueError('No PDB info stream')


def inspect(folder):
    exe, pdb = folder / 'emule.exe', folder / 'emule.pdb'
    image = exe.read_bytes()
    guid, age = pe_identity(image)
    assert (guid, age) == pdb_identity(pdb.read_bytes()), 'PDB does not match EXE'
    return dict(exe_bytes=exe.stat().st_size, exe_sha256=sha(exe), pdb_bytes=pdb.stat().st_size,
                pdb_sha256=sha(pdb), guid=guid, age=age,
                instrumented='EMULE_IO_DIAG'.encode('utf-16-le') in image)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--smoke', type=Path, required=True)
    parser.add_argument('--run', required=True)
    parser.add_argument('--source', required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    assert not args.output.exists()
    variants = {name: inspect(args.build / name) for name in ('baseline', 'candidate')}
    assert variants['candidate']['instrumented'] and not variants['baseline']['instrumented']
    results = json.loads((args.smoke / 'results.json').read_text(encoding='utf-8-sig'))
    assert {r['mode'] for r in results} == {'baseline', 'candidate-off', 'candidate-on'}
    for result in results:
        variant = 'baseline' if result['mode'] == 'baseline' else 'candidate'
        assert result['exitCode'] == 0 and result['exeSha256'].lower() == variants[variant]['exe_sha256']
    checks = {}
    for name in ('metadata-result', 'extent-result', 'part-hash-result', 'preferences-result'):
        checks[name] = json.loads((args.smoke / (name + '.json')).read_text(encoding='utf-8-sig'))
    assert checks['extent-result']['completed'] and checks['extent-result']['exitCode'] == 0
    assert checks['part-hash-result']['status'] == 'PASS' and checks['part-hash-result']['exitCode'] == 0
    assert checks['preferences-result']['status'] == 'PASS' and checks['preferences-result']['exitCode'] == 0
    assert checks['preferences-result']['backupRecovery'] and checks['preferences-result']['backupPreserved'] and checks['preferences-result']['safeClose']
    report = dict(run=args.run, source=args.source, variants=variants, runtime_checks=checks)
    args.output.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
