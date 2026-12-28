#!/usr/bin/env python3
"""Runs the program on the Next in Pinesy, with keys and changes by time.

    next.py NAME [NAME ...]     cases of CASES below, or `all`
    next.py -p FILE             a plan of your own: see next.lua

It starts from NextZXOS, on a new copy of the SD card, with the NEX and the
original in one folder. Each run leaves NAME.log, with a line for each pass, and
pictures in build/test/next/NAME/latest/snap.

PINESY_HARNESS is the folder of pinesy-harness, PINESY_HARNESS_IMAGES a folder
for the copies of the SD card. DARE_BUILD is `release` or `debug`."""
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
HARNESS = os.environ.get('PINESY_HARNESS') or sys.exit('PINESY_HARNESS: the folder of pinesy-harness')
IMAGES = os.environ.get('PINESY_HARNESS_IMAGES') or sys.exit('PINESY_HARNESS_IMAGES: a folder for the copies of the SD card')
OUT = os.path.join(ROOT, 'build', 'test', 'next')
BUILD = os.path.join(ROOT, 'build', os.environ.get('DARE_BUILD', 'release'))
ORIGINAL = 'Dan Dare III - The Escape.dsk'


def run(name, plan, seconds, original=True, more=''):
    """plan is the text of a Lua table. Returns (the lines of the log, the folder)."""
    os.makedirs(OUT, exist_ok=True)
    base = os.path.join(OUT, name)
    with open(base + '.plan', 'w') as f:
        f.write('return ' + plan)
    with open(base + '.scn', 'w') as f:
        f.write('put %s/DanDareIIITheEscape.nex /dare/DARE3.NEX\n' % BUILD)
        if original:
            # the harness takes no name with a space
            copy = os.path.join(OUT, 'original.dsk')
            shutil.copy(os.path.join(ROOT, 'original', ORIGINAL), copy)
            f.write('put %s /dare/ORIG.DSK\nautostart MOVE "/dare/ORIG.DSK" TO "/dare/%s"\n' % (copy, ORIGINAL))
        f.write('autostart .cd "/dare"\nautostart .nexload DARE3.NEX\nno-network\nmame -nothrottle\n'
                'seconds %d\ntimeout 600\n%s' % (seconds, more))
    e = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(HERE, 'next.lua'), PINESY_HARNESS_RUNS=OUT,
             DARE_MAP=os.path.join(BUILD, 'tmp', 'DanDareIIITheEscape.map'), DARE_LOG=base + '.log', DARE_PLAN=base + '.plan')
    r = subprocess.run([sys.executable, os.path.join(HARNESS, 'run.py'), base + '.scn'], env=e, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True)
    folder = os.path.realpath(os.path.join(OUT, name, 'latest'))
    image = os.path.join(folder, 'sd.img')
    if os.path.islink(image) and os.path.exists(image):
        os.remove(os.path.realpath(image))
    log = open(base + '.log').read().splitlines() if os.path.exists(base + '.log') else []
    if not log:
        print(r.stdout[-1500:])
    return log, folder


if __name__ == '__main__':
    if len(sys.argv) < 3 or sys.argv[1] != '-p':
        sys.exit(__doc__)
    text = open(sys.argv[2]).read()
    name = os.path.splitext(os.path.basename(sys.argv[2]))[0]
    log, folder = run(name, text, int(re.search(r'seconds\s*=\s*(\d+)', text)[1]))
    print(folder)
    print('\n'.join(log[:3] + ['...'] + log[-3:]))
