"""Break the C++ on purpose and see that check.py notices: selftest.py"""
import concurrent.futures as cf
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BREAKS = [      # unit, function, text, replacement; the first ones change nothing and must pass
    ('Game/Stats.cpp', 'StatsTick', 'stats->mTime += dt', 'stats->mTime = stats->mTime + dt'),
    ('Game/Stats.cpp', 'StatsAccuracy', 'if (shots) *shots', 'if (shots != nullptr) *shots'),
    ('Game/Stats.cpp', 'StatsReset', 'stats->x4c_[i] = -1;', 'stats->x4c_[i] = 0;'),
    ('Game/Stats.cpp', 'StatsReset', 'stats->x36_ = 0;', ''),
    ('Game/Stats.cpp', 'StatsTick', '(health) < stats->mLastHealth', '(health) <= stats->mLastHealth'),
    ('Game/Stats.cpp', 'StatsTick', 'mLastHealth == 1.0f', 'mLastHealth >= 1.0f'),
    ('Game/Stats.cpp', 'StatsTick', 'stats->mLastHealth = health->mTable->GetHealth(health);', 'stats->mLastHealth = 0.5f;'),
    ('Game/Stats.cpp', 'StatsAccuracy', 'u32(stats->mShots[0]) == 0', 'u32(stats->mShots[0] + stats->mShots[1]) == 0'),
    ('Game/Stats.cpp', 'StatsAccuracy', 'f32(u32(stats->mHits))', 'f32(stats->mHits)'),
    ('Game/Stats.cpp', 'StatsFriendlies', 'if (lost) *lost', '*lost'),
    ('Game/Stats.cpp', 'StatsTargeting', '/ 60.0f', '/ 60.1f'),
    ('Game/Stats.cpp', 'StatsObjectDestroyed', 'gCraftManager.mCraft->GetId() == hit->mShooter &&', ''),
    ('Game/Stats.cpp', 'StatsObjectAdded', 'side == 2 && object->mSide == 1', 'side == 2 && object->mSide <= 1'),
    ('Game/Stats.cpp', 'fn_7FC46940', 'stats->x40_) > 1', 'stats->x40_) >= 1'),
    ('Game/Stats.cpp', 'fn_7FC469A4', 'stats->x6c_ != 3', 'stats->x6c_ < 3'),
    # the same instructions, but another jump table, another address
    ('Engine/Glide.cpp', 'GlideSetCurve', 'case kGlideSine: glide->mFunction = CurveSine; break;\n    case kGlideCosine:',
     'case kGlideCosine: glide->mFunction = CurveSine; break;\n    case kGlideSine:'),
    ('Engine/Glide.cpp', 'GlideSetCurve', 'mFunction = CurveRoot', 'mFunction = CurveSquare'),
]


SAME = 2


def attempt(i):
    unit, fn, old, new = BREAKS[i]
    text = open(os.path.join(ROOT, 'src', unit)).read()
    at = text.find(old, text.index(f' {fn}('))
    if at < 0:
        return i, 'the text to break is gone: update BREAKS'
    tmp = tempfile.mkdtemp()
    try:
        path = os.path.join(tmp, 'src', unit)
        os.makedirs(os.path.dirname(path))
        with open(path, 'w') as f:
            f.write(text[:at] + new + text[at + len(old):])
        side = os.path.join(ROOT, 'src', unit[:-4] + '.json')
        if os.path.exists(side):
            shutil.copy(side, os.path.dirname(path))
        env = dict(os.environ, RS2_SRC=os.path.join(tmp, 'src'), RS2_OBJ=os.path.join(tmp, 'obj'))
        p = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'check.py'), unit, '--fn', fn, '--jobs', '1'],
                           capture_output=True, text=True, env=env)
        row = next((x.strip() for x in p.stdout.splitlines() if f' {fn} ' in x), p.stdout + p.stderr)
        bad = row.startswith(('WRONG', 'partial', 'untested'))
        return i, '' if bad == (i >= SAME) else row
    finally:
        shutil.rmtree(tmp)


def main():
    missed = 0
    with cf.ThreadPoolExecutor(6) as ex:
        for i, why in ex.map(attempt, range(len(BREAKS))):
            print('FAILED' if why else 'passed' if i < SAME else 'caught', BREAKS[i][1], '|', BREAKS[i][2], '->', BREAKS[i][3], why)
            missed += bool(why)
    print(f'{len(BREAKS) - missed} of {len(BREAKS)} as expected')
    sys.exit(1 if missed else 0)


if __name__ == '__main__':
    main()
