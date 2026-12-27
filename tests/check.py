"""Проверка собранной программы в отдельном временном каталоге. Python 3.7+."""
import math
from pathlib import Path
import re
import statistics
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
exe = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else root / 'x64/Release/kp.exe'
reactor = (root / 'reactor.txt').read_text()
pipe = (root / 'pipe.txt').read_text()

def run(folder, mode, text=None, keys='', ok=True):
    if text is not None:
        (folder / (mode + '.txt')).write_bytes(text.encode())
    proc = subprocess.run([str(exe)] + ([] if keys else ['--' + mode]), cwd=folder,
                          input=keys, encoding='utf8', capture_output=True, timeout=10)
    assert (proc.returncode == 0) == ok, (mode, proc.stdout[-400:], proc.stderr)
    return proc.stdout + proc.stderr

def number(output, label):
    return float(re.search(label + r' = ([-+0-9.eE]+)', output).group(1))

def check_series(folder):
    for name, raw in [('pipe',pipe), ('reactor',reactor)]:
        out = run(folder, name, raw)
        log = (folder / (name+'_log.txt')).read_text(encoding='utf8')
        assert log in out
        xs = list(map(float, raw.split()))
        if name == 'pipe':
            qs = [min(10*x,6*x+8,3*x+20) for x in xs]
            assert 'измерение 8, Q[7] = 26' in log and 'S при превышении = 122' in log
            assert 'предупреждений 1, тревог 3' in log
            assert math.isclose(number(log,'СКО'), statistics.pstdev(qs))
            assert 'Выше среднего = 5   Ниже среднего = 5' in log
        else:
            qs = [3*x-80 if x<30 else 45+math.sqrt(4*x-122) if x<=55 else
                  55+(x-55)**2/6 for x in xs]
            assert 'предупреждений 10, тревог 5' in log
            assert 'измерение 6, Q[5]' in log
            assert number(log,'Медиана') == statistics.median(qs[6:37])
        actual = re.findall(r'^\[\d+\].*?Q=\s*([0-9.eE+-]+)', log, re.M)
        assert len(actual) == len(qs)
        assert all(math.isclose(float(a), b, rel_tol=1e-6) for a,b in zip(actual, qs))
        assert math.isclose(number(log,'Среднее'), statistics.mean(qs if name=='pipe' else qs[6:37]))
        print(name, len(xs), 'OK')

with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    run(folder,'pipe',ok=False)
    check_series(folder)
    for bad in ['', '1\n\n2', 'inf','NaN','-1','1 2','2x','1e400','2'*150,'1\0x','0\n'*10001]:
        assert 'СТАТИСТИКА' not in run(folder,'pipe',bad,ok=False)
    for bad in ['30','30.4999','101','-1','50\n'*69,'50\n'*71]:
        assert 'СТАТИСТИКА' not in run(folder,'reactor',bad,ok=False)
    print('invalid inputs OK')
    assert 'n = 10000' in run(folder,'pipe','3\n'*10000)
    out = run(folder,'pipe','1,5')
    assert 'СКО = 0   Выше среднего = 0   Ниже среднего = 0' in out
    out = run(folder,'pipe','1\n2\n3.6666666666666665')
    assert 'Выше среднего = 1   Ниже среднего = 1' in out
    out = run(folder,'pipe','0.01\n'*10)
    assert 'СКО = 0   Выше среднего = 0   Ниже среднего = 0' in out
    out = run(folder,'reactor','0\n100\n55\n30.5\n'+'42.5\n'*66,'1\n2\n0\n1\n0\n')
    assert number(out,'Медиана') == (-80+392.5)/2
    assert 'Q[0..1]' in out
    out = run(folder,'reactor',reactor,'3\n45\n28\n120\n1\n2\n2\n2\n0\n')
    assert 'Q[2..2]' in out and number(out,'Медиана') == 45
    assert 'НОРМА' in next(x for x in out.splitlines() if '[02]' in x)
    out = run(folder,'pipe',pipe,'9\n2\n2\n-1\n3\n2\n3\n2\n1\n0\n')
    assert 'Q[3..3]' in out and 'Q[0..9]' in out and out.count('S при превышении = 122') == 2
    print('limits, settings, intervals, restart OK')
