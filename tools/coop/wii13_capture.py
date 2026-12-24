#!/usr/bin/env python3
"""Register-allocation capture for MWCC Wii/1.3 (the compiler of the game code).

Compiles a unit with a private copy of the compiler that logs each function's virtual-register code, interference
graph, colouring order and result, and the backend pass that created each register. How to read it:
docs/wii13_capture.md.

  .venv/bin/python3 tools/coop/wii13_capture.py kyoshin/cf/CfCam -o /tmp/xb/traces/cam -f slerp__Q2
  .venv/bin/python3 tools/coop/wii13_capture.py kyoshin/cf/CfCam -o /tmp/xb/traces/cam --force '#12 4 0 40,39'
  .venv/bin/python3 tools/coop/wii13_capture.py --validate kyoshin/cf/CfCam monolib/core/CView

The hook and the patcher are mwcc-tools' wii_detour (Wii/1.1), read from that repository and never changed there. This
file adds what differs in Wii/1.3: the addresses and three object field offsets. The patched compiler is written to
build/detour13/ (gitignored). Never commit it and never build with it.
"""
from __future__ import annotations

import argparse
import collections
import dataclasses
import hashlib
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.coop import probe, variants  # noqa: E402

REPO = probe.REPO
CACHE = REPO / "build" / "detour13"
MWCC_TOOLS = Path(os.environ.get("MWCC_TOOLS", Path.home() / "projects" / "mwcc-tools"))
SHA13 = "1c5b66edecd72688443bbaa81879387a019c8d8821e1f66193987c39e9469dd9"

# Fields of the compiler's object record: 1.3 has four more bytes in front of +0x38.
OBJECT_OFFSETS = ((r"\(obj \+ 0x40\)", "(obj + 0x44)", 2), (r"\(obj \+ 0x48\)", "(obj + 0x4C)", 2),
                  (r"\(obj \+ 0x44\)", "(obj + 0x48)", 1))

