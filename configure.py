#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    MatchingCodeOnly,
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 2
VERSIONS = [
    "jp",  # 0
    "eu",  # 1
    "us",  # 2
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.lower,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-1"
config.compilers_tag = "20250812"
config.dtk_tag = "v1.7.4"
config.objdiff_tag = "v3.0.0-beta.14"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.0-beta.5"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-gdwarf-2")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Progress configuration
config.progress_all = False
config.progress_use_fancy = True
config.progress_code_fancy_frac = 200
config.progress_code_fancy_item = "achievements"
config.progress_data_fancy_frac = 21
config.progress_data_fancy_item = "collectopaedias"

# Library version flags

# SDK
# TODO: Ideally, only the SDK patch should need to be specified here.
# Adjusting headers to keep the SDK version define flags private from
# other libraries will likely be necessary to allow each library to have
# its own separate version define. In addition, making it so the version define
# can have the same basic name for any library without conflicts would be nice.

# HBM
sdk_hbm_version = 20090303 # JP
sdk_hbm_compiler = "Wii/1.0a"
if config.version != "jp":
    sdk_hbm_version = 20100224 # EU/US
    sdk_hbm_compiler = "Wii/1.1"

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    # "-W all",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-enc SJIS",
    "-i include",
    "-i libs/PowerPC_EABI_Support/include/stl",
    "-i libs/PowerPC_EABI_Support/include/",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version.upper()}",
]

# Debug flags
if args.debug:
    cflags_base.extend(["-DDEBUG=1", "-sym dwarf-2"])
    # Do not work currently
    #cflags_base.extend(['-pragma "dont_inline on"'])
    #cflags_base.extend(['-pragma "optimization_level 0"'])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Game/Monolithlib Flags
# Game code (kyoshin, monolib) is built with asserts enabled: retail game TUs
# carry the inlined NW4R header asserts, while the nw4r/SDK/CriWare/MSL
# libraries are release (NDEBUG) builds.
cflags_game = [
    *[flag for flag in cflags_base if flag != "-DNDEBUG=1"],
    "-ipa file",
    "-inline auto",
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-RTTI on",
    "-Cpp_exceptions on",
    "-func_align 4",
    "-i src/",
    "-i libs/monolib/include/",
    "-i libs/nw4r/include/",
    "-i libs/RVL_SDK/include/",
    "-i libs/CriWare/include/",
]

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline on",
    "-func_align 4",
    "-i libs/RVL_SDK/include/",
]

cflags_mslc = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-fp_contract off",
    "-inline on",
    "-ipa file",
    "-func_align 4",
    "-i libs/RVL_SDK/include/",
]

cflags_trk = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-inline on",
    "-func_align 4",
    "-i libs/NdevExi2A/include/",
    "-i libs/RVL_SDK/include/",
]

# Dolphin library flags
cflags_sdk = [
    *cflags_base,
    "-lang=c",
    "-inline auto",
    "-ipa file",
    "-fp_contract off",
    "-func_align 16",
    "-i libs/RVL_SDK/include/",
]

# Home Button library flags
cflags_hbm = [
    *cflags_base,
    "-lang=c++",
    "-inline auto",
    "-ipa file",
    "-fp_contract off",
    "-func_align 16",
    "-sdata 0",
    "-sdata2 0",
    "-RTTI on",
    "-i libs/RVL_SDK/include/",
    "-i libs/RVL_SDK/src/revolution/hbm/include/",
    f"-DHBM_VERSION={sdk_hbm_version}",
]

# Ndev flags
cflags_ndev = [
    *cflags_base,
    "-lang=c99",
    "-inline auto",
    "-ipa file",
    "-func_align 4",
    "-i libs/NdevExi2A/include/",
    "-i libs/RVL_SDK/include/",
]


# nw4r flags
cflags_nw4r = [
    *cflags_base,
    "-inline auto",
    "-ipa file",
    "-fp_contract off",
    "-func_align 4",
    "-i libs/nw4r/include/",
    "-i libs/RVL_SDK/include/",
]

# Criware flags
cflags_criware = [
    *cflags_base,
    "-lang=c99",
    "-sdata 0",
    "-sdata2 0",
    "-use_lmw_stmw on",
    "-i libs/CriWare/src/",
    "-i libs/RVL_SDK/include/",
    "-func_align 4",
    "-str reuse,pool,readonly",
]

config.linker_version = "Wii/1.1"

# Helper function for Dolphin libraries
def DolphinLib(lib_name: str, objects: List[Object], version=config.linker_version, extra_cflags=[]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": version,
        "src_dir": "libs",
        "cflags": cflags_sdk + extra_cflags,
        "progress_category": "sdk",
        "objects": objects,
    }

def criwareLib(lib_name, objects, extra_cflags=[], mw_version="GC/3.0a5.2"):
    return {
        "lib": lib_name,
        "mw_version": mw_version,
        "src_dir": "libs",
        "cflags": cflags_criware + extra_cflags,
        "progress_category": "criware",
        "objects": objects,
    }

