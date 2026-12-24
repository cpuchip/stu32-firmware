# Abacus core: portable C11, no platform calls. `make test` runs every check.
#
# The number engine is the Intel Decimal Floating-Point Math Library (decimal128), fetched
# from netlib and verified against a pinned sha256 by scripts/fetch-intel-dfp.sh.
CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
INTEL_SRC := third_party/intel-dfp/IntelRDFPMathLib20U5/LIBRARY/src
INTEL_LIB := build/intel/libbid.a
BID_FLAGS := -DDECIMAL_CALL_BY_REFERENCE=0 -DDECIMAL_GLOBAL_ROUNDING=0 \
             -DDECIMAL_GLOBAL_EXCEPTION_FLAGS=0
CORE := core/calc.c core/fmt.c core/fn.c core/bigint.c core/const.c core/xnum.c core/stat.c core/frac.c core/base.c core/cplx.c core/hp.c core/sbig.c core/arena.c core/eqn.c core/lin.c core/state.c core/msg.c core/list.c core/rows.c
HDRS := core/abn.h core/calc.h core/fmt.h core/fn.h core/bigint.h core/const.h core/xnum.h core/stat.h core/frac.h core/base.h core/cplx.h core/hp.h core/sbig.h core/bigint_impl.h core/xnum_impl.h core/arena.h core/eqn.h core/lin.h core/state.h
# Casimir (casim's computer algebra, CAS 004), its src/ at CASIM_PIN (scripts/fetch-casim.sh): built with no frame
# above 1 KB, as casim builds it; linked wherever the core is, and the core's CAS step built in (AB_CASIM)
CASIM_O := build/casim.o
ENGINE := build/abn_intel.o $(CASIM_O) $(INTEL_LIB)
CFLAGS += -DAB_CASIM -Ibuild/casim
LIBS := -lm

.PHONY: all test accuracy all-checks clang-check casim-config casim-build clean device-host
# make accuracy needs a python with mpmath: make all-checks PYTHON=...
PYTHON ?= python3
KEYV := $(filter-out work/002-vectors.txt work/016-vectors.txt work/017-vectors.txt work/018-vectors.txt,$(filter-out %-fmt-vectors.txt,$(wildcard work/*-vectors.txt))) tests/021-soroban.txt tests/019-soroban.txt tests/003-soroban.txt tests/018-soroban.txt tests/029-soroban.txt tests/034-soroban.txt tests/harness-soroban.txt tests/046-soroban.txt tests/047-soroban.txt tests/050-soroban.txt tests/054-soroban.txt tests/fc-soroban.txt tests/067-soroban.txt tests/082-soroban.txt tests/084-soroban.txt tests/085-soroban.txt tests/086-soroban.txt
all: build/vectors-dec build/device_host build/rows_test build/standin_test build/portrait_test build/app_test build/standin_replay build/keymap_test build/help_test build/power_test build/offscreen_test build/screen_test build/tbook_test build/keys_test build/ls027_test build/draw_test build/store_test build/store_sim build/store_img build/steps_test build/mark_drive build/load_fuzz build/markrun build/expr_test build/eqn_say_test build/vectors build/fmt_vectors build/fmt_drive build/fn_drive build/cx_drive build/xnum_test build/abn_test build/diff_test build/bi_drive build/hp_drive build/deep_test build/eqn_depth build/eqn_stack build/stackkeys build/namedrive

# every build/ target is order-only on the directory: a fresh clone has none (abacus #3803)
build:
	mkdir -p build

$(INTEL_LIB):
	CC="$(CC)" scripts/fetch-intel-dfp.sh

# The library's headers are its own; -isystem keeps our warning flags off them.
# build/casim/.pin is the export's one target: fetch-casim.sh writes it last, so it stands for casim.c, casim.h and
# casim_pin.h. With all four as targets, make -j ran the script once per target at once, and the runs raced on rm -rf
# (abacus #8172; 4 of 5 fresh make -j4 build/casim.o failed at c3981fd). A missing export file forces a run.
CASIM_FILES := build/casim/casim.c build/casim/casim.h build/casim/casim_pin.h
build/casim/.pin: CASIM_PIN $(if $(filter 3,$(words $(wildcard $(CASIM_FILES)))),,FORCE)
	scripts/fetch-casim.sh
$(CASIM_O): build/casim/.pin core/abn.h | build
	$(CC) $(CFLAGS) -Wframe-larger-than=1024 -Icore -c -o $@ build/casim/casim.c

build/abn_intel.o: core/abn_intel.c core/abn.h $(INTEL_LIB) | build
	@mkdir -p build
	$(CC) $(CFLAGS) $(BID_FLAGS) -isystem $(INTEL_SRC) -c -o $@ core/abn_intel.c

SCREEN := firmware/screen.c firmware/font5x7.c firmware/draw.c firmware/tbook.c
build/keymap_test: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) firmware/keymap.c firmware/keymap.h firmware/keys.c firmware/keys.h firmware/screen.h tests/keymap_test.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -o $@ $(CORE) $(SCREEN) firmware/keymap.c firmware/keys.c tests/keymap_test.c $(ENGINE) $(LIBS)

APP := firmware/app.c firmware/apps.c firmware/keymap.c firmware/keys.c firmware/power.c firmware/settings.c firmware/piezo.c \
       firmware/help.c firmware/help_text.c
# The games (games.list): scripts/gen_games.py exports each at its pin into build/games and writes
# build/games/games.mk (GAMES_C, GAMES_O, and a rule a game: its manifest's flags and its own include directories, always
# -Wframe-larger-than=1024 (an error by CFLAGS' -Werror; the spelling clang takes too), every object depending on the export's stamp, since git archive gives
# files their commit's time) and build/games/games.h (GAMES_DECLARE, GAMES_ENTRIES for apps.c).
# GAMES_LIST (tutor #5865, abacus #5869): another games list for the host builds; set empty, no game is linked (stu32-calc's
# keyrun). Unset, games.list as before. build/games/.which names the list the outputs came from, so a change of list
# makes them again even when no list file is newer.
GAMES_LIST ?= games.list
GAMES_SRC := $(if $(strip $(GAMES_LIST)),$(GAMES_LIST),build/games-none.list)
build/games-none.list: | build
	printf '# no games (GAMES_LIST empty)\n' > $@
build/games/.which: FORCE
	@mkdir -p build/games; echo '$(GAMES_SRC)' | cmp -s - $@ || echo '$(GAMES_SRC)' > $@
FORCE:
.PHONY: FORCE
build/games/games.mk: $(GAMES_SRC) scripts/gen_games.py build/games/.which
	python3 scripts/gen_games.py $(GAMES_SRC) build/games
build/games/.stamp build/games/games.h: build/games/games.mk
ifeq ($(filter clean,$(MAKECMDGOALS)),)       # (clean needs no games, nor a clone to make them)
include build/games/games.mk
endif
# unit 069: VER's expected CASIM and GAMES, apart from what the build generates: casim's pin cut from CASIM_PIN, and the list's
# digest by the shell's sha256sum over the list (not gen_games.py's hashlib), "none" for no game; a comment ends any line, as
# the generator reads it
VER_CASIM = $(shell cut -c1-7 CASIM_PIN)
VER_GAMES = $(shell g=$$(sed 's/\#.*//' $(GAMES_SRC) 2>/dev/null | awk 'NF{print $$1, $$2, $$3}'); if [ -n "$$g" ]; then echo "$$g" | sha256sum | cut -c1-7; else echo none; fi)
build/app_test: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) $(APP) $(GAMES_O) build/games/games.h firmware/app.h firmware/keymap.h firmware/power.h firmware/screen.h firmware/version.h tests/app_test.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -Ibuild/games -DVER_CASIM='"$(VER_CASIM)"' -DVER_GAMES='"$(VER_GAMES)"' -o $@ $(CORE) $(SCREEN) $(APP) $(GAMES_O) tests/app_test.c $(ENGINE) $(LIBS)
# abacus #12095: the stand-in scripts' FRAMECRC lines replayed through app.c; each FRAMECRC script says "# replay: current"
# or "# retired at <unit>: <why>" (tests/standin_replay.c)
build/standin_replay: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) $(APP) $(GAMES_O) build/games/games.h firmware/app.h firmware/screen.h tests/standin_replay.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -Ibuild/games -o $@ $(CORE) $(SCREEN) $(APP) $(GAMES_O) tests/standin_replay.c $(ENGINE) $(LIBS)

# unit 052: the key sequences to the deepest stacks, for scripts/resources.py's board measurements
build/stackkeys: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) $(APP) $(GAMES_O) build/games/games.h firmware/app.h firmware/keymap.h firmware/store.c firmware/store.h tests/stackkeys.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -Ibuild/games -o $@ $(CORE) $(SCREEN) $(APP) $(GAMES_O) firmware/store.c tests/stackkeys.c $(ENGINE) $(LIBS)