# Wii/1.3 address of everything the Wii/1.1 profile names. Found by aligning the two compilers' code with addresses
# masked (98% of the instructions align); each address is the only one that the aligned code uses.
PROFILE13 = dict(
    iat_get_env_strings=0x0071F2AC,
    iat_free_env_strings=0x0071F2B0,
    iat_create_file=0x0071F300,
    iat_write_file=0x0071F2F8,
    iat_set_file_ptr=0x0071F2F4,
    iat_close_handle=0x0071F2C4,
    iat_get_std_handle=0x0071F284,
    orig_outer_driver=0x005B9810,
    outer_driver_call_sites=(0x0046CC5A, 0x004C1F17, 0x004C2119),
    orig_select_colors=0x005B9B10,
    select_colors_call_site=0x005B9942,
    orig_mangle_34=0x0056FA50,
    mangle_34_call_site=0x0056F851,
    orig_mangle_0=0x0056F870,
    mangle_0_call_site=0x0056F861,
    orig_stack_frame=0x005AB2D0,
    stack_frame_call_site=0x0046CD5D,
    orig_schedule_block=0x005BC500,
    schedule_block_call_site=0x005BC4E1,
    orig_inline_can=0x00562C60,
    inline_can_call_site=0x0055ECAA,
    orig_inline_cost=0x00564E40,
    inline_cost_call_site=0x00562F17,
    addr_active_class=0x007994B2,
    addr_class_bounds=0x00775A1C,
    addr_nextvirt=0x0077D568,
    addr_ig_nodes=0x0077814C,
    addr_coalesce_parent=0x0073BA40,
    addr_use_bytes=0x00774AE0,
    addr_vol_table=0x00774578,
    addr_vol_count=0x0077577C,
    addr_claim_table=0x00774820,
    addr_claim_count=0x00775908,
    addr_save_cursor=0x0077D33C,
    addr_snap_use_bytes=0x00733DA8,
    addr_snap_save_cursor=0x00733DC8,
    addr_gpr_subrange=0x0077DADF,
    addr_fr_size=0x0073216A,
    addr_fr_above=0x00732172,
    addr_fr_outgoing=0x00732228,
    addr_fr_linkage=0x0073222C,
    addr_fr_locals=0x00732220,
    addr_locals_list=0x0077D410,
    addr_inline_threshold=0x0072F086,
    addr_block_list=0x00776EDC,
)
PASS_SITES13 = (
    (0x0046C3A0, 0x005A01B0, "stmt"),
    (0x0046CBE0, 0x005B8DE0, "globallyoptimizepcode"),
    (0x0046CC08, 0x005B9350, "peepholemergeblocks"),
    (0x0046CC50, 0x005B9790, "eliminatedeadpcode"),
    (0x0046CEC4, 0x005BC320, "scheduleinstructions"),
    (0x0046CED6, 0x005BD180, "peepholeoptimizeforward"),
    (0x0046CEEA, 0x005B9230, "peepholeoptimizeearly"),
    (0x0046CF00, 0x005C0460, "fn_5C0460"),
    (0x005B8DFA, 0x005B9350, "peepholemergeblocks"),
    (0x005B8E04, 0x005BD180, "peepholeoptimizeforward"),
    (0x005B8E0E, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B8E1D, 0x005B9230, "peepholeoptimizeearly"),
    (0x005B8E44, 0x005B8EA0, "optimizelevel4"),
    (0x005B8E5F, 0x005BD180, "peepholeoptimizeforward"),
    (0x005B8E69, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B8EA8, 0x005BA0B0, "removecommonsubexpressions"),
    (0x005B8EAE, 0x0064BA60, "propagateconstants"),
    (0x005B8EB6, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B8EC8, 0x0064AF80, "propagateaddinstructions"),
    (0x005B8ED0, 0x00649410, "findloopsinflowgraph"),
    (0x005B8ED8, 0x0064E740, "computeusedefchains"),
    (0x005B8EE8, 0x00649160, "analyzeloopsinflowgraph"),
    (0x005B8EF2, 0x0064FED0, "moveloopinvariantcode"),
    (0x005B8EFA, 0x0064E740, "computeusedefchains"),
    (0x005B8F06, 0x00652700, "analyzeForCountableLoops"),
    (0x005B8F0C, 0x00653850, "strengthreduceloops"),
    (0x005B8F1E, 0x006562A0, "optimizeloops"),
    (0x005B8F2F, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B8F37, 0x0064AF80, "propagateaddinstructions"),
    (0x005B8F49, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B8F50, 0x0064BA60, "propagateconstants"),
    (0x005B8F5F, 0x00658FF0, "deletedeadloads?"),
    (0x005B8F71, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B8F79, 0x0064AF80, "propagateaddinstructions"),
    (0x005B8F7F, 0x006564A0, "changearraytoregisters?"),
    (0x005B8F9D, 0x005B9350, "peepholemergeblocks"),
    (0x005B8FA7, 0x005BD180, "peepholeoptimizeforward"),
    (0x005B8FB0, 0x005BA0B0, "removecommonsubexpressions"),
    (0x005B8FCC, 0x00659100, "vectorarraystoregs"),
    (0x005B8FD8, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B8FE2, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B8FEB, 0x00649410, "findloopsinflowgraph"),
    (0x005B9000, 0x0064E740, "computeusedefchains"),
    (0x005B9011, 0x00655690, "fn_655690"),
    (0x005B9027, 0x004704F0, "fn_4704F0"),
    (0x005B9031, 0x004704F0, "fn_4704F0"),
    (0x005B9039, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B904F, 0x0064E740, "computeusedefchains"),
    (0x005B9063, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B9080, 0x0064BA60, "propagateconstants"),
    (0x005B9095, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B90A4, 0x0064AC10, "propagatecopyinstructions"),
    (0x005B90B3, 0x00649160, "analyzeloopsinflowgraph"),
    (0x005B90B9, 0x0064FED0, "moveloopinvariantcode"),
    (0x005B90C1, 0x005BA0B0, "removecommonsubexpressions"),
)


