"""Takes the manual's pictures (tools/manual/shots.txt) with the app itself, one run per line.

    py -3 tools/manual/make_shots.py [NAME ...]
    py -3 tools/manual/make_shots.py --itch [NAME ...]    # the store pictures: itch_shots.txt -> art/itch/shots

Each line of shots.txt is `NAME | profile | frames | extra arguments`. The app runs hidden and muted
(`--mute --autoplay`), from a fresh folder of its own under work/shots (it writes its round file beside the profile),
with a progress file made here (`fresh` = a newcomer, `mid` = somebody half through the courses), 720 x 1280 unless
the line has its own `--size` (the landscape pictures of PC and Steam Deck: `--size 1280x800`), and stops after the given number of frames with the last frame as docs/manual/shots/NAME.jpg. Each run has a time limit
of 60 seconds; only processes started here are ever killed. Needs bin/msvc/DokoCount.exe (build.ps1 first).
"""
import json
import os
import shutil
import subprocess
import sys
import time

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
OUT = os.path.join(ROOT, 'docs', 'manual', 'shots')
WORK = os.path.join(ROOT, 'work', 'shots')
LIMIT = 60


def exe_path():
    """The program: this tree's bin/msvc, else (a worktree) the main checkout's."""
    for base in (ROOT, os.path.normpath(os.path.join(ROOT, '..', '..', '..'))):
        p = os.path.join(base, 'bin', 'msvc', 'DokoCount.exe')
        if os.path.isfile(p):
            return p
    sys.exit('no bin/msvc/DokoCount.exe: .\\build.ps1 first')


LESSONS = (['A%d' % i for i in range(0, 12)] + ['K%d' % i for i in range(1, 10)] + ['P%d' % i for i in range(1, 10)] +
           ['B%d' % i for i in range(1, 10)] + ['S%d' % i for i in range(1, 8)] + ['T%d' % i for i in range(1, 9)])


def lesson(done, rung=0, tasks=0, right=0):
    return {'mastered': done, 'right': right, 'rung': rung, 'tasks': tasks, 'testDone': 0, 'testRight': 0,
            'testSeconds': 0.0, 'testing': False, 'window': [], 'wrongStreak': 0}


