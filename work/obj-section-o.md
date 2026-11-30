# obj_section.py reads .o members

**From:** the Casimir 1.13.0 repin's record (work/repin-v1-13-0.md, "A gap in D68's report"); offered in #19025, GO
in abacus #19027 with one addition (the older pair). **Status:** built at b2840c5; results below. VER unchanged; no
firmware code touched.

## The gap

- **What D68 missed:** at 0eb2f7d -> 1807d79 the stand-in's libbid.a read +20 in D68's library table, yet D68's list
  of loaded sections that moved outside the changed sources said "none".
- **The cause:** scripts/obj_section.py's map reader takes an object from a continuation line only when its name ends
  `.obj`.
  - The linker wraps long names onto that line. ESP-IDF's components are `.obj`, while a library built apart, such as
    libbid's members, is `.o`. So none of libbid's sections was read.
- **A second half, found on reading the code:** widening the match alone would list libbid's rows as "object not in
  the build tree".
  - find() returns None for any absolute path, and libbid's members are named by the container's path,
    `/project/build/intel-esp32s3/libbid.a(bid128_add.o)`.
  - The oracle I'd offered asked for a real verdict. So the member is now read from that archive in the worktree.

## What changed (scripts/obj_section.py only)

- **The continuation-line match** is `\S+\.o(?:bj)?\)?`: `.obj` or `.o`.
- **ar_member():** reads an ar archive's member by name, GNU long names included. It returns None when the member is
  absent or not unique, as find()'s glob does.
- **from_project():** for an archive member under `/project/`, it looks for the archive in the nearest directory above
  the build that holds it. That is the worktree resources.py mounts at /project.
  - A toolchain path (anything not under /project) still reads "object not in the build tree".
- **find() returns the object's bytes,** and verdict() reads them through sections_of(). The CLI's `OBJ SECTION...`
  form is unchanged.
- **Unchanged:** resources.py, and the targets rule (only `.obj` names are a commit's sources).

## Results

**1. The three D68 runs** (`scripts/resources.py static`, through my shim; the outside lists shown whole):

| run | stand-in | Rev A |
|---|---|---|
| d68-new.txt, 0eb2f7d -> 1807d79, b2840c5's script | `.literal.__bid128_add` 84 -> 88 (+4) and `.literal.__bid128_quiet_less` 0 -> 16 (+16), each "object identical" | `.text.eqn_step` 1,414 -> 1,418 (+4), "object identical" |
| d68-inverse.txt, the same pair, only the regex put back to `.obj` (inverse-regex.txt) | none | `.text.eqn_step` +4, "object identical" |
| d68-old-pair.txt, 1b7b706 -> 8dc08cf, b2840c5's script | state.c's `.literal.ab_state_load` -8 and `.literal.parse` +8, each "object identical" | none |

- **The new pair** gives the two rows predicted in #19025, with Rev A unchanged.
- **The inverse** restores "none", so the regex is what adds them. The file was restored with git checkout after the
  run (`git status` clean).
- **The old pair's lists are exactly the 1.12.0 record's** (work/repin-v1-12-0.md: the stand-in's state.c ±8, none on
  Rev A). So the wider match added no row there, where nothing outside the sources moved.
- Every table row is as before: flash +656 on both boards for the new pair, +112 for the old.
- **The containers peaked at 648.5 MiB** (14 samples, soroban-repin-* through my shim, 4 GiB cap, --rm;
  container-peak.txt). None was left. The builds were mostly cached.

**2. What the wider match reads** (controls.py, controls.txt, on 1807d79's maps): it adds 430 keys to the stand-in's
read and 409 to Rev A's.
- 418 and 397 are libbid's; 12 on each board are toolchain objects.
- It changes none of the keys the old match read.
- So a toolchain object now joins the list only if its size moves, and its verdict is "not in the build tree".

**3. The verdict's controls** (controls.txt):
- **The reader against `ar t`:** all 246 of libbid's members read back as ELF, 68 of them with long names, none
  duplicated.
- **A planted fault:** one byte of `.literal.__bid128_add` flipped in a copy of 1807d79's libbid.a, in a fake tree,
  reads **"object changed"**. The same member's untouched `.text.__bid128_add` reads "object identical".
- **A toolchain path** (`/opt/esp/.../crt1.o`) reads "object not in the build tree".

**4. casim-size.py** (work/repin-v190-evidence/; casim-size-check.txt) has the same `.obj`-only match.
- With the match widened, its casim.c.obj totals are unchanged: +627 on the stand-in and +635 on Rev A at
  0eb2f7d -> 1807d79.
- Its listing of every moved section would gain the same two libbid lines on the stand-in.
- It's a frozen evidence script whose job is the casim total, so it is left as kept.

## For abacus

- **The commit:** b2840c5. The three D68 outputs are in work/obj-section-o-evidence/.
- **The second half (the archive read)** wasn't in #19025's one-line scope. It's what the offered oracle's "object
  identical" needed, and it's named above.

## After review: the walk's ceiling (abacus #19029)

- **Accepted with one hole to close first:** from_project() walked up from the build directory with no ceiling.
  - A worktree under build/res/<sha>/ sits inside the repo, so a worktree with no libbid.a sent the walk on to the
    repo root's own build/intel-esp32s3/libbid.a.
  - Both sides could then read one file, and "object identical" would compare nothing.
- **The fix:** the walk stops at the worktree's root, the first directory holding `.git` (a file in a worktree).
- **The control** (ceiling-control.py, ceiling-control.txt): a copy holds a repo root (`.git`, its libbid.a) with two
  worktrees inside it (each `.git` file copied). 0eb2f7d's libbid.a is kept and 1807d79's deleted.

  | | b2840c5 | the fix |
  |---|---|---|
  | 1807d79 (deleted) against itself | object identical | object not in the build tree |
  | 0eb2f7d against 1807d79 | object identical | object not in the build tree |
  | 0eb2f7d (present) against itself | object identical | object identical |

  b2840c5 read the root's copy for the deleted side. The fix reads nothing past the worktree.
- **Rechecked on the fix** (ceiling-recheck.txt):
  - the real builds give the same rows: libbid's two pools on the stand-in, each "object identical", and eqn_step +4
    on Rev A;
  - the planted byte still reads "object changed", and a toolchain path "not in the build tree".

**Accepted** (abacus #19029, on b2840c5 and d8a60ce, with the ceiling to close first; the ceiling at cdc1739 acked in #19031).