build/standin_test: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) $(APP) $(GAMES_O) build/games/games.h firmware/standin.c firmware/standin.h firmware/app.h firmware/keymap.h firmware/screen.h tests/standin_test.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -Ibuild/games -o $@ $(CORE) $(SCREEN) $(APP) $(GAMES_O) firmware/standin.c tests/standin_test.c $(ENGINE) $(LIBS)

# T404: the 10.1" panel's portrait screen and touch map (firmware/portrait.c over standin.c's drawing)
build/portrait_test: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) $(APP) $(GAMES_O) build/games/games.h firmware/standin.c firmware/standin.h firmware/portrait.c firmware/portrait.h firmware/app.h firmware/keymap.h firmware/screen.h tests/portrait_test.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -Ibuild/games -o $@ $(CORE) $(SCREEN) $(APP) $(GAMES_O) firmware/standin.c firmware/portrait.c tests/portrait_test.c $(ENGINE) $(LIBS)

build/offscreen_test: firmware/offscreen.c firmware/offscreen.h tests/offscreen_test.c | build
	$(CC) $(CFLAGS) -Ifirmware -o $@ firmware/offscreen.c tests/offscreen_test.c

# unit 075: HELP's text against the keymap (help_test.c). firmware/help_text.c is generated from help/help.txt by
# scripts/gen_help.py and committed, as keymap.c is; no rule remakes it, so make test's --check finds a stale one
build/help_test: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) $(APP) $(GAMES_O) build/games/games.h firmware/app.h firmware/apps.h firmware/keymap.h firmware/help.h firmware/power.h firmware/screen.h tests/help_test.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -Ibuild/games -DVER_CASIM='"$(VER_CASIM)"' -DVER_GAMES='"$(VER_GAMES)"' -Wl,--wrap=help_lines -o $@ $(CORE) $(SCREEN) $(APP) $(GAMES_O) tests/help_test.c $(ENGINE) $(LIBS)

build/power_test: firmware/gauge.c firmware/gauge.h firmware/power.c firmware/power.h firmware/pins.c firmware/pins.h firmware/piezo.c firmware/piezo.h tests/power_test.c | build
	$(CC) $(CFLAGS) -Ifirmware -o $@ firmware/gauge.c firmware/power.c firmware/pins.c firmware/piezo.c tests/power_test.c -lm

build/screen_test: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) firmware/screen.h firmware/font5x7.h firmware/ls027.h tests/screen_test.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -o $@ $(CORE) $(SCREEN) tests/screen_test.c $(ENGINE) $(LIBS)
# unit 080: the textbook display's readback over casim's golden corpus at CASIM_PIN (fetch-casim.sh exports it) and the
# synthetic sweep, the census, and the drawn text tutor quotes
build/tbook_test: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) firmware/screen.h firmware/tbook.h tests/tbook_test.c build/casim/.pin | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -o $@ $(CORE) $(SCREEN) tests/tbook_test.c $(ENGINE) $(LIBS)

build/keys_test: firmware/keys.c firmware/keys.h tests/keys_test.c | build
	$(CC) $(CFLAGS) -Ifirmware -o $@ firmware/keys.c tests/keys_test.c

build/draw_test: firmware/draw.c firmware/draw.h firmware/font5x7.c tests/draw_test.c | build
	$(CC) $(CFLAGS) -Ifirmware -o $@ firmware/draw.c firmware/font5x7.c tests/draw_test.c

build/ls027_test: firmware/ls027.c firmware/ls027.h tests/ls027_test.c | build
	$(CC) $(CFLAGS) -Ifirmware -o $@ firmware/ls027.c tests/ls027_test.c

build/store_test: $(CORE) $(HDRS) $(ENGINE) firmware/store.c firmware/store.h firmware/settings.c firmware/settings.h firmware/piezo.c tests/store_test.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -o $@ $(CORE) firmware/store.c firmware/settings.c firmware/piezo.c tests/store_test.c $(ENGINE) $(LIBS)
# unit 096: the mark's census (work/mark-exact-rounded.md): each case of tests/mark-table.txt through the core in STU
build/mark_drive: $(CORE) $(HDRS) $(ENGINE) tests/mark_drive.c tests/opnames.h | build
	$(CC) $(CFLAGS) -Icore -Itests -o $@ $(CORE) tests/mark_drive.c $(ENGINE) $(LIBS)
# unit 095: the steps census (work/cas-steps-device.md): every corpus case paged as the firmware pages it
build/steps_test: $(ENGINE) core/arena.h tests/steps_test.c tests/steps-corpus.txt | build
	$(CC) $(CFLAGS) -Icore -o $@ tests/steps_test.c $(ENGINE) $(LIBS)
# unit 092: the store over a simulated flash, driven by a script (work/092-store-wear.md's interface, the hidden set's)
# unit 112 (abacus #24821): an image as the stand-in's abstate partition holds it, for device/standin/run.sh's BOOT_IMAGE
build/store_img: $(CORE) $(HDRS) $(ENGINE) firmware/store.c firmware/store.h tests/store_img.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -o $@ $(CORE) firmware/store.c tests/store_img.c $(ENGINE) $(LIBS)

build/store_sim: $(CORE) $(HDRS) $(ENGINE) firmware/store.c firmware/store.h tests/store_sim.c | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -o $@ $(CORE) firmware/store.c tests/store_sim.c $(ENGINE) $(LIBS)

build/expr_test: $(CORE) $(HDRS) $(ENGINE) tests/expr_test.c | build
	$(CC) $(CFLAGS) -Icore -o $@ $(CORE) tests/expr_test.c $(ENGINE) $(LIBS)
# unit 089: the worksheet's rows: the census against rows.c's table, the invariant, and the format (tests/rows_test.c)
build/rows_test: $(CORE) $(HDRS) $(ENGINE) tests/rows_test.c tests/opnames.h | build
	$(CC) $(CFLAGS) -Icore -Itests -o $@ $(CORE) tests/rows_test.c $(ENGINE) $(LIBS)

build/eqn_say_test: $(CORE) $(HDRS) $(ENGINE) tests/eqn_say_test.c | build
	$(CC) $(CFLAGS) -Icore -o $@ $(CORE) tests/eqn_say_test.c $(ENGINE) $(LIBS)

build/load_fuzz: $(CORE) $(HDRS) $(ENGINE) tests/load_fuzz.c | build
	$(CC) $(CFLAGS) -Icore -o $@ $(CORE) tests/load_fuzz.c $(ENGINE) $(LIBS)

build/markrun: $(CORE) $(HDRS) $(ENGINE) tests/markrun.c | build
	$(CC) $(CFLAGS) -Icore -o $@ $(CORE) tests/markrun.c $(ENGINE) $(LIBS)

