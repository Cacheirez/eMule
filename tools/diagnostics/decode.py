"""Decode only a stopped DownloadIoDiagnostics::g_slots ring (WinDbg .writemem)."""
import argparse
import csv
import struct
from collections import Counter
from pathlib import Path

KINDS = ('Timer QueueProcess PartProcess FlushBuffer SyncFile FileLength FreeSpace '
         'ResizeFile HashPart HashRead SaveMetadata CommitMetadata ReplaceMetadata '
         'BackupMetadata QueueLock WriteSubmit WriteComplete BufferState DrawItem '
         'UpdateItem QueueState Shutdown WriteQueueAge DownloadRate GlobalBufferBytes WriteInFlight MetadataStage ExtentValidation PreferencesStage PreferencesIO PreferencesSnapshot').split()
FIELDS = 'sequence qpc span kind phase thread object value depth duration'.split()
SLOT = struct.Struct('<II10Q')

def decode(data):
    if len(data) != 8192 * SLOT.size:
        raise ValueError(f'Expected {8192 * SLOT.size} bytes; got {len(data)}')
    rows = []
    for raw in SLOT.iter_unpack(data):
        busy, reserved, *event = raw
        if busy or not event[0]:
            continue
        if reserved or not 1 <= event[3] <= len(KINDS) or event[4] > 2:
            raise ValueError('Invalid event layout; verify matching executable/PDB')
        rows.append(dict(zip(FIELDS, event)))
    return sorted(rows, key=lambda r: r['sequence'])

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('ring', type=Path)
    parser.add_argument('--frequency', type=int, required=True)
    parser.add_argument('--csv', type=Path, required=True)
    args = parser.parse_args()
    if args.frequency <= 0:
        parser.error('frequency must be positive (from g_frequency.QuadPart)')
    rows = decode(args.ring.read_bytes())
    with args.csv.open('w', newline='', encoding='utf-8') as out:
        writer = csv.DictWriter(out, fieldnames=FIELDS + ['name', 'duration_ms'])
        writer.writeheader()
        for row in rows:
            writer.writerow(dict(row, name=KINDS[row['kind'] - 1],
                                 duration_ms=row['duration'] * 1000 / args.frequency))
    print(f'events={len(rows)} capacity=8192; {args.csv}')
    for kind, count in sorted(Counter(r['kind'] for r in rows).items()):
        completed = [r['duration'] * 1000 / args.frequency for r in rows
                     if r['kind'] == kind and (r['phase'] == 2 or kind in (17, 23))]
        print(f'{KINDS[kind - 1]} count={count} max_ms={max(completed, default=0):.3f}')
    timers = [r['qpc'] for r in rows if r['kind'] == 1 and r['phase'] == 1]
    if len(timers) > 1:
        gaps = [(b-a)*1000/args.frequency for a,b in zip(timers, timers[1:])]
        print(f'timer_max_interval_ms={max(gaps):.3f}; proxy only, not input latency')
    print('Overwritten/dropped events and active scopes can be absent; no acceptance verdict.')

if __name__ == '__main__':
    main()
