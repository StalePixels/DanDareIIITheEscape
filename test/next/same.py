#!/usr/bin/env python3
"""The rules on the Next against the same rules on this computer, pass by pass.

    same.py [SEED ...]

rules/run.sh compares the rules with the original on this computer. This one
finds what the compiler for the Next makes different. next.py says what it needs,
and a C compiler."""
import os
import random
import subprocess
import sys

from next import OUT, ROOT, run

SIZE = 26 + 18 + 48 + 352
PASSES = 260
# The bubbles start from random numbers of the title, and nothing follows from them.
BUBBLES = range(26, 26 + 18)


def keys(seed):
    r, out = random.Random(seed), []
    while len(out) < PASSES:
        k = r.choice((0, 1, 1, 2, 8, 8, 9, 10, 16, 17, 24, 25, 26))
        out += [k] * r.randrange(3, 16)
    return bytes(out[:PASSES])


def main(seeds):
    good = True
    os.makedirs(OUT, exist_ok=True)
    memory, replay = os.path.join(OUT, 'memory.bin'), os.path.join(OUT, 'replay')
    subprocess.check_call([sys.executable, os.path.join(ROOT, 'tools', 'map', 'memory.py'), memory])
    subprocess.check_call(['cc', '-O1', '-DHOST', '-o', replay, os.path.join(ROOT, 'test', 'next', 'replay.c')]
                          + [os.path.join(ROOT, 'src', 'rules', f) for f in ('rules.c', 'state.c')])
    for seed in seeds:
        name = 'same%d' % seed
        path = os.path.join(OUT, name + '.keys')
        with open(path, 'wb') as f:
            f.write(keys(seed))
        run(name, '{ play = true, force = "%s", seed = %d, stop = 70, seconds = 80 }' % (path, seed), 80)
        mine = open(os.path.join(OUT, name + '.state'), 'rb').read()
        want = subprocess.run([replay, memory, path, str(seed)], stdout=subprocess.PIPE).stdout
        n = min(len(mine), len(want)) // SIZE
        wrong = None
        for i in range(n):
            a, b = bytearray(mine[i * SIZE:(i + 1) * SIZE]), bytearray(want[i * SIZE:(i + 1) * SIZE])
            for z in BUBBLES:
                a[z] = b[z]
            # the seed goes in after the first state is taken from the program
            if i and a != b:
                wrong = i
                break
        ok = wrong is None and n > 100
        good &= ok
        print('same %d: %s' % (seed, '%d passes are the same' % n if ok else 'only %d passes' % n if wrong is None else
                               'DIFFERENT at pass %d, bytes %s' % (wrong, [z for z in range(SIZE) if a[z] != b[z]][:12])))
    return good


if __name__ == '__main__':
    sys.exit(not main([int(a) for a in sys.argv[1:]] or [1, 2, 3]))