build/vectors: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) firmware/screen.h tests/vectors.c tests/norm.h tests/opnames.h firmware/store.c firmware/store.h firmware/keymap.c firmware/keymap.h | build
	$(CC) $(CFLAGS) -Icore -Ifirmware -Itests -o $@ $(CORE) $(SCREEN) firmware/store.c firmware/keymap.c tests/vectors.c $(ENGINE) $(LIBS)

# unit 109 (T391, abacus #24642): the vectors with every OK casim answer taken as DECIMAL_FORM (cas_decimal), for
# condition 2 of the exact mark, which no short key sequence reaches; tests/109-decimal.txt runs on it
build/vectors-dec: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) firmware/screen.h tests/vectors.c tests/norm.h tests/opnames.h firmware/store.c firmware/store.h firmware/keymap.c firmware/keymap.h | build
	$(CC) $(CFLAGS) -DAB_TEST_DECIMAL -Icore -Ifirmware -Itests -o $@ $(CORE) $(SCREEN) firmware/store.c firmware/keymap.c tests/vectors.c $(ENGINE) $(LIBS)

# unit 047: the parser's depth guard at the deepest site, on a guarded thread stack; the units the parser reaches
# (tests/eqn_depth.py's rule); the stack a check parse uses, painted
build/deep_test: $(CORE) $(HDRS) $(ENGINE) tests/deep_test.c | build
	$(CC) $(CFLAGS) -Icore -o $@ $(CORE) tests/deep_test.c $(ENGINE) $(LIBS) -lpthread

build/eqn_depth: $(CORE) $(HDRS) $(ENGINE) tests/eqn_depth.c | build
	$(CC) $(CFLAGS) -Icore -o $@ $(CORE) tests/eqn_depth.c $(ENGINE) $(LIBS)

build/eqn_stack: $(CORE) $(HDRS) $(ENGINE) tests/eqn_stack.c | build
	$(CC) $(CFLAGS) -Icore -o $@ $(CORE) tests/eqn_stack.c $(ENGINE) $(LIBS) -lpthread

build/fmt_vectors: $(CORE) $(HDRS) $(ENGINE) tests/fmt_vectors.c | build
	$(CC) $(CFLAGS) -Icore -o $@ $(CORE) tests/fmt_vectors.c $(ENGINE) $(LIBS)

build/fmt_drive: core/fmt.c core/fn.c core/hp.c core/frac.c core/bigint.c core/arena.c core/sbig.c core/xnum.c core/base.c $(HDRS) $(ENGINE) tests/fmt_drive.c | build
	$(CC) $(CFLAGS) -Icore -o $@ core/fmt.c core/fn.c core/hp.c core/frac.c core/bigint.c core/arena.c core/sbig.c core/xnum.c core/base.c tests/fmt_drive.c $(ENGINE) $(LIBS)

build/cx_drive: core/cplx.c core/hp.c core/sbig.c core/xnum.c core/bigint.c core/arena.c $(HDRS) $(ENGINE) tests/cx_drive.c | build
	$(CC) $(CFLAGS) -Icore -o $@ core/cplx.c core/hp.c core/sbig.c core/xnum.c core/bigint.c core/arena.c tests/cx_drive.c $(ENGINE) $(LIBS)

# unit 045: bigint_impl.h's arithmetic, both its types, for tests/bi_fuzz.py (Python's exact integers the oracle)
build/bi_drive: core/bigint.c core/sbig.c core/xnum.c core/arena.c $(HDRS) $(ENGINE) tests/bi_drive.c | build
	$(CC) $(CFLAGS) -Icore -o $@ core/bigint.c core/sbig.c core/xnum.c core/arena.c tests/bi_drive.c $(ENGINE) $(LIBS)
# unit 045's review: hp_div's quotient exact, truncated to p digits (tests/hp_div_fuzz.py, Python's Fraction the oracle)
build/hp_drive: core/hp.c core/sbig.c core/xnum.c core/bigint.c core/arena.c $(HDRS) $(ENGINE) tests/hp_drive.c | build
	$(CC) $(CFLAGS) -Icore -o $@ core/hp.c core/sbig.c core/xnum.c core/bigint.c core/arena.c tests/hp_drive.c $(ENGINE) $(LIBS)
build/xnum_test: core/xnum.c core/bigint.c core/arena.c $(HDRS) $(ENGINE) tests/xnum_test.c | build
	$(CC) $(CFLAGS) -Icore -o $@ core/xnum.c core/bigint.c core/arena.c tests/xnum_test.c $(ENGINE) $(LIBS)

build/namedrive: $(CORE) $(HDRS) $(ENGINE) tests/namedrive.c | build
	$(CC) $(CFLAGS) -Icore -o $@ $(CORE) tests/namedrive.c $(ENGINE) $(LIBS)

build/fn_drive: core/fn.c core/hp.c core/bigint.c core/arena.c core/sbig.c core/xnum.c $(HDRS) $(ENGINE) tests/fn_drive.c | build
	$(CC) $(CFLAGS) -Icore -o $@ core/fn.c core/hp.c core/bigint.c core/arena.c core/sbig.c core/xnum.c tests/fn_drive.c $(ENGINE) $(LIBS)
# unit 034 review: y^x's first precision lowered so that roundings fall near midpoints; the Ziv loop must keep
# them correctly rounded (tests/pow_exact.py); unit 044: the one-input functions' too (ZIV_FIRST, tests/fn_fuzz.py)
build/fn_drive_p37: core/fn.c core/hp.c core/bigint.c core/arena.c core/sbig.c core/xnum.c $(HDRS) $(ENGINE) tests/fn_drive.c | build
	$(CC) $(CFLAGS) -DPOW_FIRST=37 -DZIV_FIRST=37 -Icore -o $@ core/fn.c core/hp.c core/bigint.c core/arena.c core/sbig.c core/xnum.c tests/fn_drive.c $(ENGINE) $(LIBS)

build/abn_test: $(HDRS) $(ENGINE) tests/abn_test.c tests/norm.h tests/cases.h | build
	$(CC) $(CFLAGS) -Icore -o $@ tests/abn_test.c $(ENGINE) $(LIBS)

build/diff_test: $(HDRS) $(ENGINE) tests/diff_test.c tests/dref.c tests/dref.h tests/norm.h tests/cases.h | build
	$(CC) $(CFLAGS) -Icore -Itests -o $@ tests/diff_test.c tests/dref.c $(ENGINE) $(LIBS)