def detour_module(name: str):
    path = MWCC_TOOLS / "wii_detour" / f"{name}.py"
    if not path.is_file():
        raise SystemExit(f"wii13_capture: {path} not found (set MWCC_TOOLS)")
    key = f"wii_detour_{name}"
    if key not in sys.modules:
        spec = importlib.util.spec_from_file_location(key, path)
        mod = importlib.util.module_from_spec(spec)
        sys.modules[key] = mod
        keep, sys.dont_write_bytecode = sys.dont_write_bytecode, True  # no __pycache__ in mwcc-tools
        try:
            spec.loader.exec_module(mod)
        finally:
            sys.dont_write_bytecode = keep
    return sys.modules[key]


def hook_source() -> str:
    text = (MWCC_TOOLS / "wii_detour" / "hook.c").read_text()
    # One pass over all patterns: the new offsets are old offsets of other fields.
    counts = [0] * len(OBJECT_OFFSETS)

    def shift(m: re.Match[str]) -> str:
        i = next(i for i, (pat, _, _) in enumerate(OBJECT_OFFSETS) if re.fullmatch(pat, m.group(0)))
        counts[i] += 1
        return OBJECT_OFFSETS[i][1]

    text = re.sub("|".join(pat for pat, _, _ in OBJECT_OFFSETS), shift, text)
    if counts != [n for _, _, n in OBJECT_OFFSETS]:
        raise SystemExit(f"wii13_capture: hook.c changed, object field uses {counts}: check OBJECT_OFFSETS")
    return text


def detoured_compiler(rebuild: bool = False) -> Path:
    """The patched private copy of the compiler, made on first use and again when hook.c or this file changes."""
    src = REPO / "build" / "compilers" / "Wii" / "1.3" / "mwcceppc.exe"
    dst = CACHE / "Wii" / "1.3" / "mwcceppc.exe"
    text = hook_source()
    key = hashlib.sha256(text.encode() + Path(__file__).read_bytes()
                         + (MWCC_TOOLS / "wii_detour" / "patch_pe.py").read_bytes()).hexdigest()
    stamp = CACHE / "stamp"
    if not rebuild and dst.is_file() and stamp.is_file() and stamp.read_text() == key:
        return dst
    pp = detour_module("patch_pe")
    base = next(p for p in pp.PROFILES.values() if p.name == "Wii/1.1")
    pp.PROFILES[SHA13] = dataclasses.replace(base, name="Wii/1.3", sha256=SHA13, pass_sites=PASS_SITES13, **PROFILE13)
    dst.parent.mkdir(parents=True, exist_ok=True)
    pp.HERE, pp.HOOK_C, pp.HOOK_O = CACHE, CACHE / "hook.c", CACHE / "hook.o"  # keep mwcc-tools untouched
    pp.HOOK_C.write_text(text)
    pp.patch_pe(src, dst, rebuild_hook=True)
    for dll in src.parent.glob("*.dll"):  # the compiler loads its licence DLL from its own directory
        shutil.copy2(dll, dst.parent / dll.name)
    stamp.write_text(key)
    return dst


IMAGE = "mwcc-wii-capture:latest"   # mwcc-tools' sandbox: qemu-i386 and wibo. The patched compiler crashes under the Mac's wibo.


def compile_in_container(argv: list[str], exe: Path, out: Path, root: Path, env: dict[str, str]) -> Path:
    """Run the project's compile command for `argv` in the sandbox, with `exe` as the compiler and `root` as the tree.

    Without sjiswrap, which hangs there: Japanese strings keep their UTF-8 bytes, the code is the same."""
    root = root.resolve()
    out.mkdir(parents=True, exist_ok=True)
    i = next(i for i, a in enumerate(argv) if "mwcceppc" in a)
    args = [a for a in argv[i + 1:] if a not in ("-MMD", "-MD")]
    args[args.index("-o") + 1] = "/out"
    name = f"wii13-{os.getpid()}-{out.parent.name}"
    cmd = ["docker", "run", "--rm", "--pull", "never", "--name", name, "--platform", "linux/arm64", "--network", "none",
           "--read-only", "--cap-drop", "ALL", "--security-opt", "no-new-privileges", "--pids-limit", "64",
           "--memory", "1g", "--cpus", "1", "-w", "/workspace", "-v", f"{exe.resolve().parent}:/comp:ro",
           "-v", f"{root}:/workspace:ro", "-v", f"{out.resolve()}:/out:rw"]
    for k, v in env.items():
        cmd += ["-e", f"{k}={v}"]
    cmd += [IMAGE, "qemu-i386", "/usr/local/bin/wibo", "/comp/mwcceppc.exe", *args]
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, errors="replace", timeout=300)
    except subprocess.TimeoutExpired:
        subprocess.run(["docker", "kill", name], capture_output=True)
        raise
    if p.returncode:
        raise SystemExit(f"wii13_capture: compile failed ({p.returncode})\n{(p.stdout + p.stderr).strip()[-1500:]}")
    return out / (Path(args[args.index("-c") + 1]).stem + ".o")


