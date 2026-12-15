"""Validate owned synthetic fixtures. Never ingest a user's dump or filenames."""
import csv
import json
from pathlib import Path
import struct
import sys


def load(path):
    return json.loads(path.read_text(encoding='utf-8'))


def check(condition, message):
    if not condition:
        raise AssertionError(message)


def dump_identity(path, pid):
    data = path.read_bytes()
    check(data[:4] == b'MDMP', 'Minidump signature')
    count, directory = struct.unpack_from('<II', data, 8)
    streams = {}
    for i in range(count):
        kind, size, offset = struct.unpack_from('<III', data, directory + i * 12)
        check(offset + size <= len(data), 'Stream bounds')
        streams[kind] = (offset, size)
    check(3 in streams and 4 in streams and 7 in streams, 'Thread/module/system streams')
    threads = struct.unpack_from('<I', data, streams[3][0])[0]
    check(threads >= 2, 'GUI and event flood threads present')
    check(15 in streams, 'Misc process identity')
    off, _ = streams[15]
    check(struct.unpack_from('<I', data, off + 8)[0] == pid, 'Dump belongs to owned fixture')
    return {'bytes': len(data), 'threads': threads}


def main(root):
    unit = load(root / 'unit/unit/unit-result.json')
    check(unit == {'rotation': True, 'quota': True}, 'Rotation and hard I/O quota')
    results = {}
    for name in ('responsive', 'startup', 'hang', 'fallback', 'repeated', 'quota', 'timeout', 'closing', 'decoy', 'replacement', 'episodes'):
        sessions = [p for p in (root / name).iterdir() if p.is_dir()]
        check(len(sessions) == 1, 'One fresh session per test')
        session = sessions[0]
        check(not (session / 'monitor-error.txt').exists(), 'No monitor exception')
        result = load(session / 'monitor-result.json')
        fixture = load(session / 'fixture-result.json')
        identity = load(session / 'session.json')
        check(result['pid'] == fixture['pid'] == identity['pid'], 'Pinned child identity')
        check(fixture['graceful'] and fixture['events'] > 8192, 'Graceful fixture and independent event flood')
        histories = list(session.glob('gui-*.csv'))
        check(1 <= len(histories) <= 2 and sum(p.stat().st_size for p in histories) <= 8 * 1024**2, 'Bounded GUI history')
        rows = []
        for path in histories:
            rows.extend(csv.DictReader(path.open(encoding='utf-8', newline='')))
        phases = {row['phase'] for row in rows}
        check('armed' in phases, 'Monitor arms only after successful GUI probes')
        dumps = list(session.glob('*.dmp'))
        check(len(dumps) <= 2 and result['attempts'] <= 2, 'At most two attempts/files')
        details = [dump_identity(p, identity['pid']) for p in dumps]
        if name in ('responsive', 'startup', 'closing'):
            check(result['attempts'] == 0 and not dumps, 'No false capture in lifecycle/control')
        if name == 'startup':
            check(result['startup_timeouts'] >= 1, 'Slow startup exercised')
        if name == 'closing':
            check(result['reason'] == 'requested_close', 'Stop monitoring before normal close')
        if name == 'hang':
            check(result['timeouts'] >= 1 and result['captures'] >= 1 and dumps, 'Actual pause captured')
            check('sample' in phases and 'capture_end' in phases, 'Recovery sampled')
            # Sampling runs independently while the separate dump writer is active.
            check(any(r['phase'] == 'no_response' for r in rows), 'Separate GUI timeout history')
        if name in ('decoy', 'replacement'):
            check(result['captures'] >= 1 and dumps, 'Capture after transient/replaced window')
            selected = [r for r in rows if r['phase'] == 'window_selected']
            if name == 'decoy':
                check(len(selected) == 1, 'Transient same-class window never selected')
            else:
                check(len({r['hwnd'] for r in selected}) >= 2 and 'window_lost' in phases, 'Main window rediscovered and rearmed')
        if name == 'fallback':
            check(result['captures'] >= 1 and dumps and all(p.name.endswith('-lite.dmp') and p.stat().st_size <= 2 * 1024**2 for p in dumps), 'Bounded lighter fallback dump')
        if name == 'repeated':
            check(fixture['pauses'] == 1, 'One persistent fixture pause')
            check(result['attempts'] == result['captures'] == len(dumps) == 1, 'Persistent pause consumes only one capture')
        if name == 'episodes':
            check(fixture['pauses'] == 2, 'Two triggered fixture pauses')
            check(result['attempts'] == result['captures'] == len(dumps) == 2, 'Two distinct pauses consume two captures')
            begin = [i for i, r in enumerate(rows) if r['phase'] == 'capture_begin']
            check(any(r['phase'] == 'pause_rearmed' for r in rows[begin[0]+1:begin[1]]), 'Recovery rearmed between captures')
            check(sum(r['phase'] == 'sample' and r['responded'] == '1' for r in rows[begin[0]+1:begin[1]]) >= 3, 'Three responsive probes separate episodes')
        if name == 'quota':
            check(result['failures'] >= 1 and not dumps, 'Partial over-quota dumps removed')
        if name == 'timeout':
            check(result['writer_timeouts'] >= 1 and result['target_alive_after_writer_timeout'], 'Only isolated writer timed out')
            check(not dumps, 'Timed-out writer leaves no partial dump')
            begin = next(i for i, r in enumerate(rows) if r['phase'] == 'capture_begin')
            end = next(i for i, r in enumerate(rows) if r['phase'] == 'snapshot_writer_timeout')
            check(any(r['phase'] == 'no_response' for r in rows[begin + 1:end]), 'History continues while dump writer is stalled')
        results[name] = dict(result, fixture_events=fixture['events'], dump_details=details, history_rows=len(rows))
    summary = {'status': 'PASS', 'cases': results, 'rotation': True, 'hard_quota': True}
    (root / 'synthetic-summary.json').write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    print('PASS: 11 owned-process scenarios; history rotation, dump quota, identity, graceful close.')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
