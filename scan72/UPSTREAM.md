# Upstream

Scan 3.1 (2019-07-06), Copyright (C) 2015-2019 Fabien Letouzey, GPL-3.0.
Source: https://github.com/rhalbersma/scan (commit 7aae17e7b7bfc47744601afb1ee7655e18983ce5).

Only the Frisian data files (`eval_frisian`, `book_frisian`) are included; the
prebuilt executables and other variants' data were left out. `scan.ini` is set
to `variant = frisian`. Changes to the sources are tracked in git history.

## Changes to Scan

- `src/eval.cpp` replaced: the pattern evaluation is gone, the engine uses the network in `src/nnet.hpp/.cpp`
  (`data/eval_frisian.net`).  The original evaluation is kept in `tools/legacy/` only for the first round of
  training labels and for comparison matches; it is not part of the engine.
- `src/Makefile`: `nnet.o`, `-mbmi2`.
- `data/eval_frisian` (the old pattern weights) moved to `tools/legacy/data/`.
