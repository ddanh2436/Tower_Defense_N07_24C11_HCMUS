"""Bang can bang: bot choi moi map bang tung loai tru, dem so van thang. Can build truoc (dich h).

python tools/bench.py [--games 72] [--maps 1 2 3] [--seed 50000] [--mode thuthach]

Khong co --seed thi map M dung hat giong 1000*(M-1)+1, +2, ... Co --seed S thi moi map dung S+1, S+2, ..."""

import argparse
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
COLUMNS = ['cung', 'phao', 'bang', 'set', 'no', 'tron', 'tron+kn']  # map 7, 8: gatling, coi, ten lua, min, loa

p = argparse.ArgumentParser(description='Do ti le thang cua bot')
p.add_argument('--games', type=int, default=72, help='so van moi o')
p.add_argument('--maps', type=int, nargs='+', default=[*range(1, 11)], choices=range(1, 11))
p.add_argument('--seed', type=int, help='hat giong goc, de do tren day van khac')
p.add_argument('--mode', choices=['chiendich', 'thuthach'], default='chiendich', help='che do choi')
p.add_argument('--exe', type=Path, help='duong dan h.exe (mac dinh: tim trong build/)')
args = p.parse_args()
exe = args.exe or next((f for f in (ROOT / 'build').rglob('h*') if f.name in ('h', 'h.exe')), None)
if not exe:
    sys.exit('Chua co build/h.exe: cmake -S . -B build && cmake --build build')


def cell(job):
    map_no, col = job
    # Cot cuoi: van la kieu xay tron, them ky nang.
    cmd = [str(exe.resolve()), 'bot', str(map_no - 1), str(int(col == 6)), str(args.games), str(min(col, 5))]
    cmd.append(str(1000 * (map_no - 1) if args.seed is None else args.seed))
    if args.mode == 'thuthach':
        cmd.append('2')  # HARD trong enum Mode
    # Nhuong may cho nguoi dang choi: uu tien thap nhat (chi Windows co co nay).
    # Khong cho Windows mo cua so console rieng cho tung h.exe.
    low = getattr(subprocess, 'IDLE_PRIORITY_CLASS', 0) | getattr(subprocess, 'CREATE_NO_WINDOW', 0)
    out = subprocess.run(
        cmd, cwd=ROOT / 'Tower', capture_output=True, text=True, check=True, creationflags=low
    ).stdout
    return re.search(r'(\d+)/\d+', out)[1]


with ThreadPoolExecutor(max(1, os.cpu_count() // 2)) as pool:
    wins = pool.map(cell, [(m, c) for m in args.maps for c in range(7)])
    print(f'{args.games} van/o', *(f'{c:>8}' for c in COLUMNS))
    for m in args.maps:
        print(f'MAP_{m}    ', *(f'{next(wins):>8}' for _ in COLUMNS), flush=True)
