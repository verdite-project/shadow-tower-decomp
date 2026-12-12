# Shadow Tower

Binary-matching decompilation of Shadow Tower for the PlayStation, North American
release `SLUS-00863`.

Original project contributions are dedicated to the public domain under
[CC0 1.0 Universal](LICENSE), to the extent of the contributors' rights.
This does not grant rights to FromSoftware's game or Sony/Psy-Q material.
No game data is included: supply your own disc image. The Nix environment
downloads Sony's Runtime Library 4.2 and the Psy-Q 4.x tools separately; see
[the toolchain documentation](docs/toolchain.md).

The disc carries seven linked programs and 36 code overlays, 43 images in
all. `PSX.EXE` (the boot file `SLUS_008.63`; the disc also holds an
identical `PSX.EXE`) is a program sequencer: its table names, by index,
`STR.EXE`, `TITLE.EXE`, `OPTXT.EXE`, `ST.EXE`, `END.EXE` and `VS.EXE`. It
runs index 0 (`STR.EXE`) first, then after each program returns it loads
the index that program left in the byte at `0x800103F0`. `STR.EXE` (the
boot movies) hands over to `TITLE.EXE`. `TITLE.EXE` picks `OPTXT.EXE` (the
opening text) for a new game, `ST.EXE` for Continue (also writing 2 to the
mailbox byte `0x800103F1`), `VS.EXE` for versus, and `STR.EXE` again when the
title screen times out. `OPTXT.EXE` hands over to `ST.EXE`, `ST.EXE` to
`END.EXE`, and `END.EXE` and `VS.EXE` back to `TITLE.EXE`. All programs but
`TITLE.EXE` (`0x80012000`) load at `0x80011000`.

| Image | Disc file | Load address | Load size |
| :---- | :-------- | -----------: | --------: |
| `PSX.EXE` | `SLUS_008.63` | `0x80010000` | `0x800` |
| `STR.EXE` | `STR.EXE` | `0x80011000` | `0x22000` |
| `ST.EXE` | `ST.EXE` | `0x80011000` | `0x77800` |
| `TITLE.EXE` | `TITLE.EXE` | `0x80012000` | `0x17000` |
| `OPTXT.EXE` | `OPTXT.EXE` | `0x80011000` | `0xe800` |
| `VS.EXE` | `VS.EXE` | `0x80011000` | `0x52800` |
| `END.EXE` | `END.EXE` | `0x80011000` | `0x1f000` |
| `FDAT_nnn.BIN` (36) | `ST\COM\FDAT.T` entry *nnn* | `0x801EB560` | `0x2800`–`0x4800` |

`ST.EXE` loads one headerless code overlay at a time from `ST\COM\FDAT.T`
(entries 2, 12, ..., 472; the other entries are data) at `0x801EB560`, the
end of its own `.bss`. The overlays share `ST.EXE`'s address space and call
straight into its code, and each starts with an id word and 32 handler
pointers. Overlay `FDAT_nnn.BIN` belongs to area `nnn / 10`: the images
keep their archive-entry names (`--image fdat_012`) and the source folders
add the area's name ([src/maps/README.md](src/maps/README.md)). Entries 2,
322 and 402 are byte-identical. `config/images.toml` records every hash and
layout.

## Getting started

```sh
nix develop
kf extract --disc /path/to/ShadowTower.cue   # checks the disc hash, writes retail/
kf init --retail-dir retail
kf build
kf status
```

`config/images.toml` records the disc, executable, archive and overlay
hashes. `kf extract` refuses any other dump; it copies the programs and
`FDAT.T` and slices the overlays out of it (`kf init` re-derives missing
overlay files from `retail/FDAT.T`).

The tooling and matching workflow come from the King's Field II
(`SLPS-00069`) project, which builds on the King's Field (`SLPS-00017`)
project. The toolchain and link model are Shadow Tower's own: the SN Systems
GCC 2.7.2 compiler (a rebuild), the DOS builds ASPSX 2.79D, DMPSX 3.0,
PSYLINK 2.73D and CPE2X 1.5, and Runtime Library 4.2, which rebuild `PSX.EXE`
byte-identical. See [AGENTS.md](AGENTS.md) for the reconstruction rules.
[The compiler notes](docs/compiler-notes.md) explain how the compiler's passes
decide the code that byte-matching depends on.

