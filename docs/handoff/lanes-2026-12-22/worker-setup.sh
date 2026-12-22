#!/bin/bash
# Usage: worker-setup.sh <name>             Creates a built, detached worktree of main's HEAD.
#        worker-setup.sh <name> --refresh   Moves an existing one to main's HEAD between batches. Its edits are
#                                           saved to <output dir>/before-refresh-<time>/ first, then removed.
set -euo pipefail
# One full build at a time across all workers.
if [ -z "${XB_SETUP_LOCKED:-}" ]; then mkdir -p /tmp/xb; XB_SETUP_LOCKED=1 exec /usr/bin/lockf -k /tmp/xb/full-build.lock "$0" "$@"; fi
MAIN=/Users/ahmed/projects/xenoblade; NAME=${1:?batch name}; MODE=${2:-}
WT=$MAIN/.claude/worktrees/$NAME; OUT=/tmp/xb/lanes/$NAME
mkdir -p "$OUT"
if [ "$MODE" = --refresh ]; then
  case "$NAME" in w[0-9]*) ;; *) echo "refresh only handles the reused w<N> worktrees"; exit 1;; esac
  cd "$WT"
  [ "$(git rev-parse --show-toplevel)" = "$WT" ] || { echo "not a worktree: $WT"; exit 1; }
  SAVE=$OUT/before-refresh-$(date +%m%d-%H%M%S); mkdir -p "$SAVE"
  git diff --binary HEAD > "$SAVE/edits.patch"
  git ls-files --others --exclude-standard | { grep -vxE '\.venv|ninja' || true; } > "$SAVE/new-files.txt"
  tar -cf "$SAVE/new-files.tar" -T "$SAVE/new-files.txt"
  while IFS= read -r f; do rm -f -- "$f"; done < "$SAVE/new-files.txt"
  git checkout --quiet --force --detach "$(git -C "$MAIN" rev-parse HEAD)"
else
[ -e "$WT" ] && { echo "exists: $WT"; exit 1; }
git -C "$MAIN" worktree add --detach "$WT" HEAD
cd "$WT"
ln -s "$MAIN/.venv" .venv
[ -e ninja ] || ln -s .venv/bin/ninja ninja
mkdir -p build
# Clone, never symlink: the first build re-downloads tools in place, which breaks a shared copy (macOS kills the rewritten binary).
for d in binutils compilers tools; do cp -cR "$MAIN/build/$d" "build/$d"; done
for r in us eu jp; do mkdir -p "orig/$r"; for p in "$MAIN/orig/$r"/*; do
  [ -e "orig/$r/$(basename "$p")" ] || ln -s "$p" "orig/$r/"; done; done
fi
.venv/bin/python3 tools/coop/run.py configure
.venv/bin/ninja build/us/config.json
.venv/bin/ninja -k 0 all_source progress || echo "note: ninja exited non-zero; check the output above"
.venv/bin/python3 tools/coop/run.py text-order-gate > "$OUT/baseline-order.txt" 2>&1 || true
.venv/bin/python3 tools/coop/run.py link-gate > "$OUT/baseline-link.txt" 2>&1 || true
echo "worktree: $WT"; echo "output:   $OUT"; tail -3 "$OUT"/baseline-*.txt
