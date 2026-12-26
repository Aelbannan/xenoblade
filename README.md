<div align="center">

# Xenoblade Chronicles (Wii)

**Byte-matching C/C++ decompilation of *Xenoblade Chronicles* (`main.dol`) for the Nintendo Wii**

[![Build Status](https://github.com/Aelbannan/xenoblade/actions/workflows/build.yml/badge.svg)](https://github.com/Aelbannan/xenoblade/actions/workflows/build.yml)
[![Registry](https://github.com/Aelbannan/xenoblade/actions/workflows/registry.yml/badge.svg)](https://github.com/Aelbannan/xenoblade/actions/workflows/registry.yml)
[![Code Smells](https://github.com/Aelbannan/xenoblade/actions/workflows/code-smells.yml/badge.svg)](https://github.com/Aelbannan/xenoblade/actions/workflows/code-smells.yml)
[![Upstream](https://img.shields.io/badge/fork%20of-xbret%2Fxenoblade-blue)](https://github.com/xbret/xenoblade)
[![Platform](https://img.shields.io/badge/platform-Nintendo%20Wii-00a4e4)](https://en.wikipedia.org/wiki/Wii)

<p>
  <a href="#project-status">Status</a> ·
  <a href="#supported-versions">Versions</a> ·
  <a href="#codebase-overview">Codebase</a> ·
  <a href="#building">Building</a> ·
  <a href="#diffing--tooling">Tooling</a> ·
  <a href="#documentation">Docs</a>
</p>

<img src="assets/progress-map.svg" alt="Xenoblade Chronicles (Wii) decompilation progress map" width="100%">

</div>

> [!IMPORTANT]
> This repository does **not** contain any copyrighted game assets, retail binaries, or assembly. A legally obtained copy of *Xenoblade Chronicles* is required to extract `main.dol` and RELs for building and verification.
>
> This is a downstream fork of [xbret/xenoblade](https://github.com/xbret/xenoblade). Do **not** submit LLM-assisted changes upstream.

---

## Overview

This project reconstructs *Xenoblade Chronicles* (Wii) as clean, high-level C/C++ that compiles with the original **Metrowerks CodeWarrior (MWCC)** PowerPC toolchain into object files matching the retail binary instruction-for-instruction.

Every function in the US `main.dol` is tracked in [`tools/coop/targets.json`](tools/coop/targets.json) and verified against the retail executable via [decomp-toolkit (`dtk`)](https://github.com/encounter/decomp-toolkit) and [objdiff](https://github.com/encounter/objdiff).

---

## Project status

<!-- BEGIN GENERATED COOP STATUS -->

Region: `us` · acceptance bar: `EQUIVALENT_MATCH` or `FULL_MATCH` (policy `equivalent`)

| Metric | Count |
|---|---|
| Targets (registry) | 19322 |
| Buildable | 19322 |
| Accepted | 19322 (`FULL_MATCH` 19322 · `EQUIVALENT_MATCH` 0) |
| Accepted bytes | 4940856 / 4940856 (100.0%) of catalogued function bytes |
| — `FULL_MATCH` bytes | 4940856 (100.0%) |
| — `EQUIVALENT_MATCH` bytes | 0 (0.0%) |
| Active (in progress) | 0 |
| Code-only units (`MatchingCodeOnly`: code linked, data owned elsewhere; not counted as data) | 2 (`snd_Task`, `CLib`) |

<!-- END GENERATED COOP STATUS -->

The graphic and status table above are generated directly from [`tools/coop/targets.json`](tools/coop/targets.json):

```sh
.venv/bin/python3 tools/coop/progress_map.py           # regenerate assets/progress-map.svg
.venv/bin/python3 tools/coop/readme_status.py --write  # refresh the table above
.venv/bin/python3 tools/coop/registry_check.py         # verify registry + README freshness
```

To keep them refreshed automatically on commit, install the repo hook once:

```sh
bash .githooks/install.sh
```

---

## Supported versions

| Region | Game ID | `main.dol` SHA-1 | Notes |
|:------:|:-------:|------------------|-------|
| **US** | `SX4E01` | `214b15173fa3bad23a067476d58d3933ad7037b7` | Default target for runner & registry |
| **EU** | `SX4P01` | `10d34dbf901e5d6547718176303a6073ee80dda2` | Pass `--version eu` |
| **JP** | `SX4J01` | `a564033aee46988743d8f5e6fdc50a8c65791160` | Pass `--version jp` |

---

## Codebase overview

| Directory | Subsystem | Role |
|-----------|-----------|------|
| [`src/kyoshin/`](src/kyoshin/) | `kyoshin` | Core game logic — battle, fields, menus, quests, camera, AI, events |
| [`libs/monolib/`](libs/monolib/) | `monolib` | Monolith Soft engine — scene graph, views, tasks, math, resource management |
| [`libs/RVL_SDK/`](libs/RVL_SDK/) | `RVL_SDK` | Nintendo Wii Revolution SDK (GX, OS, DVD, AX, WPAD, KPAD, NAND, etc.) |
| [`libs/nw4r/`](libs/nw4r/) | `nw4r` | NintendoWare for Revolution (`g3d`, `lyt`, `snd`, `ut`, `math`, `db`) |
| [`libs/CriWare/`](libs/CriWare/) | `CriWare` | CRI Middleware (ADX/ADXF audio and filesystem streaming) |
| [`libs/PowerPC_EABI_Support/`](libs/PowerPC_EABI_Support/) | `PowerPC_EABI_Support` | Metrowerks MSL C/C++ runtime and PowerPC EABI helpers |
| [`libs/NdevExi2A/`](libs/NdevExi2A/) | `NdevExi2A` | Wii devkit EXI2A communication library |

Game code (`kyoshin`, `monolib`) compiles with **MWCC Wii/1.3**; per-unit compiler pins live in [`configure.py`](configure.py).

---

## Building

All repository scripts expect the project virtual environment (`.venv/bin/python3`).

### 1. Dependencies

<details open>
<summary><strong>macOS</strong></summary>

```sh
brew install ninja
brew install --cask --no-quarantine gcenx/wine/wine-crossover
# After macOS upgrades, if Wine is quarantined:
# sudo xattr -rd com.apple.quarantine '/Applications/Wine Crossover.app'
```

</details>

<details>
<summary><strong>Linux</strong></summary>

Install `ninja` from your package manager. On `x86`/`x86_64`, [wibo](https://github.com/decompals/wibo) is downloaded automatically; other architectures require `wine`.

</details>

<details>
<summary><strong>Windows</strong></summary>

Install native [Python](https://www.python.org/downloads/) and [ninja](https://github.com/ninja-build/ninja/releases) on `%PATH%`. Native tooling is recommended over WSL so `objdiff` receives file-watch notifications.

</details>

### 2. Extract the retail binary

Using [Dolphin Emulator](https://dolphin-emu.org/), extract your game disc to `orig/<region>` (for example, `orig/us`). Only these files are needed:

- `orig/<region>/sys/main.dol`
- `orig/<region>/files/rels/*.rel`

### 3. Configure and build

```sh
.venv/bin/python3 configure.py --version us --map
ninja
```

Or using the project runner:

```sh
cp tools/coop/coop.example.json coop.json
.venv/bin/python3 tools/coop/run.py baseline
```

---

## Diffing & tooling

### Visual diffing (`objdiff`)

After the first build, `objdiff.json` is generated in the repository root. Open the repo in [objdiff](https://github.com/encounter/objdiff) and select any unit to inspect assembly, data, and relocations with automatic rebuilds on save.

### CLI tools

| Tool | Purpose | Example |
|------|---------|---------|
| `hexdiff.py` | Fast (~1s) per-unit / per-function build + diff | `.venv/bin/python3 tools/coop/hexdiff.py <unit> --symbol <sym>` |
| `run.py` | Target registry, cycling, size budgets, symbol recovery | `.venv/bin/python3 tools/coop/run.py status` |
| `variants.py` | Out-of-tree compilation & ranking of candidate spellings | `.venv/bin/python3 tools/coop/variants.py <unit> <spec> -s <sym>` |
| `wii13_capture.py` | MWCC Wii/1.3 register-allocator trace (Docker) | `.venv/bin/python3 tools/coop/wii13_capture.py <unit> -o <out> -f <sym>` |
| `wii_iro_dump.py` | MWCC frontend IR optimizer pass & CSE dump | `.venv/bin/python3 tools/coop/wii_iro_dump.py <unit> -f <sym> --cse` |
| `reloc_map.py` | Relocation drift diagnosis across units | `.venv/bin/python3 tools/coop/reloc_map.py diff <unit> --symbol <sym> --no-build` |
| `mwcc_kb.py` | Searchable MWCC compiler pattern knowledge base | `.venv/bin/python3 tools/mwcc_kb.py search "<terms>"` |

---

## Documentation

| Document | Description |
|----------|-------------|
| [`AGENTS.md`](AGENTS.md) | Agent entry point, tool rules, and checkpoint policy |
| [`.agents/skills/xenoblade-decomp/SKILL.md`](.agents/skills/xenoblade-decomp/SKILL.md) | Full decompilation workflow and acceptance protocol |
| [`PLAN.md`](PLAN.md) | Architecture invariants, legal boundaries, and matching policy (§17) |
| [`docs/MWCC_CASES.md`](docs/MWCC_CASES.md) | Documented MWCC compiler quirks and matching recipes |
| [`docs/MWCC_PATTERNS.md`](docs/MWCC_PATTERNS.md) | Compiler pattern reference and IR dump guide |
| [`docs/coding_style_guidelines.md`](docs/coding_style_guidelines.md) | C/C++ style conventions |
| [`tools/coop/targets.json`](tools/coop/targets.json) | Canonical function registry |

---

<details>
<summary><strong>PPC equivalence verifier metadata (auto-synced)</strong></summary>

<!-- BEGIN GENERATED PPC_EQUIVALENCE_VERSION -->

- Architecture model: `broadway-ppc32-be-v51`
- Result format: `24`
- Certificate format: `20`

<!-- END GENERATED PPC_EQUIVALENCE_VERSION -->

<!-- BEGIN GENERATED PROOF_STATUS_TABLE -->

| Status | Value |
|---|---|
| `EQUIVALENT` | `equivalent` |
| `NOT_EQUIVALENT` | `not_equivalent` |
| `INCONCLUSIVE_TIMEOUT` | `inconclusive_timeout` |
| `INCONCLUSIVE_UNKNOWN` | `inconclusive_unknown` |
| `INCONCLUSIVE_UNSUPPORTED` | `inconclusive_unsupported` |
| `INCONCLUSIVE_ABSTRACTION` | `inconclusive_abstraction` |
| `INCONCLUSIVE_LAYOUT` | `inconclusive_layout` |
| `INCONCLUSIVE_UNVALIDATED_CALLEE` | `inconclusive_unvalidated_callee` |
| `INCONCLUSIVE_UNMODELED_EXCEPTION` | `inconclusive_unmodeled_exception` |
| `INCONCLUSIVE_SMT_DISABLED` | `inconclusive_smt_disabled` |
| `INVALID_INPUT` | `invalid_input` |
| `INTERNAL_ERROR` | `internal_error` |

<!-- END GENERATED PROOF_STATUS_TABLE -->

</details>