## Layout

```
config/          images.toml (hashes, layouts), units.toml (the 219 retail objects in
                 link order), match_baseline.tsv; retail/ holds the curated function,
                 data, identity and relocation inventories
src/             the reconstructed C, by program and subsystem (src/README.md)
  boot/          PSX.EXE, the program sequencer
  frontend/      STR.EXE movie/, TITLE.EXE title/, OPTXT.EXE opening/, END.EXE ending/
  game/          ST.EXE, the game, a folder per subsystem:
                   core/ cd/ gfx/ model/ anim/ world/ area/ collision/ math/
                   creature/ object/ item/ effect/ player/ menu/ ui/ save/
                   sound/ input/
  versus/        VS.EXE, versus mode: core/ cd/ gfx/ model/ anim/ fighter/ effect/
                 menu/ ui/ save/ sound/
  maps/          the FDAT overlays, NNN_<area>/ each, common/ for the code they
                 share (src/maps/README.md)
  units/         the retail objects that hold no code, only storage placement,
                 <image key>/<unit>.c (src/units/README.md)
include/         headers, mirroring src/: kf/lib/ (claims, types), game/<subsystem>/,
                 versus/<subsystem>/, maps/, frontend/ (include/README.md)
vendor/include/  SDK wrappers and declaration shims for Runtime Library 4.2
docs/            toolchain, build, linking, matching and inventory guides
scripts/         kf (the build, analysis and matching CLI) and psxbuild (native SDK
                 chain); tests/ covers both
nix/  tools/  patches/   toolchain derivations, GCC trace hooks, tool patches
retail/  build/  generated or local, gitignored
```

The folder guides: [src/](src/README.md), [src/units/](src/units/README.md)
(the placement units, and why the retail objects keep their own storage),
[src/maps/](src/maps/README.md) (which overlay is which area) and
[include/](include/README.md).

<!-- match-score:start -->
## Match status

_Auto-generated by `kf check` (the final `kf analyze` edge) and `kf bank`; do not hand-edit._

**Overall: 1,934 / 1,934 functions exact (100.00%) &middot; 100.00% exact-code coverage &middot; 100.00% fuzzy.**