def nw4rLib(lib_name, objects, extra_cflags=[]):
    return {
        "lib": lib_name,
        "mw_version": "GC/3.0a5.2",
        "src_dir": "libs",
        "cflags": cflags_nw4r + extra_cflags,
        "progress_category": "nw4r",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching
# MatchingCodeOnly (imported from tools/project.py): code matches and is linked like Matching,
# but the unit's data is still owned elsewhere (PLAN.md §17.7). Reported separately by progress
# and README; tools/coop/code_only_check.py requires the source to only declare foreign data.


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    {
        "lib": "kyoshin",
        "mw_version": config.linker_version,
        "cflags": cflags_game,
        "progress_category": "game",
        "objects": [
            # CGame.cpp code matches (100% functions) but data is 87.5% for US
            # due to section padding differences, so it is NonMatching for US.
            Object(NonMatching, "kyoshin/CGame.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            # TU-final: 9/9 FULL_MATCH, split 0x16C exact (0 spare). The asm bl
            # to CDesktop::entryTable is a PLAN.md §17.6 DECOMP_ASM_INSN opword
            # escape (retail li+bl pair); .data base anchoring via sGameMainIcon
            # keeps MWCC's stmw r30/r31 frame identical to retail.
            Object(Matching, "kyoshin/main.cpp"),
            Object(Matching, "kyoshin/plugin/pluginDeb.cpp"),
            Object(Matching, "kyoshin/plugin/pluginWait.cpp"),
            Object(NonMatching, "kyoshin/plugin/ocBuiltin.cpp"),
            Object(Matching, "kyoshin/plugin/ocThread.cpp"),
            Object(Matching, "kyoshin/plugin/ocMsg.cpp"),
            Object(NonMatching, "kyoshin/plugin/ocBdat.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/plugin/ocUnit.cpp"),
            Object(NonMatching, "kyoshin/CTaskGame.cpp", extra_cflags=["-O4,s", "-inline noauto", "-func_align 16"], link_transform={
                # Thunk-recovery pilot:
                # really cbRenderBefore (MWCC @88@cbRenderBefore proof), so the
                # base impl is defined under its true name. The link copy keeps
                # the historical symbols.txt name (CHelp/CBgTex rename idiom) so
                # the registry + linked map stay stable.
                "renames": [
                    ("cbRenderBefore__10IScnRenderFv", "handleEmptyRender__10IScnRenderFv"),
                ],
            }),
            Object(NonMatching, "kyoshin/cf/CTaskGameCf.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CTaskGameEff.cpp",
                   extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "kyoshin/plugin/ocCfp.cpp"),
            Object(Matching, "kyoshin/plugin/pluginMain.cpp"),
            Object(NonMatching, "kyoshin/plugin/pluginUi.cpp"),
            Object(Matching, "kyoshin/plugin/pluginEve.cpp"),
            Object(NonMatching, "kyoshin/plugin/pluginCfs.cpp"),
            Object(Matching, "kyoshin/plugin/pluginMath.cpp"),
            Object(NonMatching, "kyoshin/action/CActParamAnim.cpp"),
            Object(NonMatching, "kyoshin/action/CActParamData.cpp", extra_cflags=["-inline noauto"]),
            Object(Matching, "kyoshin/cf/CMcaFile.cpp"),
            Object(NonMatching, "kyoshin/cf/CTaskEnvironment.cpp"),
            Object(NonMatching, "kyoshin/CTimeLightGrp.cpp"),
            Object(NonMatching, "kyoshin/cf/CActParamAnimGame.cpp"),
            Object(NonMatching, "kyoshin/plugin/pluginCam.cpp"),
            Object(Matching, "kyoshin/cf/CTaskGameEffAfter.cpp"),
            Object(Matching, "kyoshin/plugin/pluginPad.cpp"),
            Object(NonMatching, "kyoshin/cf/CfRes.cpp", extra_cflags=["-inline noauto", "-func_align 4"]),
            Object(NonMatching, "kyoshin/cf/IResInfo.cpp", extra_cflags=["-inline noauto"]),
            Object(Matching, "kyoshin/cf/CfScript.cpp", extra_cflags=["-inline noauto"]),
            Object(Matching, "kyoshin/cf/CfTaskMain.cpp"),
            Object(NonMatching, "kyoshin/cf/CfTFile.cpp"),
            Object(NonMatching, "kyoshin/cf/CfCamEvent.cpp"),
            Object(Matching, "kyoshin/cf/CfCamDirectionIntf.cpp"),
            Object(Matching, "kyoshin/cf/CfCamLookatIntf.cpp"),
            Object(Matching, "kyoshin/cf/CfCamTargetIntf.cpp"),
            Object(NonMatching, "kyoshin/cf/CfCam.cpp", extra_cflags=["-inline noauto"]),  # retail never auto-inlines same-TU helpers (yawFromVec/resetHist/absFloat/xzLength/getBit1_4EC/offsetFromDir keep real bl); replaces 120 __declspec(noinline) + 6 split decls
            Object(NonMatching, "kyoshin/cf/CfCamEvent_1.cpp", mw_version="GC/3.0a5.2", extra_cflags=["-inline noauto"]),  # was -sdata 0 (SDA wall: lis+lwz vs retail SDA21; removal 10/39->17/39 FULL; GC/3.0a5.2 kept for two-cmpi range form; -O4,s probe REVERTED: 17->14, broke ReleaseAllSlots/MappedSlot/ThenFire)
            Object(NonMatching, "kyoshin/cf/CfGameManager.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/cf/CtrlEnemy.cpp"),
            Object(NonMatching, "kyoshin/cf/CtrlMoveBase.cpp"),
            # CtrlMoveEne: game default -inline auto (no "-inline noauto" pin).  Evidence: retail
            # .data 0x805278F0-0x80527920 holds a second copy of the MoveHeading/Pursuit/
            # StepMoveList/FleeWander/RunMoveStateMachine ptmf constants, emitted by the
            # out-of-line copies of small hook-setter helpers that -inline auto inlined into
            # every caller (dead-stripped by mwld).
            Object(NonMatching, "kyoshin/cf/CtrlMoveEne.cpp"),
            Object(NonMatching, "kyoshin/cf/CtrlNpc.cpp"),
            Object(NonMatching, "kyoshin/cf/CtrlPc.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/cf/CtrlRemote.cpp"),
            Object(NonMatching, "kyoshin/cf/CtrlObjectParam.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/code_800A3B24.cpp"),
            Object(Matching, "kyoshin/code_800A75FC.cpp"),
            Object(NonMatching, "kyoshin/code_800AA008.cpp"),
            Object(NonMatching, "kyoshin/cf/CfCollCircleImpl.cpp"),
            Object(NonMatching, "kyoshin/cf/CfCollSphereImpl.cpp"),
            Object(Matching, "kyoshin/cf/CfCollAABBImpl.cpp"),
            Object(Matching, "kyoshin/cf/CfCollCylinderImpl.cpp"),
            Object(Matching, "kyoshin/cf/CfCollCapsuleImpl.cpp"),
            Object(NonMatching, "kyoshin/cf/object/CfObjectColl.cpp", extra_cflags=["-RTTI off"]),
            Object(NonMatching, "kyoshin/cf/object/CfObjectEff.cpp"),
            Object(NonMatching, "kyoshin/cf/object/CfObjectEne.cpp"),
            Object(NonMatching, "kyoshin/code_800B06A4.cpp", extra_cflags=["-inline noauto"]),  # library default Wii/1.1 (census_compiler_version 2026-12-05: Wii/1.x matches 7 more functions than GC/3.0a5.2 - reslist ctors/dtors, buildSingleton, clearAllReslists, fileObjectIntoPools, tickSpeedPass; the 3 GC-only matches were range-check fusion (const-first compares, MWCC_PATTERNS) and a virtual delete). -inline noauto: without it ~75 retail out-of-line helpers get auto-inlined.
            Object(NonMatching, "kyoshin/cf/object/CfObjectMap.cpp"),
            Object(NonMatching, "kyoshin/cf/object/CfObjectModel.cpp"),
            Object(NonMatching, "kyoshin/cf/object/CfObjectMove.cpp"),
            Object(Matching, "kyoshin/cf/object/CfObjectNpc.cpp"),
            Object(Matching, "kyoshin/cf/object/CfObjectObj.cpp"),
            Object(NonMatching, "kyoshin/cf/object/CfObjectPc.cpp"),
            Object(Matching, "kyoshin/cf/object/CfObjectPoint.cpp", extra_cflags=["-RTTI off"]),  # -RTTI off: the compiler still emits the class vtable (retail .data 0x178 = __vt__Q22cf13CfObjectPoint, byte-identical) but no type-name string, matching retail (CfObjectPoint .rodata is only the 0x10 "name/icon_type" table; the cf::CfObjectPoint typeinfo record + name string ship from CfObjectColl.cpp's ranges, where the weak copy landed)
            Object(Matching, "kyoshin/cf/code_800C17DC.cpp"),
            Object(NonMatching, "kyoshin/cfsys/CfObjectImplWalker.cpp"),
            Object(NonMatching, "kyoshin/cfsys/CfObjectImplPc.cpp"),
            Object(Matching, "kyoshin/cfsys/CfObjectImplObj.cpp"),
            Object(Matching, "kyoshin/cfsys/CfObjectImplNpc.cpp"),
            Object(NonMatching, "kyoshin/cfsys/CfObjectImplMove.cpp"),
            Object(NonMatching, "kyoshin/cfsys/CfObjectImplEne.cpp"),
            Object(NonMatching, "kyoshin/cf/CtrlAct.cpp", mw_version="Wii/1.1"),  # VERIFIED 2026-08: Wii/1.1 emits retail early-stw-before-args for address-taken gate locals (GC/3.0a5.2 sinks them) - net 9->12 FULL_MATCH, ctrlActDispatchEntry 98.5%/stepActMotion 91.5%/testHeightGap 94.8% now pure reg-swap; split PASS 0x2C4 spare
            Object(NonMatching, "kyoshin/cf/CBattleManager.cpp"),  # RTTI on (2026-11-19): hand-declared CtrlAct/__RTTI__ arrays removed; compiler emits the RTTI.
            Object(Matching, "kyoshin/cf/code_800F42AC.cpp"),
            Object(NonMatching, "kyoshin/cf/CfObjectEnumList.cpp"),
            Object(NonMatching, "kyoshin/cf/CfObjectSelectorObj.cpp"),
            Object(NonMatching, "kyoshin/CMainMenu.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuArtsSelect.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuBattleDamage.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuBattlePlayerState.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuEnemyState.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuFade.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuKeyAssign.cpp"),
            Object(NonMatching, "kyoshin/CMiniMap.cpp"),
                        # -func_align 4: retail menu TU is packed on 4-byte boundaries
            # (default -func_align 16 adds 0xB4 of inter-function padding,
            # pushing .text over the split budget).
            Object(Matching, "kyoshin/menu/CMenuQuestLog.cpp",
                   extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/menu/CMenuSymbolMark.cpp"),
            Object(NonMatching, "kyoshin/CQuestWindow.cpp", extra_cflags=["-O4,s", "-func_align 4", "-inline noauto"]),
            # One retail TU holds CSystemWindow + CSysWinSelect (adjustor thunks of both
            # classes trail CSysWinSelect's code; vtables/RTTI emitted in reverse order).
            Object(NonMatching, "kyoshin/CSystemWindow.cpp"),
            Object(NonMatching, "kyoshin/CTagProcessor.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # retail TU is -O4,s (size)
            Object(NonMatching, "kyoshin/CTalkWindow.cpp"),
            Object(NonMatching, "kyoshin/CUIBattleManager.cpp"),
            Object(NonMatching, "kyoshin/CUICfManager.cpp"),
            Object(NonMatching, "kyoshin/code_80135FDC.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/CUIWindowManager.cpp"),
            Object(NonMatching, "kyoshin/cf/CfBdat.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuUpdate.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/menu/CMenuLandTelop.cpp"),
            Object(NonMatching, "kyoshin/cf/object/CBattleState.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuGetItem.cpp"),
            Object(NonMatching, "kyoshin/cf/object/CAIAction.cpp"),
            Object(NonMatching, "kyoshin/cf/CArtsParam.cpp"),
            Object(NonMatching, "kyoshin/cf/CItem.cpp"),
            Object(NonMatching, "kyoshin/cf/CCharEffect.cpp"),
            Object(NonMatching, "kyoshin/cf/CCharEffectEne.cpp"),
            Object(NonMatching, "kyoshin/CCol6System.cpp"),
            Object(NonMatching, "kyoshin/CCol6Invite.cpp"),
            Object(NonMatching, "kyoshin/cf/CTaskREvent.cpp"),
            Object(NonMatching, "kyoshin/cf/CInfoCf.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuItem.cpp"),
            Object(Matching, "kyoshin/realtimeevt/CREvtMem.cpp"),
            Object(NonMatching, "kyoshin/cf/CTaskREvtSequence.cpp"),
            Object(Matching, "kyoshin/cf/CfResObjImpl.cpp"),
            Object(NonMatching, "kyoshin/cf/CfResReloadImpl.cpp", mw_version="GC/3.0a5.2"),
            Object(NonMatching, "kyoshin/cf/code_8016F2E0.cpp"),  # Wii/1.1: getReloadDelay/seedReloadTmr only match here; loadReloadInfo store order is the open residual (docs/orchestrator_followups.md)
            Object(NonMatching, "kyoshin/cf/CfMapEffectManager.cpp"),
            Object(NonMatching, "kyoshin/cf/object/CfObjectActor.cpp"),
            Object(NonMatching, "kyoshin/realtimeevt/CREvtModel.cpp"),
            Object(NonMatching, "kyoshin/cf/CfMapItemManager.cpp"),
            Object(NonMatching, "kyoshin/cf/object/CActorParam.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuZeal.cpp"),
            Object(NonMatching, "kyoshin/realtimeevt/CREvtCamera.cpp"),
            Object(NonMatching, "kyoshin/realtimeevt/CREvtModelMap.cpp"),
            Object(NonMatching, "kyoshin/realtimeevt/CREvtModelObj.cpp"),
            Object(NonMatching, "kyoshin/realtimeevt/CREvtModelPc.cpp"),
            Object(NonMatching, "kyoshin/realtimeevt/CREvtEffect.cpp"),
            Object(Matching, "kyoshin/realtimeevt/CREvtObj.cpp"),
            Object(NonMatching, "kyoshin/plugin/pluginTime.cpp"),
            Object(NonMatching, "kyoshin/plugin/pluginBtl.cpp"),
            Object(NonMatching, "kyoshin/code_801862C0.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuPTGauge.cpp"),
            Object(NonMatching, "kyoshin/menu/code_80187F14.cpp"),
            # Demoted 2026-11-17: the pseudo-constructor calls the cursor ctor through the fake
            # C name __ct__CCur18; retail calls CCur18::CCur18(ArcResourceAccessor*). Re-promote once
            # CMenuSelectShop has a real constructor.
            Object(NonMatching, "kyoshin/menu/CMenuSelectShop.cpp", extra_cflags=["-O4,s", "-func_align 4", "-inline noauto"]),
            Object(NonMatching, "kyoshin/menu/CMenuShopSell.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/menu/CMenuShopBuy.cpp", extra_cflags=["-O4,s", "-func_align 4", "-inline noauto"]),
            Object(NonMatching, "kyoshin/menu/code_8018C5FC.cpp"),
            Object(NonMatching, "kyoshin/cf/CfResPcImpl.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/cf/code_8018F8D8.cpp"),
            Object(Matching, "kyoshin/menu/CMenuPTState.cpp", extra_cflags=["-inline noauto"]),
            Object(Matching, "kyoshin/cf/code_80194310.cpp"),
            Object(NonMatching, "kyoshin/cf/CPartsChange.cpp", extra_cflags=["-inline noauto"]),  # wave-i A/B after deleting the dummy twin definitions: default 45/84, -inline noauto 50/84 (5 accepted fns lost under default)
            Object(NonMatching, "kyoshin/cf/CtrlMovePC.cpp"),
            Object(Matching, "kyoshin/cf/CtrlMoveNpc.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuBattleMode.cpp"),
            Object(NonMatching, "kyoshin/COccCulling.cpp"),
            Object(NonMatching, "kyoshin/CSimpleEveTalkWin.cpp"),
            Object(NonMatching, "kyoshin/cf/CTaskCulling.cpp"),
            Object(Matching, "kyoshin/cf/CVision.cpp"),  # RTTI on verified 2026-11-19: weak RTTI dedups into the retail records; all 38 functions and .data/.rodata/.sdata/.sdata2 byte-identical
            Object(NonMatching, "kyoshin/code_801A929C.cpp"),
            Object(Matching, "kyoshin/plugin/pluginSnd.cpp"),
            Object(Matching, "kyoshin/plugin/pluginGame.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuVision.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuBattleCommu.cpp"),
            Object(NonMatching, "kyoshin/cf/CPcEffect07.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuGetItemMulti.cpp"),
            Object(NonMatching, "kyoshin/cf/CSuddenCommu.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuKizunaTalk.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/menu/CMenuItemExchange.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/cf/CfSoundMan.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/cf/CfPadTask.cpp"),
            Object(NonMatching, "kyoshin/cf/code_801C2C14.cpp"),
            Object(Matching, "kyoshin/realtimeevt/CREvtLight.cpp"),
            # TU-final: 10/10 FULL_MATCH, split 0x55C exact. Retail CBgTex
            # frames use stmw/lmw block saves (2-3 callee-saved regs): needs
            # -O4,s (MWCC_CASES §16); -func_align 4 keeps .text packed
            # like retail (no inter-function padding). US retail strips the
            # member manglings (kept only for __dt__/OnFileEvent), so the link
            # copy renames the compiled mangled names to the retail-unmangled
            # names via objcopy --redefine-sym (CHelp pattern); objdiff/hexdiff
            # keep the compiled object.
            Object(
                Matching,
                "kyoshin/CBgTex.cpp",
                extra_cflags=["-O4,s", "-func_align 4"],
                link_transform={
                    "renames": [
                        ("BgTex_SetupRegion_3A24__6CBgTexFv", "BgTex_SetupRegion_3A24"),
                        ("BgTex_Acquire_3C14__6CBgTexFv", "BgTex_Acquire_3C14"),
                        ("BgTex_Tick_3D54__6CBgTexFv", "BgTex_Tick_3D54"),
                        ("BgTex_Draw_3D7C__6CBgTexFPQ34nw4r3lyt8DrawInfo",
                         "BgTex_Draw_3D7C"),
                        ("BgTex_Release_3D9C__6CBgTexFv", "BgTex_Release_3D9C"),
                        ("BgTex_IsLoaded_3E34__6CBgTexFv", "BgTex_IsLoaded_3E34"),
                        ("BgTex_MarkLoaded_3E3C__6CBgTexFv", "BgTex_MarkLoaded_3E3C"),
                    ],
                },
            ),
            Object(NonMatching, "kyoshin/CTitleAHelp.cpp", extra_cflags=["-O4,s", "-func_align 16"]),
            Object(NonMatching, "kyoshin/CItemBoxGrid.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "kyoshin/CCur.cpp",
                   extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CSortMenu.cpp",
                   extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CItemBoxInfo.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # retail TU is -O4,s (size): no auto-inline, so the same-TU helpers stay out of line without noinline/pragma scaffolding
            # Demoted 2026-10-23: per-function bytes match but raw .text symbol order differs from retail.
            Object(NonMatching, "kyoshin/CNumSelect.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/CItemBoxLine.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            # Demoted 2026-10-23: per-function bytes match but raw .text symbol order differs from retail.
            Object(NonMatching, "kyoshin/CScrollBar.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/code_801F3BE0.cpp"),
            Object(NonMatching, "kyoshin/cf/CfGimmickObject.cpp"),
            Object(NonMatching, "kyoshin/cf/object/CfObjectTbox.cpp"),
            Object(NonMatching, "kyoshin/cf/CfResTboxImpl.cpp"),
            Object(NonMatching, "kyoshin/CPartyStateWin.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # retail TU is -O4,s (size): no auto-inline, so the same-TU helpers stay out of line without noinline/pragma scaffolding
            Object(NonMatching, "kyoshin/CModelDisp.cpp"),
            Object(NonMatching, "kyoshin/CPartyState.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/plugin/pluginUnit.cpp"),
            Object(NonMatching, "kyoshin/menu/parts/CModelDispEquip.cpp", extra_cflags=["-ipa off", "-O4,s", "-func_align 4"]),  # wave-i forced A/B: -ipa off 49/54, default / -inline noauto 48/54 (BuildPartyModel 100%->98.6%)
            Object(NonMatching, "kyoshin/CEquipChange.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/cf/CfMapMineManager.cpp"),
            Object(NonMatching, "kyoshin/CItemBoxGridSubMenu.cpp"),
            Object(Matching, "kyoshin/cf/CfGimmick.cpp"),
            Object(NonMatching, "kyoshin/cf/CfGimmickElv.cpp"),
            Object(NonMatching, "kyoshin/cf/CfGimmickLock.cpp"),
            Object(NonMatching, "kyoshin/cf/CfGimmickWarp.cpp"),
            Object(NonMatching, "kyoshin/cf/CfGimmickJump.cpp"),
            Object(Matching, "kyoshin/cf/CfGimmickItem.cpp"),
            Object(NonMatching, "kyoshin/makecrystal/CMenuMakeCrystal.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/makecrystal/CMakeCrystalWin.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # retail TU is -O4,s: the state handlers stay out of line under the tick switch
            Object(NonMatching, "kyoshin/makecrystal/CMCCrystalBox.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/makecrystal/CMCCrystalInfo.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/makecrystal/CModelDispMakeCrystal.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "kyoshin/makecrystal/CMCCylinderGauge.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/makecrystal/CMCCrystalList.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/makecrystal/CMCEffStart.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/menu/CMenuQstCnt.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # -func_align 4 after -O4,s: retail tiles this unit's functions at 4 bytes (-O4,s alone re-aligns them to 16 and costs the split 0x60)
            # Retail CMenuQstCnt .text ends after its MI adjusting thunks at
            # 0x80228DE4; the QstData members that follow are the next TU.
            Object(NonMatching, "kyoshin/menu/code_80228DE4.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CQstLogList.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CQstLogInfo.cpp", extra_cflags=["-O4,s", "-func_align 4", "-inline noauto"]),
            Object(NonMatching, "kyoshin/CSysWin.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CSelShopWin.cpp"),
            Object(NonMatching, "kyoshin/CExchangeWin.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CPresentWin.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/makecrystal/CMCCrystalSupport.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuArtsSet.cpp"),
            # Retail CMenuArtsSet .text ends after its @88@ MI adjusting thunks
            # at 0x80231950; the 109 CArtsList/SArts helper bodies that follow
            # are the next TU.
            Object(NonMatching, "kyoshin/menu/code_80231950.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # retail size TU (stmw/lmw prologues, subic/subfe idioms); replaces 60 optimize_for_size pragmas + 71 noinline
            Object(NonMatching, "kyoshin/CArtsInfo.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # retail TU is -O4,s (size): no auto-inline, so the same-TU helpers stay out of line without noinline/pragma scaffolding
            Object(NonMatching, "kyoshin/cf/CfNandManager.cpp"),
            Object(NonMatching, "kyoshin/code_802405F4.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuMapSelect.cpp"),
            Object(NonMatching, "kyoshin/CMapSel.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "kyoshin/CFade.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CFloorMap.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuMapSelectSC.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "kyoshin/menu/CMenuPause.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuCollepedia.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CCollepedia.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/menu/CMenuKizunagram.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CKizunagram.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # wave-i A/B after removing the two C++ dummy twins: default 70/83, +`-ipa off` 70/83, +`-inline noauto` 70/83 (all identical); no extra flag
            Object(NonMatching, "kyoshin/CPcKizunagram.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CPcKizunaChart.cpp"),
            Object(NonMatching, "kyoshin/code_8025FB10.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuPassiveSkill.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CPassiveSkill.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # retail TU is -O4,s (size): no auto-inline, so the same-TU helpers stay out of line without any noinline/pragma scaffolding
            Object(NonMatching, "kyoshin/cf/CfGimmickEne.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuBattleEnd.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuPlayAward.cpp", extra_cflags=["-O4,s", "-func_align 4", "-inline noauto"]),  # -func_align 4 after -O4,s: retail tiles this unit's functions at 4 bytes (-O4,s alone re-aligns them to 16)
            # Retail CMenuPlayAward .text ends after its @88@ MI adjusting thunks
            # at 0x80272AD8; the CPlayAwardEntry/EntryArray/List widget that
            # follows is the next TU.
            Object(NonMatching, "kyoshin/menu/code_80272AD8.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/menu/CMenuKizunaTalkList.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CKizunaTalkList.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CSysWinBuff.cpp"),
            Object(NonMatching, "kyoshin/cf/ICamControlRemote.cpp"),
            Object(Matching, "kyoshin/cf/ICamControlGc.cpp"),
            Object(Matching, "kyoshin/cf/ICamControlClassic.cpp"),
            Object(NonMatching, "kyoshin/code_8027513C.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuLvUp.cpp"),
            Object(NonMatching, "kyoshin/cf/chain/CChain.cpp"),
            Object(Matching, "kyoshin/cf/chain/CChainActorList.cpp", extra_cflags=["-RTTI off"]),  # DL4-t3 experiment: retail carries manual vtables/RTTI pairs, no __RTTI__; -RTTI off drops weak typeinfo so .rodata/.sdata start empty for hand-built tables
            Object(Matching, "kyoshin/cf/chain/CChainTime.cpp"),
            Object(NonMatching, "kyoshin/cf/chain/CChainTimer.cpp"),
            Object(NonMatching, "kyoshin/CSysWinScenarioLog.cpp"),
            # Retail CSysWinScenarioLog .text ends after its @108@/@112@ MI
            # adjusting thunks at 0x8028130C; the SysWinLog_* polling/scan
            # helpers that follow are the next TU.
            Object(NonMatching, "kyoshin/code_8028130C.cpp"),
            Object(NonMatching, "kyoshin/cf/chain/CChainActorEne.cpp"),
            Object(NonMatching, "kyoshin/cf/chain/CChainActorPc.cpp"),
            Object(NonMatching, "kyoshin/CEquipItemBox.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/menu/CMenuSave.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CSaveLoad.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/menu/CMenuPTChangeNotice.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/cf/chain/CChainCombo.cpp"),
            Object(NonMatching, "kyoshin/CSysWinSave.cpp"),
            # Retail CSysWinSave .text ends after its @108@/@112@ MI adjusting
            # thunks at 0x80296E20; the three chain-gauge helpers that follow
            # are the next TU (and own the whole .sdata2 pool).
            Object(NonMatching, "kyoshin/code_80296E20.cpp"),
            # TU-final: 7/7 FULL_MATCH (hexdiff --all), split 0x440 exact fit.
            # objdiff's section metric shows data 0.0% from the retail
            # compiler-generated dtor .extab/@etb blobs; the authoritative
            # data gate (run.py data diff DATA_SECTIONS) excludes .extab and
            # the TU defines no data sections (same residual as promoted
            # kyoshin/realtimeevt/CREvtLight).
            Object(Matching, "kyoshin/realtimeevt/CREvtMovie.cpp"),
            Object(Matching, "kyoshin/CTaskGamePic.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "kyoshin/CTaskGameEvt.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/cf/CHelpManager.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "kyoshin/cf/CHelpListHolder.cpp"),
            Object(Matching, "kyoshin/code_80296898.cpp"),
            Object(NonMatching, "kyoshin/makecrystal/CMCGetItemBox.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/menu/CMenuTutorial.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "kyoshin/CTutorial.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "kyoshin/menu/CMenuOption.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/COption.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # wave-i follow-up: retail is a size TU; -O4,s alone reproduces the three #pragma optimize_for_size bodies byte-for-byte (object SHA-256 identical). A/B: pragma-free -inline noauto 19/48, -func_align 4 alone 17/48, -O4,s (+ -func_align 4 / -inline noauto) 22/48 with byte-identical objects; no codegen pragmas needed
            Object(NonMatching, "kyoshin/menu/CMenuSkipTimer.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CSkipTimer.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # default -ipa file folds the natural CSysWin/CSkipTimer2 assignments; -ipa off loses BeginLoad/OnFileEvent, -inline noauto is identical here
            Object(NonMatching, "kyoshin/cf/chain/CChainEffect.cpp"),
            Object(Matching, "kyoshin/cf/voice/CCharVoice.cpp"),
            Object(NonMatching, "kyoshin/cf/voice/CCharVoiceMan.cpp"),
            Object(NonMatching, "kyoshin/cf/voice/cvsys/CVS_THREAD.cpp"),
            Object(Matching, "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_END.cpp"),
            Object(NonMatching, "kyoshin/cf/voice/cvsys/CVS_THREAD_BUF.cpp"),
            Object(Matching, "kyoshin/cf/voice/cvsys/CVS_THREAD_CHAIN.cpp"),
            Object(Matching, "kyoshin/cf/voice/cvsys/CVS_THREAD_DOWN.cpp"),
            Object(NonMatching, "kyoshin/cf/voice/cvsys/CVS_THREAD_EHP.cpp"),
            Object(Matching, "kyoshin/cf/voice/cvsys/CVS_THREAD_FAINT.cpp"),
            Object(NonMatching, "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.cpp"),
            Object(NonMatching, "kyoshin/cf/voice/cvsys/CVS_THREAD_HP.cpp"),
            Object(Matching, "kyoshin/cf/voice/cvsys/CVS_THREAD_PARTY_GAGE.cpp"),
            Object(Matching, "kyoshin/cf/voice/cvsys/CVS_THREAD_REVIVE.cpp"),
            Object(Matching, "kyoshin/cf/voice/cvsys/CVS_THREAD_SUDDEN.cpp"),
            Object(NonMatching, "kyoshin/cf/voice/cvsys/CVS_THREAD_TENSION_UP.cpp"),
            Object(Matching, "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_BREAK.cpp"),
            Object(NonMatching, "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_TELL.cpp"),
            Object(Matching, "kyoshin/menu/CMenuBattleChain.cpp"),
            Object(Matching, "kyoshin/menu/code_802ADB08.cpp"),
            Object(Matching, "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_END_SP.cpp"),
            Object(Matching, "kyoshin/cf/CfGimmickSaveOff.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuTutorialList.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "kyoshin/CTutorialList.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "kyoshin/CLoad.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "kyoshin/CNandData.cpp"),
            Object(NonMatching, "kyoshin/ErrMesData.cpp", shift_jis = False, extra_cflags=["-enc UTF8"]), #JP only
            Object(NonMatching, "kyoshin/CErrMes.cpp"), #EU/US only
            Object(NonMatching, "kyoshin/plugin/pluginHelp.cpp"),
            Object(NonMatching, "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.cpp"),
            Object(Matching, "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_BEGIN.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuGCItem.cpp"),
            Object(NonMatching, "kyoshin/menu/CMenuGameClear.cpp"),
            Object(NonMatching, "kyoshin/cf/CfHikariItemManager.cpp"),
            Object(NonMatching, "kyoshin/CUIErrMesWin.cpp"),
            Object(Matching, "kyoshin/menu/CMenuTitle.cpp"),
            Object(NonMatching, "kyoshin/CTitle.cpp", extra_cflags=["-inline noauto"]),
            # TU-final 2026: 7/7 FULL_MATCH, split 0x12C exact. All symbols.txt
            # annotations now use the compiled mangled names (refreshPartyMenu
            # renamed 2026-11-19), so no link-time renames are needed.
            Object(Matching, "kyoshin/help/CHelp.cpp"),
            Object(Matching, "kyoshin/help/CHelp_ArtsAttack.cpp"),
            Object(Matching, "kyoshin/help/CHelp_ArtsSet.cpp"),
            Object(Matching, "kyoshin/help/CHelp_CkKizuna.cpp"),
            Object(Matching, "kyoshin/help/CHelp_CloseItemMenu.cpp"),
            Object(Matching, "kyoshin/help/CHelp_CloseSysMenu.cpp"),
            Object(Matching, "kyoshin/help/CHelp_EndEvent.cpp"),
            Object(Matching, "kyoshin/help/CHelp_EnemyCount.cpp"),
            Object(Matching, "kyoshin/help/CHelp_EnemyEnable.cpp"),
            Object(Matching, "kyoshin/help/CHelp_EtherMake.cpp"),
            Object(Matching, "kyoshin/help/CHelp_Exchange.cpp"),
            Object(Matching, "kyoshin/help/CHelp_GameOver.cpp"),
            Object(Matching, "kyoshin/help/CHelp_ItemCole.cpp"),
            Object(Matching, "kyoshin/help/CHelp_Kizuna.cpp"),
            Object(NonMatching, "kyoshin/help/CHelp_LandMark.cpp"),
            Object(NonMatching, "kyoshin/help/CHelp_LearnArts.cpp"),
            Object(Matching, "kyoshin/help/CHelp_ClosePartyMenu.cpp"),
            Object(Matching, "kyoshin/help/CHelp_OpenPartyMenu.cpp"),
            Object(Matching, "kyoshin/help/CHelp_Pg.cpp"),
            Object(Matching, "kyoshin/help/CHelp_CloseQuestMenu.cpp"),
            Object(Matching, "kyoshin/help/CHelp_ShopBuy.cpp"),
            Object(Matching, "kyoshin/help/CHelp_Sp.cpp"),
            Object(NonMatching, "kyoshin/help/CHelp_Talk.cpp"),
            Object(Matching, "kyoshin/help/CHelp_Target.cpp"),
            Object(NonMatching, "kyoshin/help/CHelp_ToAttack.cpp"),
            Object(NonMatching, "kyoshin/code_802B8A3C.cpp"),
            Object(Matching, "kyoshin/plugin/pluginVoice.cpp"),
            Object(Matching, "kyoshin/code_802B9064.cpp"),
            Object(Matching, "kyoshin/CBattery.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
        ],
    },
    {
        "lib": "Runtime.PPCEABI.H.a",
        "mw_version": config.linker_version,
        "src_dir": "libs",
        "cflags": cflags_runtime,
        "progress_category": "mw",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/__mem.c"),
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/__va_arg.c"),
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/global_destructor_chain.c"),
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/New.cp", extra_cflags = ["-Cpp_exceptions on", "-RTTI on"]),
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/NMWException.cp", extra_cflags = ["-Cpp_exceptions on"]),
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/ptmf.c"),
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/MWRTTI.cp", extra_cflags = ["-Cpp_exceptions on", "-RTTI on"]),
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/runtime.c"),
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/__init_cpp_exceptions.cpp"),
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/Gecko_ExceptionPPC.cp", extra_cflags = ["-Cpp_exceptions on"]),
            Object(Matching, "PowerPC_EABI_Support/src/Runtime/GCN_mem_alloc.c"),
        ],
    },
    {
        "lib": "MSL_C.PPCEABI.bare.H",
        "mw_version": config.linker_version,
        "src_dir": "libs",
        "cflags": cflags_mslc,
        "progress_category": "mw",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/alloc.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/ansi_files.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/ansi_fp.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/arith.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/assert.c"), #JP only
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/buffer_io.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/ctype.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/direct_io.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/errno.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/file_io.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/FILE_POS.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/locale.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/mbstring.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/mem.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/mem_funcs.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/math_api.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/misc_io.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/printf.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/rand.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/float.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/scanf.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/signal.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/string.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/strtold.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/strtoul.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/wcstoul.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/wctype.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/wmem.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/wprintf.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/wscanf.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/wstring.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/wchar_io.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/PPC_EABI/uart_console_io_gcn.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/PPC_EABI/abort_exit_ppc_eabi.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/secure_error.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/math_double.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/math_sun.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_acos.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_asin.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log10.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_atan.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ceil.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_copysign.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_floor.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_frexp.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ldexp.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_modf.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_acos.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_asin.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log10.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_sqrt.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/PPC_EABI/math_ppc.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_sqrt.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MSL_C/MSL_Common/extras.c"),
        ],
    },
    {
        "lib": "TRK_Hollywood_Revolution",
        "mw_version": "Wii/1.0a",
        "src_dir": "libs",
        "cflags": cflags_trk,
        "progress_category": "mw",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/__exception.s"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/targsupp.s"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/custconn/cc_gdev.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/custconn/MWCriticalSection_gc.cpp"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/custconn/CircleBuffer.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/flush_cache.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/main_TRK.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/mainloop.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/mem_TRK.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/dispatch.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/dolphin_trk.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/dolphin_trk_glue.c", extra_cflags = ["-str pool"]),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/notify.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/nubevent.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/nubinit.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/serpoll.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/string_TRK.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/support.c", extra_cflags = ["-str pool"]),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/targcont.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/mpc_7xx_603e.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/msg.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/msgbuf.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/msghndlr.c", extra_cflags = ["-str pool"]),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/mslsupp.c"),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/targimpl.c", extra_cflags = ["-inline auto", "-pool off"]),
            Object(Matching, "PowerPC_EABI_Support/src/MetroTRK/target_options.c"),
        ],
    },
    {
        "lib": "NdevExi2A",
        "mw_version": "GC/3.0a5.2",
        "src_dir": "libs",
        "cflags": cflags_ndev,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "NdevExi2A/src/DebuggerDriver.c"),
            Object(Matching, "NdevExi2A/src/exi2.c"),
        ],
    },
    DolphinLib(
        "ai",
        [
            Object(Matching, "RVL_SDK/src/revolution/ai/ai.c"),
        ],
    ),
    DolphinLib(
        "arc",
        [
            Object(Matching, "RVL_SDK/src/revolution/arc/arc.c"),
        ],
    ),
    DolphinLib(
        "ax",
        [
            Object(Matching, "RVL_SDK/src/revolution/ax/AX.c"),
            Object(Matching, "RVL_SDK/src/revolution/ax/AXAlloc.c"),
            Object(Matching, "RVL_SDK/src/revolution/ax/AXAux.c"),
            Object(Matching, "RVL_SDK/src/revolution/ax/AXCL.c"),
            Object(Matching, "RVL_SDK/src/revolution/ax/AXOut.c"),
            Object(Matching, "RVL_SDK/src/revolution/ax/AXSPB.c", extra_cflags=["-inline noauto"]),  # retail TU never auto-inlined: -inline noauto replaces the DECOMP_DONT_INLINE on __AXDepopFadeMain/Rmt (hexdiff --all byte-identical)
            Object(Matching, "RVL_SDK/src/revolution/ax/AXVPB.c"),
            Object(Matching, "RVL_SDK/src/revolution/ax/AXProf.c"),
            Object(Matching, "RVL_SDK/src/revolution/ax/AXComp.c"),
            Object(Matching, "RVL_SDK/src/revolution/ax/DSPCode.c"),
        ],
    ),
    DolphinLib(
        "axfx",
        [
            Object(Matching, "RVL_SDK/src/revolution/axfx/AXFXReverbHi.c"),
            Object(Matching, "RVL_SDK/src/revolution/axfx/AXFXReverbHiExp.c"),
            Object(Matching, "RVL_SDK/src/revolution/axfx/AXFXDelayExp.c"),
            Object(Matching, "RVL_SDK/src/revolution/axfx/AXFXDelayExpDpl2.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/axfx/AXFXReverbStdExp.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/axfx/AXFXReverbStdExpDpl2.c"),
            Object(Matching, "RVL_SDK/src/revolution/axfx/AXFXChorusExp.c"),
            Object(Matching, "RVL_SDK/src/revolution/axfx/AXFXChorusExpDpl2.c"),
            Object(Matching, "RVL_SDK/src/revolution/axfx/AXFXLfoTable.c"),
            Object(Matching, "RVL_SDK/src/revolution/axfx/AXFXSrcCoef.c"),
            Object(Matching, "RVL_SDK/src/revolution/axfx/AXFXHooks.c"),
        ],
    ),
    DolphinLib(
        "base",
        [
            Object(Matching, "RVL_SDK/src/revolution/base/PPCArch.c"),
        ],
    ),
    DolphinLib(
        "bte",
        [
            Object(Matching, "RVL_SDK/src/revolution/bte/gki/gki_buffer.c", extra_cflags=["-func_align 16"]),
            # Default -func_align 16: inter-fn pad + first-loop nop in GKI_update_timer_list (8/8 FULL).
            Object(Matching, "RVL_SDK/src/revolution/bte/gki/gki_time.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/gki/gki_ppc.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/hci/hcisu_h2.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/bte/hci/uusb_ppc.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/dm/bta_dm_cfg.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/hh/bta_hh_cfg.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/sys/bta_sys_cfg.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/main/bte_hcisu.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/main/bte_init.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/main/bte_logmsg.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/main/bte_main.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/main/btu_task1.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/sys/bd.c", extra_cflags=["-func_align 4"]),
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/sys/bta_sys_conn.c", extra_cflags=["-func_align 4"]),  # retail bte packed (not 16-aligned): -func_align 16 pads 4x0xC after fn bodies, .text 0x30 over slice (0x254); align 4 restores packed layout (see bta_dm_act note)
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/sys/bta_sys_main.c", extra_cflags=["-func_align 4"]),
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/sys/ptim.c", extra_cflags=["-func_align 4"]),
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/sys/utl.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/dm/bta_dm_act.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa file"]),
            # bta_dm_act.c: retail bte compiled with GC/3.0a5.2 (mwcc_41_60831) —
            # Wii/1.1 (mwcc_43_151) floats li-before-lis / mr-before-stb scheduling
            # on cback-dispatch stores (rssi/link_quality/new_link_key soft-cap,
            # KB ref:51910fc0cc); GC/3.0a5.2 reproduces retail byte-for-byte and
            # keeps all other functions in the unit at 100%. -func_align 4 matches
            # the bte family layout (retail packed, not 16-aligned) so the unit
            # .text fits the split budget.
            # bta_dm_api.c: retail bte compiled with GC/3.0a5.2 (see bta_dm_act /
            # btm_devctl notes); Wii/1.1 schedules mr-before-sth after the event
            # store and keeps the AddDevice loop counter in a volatile reg.
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/dm/bta_dm_api.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa file"]),
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/dm/bta_dm_main.c", extra_cflags=["-func_align 4"]),  # retail packed: -func_align 16 pads 0x98->0xA0, .text 0x8 over slice (0x160)
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/dm/bta_dm_pm.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa off"]),  # -ipa file reverses .text emission order vs retail
            # bta_hh_act.c: retail bte built with GC/3.0a5.2 (see bta_dm_act /
            # btm_devctl notes); Wii/1.1 lowers dense event switches to cmp
            # chains instead of jump tables and schedules li/stb differently.
            # -func_align 4 matches the bte family layout (retail packed, not
            # 16-aligned) and removes the spurious mtctr/bdnz loop nop.
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/hh/bta_hh_act.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # promoted 2026-08: -func_align 4 (bte-family packed convention) fixes bta_hh_cback 39.5%->100% and the 0x94 split overage; HID event enum corrected to hidh_api.h order (CTRL_DATC frees p_data) making .data byte+reloc exact — 18/18 FULL_MATCH (us-802e5ee8 cycle-certified) + data MATCH
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/hh/bta_hh_api.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa file"]),
            Object(Matching, "RVL_SDK/src/revolution/bte/bta/hh/bta_hh_main.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),
            Object(MatchingCodeOnly, "RVL_SDK/src/revolution/bte/bta/hh/bta_hh_utils.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),
            # btm_acl.c: retail bte built with GC/3.0a5.2 (see btm_devctl / bta_dm_act
            # notes); -func_align 4 matches the bte btm family (btm_sec/discovery)
            # and removes the spurious mtctr nop in small loops (KB ref:a62b281252).
            Object(NonMatching, "RVL_SDK/src/revolution/bte/stack/btm/btm_acl.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/btm/btm_dev.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa file"]),  # bte btm family: retail bte compiled with GC/3.0a5.2 (bta_dm_api/btm_devctl notes); -func_align 4 packs .text into the retail split budget
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/btm/btm_devctl.c", mw_version = "GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail bte built with GC 3.0a-family; -func_align 4 matches the bte btm family (btm_sec/discovery) and packs .text to the retail split budget; Wii/1.1 merges struct copies into lwz (see MWCC_CASES)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/btm/btm_discovery.c", extra_cflags=["-func_align 4"]),  # retail packed: -func_align 16 pads 0x78->0x80 and 0x130->0x140, .text 0x10 over slice (0x134)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/btm/btm_inq.c", mw_version = "GC/3.0a3.4", extra_cflags=["-func_align 4", "-ipa off"]),  # GC/3.0a3.4 reproduces the BTM_StartInquiry retail constant-hoist (li r4,1 into the inqparms copy) byte-for-byte; a5.2 allocates r4 as the copy-pair reg and cannot hoist (MWCC_CASES constant-hoist note). -func_align 4 / -ipa off avoid the scheduling NOPs before mtctr-counted loops. wave-i forced A/B: -ipa off 20/25, default 14/25
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/btm/btm_main.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/btm/btm_pm.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail bte family is packed (no 16-byte fn padding); -func_align 4 packs .text into the split budget (MWCC_CASES btm_devctl/btm_inq notes)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/btm/btm_sco.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail bte built with GC 3.0a-family (see btm_devctl/btm_inq); -func_align 4 removes the spurious ori nop before mtctr-counted loops and matches the bte btm family layout (MWCC_CASES btm_sco notes)
            Object(NonMatching, "RVL_SDK/src/revolution/bte/stack/btm/btm_sec.c", mw_version = "GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail bte built with GC 3.0a-family (see btm_devctl/btm_inq); -func_align 4 matches retail's 4-aligned functions and packs .text into the split budget (MWCC_CASES btm_devctl size row); Wii/1.1 merges byte-copies into lwz and schedules li/stb differently; -ipa file (default) keeps forward TU function/pool emission vs retail (dropping -ipa off; see l2c_api.c/hidh_api.c MWCC_CASES)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/btu/btu_hcif.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa file"]),
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/btu/btu_init.c", extra_cflags=["-func_align 4"]),  # wave-i A/B: default 2/2 == -ipa off 2/2
                                                                                                                                                                                                            Object(Matching, "RVL_SDK/src/revolution/bte/stack/wbt/wbt_ext.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail bte built with GC/3.0a5.2 (bte family, see bta_dm_act/btm_devctl notes); volatile handle keeps the failure-path handle=0 store so the 0 lives in r31 across calls — FULL_MATCH
            # gap_api.c: retail bte compiled with GC/3.0a5.2 (bte family, see
            # bta_dm_act/btm_devctl notes); Wii/1.1 floats li-before-addi on the
            # callback/trace stores in GAP_Init (KB ref:51910fc0cc).
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/gap/gap_api.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/gap/gap_conn.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/gap/gap_utils.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa off"]),  # retail bte built with GC 3.0a-family; with the current retail relocs -ipa off 6/6, default 2/6, -inline noauto 2/6
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/hcic/hcicmds.c", mw_version="GC/3.0a5.2", extra_cflags=["-O4", "-func_align 4"]),  # retail prologue scheme: individual stw for <=4 saved regs, _savegpr for >=5 (see MWCC_CASES); -O4,s would emit _savegpr for 3-4 regs, breaking inquiry/hold_mode/park_mode/set_host_buf_size. Tradeoff: copy-loop funcs (write_cur_iac_lap) unroll under -O4.
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/hid/hidd_api.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/hid/hidd_conn.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/hid/hidd_mgmt.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/hid/hidd_pm.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa file"]),  # retail bte built with GC 3.0a-family (see bta_hh_act/btm_devctl notes); Wii/1.1 lowers the {0,2,3} set_now dispatch to a linear cmpwi chain instead of the retail cmpwi/bge tree; -func_align 4 packs the unit .text into the retail split (retail packed, not 16-aligned)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/hid/hidh_api.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail bte built with GC 3.0a-family (see hidh_conn.c note); -func_align 4 removes the scheduling ori r0,r0,0 nop before mtctr-counted loops; -ipa off reverses the TU function/pool emission order vs retail (pooled-string immediates in HID_HostWriteDev / HID_HostSetSecurityLevel shift), so the unit needs -ipa file (forward pool) — same fix as l2c_api.c
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/hid/hidh_conn.c", mw_version = "GC/3.0a3.4", extra_cflags=["-func_align 4", "-ipa off"]),  # current retail relocs: -ipa off 16/16, default 4/16, -inline noauto 2/16. FLAG TEST a3.4
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/l2cap/l2c_api.c", mw_version = "GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail l2cap built with GC 3.0a-family (see btm_devctl/btm_inq/l2c_csm); -ipa off reverses the TU string-pool emission order vs retail (pooled-string immediates in DataWrite/Register/ConnectReq/ConnectRsp shift), so the unit needs -ipa file (forward pool) — verified 0 regressions on all 12 matched functions; Wii/1.1 schedules mr-before-stb floats on the ConfigReq fcr_present store (MWCC_CASES 7c2/gap_conn)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/l2cap/l2c_csm.c", mw_version = "GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa off"]),  # retail l2cap built with GC 3.0a-family (see btm_devctl/btm_inq/l2c_link); Wii/1.1 lowers dense event switches to signed cmpwi equality chains instead of the retail subi/cmplwi jump table and selects SDA21 addressing for l2cb (see MWCC_CASES bta_hh/bte units); wave-i forced A/B: -ipa off 11/11, default 0/11 (reloc drift on 11/11)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/l2cap/l2c_link.c", mw_version = "GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail bte built with GC 3.0a-family, packed (no 16-byte fn padding); default -func_align 16 blows the split; -ipa off reversed TU function/pool emission vs retail (pooled-string immediates in check_send_pkts/timeout shifted), so the unit needs default -ipa file (forward pool) — same fix as l2c_api.c/hidh_api.c (see MWCC_CASES §8 hidh_api)
            Object(NonMatching, "RVL_SDK/src/revolution/bte/stack/l2cap/l2c_main.c", mw_version = "GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail bte built with GC 3.0a-family (see btm_devctl/btm_inq/l2c_csm/l2c_utils); Wii/1.1 lowers the sparse event switch to a linear cmpwi chain (retail: cmpwi/bge tree) and schedules the held-packets decrement store-before-test; -func_align 4 packs the unit (no 16-byte fn padding). Unit .text is 8 bytes over the split until process_l2cap_cmd is matched (currently +8 under this compiler)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/l2cap/l2c_utils.c", mw_version = "GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail l2cap built with GC 3.0a-family (see btm_devctl/btm_inq); retail l2c_utils is 4-aligned (zero fn padding) — -func_align 16 inserts alignment ori nops (l2cu_allocate_lcb/l2cu_lcb_disconnecting) and 160B of padding, blowing the split once echo loops are inlined; Wii/1.1 merges the indexed pool load into lbzu (l2cu_find_ccb_by_cid) and inserts an mtctr-loop nop (l2cu_lcb_disconnecting)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/rfcomm/port_api.c"),
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/rfcomm/port_rfc.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail rfcomm built packed with GC 3.0a-family (see port_utils.c / rfc_utils.c); -ipa off reversed the TU function/pool emission order vs retail (pooled-string immediates in PORT_PortNegCnf / PORT_FlowInd shift by 0x40), so the unit needs -ipa file (forward pool) — same fix as hidh_api.c §8 / l2c_api.c; Wii/1.1 floats stb/rlwinm order in PORT_ControlCnf/PORT_LineStatusInd (retail test-before-store)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/rfcomm/port_utils.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail bte built packed with GC 3.0a-family (see bta_hh_api/btm_inq); Wii/1.1 schedules the port_find_dlci_port return mr after the stb (retail mr-before-stb) and inflates select_mtu/flow_control_peer; -ipa off reversed the TU string pool (MWCC_CASES l2c_api / hidh_api)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/rfcomm/rfc_l2cap_if.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail rfcomm built with GC 3.0a-family (see rfc_utils.c / rfc_mx_fsm.c); Wii/1.1 schedules the rfcomm_l2cap_if_init callback-struct stores with base-lis-first and an early stwu (retail hoists all lis, then stwu merges base+0x14)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/rfcomm/rfc_mx_fsm.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail pool forward-ordered: -ipa off reverses the -str reuse string pool (MWCC_CASES l2c_api / hidh_api)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/rfcomm/rfc_port_fsm.c", mw_version = "GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # retail bte built with GC 3.0a-family (see rfc_utils.c / btm_devctl); -func_align 4 removes inter-fn padding that blows the split (rfc_port_if pattern)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/rfcomm/rfc_port_if.c", mw_version = "GC/3.0a3.4", extra_cflags=["-func_align 4", "-ipa file"]),  # retail rfcomm built packed (no 16-byte fn padding); default -func_align 16 adds 0x3C of inter-fn padding and blows the split; GC/3.0a3.4 reproduces the RFCOMM_FlowReq call-arg schedule (12/12 FULL_MATCH, split 0x52C exact)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/rfcomm/rfc_ts_frames.c", mw_version="GC/3.0a3.4", extra_cflags=["-func_align 4", "-ipa off"]),  # retail rfcomm built packed with GC 3.0a-family (see rfc_utils.c / rfc_mx_fsm.c); Wii/1.1 + -func_align 16 insert ori r0,r0,0 before the rfc_send_test shift loop and float mr/li arg setup in rfc_send_fcon/fcoff; wave-i forced A/B: -ipa off 15/15, default 13/15
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/rfcomm/rfc_utils.c", mw_version = "GC/3.0a3.4", extra_cflags=["-func_align 4", "-ipa file"]),  # -ipa file (forward pool): -ipa off reversed the TU function/pool emission order, shifting pooled-string immediates in rfc_port_closed (0x68/0x54/0x10 vs 0x18/0x28/0x3c) - us-80305588 FULL_MATCH at 100%; -func_align 16 variant inserts scheduling NOPs (keep 4)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/sdp/sdp_api.c", mw_version="GC/3.0a3.4", extra_cflags=["-func_align 4"]),  # wave-i forced-rebuild A/B: default 9/9 == -ipa off 9/9; retail sdp built
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/sdp/sdp_db.c", mw_version="GC/3.0a3.4", extra_cflags=["-func_align 4", "-ipa file"]),  # retail sdp built with GC 3.0a-family, packed (see sdp_utils / btm_inq notes)
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/sdp/sdp_discovery.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa off"]),  # retail sdp built with GC 3.0a-family, packed (see sdp_utils / sdp_db notes); Wii/1.1 -func_align 16 + IPA inserts an alignment ori r0,r0,0 before the ARRAY_TO_STREAM loop in sdpu_build_uuid_seq; wave-i forced A/B: -ipa off 8/10, default 4/10
            Object(NonMatching, "RVL_SDK/src/revolution/bte/stack/sdp/sdp_main.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa off"]),  # forced-rebuild A/B with current retail: -ipa off 10/11, default -ipa file 0/11, -inline noauto 0/11
            Object(NonMatching, "RVL_SDK/src/revolution/bte/stack/sdp/sdp_server.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4"]),  # wave-i A/B: default 0/4 == -ipa off 0/4; retail sdp built
            Object(Matching, "RVL_SDK/src/revolution/bte/stack/sdp/sdp_utils.c", mw_version="GC/3.0a5.2", extra_cflags=["-func_align 4", "-ipa file"]),  # retail bte built with GC 3.0a-family, -func_align 4 and no IPA (see MWCC_CASES btm_inq / l2c_utils)
        ],
    ),
    DolphinLib(
        "cx",
        [
            Object(NonMatching, "RVL_SDK/src/revolution/cx/CXStreamingUncompression.c"),
            Object(Matching, "RVL_SDK/src/revolution/cx/CXUncompression.c"),
            Object(Matching, "RVL_SDK/src/revolution/cx/CXSecureUncompression.c"),
        ],
    ),
    DolphinLib(
        "db",
        [
            Object(Matching, "RVL_SDK/src/revolution/db/db.c"),
        ],
    ),
    DolphinLib(
        "dsp",
        [
            Object(Matching, "RVL_SDK/src/revolution/dsp/dsp.c"),
            Object(Matching, "RVL_SDK/src/revolution/dsp/dsp_debug.c"),
            Object(Matching, "RVL_SDK/src/revolution/dsp/dsp_task.c"),
        ],
    ),
    DolphinLib(
        "dvd",
        [
            Object(Matching, "RVL_SDK/src/revolution/dvd/dvdfs.c"),
            Object(Matching, "RVL_SDK/src/revolution/dvd/dvd.c"),
            Object(Matching, "RVL_SDK/src/revolution/dvd/dvdqueue.c"),
            Object(Matching, "RVL_SDK/src/revolution/dvd/dvderror.c"),
            Object(Matching, "RVL_SDK/src/revolution/dvd/dvdidutils.c"),
            Object(Matching, "RVL_SDK/src/revolution/dvd/dvdFatal.c"),
            Object(Matching, "RVL_SDK/src/revolution/dvd/dvdDeviceError.c"),
            Object(Matching, "RVL_SDK/src/revolution/dvd/dvd_broadway.c"),
        ],
    ),
    DolphinLib(
        "enc",
        [
            Object(Matching, "RVL_SDK/src/revolution/enc/encutility.c"),
            Object(Matching, "RVL_SDK/src/revolution/enc/encunicode.c"), #EU/US only
            Object(Matching, "RVL_SDK/src/revolution/enc/encjapanese.c", shift_jis = False, extra_cflags=["-enc UTF8"]), #JP only
        ],
    ),
    DolphinLib(
        "esp",
        [
            Object(Matching, "RVL_SDK/src/revolution/esp/esp.c"),
        ],
    ),
    DolphinLib(
        "euart",
        [
            Object(Matching, "RVL_SDK/src/revolution/euart/euart.c"),
        ],
    ),
    DolphinLib(
        "exi",
        [
            Object(Matching, "RVL_SDK/src/revolution/exi/EXIBios.c", extra_cflags=["-schedule off"]),  # retail EXIBios emits strict source-order code (see MWCC_CASES exi/EXIBios note); -schedule off makes all 17 matched fns byte-identical
            Object(Matching, "RVL_SDK/src/revolution/exi/EXIUart.c"),
            Object(Matching, "RVL_SDK/src/revolution/exi/EXICommon.c"),
        ],
    ),
    DolphinLib(
        "fs",
        [
            Object(Matching, "RVL_SDK/src/revolution/fs/fs.c"),
        ],
    ),
    DolphinLib(
        "gx",
        [
            Object(Matching, "RVL_SDK/src/revolution/gx/GXInit.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/gx/GXFifo.c"),
            Object(Matching, "RVL_SDK/src/revolution/gx/GXAttr.c"),
            Object(Matching, "RVL_SDK/src/revolution/gx/GXMisc.c"),
            Object(Matching, "RVL_SDK/src/revolution/gx/GXGeometry.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/gx/GXFrameBuf.c"),
            Object(Matching, "RVL_SDK/src/revolution/gx/GXLight.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/gx/GXTexture.c"),
            Object(Matching, "RVL_SDK/src/revolution/gx/GXBump.c", mw_version = "Wii/1.0", extra_cflags=["-inline noauto"]),
            Object(Matching, "RVL_SDK/src/revolution/gx/GXTev.c"),
            Object(Matching, "RVL_SDK/src/revolution/gx/GXPixel.c"),
            Object(Matching, "RVL_SDK/src/revolution/gx/GXDisplayList.c"),
            Object(Matching, "RVL_SDK/src/revolution/gx/GXTransform.c"),
            Object(Matching, "RVL_SDK/src/revolution/gx/GXPerf.c"),
        ],
    ),
    {
        "lib": "homebuttonLib",
        "mw_version": sdk_hbm_compiler,
        "src_dir": "libs",
        "cflags": cflags_hbm,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "RVL_SDK/src/revolution/hbm/HBMFrameController.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/HBMAnmController.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/HBMGUIManager.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/HBMController.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/HBMRemoteSpk.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/HBMAxSound.cpp", link_transform={
                # mwldeppc symbol-hash collision: the HBMSEQ* names are
                # unresolvable in the full link at the current symbol scale.
                # The link uses a renamed *.link.o copy; the compiled object
                # (objdiff / split checks) keeps the retail names.
                "renames": [
                    ("HBMSEQInit", "hbmseq_fix_Init"),
                    ("HBMSEQQuit", "hbmseq_fix_Quit"),
                    ("HBMSEQSetState", "hbmseq_fix_SetState"),
                    ("HBMSEQRunAudioFrame", "hbmseq_fix_RunAudioFrame"),
                    ("HBMSEQAddSequence", "hbmseq_fix_AddSequence"),
                    ("HBMSEQRemoveSequence", "hbmseq_fix_RemoveSequence"),
                    ("HBMSEQGetState", "hbmseq_fix_GetState"),
                    ("HBMSEQSetVolume", "hbmseq_fix_SetVolume"),
                ],
            }),
            Object(Matching, "RVL_SDK/src/revolution/hbm/HBMCommon.cpp"),
            Object(NonMatching, "RVL_SDK/src/revolution/hbm/HBMBase.cpp", extra_cflags=["-RTTI off"]),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_animation.cpp"),
            Object(
                Matching,
                "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_arcResourceAccessor.cpp",
                mw_version = "Wii/1.0a" if sdk_hbm_version > 20090303 else sdk_hbm_compiler), # Only matches on 1.0a in EU/US
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_bounding.cpp", link_transform={
                # Retail declares __sinit_\lyt_bounding_cpp as a global symbol
                # (symbols.txt, FORCEACTIVE in ldscript.lcf); MWCC emits the
                # auto-generated sinit as local. Globalize on the link-only copy.
                "globalize": [r"__sinit_\lyt_bounding_cpp"],
            }),
            Object(NonMatching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_common.cpp"),  # demoted 2026-08: DrawQuad detail 68 structural — re-match before promoting
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_drawInfo.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_group.cpp"),
            Object(NonMatching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_layout.cpp"),
            Object(NonMatching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_material.cpp"),
            Object(NonMatching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_pane.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_picture.cpp", extra_cflags=["-func_align 4"]),  # retail lyt_picture packed at 4-byte fn alignment (Append at 0x250 after 0x24C); 16-align + 2 WIP bodies blows the split
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_resourceAccessor.cpp"),
            Object(NonMatching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_textBox.cpp", extra_cflags=["-func_align 4"]),  # fit split: 16-align + WIP DrawSelf dtor-call bloat overruns 0x1450
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_window.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/math/math_triangular.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_binaryFileFormat.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_CharStrmReader.cpp"),
            Object(NonMatching, "RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_CharWriter.cpp"),  # demoted 2026-08: ctor + SetupGX + SetupGXWithColorMapping structural — re-match before promoting
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_Font.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_LinkList.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_list.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_ResFont.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_ResFontBase.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_TagProcessorBase.cpp"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_TextWriterBase.cpp", extra_cflags=["-func_align 4"]),  # fit split: 16-align overruns 0x5470 (retail packed align 4; 2 PrintImpl bodies reg-swap-only; cf. lyt_picture/lyt_textBox)
            Object(Matching, "RVL_SDK/src/revolution/hbm/mix.c"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/syn.c"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/synctrl.c"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/synenv.c"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/synmix.c"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/synpitch.c"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/synsample.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/hbm/synvoice.c"),
            Object(Matching, "RVL_SDK/src/revolution/hbm/seq.c", extra_cflags=["-inline noauto"], link_transform={
                # See HBMAxSound.cpp: link-only rename of the HBMSEQ* symbols
                # (definitions here, references in HBMAxSound.o) to dodge the
                # mwldeppc symbol-hash collision in the full link.
                "renames": [
                    ("HBMSEQInit", "hbmseq_fix_Init"),
                    ("HBMSEQQuit", "hbmseq_fix_Quit"),
                    ("HBMSEQSetState", "hbmseq_fix_SetState"),
                    ("HBMSEQRunAudioFrame", "hbmseq_fix_RunAudioFrame"),
                    ("HBMSEQAddSequence", "hbmseq_fix_AddSequence"),
                    ("HBMSEQRemoveSequence", "hbmseq_fix_RemoveSequence"),
                    ("HBMSEQGetState", "hbmseq_fix_GetState"),
                    ("HBMSEQSetVolume", "hbmseq_fix_SetVolume"),
                ],
            }),
        ],
    },
    DolphinLib(
        "ipc",
        [
            Object(Matching, "RVL_SDK/src/revolution/ipc/ipcMain.c"),
            Object(Matching, "RVL_SDK/src/revolution/ipc/ipcclt.c"),
            Object(Matching, "RVL_SDK/src/revolution/ipc/memory.c"),
            Object(Matching, "RVL_SDK/src/revolution/ipc/ipcProfile.c"),
        ],
    ),
    DolphinLib(
        "kpad",
        [
            Object(NonMatching, "RVL_SDK/src/revolution/kpad/KPAD.c", mw_version="Wii/1.0a"),  # Wii/1.0a (=1.0RC1): 12/29 vs 11/29 under Wii/1.1; 1.5+ regress
        ],
    ),
    DolphinLib(
        "mem",
        [
            Object(Matching, "RVL_SDK/src/revolution/mem/mem_heapCommon.c"),
            Object(Matching, "RVL_SDK/src/revolution/mem/mem_expHeap.c"),
            Object(Matching, "RVL_SDK/src/revolution/mem/mem_frameHeap.c"),
            Object(Matching, "RVL_SDK/src/revolution/mem/mem_allocator.c"),
            Object(Matching, "RVL_SDK/src/revolution/mem/mem_list.c"),
        ],
    ),
    DolphinLib(
        "mix",
        [
            Object(Matching, "RVL_SDK/src/revolution/mix/mix.c"),
            Object(Matching, "RVL_SDK/src/revolution/mix/remote.c"),
        ],
    ),
    DolphinLib(
        "mtx",
        [
            Object(Matching, "RVL_SDK/src/revolution/mtx/mtx.c"),
            Object(Matching, "RVL_SDK/src/revolution/mtx/mtxvec.c"),
            Object(Matching, "RVL_SDK/src/revolution/mtx/mtx44.c"),
            Object(Matching, "RVL_SDK/src/revolution/mtx/vec.c"),
            Object(Matching, "RVL_SDK/src/revolution/mtx/quat.c"),
        ],
    ),
    DolphinLib(
        "nand",
        [
            Object(Matching, "RVL_SDK/src/revolution/nand/nand.c"),
            Object(Matching, "RVL_SDK/src/revolution/nand/NANDOpenClose.c", extra_cflags=["-inline noauto"]),
            Object(Matching, "RVL_SDK/src/revolution/nand/NANDCore.c"),
            Object(Matching, "RVL_SDK/src/revolution/nand/NANDCheck.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/nand/NANDLogging.c", extra_cflags=["-inline noauto"]),
        ],
    ),
    DolphinLib(
        "os",
        [
            Object(Matching, "RVL_SDK/src/revolution/os/OS.c"),  # promoted 2026: 20/20 FULL_MATCH — MemClear flush needs left-assoc `(u8*)mem + size - 0x40000` (r30 coalesce; parens give r0 scratch)
            Object(Matching, "RVL_SDK/src/revolution/os/OSAlarm.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSAlloc.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSArena.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSAudioSystem.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSCache.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSContext.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSError.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/os/OSExec.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSFatal.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSFont.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSInterrupt.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSLink.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSMessage.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSMemory.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSMutex.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSReboot.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSReset.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSRtc.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSSync.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSThread.c"),  # promoted 2026: 23/23 FULL_MATCH, split PASS (hexdiff --all)
            Object(Matching, "RVL_SDK/src/revolution/os/OSTime.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSUtf.c", mw_version = "GC/3.0a5.2"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSIpc.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSStateTM.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/__start.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSPlayRecord.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSStateFlags.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSNet.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSNandbootInfo.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/os/OSPlayTime.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSCrc.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/OSLaunch.c"),
            Object(Matching, "RVL_SDK/src/revolution/os/__ppc_eabi_init.c", extra_cflags=["-O1,p", "-inline noauto"]),  # -inline noauto: keeps the -O4 re-raised __init_cpp out of line (retail keeps a 0x20 bl trampoline in __init_user); unit is -O1,p so __init_user tail-call fold is keyed to the global -opt level; -O1,p keeps its 0x20 frame while the sibling pragmas (source) re-raise __init_cpp/exit to -O4 codegen (MWCC_CASES __init_user entry)
        ],
    ),
    DolphinLib(
        "pad",
        [
            Object(Matching, "RVL_SDK/src/revolution/pad/Pad.c"),
        ],
    ),
    DolphinLib(
        "sc",
        [
            Object(Matching, "RVL_SDK/src/revolution/sc/scsystem.c"),
            Object(Matching, "RVL_SDK/src/revolution/sc/scapi.c"),
            Object(Matching, "RVL_SDK/src/revolution/sc/scapi_prdinfo.c"),
        ],
        "Wii/1.0a",
    ),
    DolphinLib(
        "si",
        [
            Object(NonMatching, "RVL_SDK/src/revolution/si/SIBios.c"),
            Object(Matching, "RVL_SDK/src/revolution/si/SISamplingRate.c"),
        ],
    ),
    DolphinLib(
        "tpl",
        [
            Object(Matching, "RVL_SDK/src/revolution/tpl/TPL.c"),
        ],
    ),
    DolphinLib(
        "usb",
        [
            Object(Matching, "RVL_SDK/src/revolution/usb/usb.c"),
        ],
    ),
    DolphinLib(
        "vi",
        [
            Object(NonMatching, "RVL_SDK/src/revolution/vi/vi.c"),
            Object(Matching, "RVL_SDK/src/revolution/vi/i2c.c"),
            Object(NonMatching, "RVL_SDK/src/revolution/vi/vi3in1.c"),
        ],
    ),
    DolphinLib(
        "wenc",
        [
            Object(Matching, "RVL_SDK/src/revolution/wenc/wenc.c", mw_version = "GC/3.0a5.2", extra_cflags=["-func_align 16"]),
        ],
    ),
    DolphinLib(
        "wpad",
        [
            Object(NonMatching, "RVL_SDK/src/revolution/wpad/WPAD.c", mw_version="Wii/1.0a"),  # Wii/1.0a (=1.0RC1): 65/77 vs 64/77 under Wii/1.1 (__wpadCalcRadioQuality); WPADHIDParser stays default (1.1 sums higher)
            Object(NonMatching, "RVL_SDK/src/revolution/wpad/WPADHIDParser.c"),
            Object(Matching, "RVL_SDK/src/revolution/wpad/WPADEncrypt.c"),
            Object(Matching, "RVL_SDK/src/revolution/wpad/WPADMem.c"),
            Object(Matching, "RVL_SDK/src/revolution/wpad/debug_msg.c"),
        ],
    ),
    DolphinLib(
        "wud",
        [
            Object(NonMatching, "RVL_SDK/src/revolution/wud/WUD.c",
                   extra_cflags=["-O4,p", "-inline auto", "-func_align 4"]),
            Object(Matching, "RVL_SDK/src/revolution/wud/WUDHidHost.c"),
            Object(Matching, "RVL_SDK/src/revolution/wud/debug_msg.c"),
        ],
    ),
    criwareLib(
        "libadxwii",
        [
            Object(Matching, "CriWare/src/adx/adxf/adx_fini.c", extra_cflags=["-O4,s"]),
            Object(NonMatching, "CriWare/src/adx/adxf/adx_fs.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxf/adx_fcch.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/adx_fsvr.c"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_inis.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/adx_lsc.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/adx_mng.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/adx_sfa.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_sjd.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_stmc.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/adx_tlk2.c", mw_version = "Wii/1.1"),  # retail adx_tlk2 is Wii/1.1-built: adxt_StartAfs 96.8% soft-cap (3 structural, ~50 GC experiments incl all 9 GC compilers) -> 100% byte-identical on Wii/1.1 (MWCC_CASES 7d2-style store schedule); unit 3/3 FULL_MATCH, 0 regressions
            Object(NonMatching, "CriWare/src/adx/adxt/adx_tlk.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_tsvr.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_xpnd.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/adx_amp.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/adx_bahx.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_baif.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_bsc.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_bwav.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/adx_crs.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_dcd5.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_dcd.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/adx_errs.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/ahx/ahx_ftbl.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/ahx/ahx_link.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/ahx/ahx_mflt_c.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/ahx/ahx_mwin2_c.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/ahx/ahx_sbf2.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/ahx/ahx_sbf.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/ahx/ahx_sjd.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/ahx/ahx_wtbl.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/ahx/adx_hdr.c", mw_version = "Wii/1.1", extra_cflags=["-inline noauto"]),  # wave-i A/B: -inline off 2/3 (ADX_DecodeHeader 26%, split +8), -inline auto 2/3 (0%, split +0xCC), -inline noauto 3/3 (100%, split exact)
            Object(Matching, "CriWare/src/adx/ahx/ahx_atbl.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/ahx/ahx_bsr.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/ahx/ahx_cmn.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/ahx/ahx_dcd.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/cricfg/cfg_lib.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/cvfs/cri_cvfs.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/gcci/gcci.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/gcci/gcci_sub.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/lsc/lsc_err.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/lsc/lsc_ini.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/lsc/lsc_svr.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/lsc/lsc.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/lsc/lsc_crs.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/mfci/mfci.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/sj/sj_mem.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/sj/sj_rbf.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/sj/sj_uni.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/sj/sj_utl.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/sj/sj_crs.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/sj/sj_err.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/svm/svm.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_dcd3.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/adx_bsps.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/adx_bau.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/wiirna/rna_crs.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/wiirna/rna_err.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/wiirna/ax_rna.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/adx/adxt/srcwii/adx_mwii.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/srcwii/adx_suwii.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/adxt/srcwii/adx_rnawii.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/adx/std/cri_crw_std.c", mw_version = "Wii/1.1"),
        ],
    ),
    criwareLib(
        "libmwsfdwii",
        [
            Object(NonMatching, "CriWare/src/sofdec/cft/srcgc/cftyp422_ppc.c"),
            Object(Matching, "CriWare/src/sofdec/cft/cft_common.c"),
            Object(NonMatching, "CriWare/src/sofdec/mwply/mwsfdfrm.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/mwply/mwsfdrna.c"),
            Object(Matching, "CriWare/src/sofdec/mwply/mwsfdrsc.c"),
            Object(NonMatching, "CriWare/src/sofdec/mwply/mwsfdsl.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/mwply/mwsfdsvm.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/mwply/mwstm.c"),
            Object(Matching, "CriWare/src/sofdec/mwply/mwsfdsee.c"),
            Object(NonMatching, "CriWare/src/sofdec/mwply/mwsfdsfx.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/mwply/mwsfdcre.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/mwply/mwsfdlib.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/mwply/mwsfdply.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/mwply/mwsfdset.c", mw_version="Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/mwply/mwsfdsvr.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/mwply/mwsfdsst.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/mwply/mwsfx_Y84C44.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/mwply/code_803A3AE4.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_bdec.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_cdec.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_cmc.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_dec.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/mpv/mpv_deli.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_emp.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/mpv/mpv_err.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_frm.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/mpv/mpv_get.c", mw_version="GC/3.0a5.2", extra_cflags=["-use_lmw_stmw off"]),  # retail mpv_get: individual stw saves (MPV_GetPicAtr counted-loop frame); the lib-level -use_lmw_stmw on would emit stmw for the whole-function optimize_for_size frame
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_hdec.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_lib.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_mc.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_vlc.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_umc.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_mcy.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/mpv/mpv_m2v.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpvabdec.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mpv/mpv_slice.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/dct/dct_ac.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/dct/dct_isr.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/dct/dct_ver.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/memcpy/mcp_not.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mps/mps_dec.c", mw_version="GC/3.0a5.2"),  # FQ-061: Wii/1.1 trades mpsdec_DecOneHd for MPSDEC_DecHdMpeg1; decide after the rest of the unit
            Object(Matching, "CriWare/src/sofdec/sfdcore/mps/mps_del.c", mw_version="GC/3.0a5.2"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/mps/mps_get.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/mps/mps_lib.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_adxt.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfd/sfd_aoap.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_buf.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfd/code_803BFD20.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfd/sfd_con.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_hds.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_lib.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfd/sfd_mem.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_mps.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_mpv.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_mpvf.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_pl2.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_ply.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_pts.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_see.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfd/sfd_set.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_tim.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfd/sfd_trn.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfd/sfd_uo.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfd/sfd_vom.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfd/sfd_tmr.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfd/sfd_tst.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfd/sfd_seeki.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfh/sfh_local.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfh/sfh_main.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/sfh/sfh_ver1.c", mw_version = "Wii/1.1"),
            Object(NonMatching, "CriWare/src/sofdec/sfdcore/sfh/sfh_ver2.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/uty/cmptime.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/uty/memcpyd.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/uty/memsetd.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/uty/muldiv.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/uty/muldivr.c"),
            Object(Matching, "CriWare/src/sofdec/sfdcore/uty/uty_tmr.c", mw_version = "Wii/1.1"),  # retail: Wii/1.1 — materializes the p2 base (addi r3,r31,8) before both pair stores in UTY_InitTmr; GC/3.0a5.2 folds to 12(r31) displacement stores (MWCC_CASES "UTY_InitTmr p2 base")
            Object(Matching, "CriWare/src/sofdec/sfx/sfx_set.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfx/sfx_cnv.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfx/sfx_inf.c"),
            Object(NonMatching, "CriWare/src/sofdec/sfx/sfx_lib.c", mw_version = "Wii/1.1"),
            Object(Matching, "CriWare/src/sofdec/sfx/sfx_alp.c", mw_version = "Wii/1.1"),  # retail sfx_alp is Wii/1.1-built: SFXA_Create constant-store schedule byte-identical only under Wii/1.1
            Object(NonMatching, "CriWare/src/sofdec/sfx/sfx_zmv.c", mw_version = "Wii/1.1"),  # retail sfx_zmv is Wii/1.1-built: SFXZ_SetTagInf/SFXZ_Destroy/sfxzmv_SetTagGrp byte-identical only under Wii/1.1 (GC/3.0a5.2 reorders the constant store after the first param store); SFXZ_Init stays byte-identical on both
            Object(Matching, "CriWare/src/sofdec/sfx/sfx_sud.c"),
            Object(Matching, "CriWare/src/sofdec/sfx/sfx_cnv_to_Y84C44.c"),
            Object(Matching, "CriWare/src/sofdec/sud/sud_lib.c", mw_version = "Wii/1.1"),
        ],
        mw_version="Wii/1.1",  # census 2026-12-01: Wii/1.1 matches mwsfdsst/mwsfdset and raises 11 sfdcore units; mpv_get/mps_del/mps_dec stay GC (byte-exact / FQ-061)
    ),
    nw4rLib(
        "libnw4r_db",
        [
            Object(Matching, "nw4r/src/db/db_console.cpp"),
            Object(Matching, "nw4r/src/db/db_DbgPrintBase.cpp"),
            Object(NonMatching, "nw4r/src/db/db_assert.cpp"),
        ],
    ),
    nw4rLib(
        "libnw4r_dw",
        [
            Object(Matching, "nw4r/src/dw/dw_Window.cpp"), #Stupid
        ]
    ),
    nw4rLib(
        "libnw4r_g3d",
        [
            Object(Matching, "nw4r/src/g3d/res/g3d_rescommon.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resdict.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resfile.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resmdl.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resshp.cpp"),
            Object(NonMatching, "nw4r/src/g3d/res/g3d_restev.cpp"),
            # Demoted 2026-11-17: literals replace the hand-built .sdata2 pool; the compiler pool differs
            # from retail only in where 0.0f/1.0f sit (retail pools them before GetLyrRate's 0.6, which
            # points at an earlier function the linker stripped and this source does not have yet).
            Object(NonMatching, "nw4r/src/g3d/res/g3d_resmat.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resvtx.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_restex.cpp"),
            Object(NonMatching, "nw4r/src/g3d/res/g3d_resnode.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resanm.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resanmclr.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resanmtexpat.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resanmtexsrt.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resanmchr.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_reslightset.cpp"),
            Object(NonMatching, "nw4r/src/g3d/res/g3d_resanmamblight.cpp"),
            Object(NonMatching, "nw4r/src/g3d/res/g3d_resanmlight.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resanmfog.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resanmcamera.cpp"),
            Object(Matching, "nw4r/src/g3d/res/g3d_resanmscn.cpp"),
            Object(Matching, "nw4r/src/g3d/g3d_transform.cpp"),
            Object(Matching, "nw4r/src/g3d/g3d_anmvis.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_anmclr.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_anmtexpat.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_anmtexsrt.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_anmchr.cpp"),
            Object(Matching, "nw4r/src/g3d/g3d_anmshp.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_anmscn.cpp"),
            Object(Matching, "nw4r/src/g3d/g3d_obj.cpp"),
            Object(Matching, "nw4r/src/g3d/g3d_anmobj.cpp"),
            Object(NonMatching, "nw4r/src/g3d/platform/g3d_gpu.cpp"),
            Object(Matching, "nw4r/src/g3d/platform/g3d_cpu.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_state.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_draw1mat1shp.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_calcview.cpp"),
            Object(Matching, "nw4r/src/g3d/g3d_dcc.cpp"),
            Object(Matching, "nw4r/src/g3d/g3d_workmem.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_calcworld.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_draw.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_camera.cpp"),
            Object(NonMatching, "nw4r/src/g3d/dcc/g3d_basic.cpp"),
            Object(NonMatching, "nw4r/src/g3d/dcc/g3d_maya.cpp"),
            Object(NonMatching, "nw4r/src/g3d/dcc/g3d_xsi.cpp"),
            Object(NonMatching, "nw4r/src/g3d/dcc/g3d_3dsmax.cpp"),
            Object(Matching, "nw4r/src/g3d/g3d_scnobj.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_scnroot.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_scnmdlsmpl.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_scnmdl.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_scnmdlexpand.cpp"),
            Object(Matching, "nw4r/src/g3d/g3d_calcmaterial.cpp"),

            Object(NonMatching, "nw4r/src/g3d/g3d_init.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_scnproc.cpp"),
            Object(Matching, "nw4r/src/g3d/g3d_fog.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_light.cpp"),
            Object(NonMatching, "nw4r/src/g3d/g3d_calcvtx.cpp"),
        ],
    ),
    nw4rLib(
        "libnw4r_lyt",
        [
            Object(Matching, "nw4r/src/lyt/lyt_init.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_pane.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_group.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_layout.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_picture.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_textBox.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_window.cpp"),
            Object(Matching, "nw4r/src/lyt/lyt_bounding.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_material.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_texMap.cpp"),
            Object(Matching, "nw4r/src/lyt/lyt_drawInfo.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_animation.cpp"),
            Object(Matching, "nw4r/src/lyt/lyt_resourceAccessor.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_arcResourceAccessor.cpp"),
            Object(NonMatching, "nw4r/src/lyt/lyt_common.cpp"),
            Object(Matching, "nw4r/src/lyt/lyt_util.cpp"),
        ],
    ),
    nw4rLib(
        "libnw4r_math",
        [
            Object(NonMatching, "nw4r/src/math/math_arithmetic.cpp"),
            Object(Matching, "nw4r/src/math/math_triangular.cpp"),
            Object(NonMatching, "nw4r/src/math/math_types.cpp"),
            Object(NonMatching, "nw4r/src/math/math_geometry.cpp"),
        ],
    ),
    nw4rLib(
        "libnw4r_snd",
        [
            Object(NonMatching, "nw4r/src/snd/snd_AxManager.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_AxVoice.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_AxVoiceManager.cpp"),
            Object(Matching, "nw4r/src/snd/snd_AxfxImpl.cpp"),
            Object(Matching, "nw4r/src/snd/snd_Bank.cpp"),
            Object(Matching, "nw4r/src/snd/snd_BankFile.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_BasicPlayer.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_BasicSound.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_BiquadFilterPreset.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_Channel.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_DisposeCallbackManager.cpp"),
            Object(Matching, "nw4r/src/snd/snd_EnvGenerator.cpp"),
            Object(Matching, "nw4r/src/snd/snd_ExternalSoundPlayer.cpp"),
            Object(Matching, "nw4r/src/snd/snd_FxChorusDpl2.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_FxDelayDpl2.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_FxReverbStdDpl2.cpp"),
            Object(Matching, "nw4r/src/snd/snd_InstancePool.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_Lfo.cpp"),
            Object(Matching, "nw4r/src/snd/snd_McsSoundArchive.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_MemorySoundArchive.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_MidiSeqPlayer.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_MmlParser.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_MmlSeqTrack.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_MmlSeqTrackAllocator.cpp"),
            Object(Matching, "nw4r/src/snd/snd_PlayerHeap.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_RemoteSpeaker.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_RemoteSpeakerManager.cpp"),
            Object(Matching, "nw4r/src/snd/snd_SeqFile.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_SeqPlayer.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_SeqSound.cpp"),
            Object(Matching, "nw4r/src/snd/snd_SeqSoundHandle.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_SeqTrack.cpp"),
            Object(Matching, "nw4r/src/snd/snd_SoundArchive.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_SoundArchiveFile.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_SoundArchivePlayer.cpp"),
            Object(Matching, "nw4r/src/snd/snd_SoundHandle.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_SoundPlayer.cpp"),
            # Alloc* / CheckPlayable / ambient helpers — outside SoundPlayer split.
            Object(NonMatching, "nw4r/src/snd/snd_SoundPlayerAlloc.cpp"),
            Object(Matching, "nw4r/src/snd/snd_SoundStartable.cpp"),
            Object(Matching, "nw4r/src/snd/snd_SoundSystem.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_SoundThread.cpp"),
            Object(Matching, "nw4r/src/snd/snd_StrmChannel.cpp"),
            Object(Matching, "nw4r/src/snd/snd_StrmFile.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_StrmPlayer.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_StrmSound.cpp"),
            Object(Matching, "nw4r/src/snd/snd_StrmSoundHandle.cpp"),
            Object(MatchingCodeOnly, "nw4r/src/snd/snd_Task.cpp"),
            Object(Matching, "nw4r/src/snd/snd_TaskManager.cpp"),
            Object(Matching, "nw4r/src/snd/snd_TaskThread.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_Voice.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_VoiceManager.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_Util.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_WaveFile.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_WaveSound.cpp"),
            Object(Matching, "nw4r/src/snd/snd_WaveSoundHandle.cpp"),
            Object(Matching, "nw4r/src/snd/snd_WsdFile.cpp"),
            Object(NonMatching, "nw4r/src/snd/snd_WsdPlayer.cpp"),
            Object(Matching, "nw4r/src/snd/snd_adpcm.cpp"),
        ],
    ),
    nw4rLib(
        "libnw4r_ut",
        [
            Object(Matching, "nw4r/src/ut/ut_LinkList.cpp"),
            Object(Matching, "nw4r/src/ut/ut_binaryFileFormat.cpp"),
            Object(Matching, "nw4r/src/ut/ut_CharStrmReader.cpp"),
            Object(NonMatching, "nw4r/src/ut/ut_TagProcessorBase.cpp"),
            Object(Matching, "nw4r/src/ut/ut_IOStream.cpp"),
            Object(Matching, "nw4r/src/ut/ut_FileStream.cpp"),
            Object(Matching, "nw4r/src/ut/ut_DvdFileStream.cpp"),
            Object(NonMatching, "nw4r/src/ut/ut_LockedCache.cpp"),
            Object(NonMatching, "nw4r/src/ut/ut_Font.cpp"),
            Object(Matching, "nw4r/src/ut/ut_RomFont.cpp"),
            Object(Matching, "nw4r/src/ut/ut_ResFontBase.cpp", extra_cflags=["-sdata", "0", "-sdata2", "0", "-align", "4"]),
            Object(Matching, "nw4r/src/ut/ut_ResFont.cpp"),
            Object(NonMatching, "nw4r/src/ut/ut_ArchiveFontBase.cpp"),
            Object(NonMatching, "nw4r/src/ut/ut_PackedFont.cpp"),
            Object(NonMatching, "nw4r/src/ut/ut_CharWriter.cpp"),
            Object(NonMatching, "nw4r/src/ut/ut_TextWriterBase.cpp"),
        ],
    ),
    {
        "lib": "monolib",
        "mw_version": "Wii/1.1",
        "src_dir": "libs",
        "cflags": cflags_game,
        "progress_category": "monolib",
        "objects": [
            Object(NonMatching, "monolib/src/math/CAttrTransform.cpp"),
            Object(Matching, "monolib/src/math/CCamUtil.cpp"),
            Object(NonMatching, "monolib/src/util/MemManager.cpp"),
            Object(NonMatching, "monolib/src/util/CPathUtil.cpp"),
            Object(Matching, "monolib/src/math/MTRand.cpp"),
            Object(Matching, "monolib/src/math/CRect16.cpp", link_transform={
                # Retail __sinit_\CRect16_cpp is global; MWCC emits it local.
                "globalize": [r"__sinit_\CRect16_cpp"],
            }),
            Object(Matching, "monolib/src/math/CVec3.cpp", link_transform={
                # Retail __sinit_\CVec3_cpp is global; MWCC emits it local.
                "globalize": [r"__sinit_\CVec3_cpp"],
            }),
            Object(Matching, "monolib/src/math/CVec4.cpp", link_transform={
                # Retail __sinit_\CVec4_cpp is global; MWCC emits it local.
                "globalize": [r"__sinit_\CVec4_cpp"],
            }),
            Object(Matching, "monolib/src/math/Main.cpp"),
            Object(Matching, "monolib/src/math/MathConstants.cpp"),
            Object(Matching, "monolib/src/math/Random.cpp"),
            Object(Matching, "monolib/src/math/FloatUtils.cpp"),
            Object(Matching, "monolib/src/math/CCol3.cpp"),
            Object(Matching, "monolib/src/math/CCol4.cpp"),
            Object(NonMatching, "monolib/src/math/CMat34.cpp"),
            Object(NonMatching, "monolib/src/math/CMat44.cpp"),
            Object(NonMatching, "monolib/src/math/CPlane.cpp", extra_cflags=["-ipa off"]),  # wave-i forced A/B: -ipa off keeps getCross 65.3% (default 55.1%); keep flag
            Object(NonMatching, "monolib/src/math/CQuat.cpp"),
            Object(Matching, "monolib/src/work/CWorkThreadSystem.cpp"),
            Object(NonMatching, "monolib/src/work/CWorkThread.cpp"),
            Object(Matching, "monolib/src/work/CWorkUtil.cpp", extra_cflags=["-func_align 4"]),
            Object(Matching, "monolib/src/core/CProc.cpp"),
            Object(Matching, "monolib/src/core/CProcRoot.cpp"),
            Object(Matching, "monolib/src/core/CRsrc.cpp", extra_cflags=["-ipa off"]),  # wave-i forced A/B: -ipa off 9/9, default 6/9
            Object(Matching, "monolib/src/core/CRsrcData.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/core/CScriptCode.cpp"),
            Object(NonMatching, "monolib/src/core/CToken.cpp"),
            Object(Matching, "monolib/src/work/CEvent1.cpp"),
            Object(NonMatching, "monolib/src/core/CSplitFrame.cpp"),
            Object(Matching, "monolib/src/core/CTaskManager.cpp"),
            Object(NonMatching, "monolib/src/core/CView.cpp"),
            Object(NonMatching, "monolib/src/core/CViewFrame.cpp"),
            Object(NonMatching, "monolib/src/core/CViewRoot.cpp", extra_cflags=["-ipa off"]),  # data_vtables.hpp __RTTI__ collision (same as CView.cpp); wave-i forced A/B: default -ipa file fails MWCC 10322 RTTI overloading; keep flag
            Object(Matching, "monolib/src/work/CWorkControl.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/work/CWorkFlowSetup.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # retail dtor frame: stmw/lmw r30+r31 save/restore (MWCC -O4,s prologue merge); -O4,p would emit separate stw/lwz. -O4,s resets -func_align, so -func_align 4 must come AFTER it or the unit gains inter-fn padding and blows the split (MWCC_CASES)
            Object(Matching, "monolib/src/work/CWorkFlowShutdownAll.cpp"),
            Object(Matching, "monolib/src/work/CWorkFlowWiiMenu.cpp"),
            Object(Matching, "monolib/src/work/CWorkFlowWiiReset.cpp"),
            Object(Matching, "monolib/src/work/CWorkFlowWiiPowerOff.cpp"),
            Object(NonMatching, "monolib/src/work/CWorkRoot.cpp", extra_cflags=["-O4,s", "-func_align 16"]),
            Object(NonMatching, "monolib/src/work/CWorkSystem.cpp", extra_cflags=["-O4,s", "-func_align 16"]),
            Object(Matching, "monolib/src/work/CWorkSystemMem.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/work/CProcess.cpp", extra_cflags=["-func_align 4"], link_transform={
                # Retail __sinit_\CProcess_cpp is global; MWCC emits it local.
                "globalize": [r"__sinit_\CProcess_cpp"],
            }),
            Object(Matching, "monolib/src/util/CDoubleListNode.cpp"),
            Object(NonMatching, "monolib/src/util/CChildListNode.cpp"),
            Object(NonMatching, "monolib/src/core/CPadManager.cpp"),
            Object(Matching, "monolib/src/util/CStopwatchUtil.cpp"),
            Object(NonMatching, "monolib/src/device/CDeviceRemotePad.cpp"),
            # 10/10 functions FULL_MATCH (hexdiff); ctor needs body-assignment
            # member inits after the manual novtable vptr store (MWCC_PATTERNS
            # "novtable ctor vptr store"). Split-size FAIL by exactly 0x58:
            # MWCC materializes the weak inline ~CDeviceBase copy
            # (__dt__11CDeviceBaseFv, same as CDeviceGX/CDeviceVICb) that the
            # retail linker GC'd out of this slice. Pending one-line fix in
            # tools/postprocess_reloc_names.py UNIT_RULES (session could not
            # edit tooling):
            #   "CDeviceSC.o": UnitRules(
            #       drop_text_symbols_as_undef=("__dt__11CDeviceBaseFv",),
            #       repack_after_drop=4,
            #   ),
            # then flip to Object(Matching, ...).
            Object(Matching, "monolib/src/device/CDeviceSC.cpp"),
            Object(NonMatching, "monolib/src/device/CDeviceVI.cpp", link_transform={
                "renames": [
                    ("thunk_456_dt", "@456@__dt__9CDeviceVIFv"),
                    ("thunk_456_error", "@456@errorWiiCB__9CDeviceVIFv"),
                    ("__dt__23reslist_P11CDeviceVICbFv", "__dt__23reslist<P11CDeviceVICb>Fv"),
                    ("__dt__29_reslist_base_P11CDeviceVICbFv", "__dt__29_reslist_base<P11CDeviceVICb>Fv"),
                ],
            }),
			Object(Matching, "monolib/src/device/CDeviceVICb.cpp"),
            Object(Matching, "monolib/src/core/CFontLayer.cpp"),
            Object(NonMatching, "monolib/src/device/CGXCache.cpp", extra_cflags=["-ipa off"]),  # wave-i forced A/B: -ipa off 30/48, default 20/48
            Object(NonMatching, "monolib/src/device/CDevice.cpp"),
            Object(NonMatching, "monolib/src/device/CDeviceClock.cpp", link_transform={
                "renames": [
                    ("__dt__29reslist_P17IDeviceClockFrameFv", "__dt__29reslist<P17IDeviceClockFrame>Fv"),
                    ("__dt__35_reslist_base_P17IDeviceClockFrameFv", "__dt__35_reslist_base<P17IDeviceClockFrame>Fv"),
                ],
            }),
            Object(NonMatching, "monolib/src/device/CDeviceFile.cpp"),
            Object(NonMatching, "monolib/src/device/CDeviceFileCri.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/device/CDeviceFileDvd.cpp"),
            Object(NonMatching, "monolib/src/device/CDeviceFileJob.cpp"),  # vtable + __RTTI__14CDeviceFileJob emitted natively from the real virtual members
            Object(NonMatching, "monolib/src/device/CDeviceFileJobReadDvd.cpp"),
            Object(NonMatching, "monolib/src/device/CDeviceFont.cpp"),
            Object(NonMatching, "monolib/src/device/CDeviceFontInfoExt.cpp"),
            Object(Matching, "monolib/src/device/CDeviceFontInfoRom.cpp"),
            Object(NonMatching, "monolib/src/device/CDeviceFontLayer.cpp"),
            Object(Matching, "monolib/src/device/CDeviceFontLoader.cpp"),
            Object(Matching, "monolib/src/device/CDeviceGX.cpp"),
            # data-diff MATCH: retail .rodata/.sdata/.data/.sbss dissolved into the TU;
            # code residual: wkStandbyLogin + ctor vtable-store scheduling (see attempts.jsonl)
            Object(NonMatching, "monolib/src/core/CDesktop.cpp", extra_cflags=["-O4,s", "-func_align 16"]),
            Object(Matching, "monolib/src/core/CDrawGX.cpp"),
            Object(NonMatching, "monolib/src/core/CException.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/core/CViewRectDataCore.cpp"),
            Object(MatchingCodeOnly, "monolib/src/lib/CLib.cpp"),
            Object(Matching, "monolib/src/lib/CLibCri.cpp"),
            Object(Matching, "monolib/src/lib/CLibCriMoviePlay.cpp", extra_cflags=["-inline noauto"]),
            Object(Matching, "monolib/src/lib/CLibCriStreamingPlay.cpp"),
            # TU-final 2026: 6/6 FULL_MATCH (hexdiff byte-identical, data
            # 100%, split 0x204 exact). Vtable symbol renamed in symbols.txt
            # (lbl_eu_8056D0F0 -> __vt__7CLibG3d) so the retail reloc name
            # matches the compiled object; objdiff still under-reports the
            # ctor until the retail .o is re-split (baked name), as with
            # CDeviceGX's own vtable.
            Object(Matching, "monolib/src/lib/CLibG3d.cpp", extra_cflags=["-i libs/monolib/src/lib"]),
            Object(Matching, "monolib/src/lib/CLibHbm.cpp"),
            Object(NonMatching, "monolib/src/lib/CLibHbmControl.cpp"),
            Object(Matching, "monolib/src/lib/CLibLayout.cpp"),
            Object(Matching, "monolib/src/lib/Class_8045F858.cpp"),
            Object(Matching, "monolib/src/lib/CLibStaticData.cpp"),
            Object(Matching, "monolib/src/lib/CLibVM.cpp"),
            Object(Matching, "monolib/src/lib/UnkClass_80460308.cpp"),
            Object(NonMatching, "monolib/src/lib/UnkClass_80460C34.cpp"),
            Object(Matching, "monolib/src/lod/CTaskLOD.cpp"),
            Object(NonMatching, "monolib/src/lod/CLODCacheManagerS.cpp"),
            Object(NonMatching, "monolib/src/lod/UnkClass_8046368C.cpp"),
            Object(NonMatching, "monolib/src/lod/code_804645CC.cpp"),
            Object(Matching, "monolib/src/lod/UnkClass_80466348.cpp"),
            Object(NonMatching, "monolib/src/lod/code_80468434.cpp"),
            Object(NonMatching, "monolib/src/lod/code_8046A530.cpp"),
            Object(NonMatching, "monolib/src/lod/LODMemMan.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/lod/code_80471450.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/mpfsys/UnkClass_80471EC8.cpp"),
            Object(NonMatching, "monolib/src/mpfsys/MPFDrawDisplayList.cpp"),
            Object(Matching, "monolib/src/mpfsys/MPFDrawMdlNoColor.cpp"),
            Object(Matching, "monolib/src/mpfsys/MPFDrawMdlColor.cpp"),
            Object(Matching, "monolib/src/mpfsys/MPFDrawBillboard.cpp"),
            Object(Matching, "monolib/src/mpfsys/MPFDrawCross.cpp"),
            Object(NonMatching, "monolib/src/mpfsys/MPFDrawBillLayTex.cpp"),
            Object(NonMatching, "monolib/src/mpfsys/code_8047BB54.cpp"),
            Object(NonMatching, "monolib/src/mpfsys/code_8047CA88.cpp"),
            Object(Matching, "monolib/src/scn/UnkClass_8047CD0C.cpp", extra_cflags=["-ipa off"]),  # re-verified after the concurrent retail reloc refresh: -ipa off 16/16, default 10/16; keep the flag
            Object(NonMatching, "monolib/src/scn/code_8047D2AC.cpp"),
            Object(NonMatching, "monolib/src/scn/UnkClass_8047E110.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnItemCameraNw4r.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnItemId.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnItemLight.cpp", extra_cflags=["-ipa off", "-inline noauto"]),
            Object(Matching, "monolib/src/scn/CScnItemLightNw4r.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnItemModel.cpp", extra_cflags=["-ipa off"]),  # wave-i forced A/B after twin removal: -ipa off 64/69, default 62/69
            Object(NonMatching, "monolib/src/scn/CScnItemModelNw4r.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnItemPool.cpp", extra_cflags=["-inline noauto"]),
            Object(Matching, "monolib/src/scn/CScnLightMan.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnMaruShadowNw4r.cpp"),  # NOT GC/3.0a5.2 (tested 2026: EA48/EA74 regress 100->90, ctor unchanged 75); ctor open item = source-shape scheduling
            Object(NonMatching, "monolib/src/scn/CScnMem.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnRoot.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnRootNw4r.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnTexWorkMan.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnVirtualLight.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/scn/code_8049431C.cpp"),
            Object(Matching, "monolib/src/scn/CVirtualLightAmb.cpp"),
            Object(NonMatching, "monolib/src/scn/CVirtualLightDir.cpp"),
            Object(NonMatching, "monolib/src/scn/CVirtualLightObj.cpp"),
            Object(NonMatching, "monolib/src/scn/CScn.cpp"),  # -O4,p (default): Draw needs separate r29-r31 spills; -O4,s emits stmw
            Object(NonMatching, "monolib/src/scn/CScn_80496B0C.cpp"),
            Object(Matching, "monolib/src/scn/CScnBlend.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnBloom.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/scn/CScnBloomBase.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/scn/CScnBloomView.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/scn/CScnCameraMan.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnEffectActNw4r.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnFadeMan.cpp"),
            Object(Matching, "monolib/src/scn/CScnFilter.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnFilterMan.cpp", extra_cflags=["-inline noauto"]),  # wave-i A/B after auditing the retail no-op helpers: default -ipa file 73/75 == -ipa off 73/75; -inline noauto keeps the empty reslist helpers out of line
            Object(Matching, "monolib/src/scn/CScnFogMan.cpp"),
            Object(Matching, "monolib/src/scn/CScnFrame.cpp"),
            Object(Matching, "monolib/src/scn/CScnIdMan.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnItemAnim.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnItemCamera.cpp"),
            Object(NonMatching, "monolib/src/vm/yvm2.c", extra_cflags=["-lang=c99"]),
            Object(Matching, "monolib/src/vm/yvm_debug.c", extra_cflags=["-lang=c99"]),
            Object(NonMatching, "monolib/src/coli/code_804A6C60.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/coli/code_804A7878.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/coli/code_804B06FC.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/coli/code_804B0924.cpp", extra_cflags=["-inline noauto"]),
            Object(Matching, "monolib/src/coli/CColiProcBase.cpp"),
            Object(NonMatching, "monolib/src/coli/CColiProc.cpp"),
            Object(NonMatching, "monolib/src/coli/code_804B2FF0.cpp"),
            Object(NonMatching, "monolib/src/coli/CTaskColiManager.cpp"),
            Object(NonMatching, "monolib/src/coli/code_804B59C8.cpp"),
            Object(NonMatching, "monolib/src/coli/code_804BAE10.cpp"),
            Object(NonMatching, "monolib/src/scn/code_804BC9EC.cpp"),
            Object(NonMatching, "monolib/src/scn/code_804BD8E8.cpp", extra_cflags=["-ipa off"]),  # wave-i forced A/B: -ipa off 28/36, default 26/36
            Object(NonMatching, "monolib/src/scn/code_804BF59C.cpp"),
            Object(NonMatching, "monolib/src/scn/CLight.cpp"),
            Object(NonMatching, "monolib/src/scn/CScnEnvLgtCtrl.cpp", extra_cflags=["-inline noauto"], link_transform={
                # Retail __sinit_\CScnEnvLgtCtrl_cpp is global; MWCC emits it local.
                "globalize": [r"__sinit_\CScnEnvLgtCtrl_cpp"],
            }),
            Object(NonMatching, "monolib/src/effect/Unknown1.cpp"),
            Object(Matching, "monolib/src/effect/code_804C8684.cpp", mw_version="GC/3.0a5.2"),  # retail EffCtl_StoreFlagAndParams pair-copy schedule (addi after both pair loads, word load after pair stores) only matches under GC/3.0a5.2
            Object(NonMatching, "monolib/src/effect/code_804C8718.cpp", extra_cflags=["-inline noauto"]),
            Object(NonMatching, "monolib/src/effect/code_804CC2B8.cpp", extra_cflags=["-inline noauto"]),  # retail TU never auto-inlined: -inline noauto replaces 50 never_inline/DECOMP_DONT_INLINE attributes (hexdiff --all byte-identical)
            Object(NonMatching, "monolib/src/effect/CETrail.cpp"),
            Object(NonMatching, "monolib/src/effect/CETrailLight.cpp"),
            Object(NonMatching, "monolib/src/effect/code_804D854C.cpp"),
            Object(Matching, "monolib/src/work/CWorkSystemCache.cpp", extra_cflags=["-O4,s"]),
            Object(NonMatching, "monolib/src/effect/code_804D9274.cpp"),
            Object(Matching, "monolib/src/nand/CNand.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/nand/CNReqtask.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/nand/CNRequest.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/nand/CNReqtaskSave.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/nand/CNReqtaskLoad.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/nand/CNReqtaskReaddir.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/nand/CNReqtaskRemove.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/nand/CNReqtaskCheck.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/effect/CERand.cpp"),
            Object(NonMatching, "monolib/src/effect/code_804DB938.cpp"),
            Object(NonMatching, "monolib/src/work/CWorkSystemPack.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "monolib/src/core/CPackItem.cpp", extra_cflags=["-O4,s", "-func_align 16"]),
            Object(NonMatching, "monolib/src/core/CArcItem.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(NonMatching, "monolib/src/core/code_804DEDA8.cpp"),  # Wii/1.1 (default): 7 functions (AllocPool x2, FindEntryValue, PickRandom, AdvanceVec28/B, BlendFrameU16) are byte-identical only under Wii/1.1; the GC/3.0a5.2 pin only served the three *_ReleaseHandle duplicate-blt guards (open: find their Wii/1.1 source shape). NOTE: -ipa off tested for SchedRes_ReleaseEntries path-B reload - no effect (pointer-walk is strength reduction, not aliasing) and reverted
            Object(NonMatching, "monolib/src/core/CSchedule.cpp"),
            Object(NonMatching, "monolib/src/core/code_804E36DC.cpp", extra_cflags=["-inline noauto"]),  # retail TU never auto-inlined: -inline noauto replaces the 3 DECOMP_DONT_INLINE on the CScheduleItem members (hexdiff --all byte-identical)
            Object(NonMatching, "monolib/src/core/ScheduleList.cpp"),
            Object(NonMatching, "monolib/src/scn/CMdlMaterial.cpp"),
            Object(Matching, "monolib/src/scn/CMdlMouth.cpp"),
            Object(NonMatching, "monolib/src/scn/CMdlAnmUV.cpp"),
            Object(Matching, "monolib/src/scn/CMdlAnmEye.cpp"),
            Object(NonMatching, "monolib/src/scn/CMdlLook.cpp", extra_cflags=["-ipa off"]),  # wave-i forced A/B: -ipa off 5/8, default 4/8
            Object(NonMatching, "monolib/src/scn/CMdlDynamics.cpp", extra_cflags=["-ipa off"]),  # wave-i forced A/B: 54/66 both, but default .text 0x6338 vs 0x4CC8 split (-ipa off 0x4C64)
            Object(Matching, "monolib/src/util/CErrorWii.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # retail packed (fn sizes sum exactly to the 0x504 slice); align 16 inserted ori r0,r0,0 loop-head pads in removeCallback + inter-fn padding; IErrorWii dtor lives in CDeviceVI.o, not here
            Object(NonMatching, "monolib/src/core/code_804EE558.cpp"),
            Object(NonMatching, "monolib/src/core/code_804F0258.cpp"),
            Object(Matching, "monolib/src/nand/CNReqtaskSaveBanner.cpp", extra_cflags=["-O4,s", "-func_align 4"]),
            Object(Matching, "monolib/src/nand/CNBanner.cpp"),
            Object(Matching, "monolib/src/nand/CNReqtaskCreatedir.cpp", extra_cflags=["-O4,s", "-func_align 4"]),  # EU/US only
        ],
    },
    {
        "lib": "retail_data",
        "mw_version": config.linker_version,
        "cflags": [],
        "progress_category": "data",
        "asm_dir": config.out_path() / "asm",
        "objects": [
            # split1.s absorbed into owning kyoshin TUs (plan:
            # .scratch/split1_plan.json); splits re-applied 2026-08-31 from
            # /tmp/split1_absorb/splits.txt after a git-restore wipe.
            # criware_data.s absorbed into owning CriWare TUs (plan:
            # .scratch/criware_data_plan.json); splits ranges moved 2026-08-28.
            # nw4r_data.s absorbed into owning nw4r/nw4hbm TUs (plan:
            # .scratch/nw4r_data_plan.json); splits ranges moved 2026-08-29.
            # monolibdata1e absorbed into monolib/src/util/CStopwatchUtil.cpp
            # (lbl_eu_80657238 .bss 0x80657238-0x806574B8)
        ],
    },
]


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("mw", "Metrowerks Code"),
    ProgressCategory("sdk", "SDK Code"),
    ProgressCategory("criware", "Criware Code"),
    ProgressCategory("monolib", "Monolithlib Code"),
    ProgressCategory("nw4r", "NW4R Code"),
    ProgressCategory("data", "Retail Data"),
]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different.
    # Must match coop.json so report.json / ninja progress agree with cycle.
    "--config",
    "functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress and write progress.json
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
