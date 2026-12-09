import os
import shutil
import time

os.system('make -C ~/CLionProjects/MBT_ST_FW clean')
os.system('make -C ~/CLionProjects/MBT_ST_FW debug')

root_dir = os.path.dirname(os.path.abspath(__file__))
debug_dir = os.path.join(root_dir, 'Debug')
desktop_dir = os.path.expanduser('~/Desktop/BT_FW')
cnt_path = os.path.join(root_dir, 'cnt.txt')
os.makedirs(desktop_dir, exist_ok=True)

try:
    with open(cnt_path, 'r') as f:
        fcnt = int(f.read().strip() or '0')
except (FileNotFoundError, ValueError):
    fcnt = 0

fcnt += 1
with open(cnt_path, 'w') as f:
    f.write(str(fcnt))

bins = []
for name in os.listdir(debug_dir):
    if name.endswith('.bin'):
        path = os.path.join(debug_dir, name)
        bins.append((name, path, os.stat(path).st_mtime))

bins.sort(key=lambda item: item[2], reverse=True)

if not bins:
    print('No .bin files found in %s' % debug_dir)
    raise SystemExit(1)

for name, path, mtime in bins:
    print('%s  Created: %s' % (name, time.ctime(mtime)))

named = [b for b in bins if b[0] != 'firmware.bin']
src_name, src, _ = named[0] if named else bins[0]

x = input('Enter File Name: ').strip()
if not x:
    x = os.path.splitext(src_name)[0]
elif x.endswith('.bin'):
    x = x[:-4]
x = '%s_%d.bin' % (x, fcnt)

dst = os.path.join(desktop_dir, x)
shutil.copy2(src, dst)
print('Copied %s -> %s' % (src_name, dst))

