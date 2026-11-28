#!/usr/bin/env python3
"""Build the pinned Xiaoli firmware with an activated ESP-IDF environment."""

import argparse
import fcntl
import os
from pathlib import Path
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('profile', choices=('c3', 's3'))
    parser.add_argument('action', choices=('build', 'reconfigure', 'menuconfig', 'size'),
                        default='build', nargs='?')
    args = parser.parse_args()

    project = Path(__file__).resolve().parent / 'xiaoli' / 'xiaozhi-esp32'
    if not (project / 'profiles' / f'{args.profile}.defaults').is_file():
        parser.error('Initialize the Xiaoli source: git submodule update --init firmware/xiaozhi/xiaoli')

    idf = os.environ.get('IDF_PATH')
    if not idf or not (Path(idf) / 'tools/idf.py').is_file():
        parser.error('Activate ESP-IDF 5.5.x with its export.sh first.')

    output = project / 'build' / args.profile
    output.mkdir(parents=True, exist_ok=True)
    with (output.parent / '.xiaoli-build.lock').open('a') as lock:
        # The two profiles share dependency-manager state in the source tree.
        fcntl.flock(lock, fcntl.LOCK_EX)
        return subprocess.call([
            sys.executable, str(Path(idf) / 'tools/idf.py'),
            '-C', str(project), '-B', str(output),
            '-D', f'IDF_TARGET=esp32{args.profile}',
            '-D', f'SDKCONFIG={output / "sdkconfig"}',
            '-D', f'SDKCONFIG_DEFAULTS=sdkconfig.defaults;profiles/{args.profile}.defaults',
            args.action,
        ])


if __name__ == '__main__':
    sys.exit(main())
