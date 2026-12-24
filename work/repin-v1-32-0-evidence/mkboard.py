"""mkboard.py CORE GRANT < sk-lines.txt > repin132-cas069.txt : the board key file from stackkeys' own key lists.
Each block of the input: '== ID | why | TEXT' then stackkeys' 'keys (...): n n ...' and 'report: ...' lines; V03 and V04 have a
second key list, two keys longer (down, EVAL), and an 'after EVAL:' line."""
import re, sys
core, grant = sys.argv[1], sys.argv[2]
print(f"""# Casimir 1.32.0 repin (abacus #29635) on board 0001 at {core}, {grant}. The first 22 lines are the 1.31.0 repin's
# (repin131-cas066.txt), with the same keys and answers: 12 of CAS 065, P01-P05 of CAS 067, Q01-Q05 of CAS 066. V01 and V02 are
# CAS 069's, an answer that was lost and two false ones that are gone. V03 and V04 are unit 115's on EXP(X)=2: 0.5 or 1 is stored in K
# first, and after the report come the soft keys ▼ and EVAL. With K = 0.5 it is CONDITION FAILS, the cursor on K INTEGER and the report
# still open; with K = 1 it goes through and the report closes. The next image after 7986c23's has to pass these on 0001 before it
# goes on any calculator (abacus #29085). In calc_task on Rev A, without WIPE. Each line starts from a hard reset, which loads
# the board's own saved state (0.67's image, CPLX off). The keys are tests/stackkeys.c's `cas s TEXT`; for the CPLX lines a scratch
# copy also presses CAS3's CPLX after the equation (CAS, ▸, ▸, CPLX, then ▸ five times round to CAS2). The host's run of the
# same keys gives each report below. After each, X dumps the state: rep= the report, stack-free= calc_task's least free stack
# since that boot. Ends with a control that must FAIL. READ THE BOARD'S STATE FIRST. Each line stores its equation, and some set
# CPLX or K, changes the app saves after 30 s without a key (APP_QUIET_MS), so the state check after this file is a restore step
# (t396-own.txt's notes; work/repin-v1-25-0.md). The reports are what casim prints: A06, B08, C02 and C07 leave out complex X's
# of an ABS (work/repin-v1-31-0.md).""")
for b in sys.stdin.read().split('== ')[1:]:
    title, _, rest = b.partition('\n')
    id_, why, text = [s.strip() for s in title.split(' | ')]
    keys = re.findall(r'^keys \([^)]*then the CAS key\): ([\d ]+)$', rest, re.M)
    rep = re.findall(r'^report: (.*)$', rest, re.M)
    more = re.findall(r'^keys \([^)]*then down, EVAL\): ([\d ]+)$', rest, re.M)
    after = re.findall(r'^after EVAL: msg=(.*) rep=(.*) row=(.*)$', rest, re.M)
    assert len(keys) == 1 and len(rep) == 1 and rep[0] != '-' and len(more) == len(after), (id_, keys, rep)
    print(f"say {id_}, {why}: {text}\nreset 30\nexpect-since-reset load: 842 bytes ok 10\nexpect-since-reset core={core} 10\nsleep 2")
    for k in keys[0].split(): print(f"send K{k}\nsleep 0.25")
    print(f"sleep 2\nsend X\nexpect rep={rep[0]}{' | row=' if id_[0] == 'V' else ''} 30")
    if more:
        assert more[0].startswith(keys[0] + ' '), id_
        for k in more[0][len(keys[0]):].split(): print(f"send K{k}\nsleep 0.25")
        m, r, w = after[0]
        print(f"sleep 1\nsend X\nexpect msg={m} heap= 10\nexpect rep={r} | row={w} | 10")
print("say CONTROL (must FAIL): an answer no key asked for\nsend X\nexpect rep=SOLVED: X=7 3")