def mid_profile(today):
    """Somebody who has done the Augen and Karten courses and some of Partner: the progress of a few weeks."""
    mastered = ['A%d' % i for i in range(0, 11)] + ['K%d' % i for i in range(1, 8)] + ['P1', 'P2', 'P3']
    j = {'version': 1, 'rules': {'nines': False, 'secondTenBeatsFirst': True, 'specialPoints': True, 'swines': True,
                                 'swinesCovert': True}}
    j['lessons'] = {}
    for i, id_ in enumerate(mastered):
        j['lessons'][id_] = lesson(True, 3 + i % 4, 40 + 3 * i, 37 + 3 * i)
    j['lessons']['K8'] = lesson(False, 2, 21, 17)
    j['lessons']['P4'] = lesson(False, 1, 9, 7)
    j['review'] = {'card:HA': [2, today], 'card:CQ': [1, today], 'lesson:A3': [2, today - 1],
                   'pattern:ATK9': [1, today]}
    j['errors'] = {'ace_as_ten': 6, 'missed_trick': 3, 'trick_value': 9, 'wrong_side': 4}
    j['choices'] = {'free.crib': '0'}
    j['days'] = [today - d for d in (30, 29, 27, 25, 24, 21, 20, 18, 17, 14, 13, 12, 10, 9, 8, 6, 5, 4, 3, 2, 1, 0)]
    j['probes'] = [[today - 28, 3, 6], [today - 14, 4, 6], [today - 3, 5, 6]]
    j['log'] = [[today - 20, 74, 81], [today - 13, 112, 110], [today - 6, 96, 96], [today - 1, 133, 133]]
    j['badges'] = ['fuchs', 'doppelkopf', 'karlchen', 'schwarz', 'serie7', 'augen', 'tag']
    j['calibration'] = [[i % 5, 15 + (i * 17) % 80] for i in range(40)]
    j['dailyDone'] = today - 1
    j['dailyLog'] = [[today - 4, 1, 40], [today - 3, 2, 35], [today - 2, 2, 31], [today - 1, 2, 28]]
    j['gameStats'] = {'n0 d1 s2 p1 L3': [38, 21, 52, 4210, 19, 3, 2, 30, 6, 21, 11, 9, 7],
                      'n0 d1 s2 p1 L2': [24, 15, 61, 3020, 12, 2, 2, 19, 3, 8, 6, 5, 2],
                      'n1 d0 s0 p1 L1': [9, 5, 11, 1100, 4, 0, 0, 6, 0, 3, 0, 0, 0]}
    j['rating'] = 1142.0
    j['countDays'] = {str(today - d): [20 + d, 17 + d // 2, 6, 4] for d in (0, 1, 2, 3, 5, 8, 10, 12, 15, 19, 22, 27, 33, 40, 50)}
    j['tournaments'] = [[today - 12, 2, 38, 2], [today - 5, 3, 21, 3]]
    j['profile'] = {'review.fox': {'count': 7, 'loss': 3.8}, 'review.gift': {'count': 9, 'loss': 3.1},
                    'review.high_trump': {'count': 5, 'loss': 2.2}, 'review.other': {'count': 4, 'loss': 1.4}}
    j['profileGames'] = 12
    j['characters'] = {'greta': [31, 11, 7, 20, 9, 11, 40], 'anton': [27, 9, 5, 18, 8, 10, 22],
                       'ilse': [22, 7, 5, 15, 7, 8, 31], 'bruno': [18, 6, 3, 12, 5, 7, 8],
                       'frieda': [9, 3, 2, 6, 3, 3, 12]}
    return j


# A finished game (doko::Round::save()), the position for a „Meine Fehler“ entry: player 0 threw the Herz-Ass on a
# Kreuz-Ass when two cards of Pik were better.
ROUND = '''round 1
level 3
tournament 0
dealer 0
games 1
dealagain 0
seed 13
written 1
undos 0
tips 0
practice 0
cast 0 1 2
totals 7 7 -7 -7
solodone 0 0 0 0
rules 0 1 1 1 1
hand CJ CQ SQ SK ST ST HJ HA DK DK
hand CJ CQ CA SJ HQ HK HT DJ DT DA
hand CK CK SJ SQ SK SA HQ HA DQ DA
hand CT CT CA SA HJ HK HT DJ DQ DT
setup 0 0 -1 1 0 0
moves a11 cCA cCK cCA cHA cDJ cDA cDT cDK cSJ cSQ cHT cCQ cCT cHJ cHK cCK cCJ cHT cSJ cHJ cCQ cDQ cDJ cDK cCJ cHQ cDQ cSQ cSK cHQ cSA cSA cDT cHA cHK cST cDA cSK cCT cST
'''


def profile_for(kind, today):
    if kind == 'fresh':
        return {}
    if kind == 'mid':
        j = mid_profile(today)
        j['mistakes'] = [{'id': 1, 'round': ROUND, 'card': 3, 'played': 'HA', 'good': ['ST', 'SK'], 'loss': 0.8,
                          'why': '', 'percent': 0, 'suit': 0, 'day': today - 1, 'right': 0, 'rightDay': -1,
                          'askedDay': -1}]
        return j
    if kind == 'house':  # every house rule and the Nachspiel switched on
        j = mid_profile(today)
        j['rules'].update({'karlchenCaught': True, 'hyper': True, 'duty': True, 'poverty': True})
        j['choices'].update({'follow': '1'})
        for id_ in ('P4', 'P6', 'P7'):
            j['lessons'][id_] = lesson(True, 1, 30, 27)
        return j
    if kind == 'four':  # the four-colour deck
        j = mid_profile(today)
        j['choices']['four'] = '1'
        return j
    sys.exit('unknown profile ' + kind)


def main():
    args = sys.argv[1:]
    itch = '--itch' in args
    only = set(a for a in args if a != '--itch')
    # The store pictures for itch.io (1920 x 1080, landscape) come from a list of their own and go beside the cover.
    listing, out = ('itch_shots.txt', os.path.join(ROOT, 'art', 'itch', 'shots')) if itch else ('shots.txt', OUT)
    exe = exe_path()
    today = int(time.time() // 86400)
    os.makedirs(out, exist_ok=True)
    for line in open(os.path.join(HERE, listing), encoding='utf-8'):
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        name, kind, frames, extra = (s.strip() for s in line.split('|', 3))
        if only and name not in only:
            continue
        folder = os.path.join(WORK, name)
        shutil.rmtree(folder, ignore_errors=True)
        os.makedirs(folder)
        profile = os.path.join(folder, 'p.json').replace('\\', '/')
        shot = os.path.join(folder, 'shot.png').replace('\\', '/')
        with open(profile, 'w', encoding='utf-8') as f:
            json.dump(profile_for(kind, today), f)
        # 720 x 1280 (the phone) unless the line names its own size (the landscape shots: 1280 x 800, PC and Deck).
        size = [] if '--size' in extra.split() else ['--size', '720x1280']
        cmd = [exe, '--mute', '--autoplay', '--profile', profile, '--frames', frames, '--shot', shot] + size + \
            extra.split()
        p = subprocess.Popen(cmd, cwd=folder, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                             creationflags=0x00004000)  # below normal priority
        try:
            p.wait(timeout=LIMIT)
        except subprocess.TimeoutExpired:
            p.kill()
            print('TIMEOUT', name)
        if os.path.isfile(shot):
            # A JPEG keeps the repository small (the felt's gradient is why a PNG is a megabyte).
            Image.open(shot).convert('RGB').save(os.path.join(out, name + '.jpg'), 'JPEG', quality=92 if itch else 88,
                                                 optimize=True)
            print(name, 'ok')
        else:
            print(name, 'MISSING')
    print('pictures in', out)


main()