def normalized(raw: str) -> str:
    """The raw trace in the form mwcc-tools reads. Register pools, node flags and opcodes are as in Wii/1.1."""
    cap = detour_module("capture")
    return cap.resolve_wii_pcode(cap.normalize_select_masks(cap.backfill_mangled_names(raw)))


def capture(unit: str, prefix: Path, force: str | None = None, schedule: bool = False, cwd: Path = REPO,
            raw: bool = False) -> Path:
    """Write PREFIX.trace/.o/.source/.manifest.json, the saved-trace form mwcc-tools' trace.load opens."""
    u = probe._resolve_unit(unit)
    argv = probe._compile_command(u["base_path"])
    exe = detoured_compiler()
    if not any("Wii/1.3/mwcceppc" in a for a in argv):
        raise SystemExit(f"wii13_capture: {unit} is not built with Wii/1.3")
    prefix = prefix.resolve()
    prefix.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="wii13_", dir="/tmp") as td:
        log = Path(td).resolve() / "o" / "raw.trace"
        env = {"MWCC_ORACLE_TRACE_FILE": "/out/raw.trace"}
        if force:
            env["MWCC_ORACLE_FORCE_ORDER"] = force
        if schedule:
            env["MWCC_ORACLE_SCHEDULE"] = "1"
        obj = compile_in_container(argv, exe, log.parent, cwd, env)
        if not log.is_file():
            raise SystemExit("wii13_capture: the hook wrote no trace")
        text = log.read_text(errors="replace")
        text = text if raw else normalized(text)

        def sibling(ext: str) -> Path:
            return prefix.parent / (prefix.name + ext)

        sibling(".trace").write_text(text)
        shutil.copy2(obj, sibling(".o"))
        src = Path(argv[argv.index("-c") + 1])
        source = (cwd / src).read_text(errors="replace")
        sibling(".source").write_text(source)
        meta = {"version": "Wii_1_0RC1", "compiler": "Wii/1.3", "source": str((cwd / src).resolve()),
                "object_sha256": hashlib.sha256(obj.read_bytes()).hexdigest(),
                "source_sha256": hashlib.sha256(source.encode()).hexdigest()}
        asm = sorted(REPO.glob(f"build/*/asm/{src.with_suffix('').as_posix().removeprefix('src/')}.s"))
        if asm:
            meta["target_asm"] = str(asm[0].resolve())
        sibling(".manifest.json").write_text(json.dumps(
            {"format_version": 1, "compilation": meta,
             "trace_sha256": hashlib.sha256(text.encode()).hexdigest()}, indent=1))
    return sibling(".trace")


# --- reading a trace ---------------------------------------------------------------------------------------------

CLASS = {"GPR": 4, "FPR": 3}


@dataclasses.dataclass
class Insn:
    p: str
    op: int
    name: str
    line: int
    regs: list[tuple[int, int, int]]   # (class, effect: 1 use, 2 def, 3 both; register number)
    numbers: tuple[int, ...] = ()      # immediate operands


@dataclasses.dataclass
class Round:
    cls: int
    nodes: dict[int, dict]      # vreg -> deg, flags, cost, n (neighbours), obj name
    order: list[int]            # vregs as select colours them
    coalesced: dict[int, int]   # vreg -> vreg it was merged into
    volatile: list[int]         # registers select may take without saving them, in the order it tries them
    cursor: int = 0             # saved registers already taken when the class starts (the frame pointer)
    color: dict[int, int] = dataclasses.field(default_factory=dict)
    ok: int = 0