| Image | Functions exact | Started | Fuzzy (overall) |
| :---- | --------------: | ------: | --------------: |
| `PSX.EXE` | 1 / 1 (100.00%) | 1 | 100.00% |
| `STR.EXE` | 20 / 20 (100.00%) | 20 | 100.00% |
| `ST.EXE` | 665 / 665 (100.00%) | 665 | 100.00% |
| `TITLE.EXE` | 18 / 18 (100.00%) | 18 | 100.00% |
| `OPTXT.EXE` | 18 / 18 (100.00%) | 18 | 100.00% |
| `VS.EXE` | 254 / 254 (100.00%) | 254 | 100.00% |
| `END.EXE` | 15 / 15 (100.00%) | 15 | 100.00% |
| `FDAT_002.BIN` | 23 / 23 (100.00%) | 23 | 100.00% |
| `FDAT_012.BIN` | 30 / 30 (100.00%) | 30 | 100.00% |
| `FDAT_022.BIN` | 26 / 26 (100.00%) | 26 | 100.00% |
| `FDAT_032.BIN` | 24 / 24 (100.00%) | 24 | 100.00% |
| `FDAT_042.BIN` | 26 / 26 (100.00%) | 26 | 100.00% |
| `FDAT_052.BIN` | 23 / 23 (100.00%) | 23 | 100.00% |
| `FDAT_062.BIN` | 25 / 25 (100.00%) | 25 | 100.00% |
| `FDAT_082.BIN` | 25 / 25 (100.00%) | 25 | 100.00% |
| `FDAT_092.BIN` | 27 / 27 (100.00%) | 27 | 100.00% |
| `FDAT_102.BIN` | 26 / 26 (100.00%) | 26 | 100.00% |
| `FDAT_112.BIN` | 25 / 25 (100.00%) | 25 | 100.00% |
| `FDAT_122.BIN` | 27 / 27 (100.00%) | 27 | 100.00% |
| `FDAT_132.BIN` | 25 / 25 (100.00%) | 25 | 100.00% |
| `FDAT_142.BIN` | 25 / 25 (100.00%) | 25 | 100.00% |
| `FDAT_152.BIN` | 28 / 28 (100.00%) | 28 | 100.00% |
| `FDAT_172.BIN` | 29 / 29 (100.00%) | 29 | 100.00% |
| `FDAT_182.BIN` | 28 / 28 (100.00%) | 28 | 100.00% |
| `FDAT_202.BIN` | 25 / 25 (100.00%) | 25 | 100.00% |
| `FDAT_212.BIN` | 27 / 27 (100.00%) | 27 | 100.00% |
| `FDAT_232.BIN` | 26 / 26 (100.00%) | 26 | 100.00% |
| `FDAT_242.BIN` | 29 / 29 (100.00%) | 29 | 100.00% |
| `FDAT_252.BIN` | 25 / 25 (100.00%) | 25 | 100.00% |
| `FDAT_262.BIN` | 29 / 29 (100.00%) | 29 | 100.00% |
| `FDAT_272.BIN` | 37 / 37 (100.00%) | 37 | 100.00% |
| `FDAT_282.BIN` | 29 / 29 (100.00%) | 29 | 100.00% |
| `FDAT_302.BIN` | 30 / 30 (100.00%) | 30 | 100.00% |
| `FDAT_322.BIN` | 23 / 23 (100.00%) | 23 | 100.00% |
| `FDAT_332.BIN` | 26 / 26 (100.00%) | 26 | 100.00% |
| `FDAT_372.BIN` | 26 / 26 (100.00%) | 26 | 100.00% |
| `FDAT_382.BIN` | 26 / 26 (100.00%) | 26 | 100.00% |
| `FDAT_402.BIN` | 23 / 23 (100.00%) | 23 | 100.00% |
| `FDAT_412.BIN` | 24 / 24 (100.00%) | 24 | 100.00% |
| `FDAT_442.BIN` | 24 / 24 (100.00%) | 24 | 100.00% |
| `FDAT_452.BIN` | 24 / 24 (100.00%) | 24 | 100.00% |
| `FDAT_462.BIN` | 24 / 24 (100.00%) | 24 | 100.00% |
| `FDAT_472.BIN` | 24 / 24 (100.00%) | 24 | 100.00% |
| **Total** | **1,934 / 1,934 (100.00%)** | **1,934** | **100.00%** |

_Exact requires 100%. The denominator excludes identified Sony/Psy-Q library functions._
<!-- match-score:end -->

<!-- executable-score:start -->
## Source-to-EXE status

_Derived from ignored outputs made by the native Psy-Q executable chain. `kf build` rebuilds them; `kf link --compare-only` refreshes only this comparison._

**Overall (7/7 images): 100.00% island-aligned byte similarity &middot; 100.00% nonzero-byte similarity.**

| Image | Same-offset file bytes | Island-aligned load bytes | Nonzero load bytes | Data modules exact |
| :---- | --------------------: | -----------------------: | -----------------: | -----------------: |
| `PSX.EXE` | 100.00% | 100.00% | 100.00% | 1 / 1 |
| `STR.EXE` | 100.00% | 100.00% | 100.00% | 1 / 1 |
| `ST.EXE` | 100.00% | 100.00% | 100.00% | 57 / 57 |
| `TITLE.EXE` | 100.00% | 100.00% | 100.00% | 1 / 1 |
| `OPTXT.EXE` | 100.00% | 100.00% | 100.00% | 2 / 2 |
| `VS.EXE` | 100.00% | 100.00% | 100.00% | 58 / 58 |
| `END.EXE` | 100.00% | 100.00% | 100.00% | 1 / 1 |

The three byte columns show similarity, not differences. Island scores allow moved regions and
small internal edits; unmatched bytes lower the score and no addresses are masked.
They exclude EXE headers and include sector padding. These describe the current source-to-EXE
outputs, but similarity is not exactness, historical tool attribution, or runtime equivalence.
Data modules exact counts complete source data-owner passes / compared owners from `kf verify data`,
including bytes, relocations, BSS layout and retail placement. Separate config-owned SDK contributions
are excluded. These strict object checks are independent of the generated executable scores.
Missing or stale outputs show —. See [the linking guide](docs/executable-linking.md)
for the algorithm, scope and per-image interactive reports.
<!-- executable-score:end -->
