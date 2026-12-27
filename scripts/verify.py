import csv
import json
import sys
from pathlib import Path

folder = Path(sys.argv[1])
meta = json.loads((folder/'metadata.json').read_text())
summary = json.loads((folder/'summary.json').read_text())
if not meta['synthetic'] or not summary['complete']:
    sys.exit('Expected a complete synthetic session')
for name, period, count in [('ppg',10000,30000), ('imu',16000,18750)]:
    with (folder/(name+'.csv')).open() as stream:
        rows = csv.reader(stream)
        next(rows)
        total = 0
        for i,row in enumerate(rows):
            values = [50000+i,90000+i] if name=='ppg' else [i,-i,16384,0,0,0]
            if list(map(int,row)) != [i,i*period,*values,0]:
                sys.exit(f'{name} mismatch at sample {i}')
            total += 1
        if total != count or summary[name] != count:
            sys.exit(f'{name} count mismatch')
        print(name, total, 'OK')