@dataclasses.dataclass
class Function:
    link: str
    seq: int
    before: list[Insn]
    after: list[Insn]
    passes: list[tuple[str, int, list[int]]]   # (step, line, first register number of each class it may create)
    rounds: list[Round]
    frame: list[str]

    def created_by(self, cls: int, vreg: int) -> str:
        """The backend step that numbered `vreg`."""
        found = "before the first statement (parameters and named locals)"
        for (name, line, counters), nxt in zip(self.passes, self.passes[1:]):
            if counters[cls] <= vreg < nxt[2][cls]:
                return f"statement at line {line}" if name == "stmt" else name
        return found


def _insn(line: str, names: dict[int, str]) -> Insn:
    head, _, ops = line.partition(" ops=")
    f = dict(t.split("=", 1) for t in head.split()[1:])
    regs = []
    numbers = []
    for op in ops.split():
        b = bytes.fromhex(op)
        if b[0] == 2:
            numbers.append(int.from_bytes(b[2:6], "little", signed=True))
        if b[0] == 0:  # register operand: class, effect, number
            regs.append((b[1], int.from_bytes(b[2:4], "little"), int.from_bytes(b[4:6], "little", signed=True)))
    return Insn(f["p"], int(f["op"]), names.get(int(f["op"]), f["op"]), int(f.get("line", 0)), regs, tuple(numbers))


