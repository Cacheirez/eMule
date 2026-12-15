"""Create bounded synthetic shared files in a NEW directory; never touch downloads."""
import argparse
import hashlib
import random
from pathlib import Path

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path)
    parser.add_argument('--mib', type=int, default=256, choices=range(1, 1025), metavar='1..1024')
    parser.add_argument('--count', type=int, default=1, choices=range(1, 9), metavar='1..8')
    args = parser.parse_args()
    if args.mib * args.count > 2048:
        parser.error('Total limit: 2048 MiB')
    args.directory.mkdir(parents=True, exist_ok=False)
    for i in range(args.count):
        generator = random.Random(720000 + i)
        digest = hashlib.sha256()
        file = args.directory / f'synthetic-{i:02d}.bin'
        with file.open('xb') as out:
            for _ in range(args.mib):
                block = generator.randbytes(1024 * 1024)
                out.write(block)
                digest.update(block)
        print(f'{file.name} bytes={args.mib * 1024 * 1024} sha256={digest.hexdigest()}')
    print('Save this manifest outside Git; use identical files for every comparison.')

if __name__ == '__main__':
    main()
