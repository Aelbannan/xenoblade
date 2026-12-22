# Lander: integrate lanes 1–3

You are the only agent that edits, lands, commits and pushes in `/Users/ahmed/projects/xenoblade`. Follow `CLAUDE.md` and
`docs/land_gate.md`. The lane agents work in their own worktrees and leave patches in `/tmp/xb/lanes/{lane1-link,lane2-pool,lane3-last}/`:

- `NNN-<unit>.patch`: source changes, in landing order.
- `config-latest.patch`: cumulative `configure.py` / `symbols.txt` / `splits.txt` edits.
- `NOTES.md`: results, evidence, renames, and `HEADER-REQUEST`s.

1. **Start from a settled tree.** `land check` judges every unledgered file, so land or hand back existing edits first. Don't revert
   another session's work.
2. **Check the link baseline.** A fresh build of `51d11985f` reported 34 new missing link symbols (mostly CriWare `sTrace*`). Find out whether that is a real
   regression before promoting units.
3. **Land the flips in `ready-flips.patch` first,** once lane 1 has re-verified them.
4. **Then take one numbered patch at a time:** read it for source-shape hacks, `git apply --check`, apply, merge that unit's config edits by hand, run
   renames through `rename_syms.py`, then `land check`. If it regresses or no longer applies, send it back to the lane with the output.
5. **Shared headers are yours.** Make `HEADER-REQUEST` changes yourself, then tell the lanes to refresh their worktrees.
6. **Checkpoint when a unit or batch is done.** Report linked units and linked bytes.