def read_functions(trace: Path) -> list[Function]:
    out: list[Function] = []
    names: dict[int, str] = {}
    passes: list = []
    fn: Function | None = None
    into: list[Insn] | None = None
    base = 0
    for line in trace.read_text(errors="replace").splitlines():
        tag, _, rest = line.partition(" ")
        if tag == "pc.opcode":
            f = dict(t.split("=", 1) for t in rest.split())
            names[int(f["op"])] = f["name"]
        elif tag == "ra.pass":
            f = dict(t.split("=", 1) for t in rest.split())
            passes.append((f["name"], int(f.get("line", 0)), [int(x) for x in f["v"].split(",")]))
        elif tag == "ra.before":
            f = dict(t.split("=", 1) for t in rest.split())
            fn = Function(f["link"], int(f["seq"]), [], [], passes, [], [])
            passes, into = [], fn.before
            out.append(fn)
        elif tag == "ra.after":
            into = fn.after if fn else None
        elif tag == "ra.end":
            into = None
        elif tag == "ra.i" and into is not None:
            into.append(_insn(line, names))
        elif tag == "fr.local" and fn:
            fn.frame.append(rest)
        elif tag == "ra.graph" and fn:
            f = dict(t.split("=", 1) for t in rest.split())
            fn.rounds.append(Round(int(f["cls"]), {}, [], {}, []))
        elif tag == "mw.pool" and fn:
            f = dict(t.split("=", 1) for t in rest.split() if "=" in t)
            r = fn.rounds[-1]
            r.cursor = int(f.get("cursor", 0))
            r.volatile = [int(x) for x in f.get("vol", "").split(",") if x]
            r.coalesced = {int(a): int(b) for a, b in (x.split(":") for x in f.get("coal", "").split(",") if x)}
        elif tag == "ra.node" and fn:
            f = dict(t.split("=", 1) for t in rest.split() if "=" in t)
            r = fn.rounds[-1]
            v = int(f["v"])
            base = int(f["p"], 16) - v * 0x20
            r.nodes[v] = {"deg": int(f["deg"]), "flags": int(f["flags"], 16), "cost": int(f["cost"]),
                          "name": f.get("oname", ""), "n": [int(x) for x in f["n"].split(",") if x],
                          "color": int(f["color"])}
        elif tag == "ra.order" and fn:
            fn.rounds[-1].order = [(int(x.split(":")[0], 16) - base) // 0x20
                                   for x in rest.split("v=")[1].split(",") if x]
        elif tag == "ra.select" and fn:
            r = fn.rounds[-1]
            r.ok = int(re.search(r" ok=(-?\d+)", line).group(1))
            for x in rest.split("v=")[1].split(","):
                if x:
                    p, color, _ = x.split(":")
                    r.color[(int(p, 16) - base) // 0x20] = int(color)
    return out


# --- validation --------------------------------------------------------------------------------------------------

SAVED_TOP = {4: 31, 3: 31, 1: 4}
REG_NAME = {4: "r", 3: "f"}


def select_model(r: Round) -> dict[int, int]:
    """Select's colours computed from the captured graph, pool and order: the lowest register of the pool that no
    neighbour holds. The pool is the volatile registers; when it has none left, the next saved register joins, r31 first."""
    color: dict[int, int] = {}
    pool = sorted(r.volatile)
    claim = SAVED_TOP[r.cls] - r.cursor
    for v in r.order:
        held = {n if n < 32 else color.get(n) for n in r.nodes[v]["n"]}
        got = next((c for c in pool if c not in held), None)
        if got is None:
            got = claim
            pool = sorted(pool + [claim])
            claim -= 1
        color[v] = got
    return color


def final_color(r: Round, v: int) -> int | None:
    seen = set()
    while v >= 32 and v in r.coalesced and v not in seen:
        seen.add(v)
        v = r.coalesced[v]
    return v if v < 32 else r.color.get(v)


def object_registers(obj: Path) -> dict[str, list[tuple[str, tuple[str, ...]]]]:
    """{function: [(mnemonic, GPR/FPR operands)]} of an object, by objdump."""
    p = subprocess.run([str(REPO / "build/binutils/powerpc-eabi-objdump"), "-Mbroadway", "-d", "--no-show-raw-insn",
                        str(obj)], capture_output=True, text=True, check=True)
    out: dict[str, list] = {}
    cur: list = []
    for line in p.stdout.splitlines():
        m = re.match(r"^[0-9a-f]+ <(.*)>:$", line)
        if m:
            cur = out.setdefault(m[1], [])
            continue
        m = re.match(r"^\s+[0-9a-f]+:\s+(\S+)\s*(.*)$", line)
        if m:
            ops = re.sub(r"<.*?>", "", m[2])
            cur.append((m[1], tuple(re.findall(r"\b[rf]\d+\b", ops))))
    return out


_BASED = frozenset("lbz lhz lha lwz lfs lfd stb sth stw stfs stfd".split())   # rD,d(rA): rA 0 is no register


def check_function(f: Function, obj: list[tuple[str, tuple[str, ...]]]) -> dict:
    """Three links from the capture to the object; see docs/wii13_capture.md."""
    res = {"nodes": 0, "model_wrong": 0, "operands": 0, "operands_wrong": 0}
    last: dict[int, Round] = {}
    for r in f.rounds:
        last[r.cls] = r
        if r.cls in (3, 4) and r.ok:
            model = select_model(r)
            res["nodes"] += len(model)
            res["model_wrong"] += sum(model[v] != r.color.get(v) for v in model)
    res["spilled"] = any(not r.ok for r in f.rounds)
    # virtual code + colours == the compiler's own code after colouring, instruction by instruction. Not after a
    # spill: the second round colours other registers than the code before the first.
    after = {i.p: i for i in f.after}
    for i in f.before:
        j = after.get(i.p)
        if res["spilled"] or j is None or j.op != i.op or len(j.regs) != len(i.regs):
            continue
        for (c, _, v), (_, _, w) in zip(i.regs, j.regs):
            if c in (3, 4) and v >= 32 and c in last:
                res["operands"] += 1
                res["operands_wrong"] += final_color(last[c], v) != w
    # the registers in the compiler's code after colouring == those in the object, as a bag of operand lists: the
    # last scheduling and peephole steps come later. The base register of small data
    # (r2, r13, or 0 in the captured code) is left out, the object has 0 there before linking.
    def bag(lists) -> collections.Counter:
        return collections.Counter(t for t in (tuple(x for x in t if x not in ("r2", "r13")) for t in lists) if t)

    mine = bag(tuple(f"{REG_NAME[c]}{v}" for c, _, v in i.regs if c in REG_NAME
                     and not (v == 0 and c == 4 and len(i.regs) > 1 and i.name in _BASED and (c, _, v) == i.regs[1]))
               for i in f.after if i.name not in ("bl", "bctrl", "bclrl", "blrl"))
    lost = mine - bag(regs for _, regs in obj)
    res["object"], res["object_same"] = sum(mine.values()), sum(mine.values()) - sum(lost.values())
    return res


def validate(units: list[str], keep: Path | None = None) -> int:
    """For each unit: byte parity with the stock compiler, then the three links for every function that matches retail."""
    bad = 0
    total = {"functions": 0, "object_exact": 0, "nodes": 0, "model_wrong": 0, "operands": 0, "operands_wrong": 0, "object": 0,
             "object_same": 0}
    for unit in units:
        with tempfile.TemporaryDirectory(prefix="wii13_", dir="/tmp") as td:
            prefix = (keep or Path(td)) / Path(unit).name
            trace = capture(unit, prefix)
            u = probe._resolve_unit(unit)
            obj = prefix.parent / (prefix.name + ".o")
            stock = compile_in_container(probe._compile_command(u["base_path"]),
                                         REPO / "build/compilers/Wii/1.3/mwcceppc.exe", Path(td) / "stock", REPO, {})
            parity = stock.read_bytes() == obj.read_bytes()
            retail = {x.name: x for x in variants.list_code_functions(REPO / u["target_path"])}
            ours = {x.name: x for x in variants.list_code_functions(obj)}
            matched = {n for n, x in retail.items() if n in ours and variants.distance(x, ours[n]) == 0}
            regs = object_registers(obj)
            rows = 0
            for f in read_functions(trace):
                if f.link not in matched or f.link not in regs or not any(r.cls in (3, 4) for r in f.rounds):
                    continue
                res = check_function(f, regs[f.link])
                rows += 1
                total["object_exact"] += res["object"] == res["object_same"]
                for k in total:
                    if k in res:
                        total[k] += res[k]
                if res["model_wrong"] or res["operands_wrong"]:
                    bad += 1
                    print(f"  {f.link}: {res}")
            total["functions"] += rows
            bad += not parity
            print(f"{unit}: parity {'EXACT' if parity else 'DIFFERENT'}, {rows} matched functions checked", flush=True)
    print(total)
    return 1 if bad else 0


def listing(f: Function) -> str:
    """The function's code before colouring: line, opcode, and per operand register[colour name] ('=' defines it)."""
    prefix = {4: "r", 3: "f", 1: "cr"}
    last = {r.cls: r for r in f.rounds}
    lines = [f"== {f.link}"]
    for k, insn in enumerate(f.before):
        operands = []
        for cls, effect, reg in insn.regs:
            if cls not in prefix or (insn.name == "bl" and effect == 2):
                continue
            text = ("=" if effect & 2 else "") + f"{prefix[cls]}{reg}"
            if reg >= 32 and cls in last:
                name = last[cls].nodes.get(reg, {}).get("name", "")
                text += f"[{prefix[cls]}{final_color(last[cls], reg)}{' ' + name if name else ''}]"
            operands.append(text)
        lines.append(f"{k:4} {insn.line:5} {insn.name:7} {' '.join(operands)}")
    return "\n".join(lines)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("unit", nargs="+")
    ap.add_argument("-o", "--out", type=Path, help="write OUT.trace, .o, .source and .manifest.json")
    ap.add_argument("--root", type=Path, default=REPO, help="tree to compile (an overlay without links out of it)")
    ap.add_argument("--schedule", action="store_true", help="also log the scheduler (sc.* records)")
    ap.add_argument("--force", help="colour in this order: 'NAME-or-#SEQ CLASS ROUND v,v,...' (class 4 GPR, 3 FPR)")
    ap.add_argument("-f", "--function", help="print the code before colouring of the functions containing this text")
    ap.add_argument("--validate", action="store_true", help="check the capture itself on the units' matched functions")
    a = ap.parse_args()
    if a.validate:
        return validate(a.unit)
    if len(a.unit) != 1 or not a.out:
        ap.error("one UNIT and -o OUT, or --validate UNIT...")
    trace = capture(a.unit[0], a.out, force=a.force, schedule=a.schedule, cwd=a.root)
    print(trace)
    if a.function:
        found = [f for f in read_functions(trace) if a.function in f.link]
        if not found:
            raise SystemExit(f"wii13_capture: no function contains {a.function!r}")
        for f in found:
            print(listing(f))
    return 0


if __name__ == "__main__":
    sys.exit(main())
