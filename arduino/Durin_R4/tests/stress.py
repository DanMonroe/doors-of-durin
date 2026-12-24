"""Stratified, reproducible dry-run interruptions. Each trial boots a fresh process."""
import itertools
import random
import subprocess
import sys

exe = sys.argv[1]
seed = int(sys.argv[2], 0)
rng = random.Random(seed)
events = ['loss', 'stale', 'weak', 'strong', 'missing', 'invalid', 'range',
          'tracking', 'stop', 'stop-loss']
cases = list(itertools.product(events, range(2), ['opening', 'closing'], ['early', 'due'])) * 6
rng.shuffle(cases)
print(f'Extended dry run, seed {seed}', flush=True)
subprocess.run([exe, 'long'], check=True, timeout=120)
for index, (event, door, direction, timing) in enumerate(cases, 1):
    # Sample inside the selected door's existing synthetic step range.
    target = rng.randrange(1, (20, 25)[door])
    args = [exe, 'inject', event, str(door), direction, str(target), str(rng.randrange(10)), timing]
    try:
        subprocess.run(args, check=True, timeout=5)
    except subprocess.SubprocessError:
        print(f'FAIL seed {seed}, trial {index}: {" ".join(args[1:])}', file=sys.stderr)
        raise
print(f'PASS {len(cases)} interrupted trials, 6 per event/door/direction/timing, seed {seed}')
