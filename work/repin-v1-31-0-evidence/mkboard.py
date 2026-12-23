"""mkboard.py CORE GRANT < sk-all.txt > repin131-cas066.txt : the board key file from stackkeys' own key lists.
Each block of the input: '== ID | why | TEXT' then stackkeys' 'keys (...): n n ...' and 'report: ...' lines."""
import re, sys
core, grant = sys.argv[1], sys.argv[2]
head = f"""# Casimir 1.31.0 repin (abacus #28912; no board run yet) on board 0001 at {core}, {grant}. This file takes the place of
# device/reva/repin130-cas067.txt, which never ran. The first 12 lines are the 1.29.0 repin's (repin129-cas065.txt), of
# which only K11 ran before the board left USB: the same keys, and the same answers but for A01 and A15, whose EXP(X)+1 has
# its family now. abacus #27961 wants them right on a board before an S3 image goes on any calculator. P01-P05 are CAS 067's
# and Q01-Q05 CAS 066's. In calc_task on Rev A, without WIPE. Each line starts from a hard reset, which loads the board's own
# saved state (0.67's image, CPLX off). The keys are tests/stackkeys.c's `cas s TEXT`; for the CPLX lines a scratch copy also
# presses CAS3's CPLX after the equation (CAS, ▸, ▸, CPLX, then ▸ five times round to CAS2). The host's run of the same keys
# gives each report below. After each, X dumps the state: rep= the report, stack-free= calc_task's least free stack since that
# boot. Ends with a control that must FAIL. READ THE BOARD'S STATE FIRST (abacus #27961). Each line stores its equation and
# the CPLX lines set CPLX, changes the app saves after 30 s without a key (APP_QUIET_MS), so the state check after this file
# is a restore step (t396-own.txt's notes; work/repin-v1-25-0.md). The reports are what casim prints: A06, B08, C02 and C07
# leave out complex X's of an ABS (work/repin-v1-31-0.md)."""
print(head)
blocks = [b for b in sys.stdin.read().split('== ')[1:]]
for b in blocks:
    title, _, rest = b.partition('\n')
    id_, why, text = [s.strip() for s in title.split(' | ')]
    keys = re.findall(r'^keys \([^)]*then the CAS key\): ([\d ]+)$', rest, re.M)
    rep = re.findall(r'^report: (.*)$', rest, re.M)
    assert len(keys) == 1 and len(rep) == 1 and rep[0] != '-', (id_, keys, rep)
    print(f"say {id_}, {why}: {text}\nreset 30\nexpect-since-reset load: 842 bytes ok 10\nexpect-since-reset core={core} 10\nsleep 2")
    for k in keys[0].split():
        print(f"send K{k}\nsleep 0.25")
    print(f"sleep 2\nsend X\nexpect rep={rep[0]} 30")
print("say CONTROL (must FAIL): an answer no key asked for\nsend X\nexpect rep=SOLVED: X=7 3")