test: all
	sh scripts/check-version.sh
	./build/abn_test
	./build/diff_test
	./build/xnum_test
	python3 tests/bi_fuzz.py build/bi_drive 1 200
	python3 tests/hp_div_fuzz.py build/hp_drive 1 5000
	./build/cx_drive < tests/cx_ties.in | diff - tests/cx_ties.out    # 045 review: exact ties of negative powers
	./build/vectors work/001-vectors.txt
	./build/vectors work/003-vectors.txt
	./build/vectors work/004-vectors.txt
	./build/vectors work/005-vectors.txt
	./build/vectors work/006-vectors.txt
	./build/vectors work/007-vectors.txt
	./build/fmt_vectors work/007-fmt-vectors.txt
	./build/vectors work/008-vectors.txt
	./build/fmt_vectors work/008-fmt-vectors.txt
	./build/vectors work/009-vectors.txt
	./build/fmt_vectors work/009-fmt-vectors.txt
	./build/vectors work/010-vectors.txt
	./build/fmt_vectors work/010-fmt-vectors.txt
	./build/vectors work/011-vectors.txt
	./build/vectors work/012-vectors.txt
	./build/vectors work/013-vectors.txt
	./build/vectors work/014-vectors.txt
	./build/vectors work/015-vectors.txt
	./build/vectors work/015b-vectors.txt
	./build/vectors work/016-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/016-vectors.txt
	./build/vectors work/017-vectors.txt
	./build/vectors work/018-vectors.txt
	./build/vectors work/021-vectors.txt
	./build/vectors work/024-vectors.txt
	./build/vectors work/024b-vectors.txt
	./build/vectors work/025-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/025-vectors.txt
	./build/vectors work/026-vectors.txt
	./build/vectors work/027-vectors.txt
	./build/vectors work/028-vectors.txt
	./build/vectors work/029-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/029-vectors.txt
	./build/vectors work/029b-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/029b-vectors.txt
	./build/vectors work/030-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/030-vectors.txt
	./build/vectors work/030b-vectors.txt
	./build/vectors work/031-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/031-vectors.txt
	./build/vectors work/031b-vectors.txt
	./build/vectors work/032-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/032-vectors.txt
	./build/vectors work/032b-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/032b-vectors.txt
	./build/vectors work/035-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/035-vectors.txt
	./build/vectors work/039-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/039-vectors.txt
	./build/vectors work/040-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/040-vectors.txt
	./build/vectors work/042-sweep-vectors.txt
	./build/vectors work/040c-red-vectors.txt
	./build/vectors work/040d-vectors.txt
	./build/vectors work/041a-vectors.txt
	./build/vectors work/041b-vectors.txt
	./build/vectors work/041c-vectors.txt
	./build/vectors work/041d-vectors.txt
	./build/vectors work/044-vectors.txt
	./build/vectors work/cas004-vectors.txt
	./build/vectors work/033-vectors.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors work/033-vectors.txt
	./build/vectors tests/021-soroban.txt
	./build/vectors tests/019-soroban.txt
	./build/vectors tests/003-soroban.txt
	./build/vectors tests/018-soroban.txt
	./build/vectors tests/029-soroban.txt
	./build/vectors tests/034-soroban.txt
	./build/vectors tests/harness-soroban.txt
	./build/vectors tests/046-soroban.txt
	./build/vectors tests/047-soroban.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/047-soroban.txt
	./build/vectors tests/048-soroban.txt    # (no save/load pass: the report and the notes are not in the image)
	./build/vectors tests/056-soroban.txt    # (no save/load pass: a bound being typed isn't in the image; D46-D47 test that)
	./build/vectors tests/057-soroban.txt    # (no save/load pass: g being typed isn't in the image; L07-L09 and Q12 save and load)
	./build/vectors tests/070-soroban.txt    # (no save/load pass: a bound being typed isn't in the image; S45-S51 save and load)
	./build/vectors tests/082-soroban.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/082-soroban.txt    # (tutor #11878: →X, →EQN, %XEXPR, %YEXPR, %XDRAWN)
	./build/vectors tests/084-soroban.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/084-soroban.txt    # (unit 084: arithmetic on an expression)
	./build/vectors tests/085-soroban.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/085-soroban.txt    # (unit 085: the spoken graph)
	./build/vectors tests/086-soroban.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/086-soroban.txt    # (unit 086: the spoken equation)
	./build/vectors tests/088-soroban.txt    # (unit 088: the CAS on the stack; no save/load pass: SOLVE's report is not in the image)
	./build/vectors tests/089-soroban.txt    # (unit 089: the worksheet's rows; no save/load pass: SAVE's image holds no page, so a
	                                         # row past MEMCLR LOAD is gone by design, and SAVEROWS is tested in the file itself)
	./build/vectors tests/n089-abacus.txt    # (abacus #14031: h089 as frozen with H11's name corrected, n089, sha256 dc4149a5...)
	./build/vectors tests/090-soroban.txt    # (unit 090: the worksheet's page; no save/load pass: SAVE's image holds no page, and
	                                         # ALG's history is the page's rows; SAVEROWS and SAVE are tested in the file itself)
	./build/vectors tests/h090-abacus.txt    # (abacus #14084: h090 as frozen, sha256 3ad3f033...)
	./build/vectors tests/h090-Bp-abacus.txt # (abacus #14085: h090-Bp, Michael's B', as frozen, sha256 eb90e05f...)
	./build/vectors tests/h093-abacus.txt    # (abacus #14169: h093 as frozen, sha256 ea0d1d08...)
	./build/vectors tests/n094-abacus.txt    # (abacus #14186: n094, h094 with E08's op name corrected, sha256 527c391b...)
	./build/vectors tests/h095-abacus.txt    # (abacus #14261: h095 as frozen, sha256 1a2370e6...)
	./build/vectors tests/093-soroban.txt    # (unit 093: selecting a row; no save/load pass: the selection is RAM only)
	./build/vectors tests/094-soroban.txt    # (unit 094: the report's ENTER and EVAL; no save/load pass: the report isn't in the image)
	./build/vectors tests/095-soroban.txt    # (unit 095: STEPS; no save/load pass: the steps are RAM only)
	./build/vectors tests/096-soroban.txt    # (unit 096: the mark; no save/load pass: INFO's row view is RAM, and the image cases SAVE and LOAD themselves)
	./build/vectors tests/hmark-abacus.txt   # (abacus #14295: hmark as frozen, sha256 e6c9ee96...6ff3; M13 amended for unit 109 on abacus #24638)
	./build/vectors tests/hmark-A-abacus.txt   # (abacus #14459: hmark-A, Michael's look A, decision 99, sha256 c500320f...51b2)
	./build/vectors tests/097-soroban.txt    # (unit 097: erf and the normal distribution)
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/097-soroban.txt
	python3 tests/fn_table.py build/fn_drive tests/erf-table.txt   # (unit 097: the accuracy, 8 units; mpmath 1.3.0's table)
	python3 tests/fn_table.py build/fn_drive tests/erf-table.txt --control   # (and its bar's control: a moved TRUE fails)
	python3 tests/fn_table.py build/fn_drive tests/herf-abacus-table.txt   # (abacus #14305: herf's table, sha256 db47211a...eaab, from tests/herfgen.py)
	./build/vectors tests/herf-abacus-v.txt   # (abacus #14306: herf-v as frozen, sha256 8e9e9924...ee14)
	./build/vectors tests/098-soroban.txt    # (unit 098: the levels' op names; their pixels are screen_test's level_ops)
	./build/vectors tests/h098-abacus.txt   # (abacus #14737: h098 as frozen, sha256 fb69a5ef...8633)
	./build/vectors tests/099-soroban.txt    # (unit 099: STU's own indirect model, work/stu-indirect.md; decisions 100, 102)
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/099-soroban.txt
	./build/vectors tests/100-soroban.txt    # (unit 100: every op that leaves a row has a name, work/row-op-names.md; abacus #16928;
	                                         # no save/load pass, as 088, 090, 093: the report, the page and the selection are RAM)
	./build/vectors tests/h099-abacus.txt   # (abacus #15082: h099 as frozen, sha256 55c11e3e...c03b)
	./build/vectors tests/h100-abacus.txt   # (abacus #16985: h100 as frozen, sha256 2c154014...757b)
	./build/vectors tests/101-soroban.txt    # (unit 101: a row's view and X's drawn form; an ALG line's words; no save/load
	                                         # pass: the selection and ALG's line are RAM)
	./build/vectors tests/h101-A-abacus.txt   # (abacus #17037: h101-A as frozen, sha256 140c760e...0190)
	./build/vectors tests/h101-B-abacus.txt   # (abacus #17037: h101-B as frozen, sha256 5cb8c7b4...eab1)
	./build/vectors tests/102-soroban.txt    # (unit 102: each page line's kind, work/page-line-kind.md; no save/load pass: the page)
	./build/vectors tests/h102-abacus.txt   # (abacus #17067: h102 as frozen, sha256 03d2a7f6...b892)
	./build/vectors tests/103-soroban.txt    # (unit 103: the face's five characters, %BOXES; the steps view's flag, %STEPSON; no
	                                         # save/load pass: the report and the steps are RAM)
	./build/vectors tests/h103-abacus.txt   # (abacus #17527: h103 as frozen, sha256 90307544...d78a)
	./build/vectors tests/104-soroban.txt    # (unit 104: ⒤ and ⒥ as three cells, the case by model, %XDRAW's fit and window; no
	                                         # save/load pass: the cursor and the typing are RAM)
	./build/vectors tests/h104-abacus.txt   # (abacus #17634: h104 as frozen, sha256 81cf5cb8...367d)
	./build/vectors tests/105-soroban.txt    # (unit 105: the tokens' own pair, %LOOK's frames against typed parentheses; no
	                                         # save/load pass: the cursor and the typing are RAM)
	./build/vectors tests/h105-abacus.txt   # (abacus #17919: h105 as frozen, sha256 f25e5cd5...0149)
	./build/vectors tests/106-soroban.txt    # (unit 106: each line's drawn string, %XCELLS beside %XLINE; no save/load pass:
	                                         # the typing is RAM)
	./build/vectors tests/h106-abacus.txt   # (abacus #17974: h106 as frozen, sha256 8a56ff23...510d)
	./build/vectors tests/repin-v170-soroban.txt    # (the Casimir 1.7.0 repin: CAS 040 through the keys; fails on 175c160)
	./build/vectors tests/repin-v180-soroban.txt    # (the Casimir 1.8.0 repin: CAS 041 through the keys; R and P lines fail on 8a76a80)
	./build/vectors tests/repin-v190-soroban.txt    # (the Casimir 1.9.0 repin: CAS 042 through the keys; R and P lines fail on c564e41)
	./build/vectors tests/repin-v1-10-0-soroban.txt    # (the Casimir 1.10.0 repin: CAS 043 through the keys; R and P lines fail on cf11f9f)
	./build/vectors tests/repin-v1-11-0-soroban.txt    # (the Casimir 1.11.0 repin: CAS 044 through the keys; R and B lines fail on 2e62056)
	./build/vectors tests/repin-v1-12-0-soroban.txt    # (the Casimir 1.12.0 repin: CAS 045 through the keys; R and L lines fail on 84da80f)
	./build/vectors tests/repin-v1-13-0-soroban.txt    # (the Casimir 1.13.0 repin: CAS 046 through the keys; R, L and Q lines fail on e7b2c51)
	./build/vectors tests/repin-v1-14-0-soroban.txt    # (the Casimir 1.14.0 repin: CAS 047 through the keys; R, L and I lines fail on 0b1a937)
	./build/vectors tests/repin-v1-15-0-soroban.txt    # (the Casimir 1.15.0 repin: CAS 048 and 049 through the keys; R, C, D and G lines fail on 1b4d146)
	./build/vectors tests/repin-v1-16-0-soroban.txt    # (the Casimir 1.16.0 repin: CAS 050's set through solve's row split, typed as harness text; S lines fail on 822fc8d)
	./build/vectors tests/repin-v1-17-0-soroban.txt    # (the Casimir 1.17.0 repin: CAS 051's biquadratics, through solve's report, its rows and steps, and from the keys; B, R, I, S, K and H01 fail on aaab7a1)
	./build/vectors tests/repin-v1-18-0-soroban.txt    # (amended by T371, each line saying so; the Casimir 1.18.0 repin: CAS 052's matrix call is not reached; the parser paths it touched, "[", a fourth entry, DET( and TRANSPOSE(, through the CAS keys; every line passes on deeeab7 too)
	./build/vectors tests/repin-v1-19-0-soroban.txt    # (amended by T371, each line saying so; the Casimir 1.19.0 repin: CAS 053's names are not reached; INVERSE(, RANK(, RREF(, LINSOLVE( and a two-argument function's closer, through the CAS keys; every line passes on 40d4841 too)
	./build/vectors tests/repin-v1-20-0-soroban.txt    # (amended by T371, each line saying so; the Casimir 1.20.0 repin: CAS 054's names are not reached; DOT(, CROSS(, NORM(, PROJ(, a two-argument closer and unlike roots, through the CAS keys; every line passes on e2ba73f too)
	./build/vectors tests/repin-v1-21-0-soroban.txt    # (amended by T371, each line saying so; the Casimir 1.21.0 repin: CAS 055's EIGENVALUES( is not reached; the name, a two-argument closer and SUBST's count of a draw, through the CAS keys; every line passes on 9515b3a too)
	./build/vectors tests/repin-v1-22-0-soroban.txt    # (amended by T371, each line saying so; the Casimir 1.22.0 repin: CAS 056's EIGENVECTORS( and its step rule are not reached; the name, a two-argument closer, a refused SOLVE that leaves no steps, and SOLVE's root list (fac_roots, sort_roots), through the CAS keys; every line passes on 929f272 too)
	./build/vectors tests/repin-v1-23-0-soroban.txt    # (the Casimir 1.23.0 repin: CAS 057's solve through the CAS keys: roots, ABS, denominators, one function, two bases, NO SOLUTION, EVERY X, UNDECIDED as CAN'T DECIDE, steps BAD_ARG as UNSUPPORTED, letters' rows, and abacus's moved lines)
	./build/vectors tests/repin-v1-24-0-soroban.txt    # (the Casimir 1.24.0 repin: CAS 059, a root or ABS line with no real root NO SOLUTION through the CAS keys, its steps UNSUPPORTED, and the lines that stay PARTIAL)
	./build/vectors tests/repin-v1-25-0-soroban.txt    # (the Casimir 1.25.0 repin: CAS 060, a held polynomial with no real root answers NO REAL ROOTS, SOLVED with a CPLX count or NO SOLUTION; a 4x4 with no real eigenvalue; a cancelled rootless factor integrates; the complex bit and the rest as at 1.24.0)
	./build/vectors tests/repin-v1-26-0-soroban.txt    # (the Casimir 1.26.0 repin: CAS 061, an exponential with no root above 0 NO SOLUTION; CAS 062, complex roots on LN, LOG and SQRT lines under CPLX, on the principal branch; without the bit as at 1.25.0)
	./build/vectors tests/repin-v1-27-0-soroban.txt    # (the Casimir 1.27.0 repin: CAS 063, a root or ABS line with no root at or above 0 NO SOLUTION; under CPLX an odd root's complex t counted left)
	./build/vectors tests/repin-v1-28-0-soroban.txt    # (the Casimir 1.28.0 repin: CAS 064, u beside a root or ABS of u read as one polynomial; under CPLX the complex roots of s^p = c counted left, and one on the end of the branch gives its X)
	./build/vectors tests/repin-v1-29-0-soroban.txt    # (the Casimir 1.29.0 repin: CAS 065, under CPLX a polynomial factor's complex roots beside an EXP, base power, ALOG or ABS, or over a divisor with a constant)
	./build/vectors tests/repin-v1-30-0-soroban.txt    # (the Casimir 1.30.0 repin: CAS 067, under CPLX: a real root over a divisor with a LN, LOG or SQRT of a number below 0, ABS(u)=0's complex roots, and EVERY X only where it's shown for complex X, with a row where the line has no value)
	./build/vectors tests/repin-v1-31-0-soroban.txt    # (the Casimir 1.31.0 repin: CAS 066, under CPLX: an EXP, ALOG or b^X equation's complex answers as families with K, the K INTEGER row under ENTER, EVAL and STEPS, and the lines refused or counted left)
	./build/vectors tests/repin-v1-32-0-soroban.txt    # (the Casimir 1.32.0 repin: CAS 069: answers lost, and false X's under CPLX, where a divisor holds a root or ABS plus something; the found answer under the report's keys)
	./build/vectors tests/repin-v1-33-0-soroban.txt    # (the Casimir 1.33.0 repin: CAS 070: with CPLX off, no roots that aren't real where the number under the root is below 0 and holds π; an odd power's real root with its minus outside, and EVAL on it)
	python3 work/matrix-screen-evidence/oracle.py --check tests/matrix-screen-soroban.txt    # (T371: the M lines are the fractions oracle's)
	./build/vectors tests/matrix-screen-soroban.txt    # (T371, the matrix screen: work/matrix-screen-build.md)
	./build/vectors tests/lines-fit-soroban.txt    # (T415: screen_lines_fit, X Y Z T as the frame fits them, for the web calc; abacus #26772)
	python3 work/matrix-screen-evidence/oracle.py --eigen tests/107-soroban.txt    # (unit 107: its vectors are A's)
	./build/vectors tests/107-soroban.txt    # (unit 107, abacus #24544: T371's fixes; each L line says whether it fails on 7c28c86)
	./build/vectors tests/108-soroban.txt    # (unit 108: CAS verbs on a selected number row refuse before the copy; R01-R03 fail on 2454e31)
	./build/vectors tests/109-soroban.txt    # (unit 109, T391: the exact mark on CAS answers, prompts, DONE's row; A1-A12 fail on 2454e31)
	./build/vectors-dec tests/109-decimal.txt    # (unit 109: condition 2, every casim answer forced to DECIMAL_FORM)
	./build/vectors tests/110-soroban.txt    # (unit 110, T392: LASTx's bit; →POL's, →REC's and ARG's parts each by its own check; ERF 0)
	./build/vectors tests/111-soroban.txt    # (unit 111, T392: the statistics registers' bits)
	./build/vectors tests/112-soroban.txt    # (unit 112, T393: positions left behind; images that load)
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/112-soroban.txt
	./build/vectors tests/113-soroban.txt    # (unit 113, abacus #24803, #24863: a waiting SOLVE ended by edits and run keys)
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/113-soroban.txt
	./build/vectors tests/114-soroban.txt    # (unit 114, abacus #24892: a program line marks its result as its key does)
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/114-soroban.txt
	AB_SLICE=1 ./build/vectors tests/114-soroban.txt    # (every run continued a line at a time: the board's path, abacus #24893)
	./build/vectors tests/115-soroban.txt    # (unit 115, abacus #28961: EVAL checks K INTEGER; no save/load pass: the report isn't in the image)
	./build/markrun 5000 1                    # (unit 114: the line table; hand, run, stepped, sliced, budget: the same bits)
	$(MAKE) -s casim-config    # (unit 108, abacus #24580: the core as casim builds it, no AB_CASIM, in every make test; fails on 2454e31)
	./build/rows_test
	./build/eqn_say_test tests/086-corpus.txt    # (unit 086: the round trip over every equation the vectors type)
	./build/eqn_say_test tests/101-alg-corpus.txt    # (unit 101: the ALG lines the vectors state, said by ab_alg_words)
	if AB_SAY_PLANT=1 ./build/eqn_say_test tests/086-corpus.txt > /dev/null; then \
	  echo "eqn_say_test: the planted reader passed: the round trip doesn't bite"; exit 1; fi
	./build/vectors tests/076-soroban.txt    # (no save/load pass: the report isn't in the image; app_test saves and loads CPLX)
	./build/vectors tests/079-soroban.txt    # (no save/load pass: the report isn't in the image)
	./build/vectors tests/073-soroban.txt    # (no save/load pass: E18 types a bound, which isn't in the image; E15, E16 save and load)
	./build/vectors tests/050-soroban.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/050-soroban.txt
	./build/vectors tests/054-soroban.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/054-soroban.txt
	./build/vectors tests/fc-soroban.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/fc-soroban.txt
	./build/vectors tests/067-soroban.txt
	AB_SAVELOAD=1 AB_STORE=1 ./build/vectors tests/067-soroban.txt
	./build/deep_test
	python3 tests/eqn_depth_fuzz.py build/eqn_depth 1 3000
	python3 tests/eqn_stack_fuzz.py build/eqn_stack 1 2000
	./build/vectors tests/038-soroban.txt
	./build/vectors tests/golden-v1.txt
	./build/load_fuzz 20000
	./build/load_fuzz walk 200000 1          # (unit 112, T393: real keys, a save and a load after every one; 7 s)
	./build/load_fuzz aim 100000 1           # (unit 112, abacus #24799: 1 to 3 bytes in the modes and positions, then 40 keys; 6 s)
	./build/expr_test
	python3 scripts/gen_opnames.py --check
	bash tests/gen_games_test.sh
	./build/store_test
	./build/store_sim tests/092-soroban-store.txt   # (unit 092: the ring, the counterexample, older firmware's slots)
	./build/store_img tests/golden-v28-0110-staleline.img build/boot-state.bin   # (unit 112: the boot test's partition; the store loads it back whole)
	./build/steps_test tests/steps-corpus.txt   # (unit 095: the census, kept)
	python3 tests/mark_table.py build/mark_drive tests/mark-table.txt   # (unit 096: the mark's census, mpmath 1.3.0's table)
	./build/store_sim tests/h092-abacus.txt   # (abacus #14223: h092 as frozen, sha256 33238a8b..., from tests/h092gen.py)
	./build/ls027_test
	./build/draw_test
	./build/keys_test
	./build/power_test
	python3 scripts/gen_help.py --check
	./build/help_test
	./build/offscreen_test
	./build/keymap_test
	./build/app_test
	./build/standin_replay device/standin/*.txt
	@mkdir -p build/standin
	./build/standin_test tests/frames/standin.crc
	@mkdir -p build/portrait
	./build/portrait_test tests/frames/portrait.crc
	python3 scripts/gen_keymap.py --check
	python3 device/reva/gen_bringup.py --check
	@mkdir -p build/frames
	./build/screen_test tests/frames
	./build/tbook_test build/casim/golden/corpus.txt
	python3 scripts/gen_font.py --check
	python3 tests/glyph_census.py    # (unit 103: every character the core and Casimir emit has a glyph or a mapping)
	python3 tests/eqn_fuzz.py 1 2000 > build/eqn_fuzz.txt
	./build/vectors build/eqn_fuzz.txt
	python3 tests/prog_fuzz.py 1 1000 > build/prog_fuzz.txt
	./build/vectors build/prog_fuzz.txt
	python3 tests/veckey_fuzz.py 1 3000 > build/veckey_fuzz.txt
	./build/vectors build/veckey_fuzz.txt
	./build/fmt_vectors work/002-vectors.txt
	python3 tests/fmt_fuzz.py build/fmt_drive 20000
	./build/device_host    # the on-chip test app on the host (abacus #11893: it stopped linking at a58cb09, unseen outside make test)
	$(MAKE) sanitize                            # (abacus #11415: under ~3 minutes, so in make test; 37 s measured)

# Needs mpmath (not part of `make test`): the unit 003/004 functions against mpmath at 150 digits,
# random statistics data sets, fractions and base operations, against exact references.
# Every check, as CI would run them: make test, then make accuracy (abacus #3984: a change that only
# accuracy's loops catch slipped past make test, ac8ad8f). Refuses to run without mpmath, since the
# fuzzers would otherwise skip and pass quietly.
# The second compiler (docs/toolchain.md, basecamp #5436): every C file of the core, the firmware, the tests and
# Casimir compiled with clang-18 -Werror in a pinned image, compile only (gcc ships). primer's wasm build is clang, and
# found what gcc passes (draw_test's argument order, casim's -Wsign-compare). The planted control must fail, or the
# flags are not biting.
CLANG_IMAGE := abacus-clang:18
CLANG_FLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Wsign-compare -DAB_CASIM -Ibuild/casim -Icore -Ifirmware \
               -Ibuild/games -Itests
clang-check: build/casim/.pin build/games/games.h
	@docker image inspect $(CLANG_IMAGE) >/dev/null 2>&1 || docker build -q -t $(CLANG_IMAGE) tools/clang
	@docker run --rm -v "$(CURDIR):/w" -w /w --user "$$(id -u):$$(id -g)" $(CLANG_IMAGE) sh -c '\
	  if clang-18 $(CLANG_FLAGS) -c -o /dev/null tools/clang/control.c 2>/dev/null; then \
	    echo "clang-check: the planted control compiled: the flags do not bite"; exit 1; fi; \
	  n=0; bad=0; \
	  for f in core/*.c firmware/*.c tests/*.c build/casim/casim.c; do \
	    x=""; [ "$$f" = core/abn_intel.c ] && x="$(BID_FLAGS) -isystem $(INTEL_SRC)"; \
	    n=$$((n + 1)); clang-18 $(CLANG_FLAGS) $$x -c -o /dev/null $$f || bad=$$((bad + 1)); \
	  done; \
	  if [ -f build/wamr/.pin ]; then n=$$((n + 1)); clang-18 $(CLANG_FLAGS) -DSTU_WASM=1 -Ifirmware/wasm \
	    -isystem build/wamr/core/iwasm/include -c -o /dev/null firmware/wasm/wasm_app.c || bad=$$((bad + 1)); \
	  else echo "clang-check: no build/wamr (scripts/fetch-wamr.sh), so firmware/wasm/wasm_app.c is not compiled"; fi; \
	  echo "clang-check: $$n files, $$bad failing (the control refused)"; [ $$bad = 0 ]'

# Casimir builds the core itself, without AB_CASIM (abacus #5873: 628c96c failed there, a helper defined but unused).
# casim-config compiles the working tree's core as casim's libcore.a rule does; casim-build runs casim's own build
# (an archive of casim at CASIM_PIN, in build/casim-build, never casim's checkout) against this repo's HEAD: it checks
# the committed core, and says so when core/ has changes not committed.
# (unit 108: casim-build makes build/libcore.a and the developer tests too; build/casim alone never compiles the
# core, so it passed on 2454e31, whose core casim's libcore.a rule refused. casim-config runs in make test.)
CASIM_CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
casim-config:
	@n=0; for f in $(CORE); do n=$$((n + 1)); $(CC) $(CASIM_CFLAGS) -Icore -c -o /dev/null $$f || exit 1; done; \
	  $(CC) $(CASIM_CFLAGS) $(BID_FLAGS) -isystem $(INTEL_SRC) -c -o /dev/null core/abn_intel.c || exit 1; \
	  echo "casim-config: $$((n + 1)) core files compiled as casim compiles them (no AB_CASIM)"
casim-build:
	@head=$$(git rev-parse HEAD); repo=$$(pwd); casim=$${CASIM_REPO:-$$repo/../casim}; \
	  git diff --quiet HEAD -- core Makefile || echo "casim-build: core/ or the Makefile has changes not committed; HEAD $$head is what casim builds"; \
	  rm -rf build/casim-build && mkdir -p build/casim-build && \
	  git -C "$$casim" archive "$$(cat CASIM_PIN)" | tar -x -C build/casim-build && \
	  $(MAKE) -s -C build/casim-build CORE_REPO="$$repo" CORE_PIN=$$head build/casim build/libcore.a >/dev/null && \
	  tests=$$(cd build/casim-build && ls tests/*_test.c | sed 's#^tests/#build/#; s#\.c$$##') && \
	  $(MAKE) -s -C build/casim-build CORE_REPO="$$repo" CORE_PIN=$$head $$tests >/dev/null && \
	  echo "casim-build: casim $$(cut -c1-7 CASIM_PIN) built against core $$(git rev-parse --short HEAD):" \
	    "build/casim, build/libcore.a (the core without AB_CASIM) and $$(echo $$tests | wc -w) developer test binaries"

all-checks:
	@$(PYTHON) -c "import mpmath" 2>/dev/null || { echo "all-checks: $(PYTHON) has no mpmath (make all-checks PYTHON=...)"; exit 1; }
	$(MAKE) test
	$(MAKE) accuracy PYTHON=$(PYTHON)
	$(MAKE) clang-check
	$(MAKE) casim-config
	$(MAKE) casim-build
	@echo "all-checks: make test, make accuracy, make clang-check, casim-config and casim-build passed"

accuracy: build/fn_drive build/fn_drive_p37 build/cx_drive build/vectors
	$(PYTHON) tests/fn_fuzz.py build/fn_drive
	$(PYTHON) tests/cx_fuzz.py build/cx_drive
	$(PYTHON) tests/range_fuzz.py build/fn_drive 1 30
	$(PYTHON) tests/pow_fuzz.py build/fn_drive 1 3400
	$(PYTHON) tests/pow_exact.py build/fn_drive 1 4000
	$(PYTHON) tests/pow_exact.py build/fn_drive_p37 2 4000
	$(PYTHON) tests/fn_fuzz.py build/fn_drive_p37 300 44     # unit 044: the loop keeps every rounding sure
	$(PYTHON) tests/fn_edge.py build/fn_drive 25 1            # unit 044 review: the range's edges, the status too
	$(PYTHON) tests/polar_fuzz.py build/fn_drive 1 1500 --rec
	$(PYTHON) tests/cxkey_fuzz.py 1 5000 > build/cxkey_fuzz.txt
	./build/vectors build/cxkey_fuzz.txt
	$(PYTHON) tests/solve_fuzz.py 1 1500 > build/solve_fuzz.txt
	./build/vectors build/solve_fuzz.txt
	$(PYTHON) tests/stat_fuzz.py 1 1500 > build/stat_fuzz.txt
	./build/vectors build/stat_fuzz.txt
	$(PYTHON) tests/frac_fuzz.py 1 3000 > build/frac_fuzz.txt
	./build/fmt_vectors build/frac_fuzz.txt
	$(PYTHON) tests/base_fuzz.py 1 5000 > build/base_fuzz.txt
	./build/vectors build/base_fuzz.txt
	# unit 016: every key-vector file with a save and load after every key, and run in slices
	for f in $(KEYV) work/016-vectors.txt work/017-vectors.txt; do AB_SAVELOAD=1 AB_STORE=1 ./build/vectors $$f || exit 1; done
	for n in 1 7 1000; do for f in $(KEYV); do AB_SLICE=$$n ./build/vectors $$f || exit 1; done; done
	for n in 1 7 1000; do AB_SLICE=$$n ./build/vectors tests/048-soroban.txt || exit 1; done    # (048: slices only)
	for n in 1 7 1000; do AB_SLICE=$$n ./build/vectors tests/056-soroban.txt || exit 1; done    # (056: slices only)
	for n in 1 7 1000; do AB_SLICE=$$n ./build/vectors tests/057-soroban.txt || exit 1; done    # (057: slices only)
	for n in 1 7 1000; do AB_SLICE=$$n ./build/vectors tests/070-soroban.txt || exit 1; done    # (070: slices only)
	./build/load_fuzz 100000 7

# The on-chip test app (tests/device), built and run on the host: the same runners and bundle
# the chip gets. The bundle is compiled without -Wpedantic (its string literals are long).
DEVICE_RUNNERS := tests/vectors.c tests/fmt_vectors.c tests/diff_test.c tests/dref.c firmware/store.c
build/device/bundle.c: tests/device/bundle.py $(wildcard work/*-vectors.txt) tests/eqn_fuzz.py tests/prog_fuzz.py tests/veckey_fuzz.py | build
	@mkdir -p build/device
	python3 tests/device/bundle.py $@
build/device/bundle.o: build/device/bundle.c tests/device/main/bundle.h | build
	$(CC) -std=c11 -O0 -Itests/device/main -c -o $@ $<
build/device/abn_test.o: tests/abn_test.c tests/norm.h tests/cases.h core/abn.h | build
	@mkdir -p build/device
	$(CC) $(CFLAGS) -DAB_DEVICE -Dmain=abn_test_main -Icore -Itests -c -o $@ $<
build/device/xnum_test.o: tests/xnum_test.c $(HDRS) | build
	@mkdir -p build/device
	$(CC) $(CFLAGS) -DAB_DEVICE -Dmain=xnum_test_main -Icore -Itests -c -o $@ $<
# draw_test as the chip runs it (a58cb09 gave the chip's CMakeLists draw.c, font5x7.c and draw_test.c, not this rule)
build/device/draw_test.o: tests/draw_test.c firmware/draw.h | build
	@mkdir -p build/device
	$(CC) $(CFLAGS) -DAB_DEVICE -Dmain=draw_test_main -Ifirmware -c -o $@ $<
build/device_host: tests/device/main/device_main.c $(DEVICE_RUNNERS) $(CORE) $(HDRS) $(ENGINE) firmware/draw.c firmware/font5x7.c build/device/bundle.o build/device/abn_test.o build/device/xnum_test.o build/device/draw_test.o | build
	$(CC) $(CFLAGS) -DAB_DEVICE -Icore -Ifirmware -Itests -Itests/device/main -o $@ tests/device/main/device_main.c $(DEVICE_RUNNERS) $(CORE) firmware/draw.c firmware/font5x7.c build/device/bundle.o build/device/abn_test.o build/device/xnum_test.o build/device/draw_test.o $(ENGINE) $(LIBS)
device-host: build/device_host
	./build/device_host

# Sanitizers (abacus #11415, after 082's ASan find in prog_insert): load_fuzz, expr_test, app_test and the key vectors
# built with AddressSanitizer and UndefinedBehaviorSanitizer (the engine's objects as they are: Intel's library and
# casim are not instrumented), and run; a report stops the run. make test runs it last (37 s on lepton, 2026-10-26;
# its first red: 5e3f85c's program pointer, reverted, in prog_insert).
SAN := -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
SAN_CFLAGS := -std=c11 -O1 -g -Wall -Wextra -Wpedantic -Werror -Wno-format-truncation -DAB_CASIM -Ibuild/casim $(SAN)
# (-Wno-format-truncation: at -O1 with the sanitizers GCC reads app_test's bounded snprintf of its 61-byte nest as
# possibly 199 bytes; the -O2 build has no such warning)
.PHONY: sanitize
build/san/load_fuzz: $(CORE) $(HDRS) $(ENGINE) tests/load_fuzz.c | build
	@mkdir -p build/san
	$(CC) $(SAN_CFLAGS) -Icore -o $@ $(CORE) tests/load_fuzz.c $(ENGINE) $(LIBS)
build/san/expr_test: $(CORE) $(HDRS) $(ENGINE) tests/expr_test.c | build
	@mkdir -p build/san
	$(CC) $(SAN_CFLAGS) -Icore -o $@ $(CORE) tests/expr_test.c $(ENGINE) $(LIBS)
build/san/app_test: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) $(APP) $(GAMES_O) build/games/games.h firmware/app.h firmware/keymap.h firmware/power.h firmware/screen.h firmware/version.h tests/app_test.c | build
	@mkdir -p build/san
	$(CC) $(SAN_CFLAGS) -Icore -Ifirmware -Ibuild/games -DVER_CASIM='"$(VER_CASIM)"' -DVER_GAMES='"$(VER_GAMES)"' -o $@ $(CORE) $(SCREEN) $(APP) $(GAMES_O) tests/app_test.c $(ENGINE) $(LIBS)
build/san/vectors: $(CORE) $(HDRS) $(ENGINE) $(SCREEN) firmware/screen.h tests/vectors.c tests/norm.h firmware/store.c firmware/store.h firmware/keymap.c | build
	@mkdir -p build/san
	$(CC) $(SAN_CFLAGS) -Icore -Ifirmware -Itests -o $@ $(CORE) $(SCREEN) firmware/store.c firmware/keymap.c tests/vectors.c $(ENGINE) $(LIBS)
build/san/rows_test: $(CORE) $(HDRS) $(ENGINE) tests/rows_test.c tests/opnames.h | build
	@mkdir -p build/san
	$(CC) $(SAN_CFLAGS) -Icore -Itests -o $@ $(CORE) tests/rows_test.c $(ENGINE) $(LIBS)
build/san/store_sim: $(CORE) $(HDRS) $(ENGINE) firmware/store.c firmware/store.h tests/store_sim.c | build
	@mkdir -p build/san
	$(CC) $(SAN_CFLAGS) -Icore -Ifirmware -o $@ $(CORE) firmware/store.c tests/store_sim.c $(ENGINE) $(LIBS)
sanitize: build/san/load_fuzz build/san/expr_test build/san/app_test build/san/vectors build/san/rows_test build/san/store_sim
	./build/san/load_fuzz 200000 7
	./build/san/load_fuzz walk 50000 7       # (unit 112: the walk under ASan and UBSan; 4 s)
	./build/san/load_fuzz aim 40000 7        # (unit 112, abacus #24799: the aimed damage where it counts, under UBSan; 6 s)
	./build/san/expr_test
	./build/san/rows_test                      # (unit 089)
	./build/san/vectors tests/089-soroban.txt
	./build/san/vectors tests/090-soroban.txt
	./build/san/vectors tests/093-soroban.txt
	./build/san/vectors tests/094-soroban.txt
	./build/san/vectors tests/095-soroban.txt
	./build/san/vectors tests/096-soroban.txt
	./build/san/vectors tests/097-soroban.txt
	./build/san/vectors tests/hmark-abacus.txt
	./build/san/vectors tests/hmark-A-abacus.txt
	./build/san/vectors tests/herf-abacus-v.txt
	./build/san/vectors tests/098-soroban.txt
	./build/san/vectors tests/h098-abacus.txt
	./build/san/vectors tests/099-soroban.txt
	./build/san/vectors tests/100-soroban.txt
	./build/san/vectors tests/h099-abacus.txt
	./build/san/vectors tests/h100-abacus.txt
	./build/san/vectors tests/101-soroban.txt
	./build/san/vectors tests/h101-A-abacus.txt
	./build/san/vectors tests/h101-B-abacus.txt
	./build/san/vectors tests/102-soroban.txt
	./build/san/vectors tests/h102-abacus.txt
	./build/san/vectors tests/103-soroban.txt
	./build/san/vectors tests/h103-abacus.txt
	./build/san/vectors tests/104-soroban.txt
	./build/san/vectors tests/h104-abacus.txt
	./build/san/vectors tests/105-soroban.txt
	./build/san/vectors tests/h105-abacus.txt
	./build/san/vectors tests/106-soroban.txt
	./build/san/vectors tests/h106-abacus.txt
	./build/san/vectors tests/113-soroban.txt   # (unit 113: solver states ended by edits and run keys)
	AB_SAVELOAD=1 AB_STORE=1 ./build/san/vectors tests/113-soroban.txt
	./build/san/vectors tests/114-soroban.txt   # (unit 114: program lines' marks)
	AB_SLICE=1 ./build/san/vectors tests/114-soroban.txt
	./build/san/vectors tests/115-soroban.txt   # (unit 115)
	./build/san/store_sim tests/092-soroban-store.txt   # (unit 092)
	./build/san/app_test
	for f in $(KEYV) work/016-vectors.txt work/017-vectors.txt; do AB_SAVELOAD=1 AB_STORE=1 ./build/san/vectors $$f || exit 1; done

clean:
	rm -rf build
