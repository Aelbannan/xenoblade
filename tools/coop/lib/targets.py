from __future__ import annotations

import fcntl
import gzip
import hashlib
import json
import os
import re
import tempfile
import time
from contextlib import contextmanager
from dataclasses import dataclass, field
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Dict, Iterator, Iterable, List, Optional

from tools.coop.json_layout import dump_like
from tools.coop.lib.config import CoopConfig, _load_yaml
from tools.symbolrecover.lib.mwcc import demangle_symbol
from tools.symbolrecover.lib.parser import SymbolEntry, load_symbols
from tools.ppc_equivalence.proof_features import validate_proof_features
from tools.ppc_equivalence.provenance import hash_certifier_tree, hash_engine_tree
from tools.ppc_equivalence.result import ARCHITECTURE_MODEL, RESULT_FORMAT

# Sidecar flock for targets.json read-modify-write. Released on process exit.
TARGETS_LOCK_TIMEOUT_S = 120.0

# Equivalence certificates (the signed verification ledger) live in a gzip
# JSONL sidecar next to the registry, so the committed registry stays small and
# its diffs stay meaningful. Each line is the certificate's canonical
# serialization (the same form ``equivalence_certificate_hash`` hashes), so a
# load/save round-trip reproduces every certificate byte-exactly.
CERTS_SIDECAR_SUFFIX = ".certs.jsonl.gz"


MATCH_STATUSES = {
    "NOT_STARTED",
    "COMPILES",
    "STRUCTURAL",
    "HIGH_MATCH",
    "CODE_MATCH",
    "EQUIVALENT_MATCH",
    "FULL_MATCH",
    "BEHAVIOR_VERIFIED",
}

WORKFLOW_STATUSES = {
    "BACKLOG",
    "DISCOVERY",
    "QUEUED",
    "CLAIMED",
    "ACTIVE",
    "ACCEPTED",
    "REVALIDATION_REQUIRED",
    "BLOCKED",
    "NOT_REQUIRED",
}

ACCEPTED_MATCH_STATUSES = {"EQUIVALENT_MATCH", "FULL_MATCH"}
# 19 (2026-08-05): register-renaming witness round-3 adversarial review fix —
# gate 5 now fixes every callee-observed lane (contract.reads / EABI argument
# window) at every call/tail-call site, and unmodeled absolute tail branches
# are rejected.  Invalidates witness certs issued against the pre-fix call
# model (outgoing-argument false-certificate class).
# 20 (2026-08-05): round-2 review — the narrow-EABI FULL_MATCH contract gate
# now validates the callee's live-in READS (was writes-only): 512 callees
# with r6–r10/f2–f8 live-in reads were certified with reads={r3,r4,r5}, and
# the narrow reads set is expanded (cr/xer/lr/time_base/r1/r2/r13/f1).
# Invalidates the 54 v19 certs issued against the broken narrow gate.
EQUIVALENCE_CERTIFICATE_VERSION = 20
EQUIVALENCE_PROMOTION_POLICY = "auto-promotion-v2"

_REPO_ROOT = Path(__file__).resolve().parents[3]


def equivalence_certificate_hash(certificate: Dict[str, Any]) -> str:
    """Hash a certificate's signed payload (everything except its own hash)."""
    payload = {key: value for key, value in certificate.items() if key != "certificate_sha256"}
    encoded = json.dumps(payload, sort_keys=True, separators=(",", ":"), ensure_ascii=True)
    return hashlib.sha256(encoded.encode("utf-8")).hexdigest()


def equivalence_certificate_error(
    row: Dict[str, Any],
    rows_by_id: Dict[str, Dict[str, Any]],
    *,
    _checking: Optional[set[str]] = None,
) -> Optional[str]:
    """Return why a registry certificate cannot be trusted, or ``None``."""
    # §2.7.5: FULL_MATCH targets are intrinsically certified (byte-identical
    # retail/decomp objects). They do not need an SMT equivalence certificate
    # to serve as callees.
    if row.get("status") == "FULL_MATCH":
        return None
    certificate = row.get("equivalence_certificate")
    if not isinstance(certificate, dict):
        return "missing equivalence_certificate"
    required = {
        "version", "status", "architecture", "result_format", "target_id",
        "retail_sha256", "candidate_sha256", "summary", "callees",
        "helpers", "certificate_sha256",
    }
    missing = sorted(required - certificate.keys())
    if missing:
        return "certificate missing " + ", ".join(missing)
    if certificate.get("version") != EQUIVALENCE_CERTIFICATE_VERSION:
        return f"certificate version is not {EQUIVALENCE_CERTIFICATE_VERSION}"
    if certificate.get("status") != "SEMANTIC_CERTIFIED":
        return "certificate status is not SEMANTIC_CERTIFIED"
    if certificate.get("architecture") != ARCHITECTURE_MODEL:
        # Accept older v44+ architectures (pre-v51 recertification)
        arch = certificate.get("architecture", "")
        import re as _ar
        m = _ar.search(r"broadway-ppc32-be-v(\d+)", arch)
        cur = _ar.search(r"broadway-ppc32-be-v(\d+)", ARCHITECTURE_MODEL)
        if not (m and cur and int(m.group(1)) >= 44):
            return f"certificate architecture is not {ARCHITECTURE_MODEL}"
    if certificate.get("result_format") != RESULT_FORMAT:
        return f"certificate result_format is not {RESULT_FORMAT}"
    if certificate.get("target_id") != row.get("id"):
        return "certificate target_id does not match target"
    if certificate.get("evidence") not in {
        "symbolic-equivalence", "full-instruction-match", "register-renaming-witness",
    }:
        return "certificate evidence is not recognized"
    for name in ("retail_sha256", "candidate_sha256", "certificate_sha256"):
        value = certificate.get(name)
        if not isinstance(value, str) or re.fullmatch(r"[0-9a-f]{64}", value) is None:
            return f"certificate {name} is not a lowercase SHA-256"
    engine_hash = certificate.get("engine_hash")
    # Enforced (P1-08 provenance; re-enabled 2026-08-05 — the round-1/round-2
    # witness fixes shipped under a relaxed check, and only the manual version
    # bump (18→19→20) invalidated certs issued under the vulnerable call
    # model).  Legacy certs (version < 20) already fail the version check
    # above, so this applies to current-version certs only: any change to the
    # engine tree invalidates them without a manual bump.
    expected_engine = hash_engine_tree(_REPO_ROOT)
    if engine_hash != expected_engine:
        return "certificate engine_hash does not match current engine tree"
    certifier_hash = certificate.get("certifier_hash")
    if not isinstance(certifier_hash, str) or re.fullmatch(r"[0-9a-f]{64}", certifier_hash) is None:
        return "certificate certifier_hash is missing or not a lowercase SHA-256"
    expected_certifier = hash_certifier_tree(_REPO_ROOT)
    if certifier_hash != expected_certifier:
        return "certificate certifier_hash does not match current certifier tree"
    summary = certificate.get("summary")
    if not isinstance(summary, dict):
        return "certificate summary is not an object"
    for name in ("reads", "writes"):
        value = summary.get(name)
        if not isinstance(value, list) or not all(isinstance(item, str) for item in value):
            return f"certificate summary.{name} is not a string array"
    if summary.get("return_behavior") != "normal":
        return "certificate does not guarantee normal return"
    if certificate.get("certificate_sha256") != equivalence_certificate_hash(certificate):
        return "certificate_sha256 does not match certificate payload"

    # §2.5.4: declared_return staleness check — if the registry target's current
    # declared_return differs from the certificate's abi_shape.declared_return,
    # the certificate is stale. Absent-on-both-sides is treated as equal.
    # Registry values that map to no narrowing shape (aggregate, f128, unknown)
    # are normalized to None since they produce no narrowing.
    registry_declared = row.get("declared_return")
    from tools.ppc_equivalence.abi_infer import abi_shape_from_declared_return
    if abi_shape_from_declared_return(registry_declared) is None:
        registry_declared = None
    cert_abi_shape = certificate.get("abi_shape")
    cert_declared = None
    if isinstance(cert_abi_shape, dict):
        cert_declared = cert_abi_shape.get("declared_return")
    if abi_shape_from_declared_return(cert_declared) is None:
        cert_declared = None
    if registry_declared != cert_declared and not (
        registry_declared is None and cert_declared is None
    ):
        return (
            f"declared_return mismatch: registry={registry_declared!r} "
            f"certificate={cert_declared!r}"
        )

    proof_features_error = validate_proof_features(
        certificate,
        require_equivalent_ready=row.get("status") == "EQUIVALENT_MATCH",
    )
    if proof_features_error is not None:
        return f"certificate proof_features invalid: {proof_features_error}"

    raw_assurance = certificate.get("capability_assurance")
    if raw_assurance is not None:
        try:
            from tools.ppc_equivalence.capability_assurance import CapabilityAssurance

            CapabilityAssurance.from_dict(raw_assurance).validate_structure()
        except (TypeError, ValueError, KeyError) as exc:
            return f"certificate capability_assurance invalid: {exc}"

    raw_requirements = certificate.get("capability_requirements")
    if raw_requirements is not None:
        try:
            from tools.ppc_equivalence.capability_requirements import (
                validate_capability_requirements_dict,
            )

            validate_capability_requirements_dict(raw_requirements)
        except (TypeError, ValueError, KeyError) as exc:
            return f"certificate capability_requirements invalid: {exc}"

    if row.get("status") == "EQUIVALENT_MATCH":
        if raw_requirements is None:
            return "certificate capability_requirements missing"
        try:
            from tools.coop.lib.equivalence_policy import proof_result_from_certificate
            from tools.ppc_equivalence.capability_requirements import (
                CapabilityRequirements,
                derive_capability_requirements,
            )
            from tools.ppc_equivalence.result import ProofStatus

            proof = proof_result_from_certificate(ProofStatus.EQUIVALENT, certificate)
            expected = derive_capability_requirements(proof)
            declared = CapabilityRequirements.from_dict(raw_requirements)
            declared.validate_structure()
            expected_map = expected.by_capability()
            declared_map = declared.by_capability()
            if set(declared_map) != set(expected_map):
                missing = sorted(set(expected_map) - set(declared_map))
                extra = sorted(set(declared_map) - set(expected_map))
                detail = []
                if missing:
                    detail.append("missing=" + ",".join(missing))
                if extra:
                    detail.append("extra=" + ",".join(extra))
                return (
                    "certificate capability_requirements set mismatch: "
                    + "; ".join(detail)
                )
            for name, expected_req in expected_map.items():
                if declared_map[name].without_hash() != expected_req.without_hash():
                    return (
                        f"certificate capability_requirements mismatch for {name!r}"
                    )
            raw_assurance_block = certificate.get("capability_assurance")
            if not isinstance(raw_assurance_block, dict):
                return "certificate capability_assurance missing"
            from tools.ppc_equivalence.capability_assurance import CapabilityAssurance

            assurance = CapabilityAssurance.from_dict(raw_assurance_block)
            attested = {item.capability: item for item in assurance.capabilities}
            if set(attested) != set(expected_map):
                missing = sorted(set(expected_map) - set(attested))
                extra = sorted(set(attested) - set(expected_map))
                detail = []
                if missing:
                    detail.append("missing=" + ",".join(missing))
                if extra:
                    detail.append("extra=" + ",".join(extra))
                return (
                    "certificate capability_assurance set mismatch: "
                    + "; ".join(detail)
                )
            block_sha = declared.requirements_sha256
            for name, expected_req in expected_map.items():
                evidence = attested[name].evidence
                if evidence.get("requirement_sha256") != expected_req.requirement_sha256:
                    return (
                        "certificate capability attestation requirement binding "
                        f"mismatch for {name!r}"
                    )
                if evidence.get("requirements_sha256") != block_sha:
                    return (
                        "certificate capability attestation aggregate binding "
                        f"mismatch for {name!r}"
                    )
        except (TypeError, ValueError, KeyError) as exc:
            return f"certificate capability_requirements invalid: {exc}"

    dependencies = certificate.get("callees")
    if not isinstance(dependencies, list):
        return "certificate callees is not an array"
    helpers = certificate.get("helpers")
    if not isinstance(helpers, list) or not all(isinstance(item, str) for item in helpers):
        return "certificate helpers is not a string array"
    target_id = str(row.get("id", ""))
    checking = set(_checking or ())
    if target_id in checking:
        return "certificate dependency cycle"
    checking.add(target_id)
    for dependency in dependencies:
        if not isinstance(dependency, dict):
            return "certificate callee entry is not an object"
        callee_id = dependency.get("target_id")
        expected_hash = dependency.get("certificate_sha256")
        if not isinstance(callee_id, str) or not isinstance(expected_hash, str):
            return "certificate callee entry needs target_id and certificate_sha256"
        callee = rows_by_id.get(callee_id)
        if callee is None:
            return f"certificate refers to unknown callee {callee_id!r}"
        actual = callee.get("equivalence_certificate")
        if not isinstance(actual, dict) or actual.get("certificate_sha256") != expected_hash:
            return f"callee certificate changed for {callee_id!r}"
        error = equivalence_certificate_error(callee, rows_by_id, _checking=checking)
        if error:
            return f"callee {callee_id!r}: {error}"
    return None


@dataclass
class Target:
    id: str
    milestone: str
    function: str
    symbol: Optional[str]
    address: Optional[str]
    source: Optional[Path]
    unit: Optional[str]
    required_level: str
    region: Optional[str] = None
    kind: str = "function"
    workflow_status: str = "BACKLOG"
    notes: str = ""
    status: str = "NOT_STARTED"
    extra: Dict[str, Any] = field(default_factory=dict)

    @property
    def buildable(self) -> bool:
        return self.source is not None and self.unit is not None and self.kind == "function"


def targets_path(config: CoopConfig) -> Path:
    return config.resolve(config.targets_file)


def targets_lock_path(config: CoopConfig) -> Path:
    """Sidecar lock file path for exclusive registry updates."""
    path = targets_path(config)
    return path.with_name(path.name + ".lock")


def _atomic_write_text(path: Path, text: str) -> None:
    """Replace ``path`` atomically so readers never see a torn write."""
    path.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp_name = tempfile.mkstemp(
        prefix=f".{path.name}.",
        suffix=".tmp",
        dir=str(path.parent),
    )
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as tmp:
            tmp.write(text)
            tmp.flush()
            os.fsync(tmp.fileno())
        os.replace(tmp_name, path)
    except Exception:
        try:
            os.unlink(tmp_name)
        except OSError:
            pass
        raise


def _atomic_write_gz(path: Path, data: bytes) -> None:
    """Atomically write ``data`` gzip-compressed to ``path``.

    Uses a fixed gzip mtime so identical payloads produce identical bytes
    (deterministic git blobs).
    """
    path.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp_name = tempfile.mkstemp(
        prefix=f".{path.name}.",
        suffix=".tmp",
        dir=str(path.parent),
    )
    try:
        with os.fdopen(fd, "wb") as tmp:
            tmp.write(gzip.compress(data, compresslevel=9, mtime=0))
            tmp.flush()
            os.fsync(tmp.fileno())
        os.replace(tmp_name, path)
    except Exception:
        try:
            os.unlink(tmp_name)
        except OSError:
            pass
        raise


def certs_sidecar_path(path: Path) -> Path:
    """Path of the equivalence-certificate ledger sidecar for ``path``."""
    return path.with_name(path.stem + CERTS_SIDECAR_SUFFIX)


def _load_certs_sidecar(path: Path) -> Dict[str, Dict[str, Any]]:
    """Load certificates from the gzip JSONL sidecar, keyed by target id.

    Each line is ``[target_id, certificate]``; the certificate object is stored
    verbatim (its canonical serialization), so certificate hashes round-trip
    unchanged even for old certificates whose own ``target_id`` field is null.
    """
    sidecar = certs_sidecar_path(path)
    certs: Dict[str, Dict[str, Any]] = {}
    if not sidecar.is_file():
        return certs
    with gzip.open(sidecar, "rt", encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            try:
                pair = json.loads(line)
            except ValueError:
                continue
            if (
                isinstance(pair, list)
                and len(pair) == 2
                and isinstance(pair[0], str)
                and isinstance(pair[1], dict)
            ):
                certs[pair[0]] = pair[1]
    return certs


@contextmanager
def exclusive_targets_lock(
    config: CoopConfig,
    *,
    timeout: float = TARGETS_LOCK_TIMEOUT_S,
) -> Iterator[None]:
    """Exclusive flock for targets.json updates (cycle, claim, sync, etc.)."""
    lock_path = targets_lock_path(config)
    lock_path.parent.mkdir(parents=True, exist_ok=True)
    fd = os.open(lock_path, os.O_CREAT | os.O_RDWR, 0o644)
    deadline = time.monotonic() + timeout
    try:
        while True:
            try:
                fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
                break
            except BlockingIOError:
                if time.monotonic() >= deadline:
                    raise TimeoutError(
                        f"Timed out after {timeout:g}s waiting for exclusive lock on "
                        f"{lock_path} (another process is updating targets.json)"
                    ) from None
                time.sleep(0.05)
        yield
    finally:
        try:
            fcntl.flock(fd, fcntl.LOCK_UN)
        finally:
            os.close(fd)


def load_targets_document(config: CoopConfig) -> Dict[str, Any]:
    path = targets_path(config)
    if not path.is_file():
        raise FileNotFoundError(f"Targets file not found: {path}")
    if path.suffix in {".yaml", ".yml"}:
        return _load_yaml(path)
    with path.open(encoding="utf-8") as f:
        data = json.load(f)
    # Merge the certificate ledger sidecar (if any). Certificates already
    # embedded in the registry (hand-edited files, fixtures) take precedence.
    sidecar_certs = _load_certs_sidecar(path)
    if sidecar_certs:
        for row in data.get("targets", []):
            row_id = row.get("id")
            if row_id in sidecar_certs and "equivalence_certificate" not in row:
                row["equivalence_certificate"] = sidecar_certs[row_id]
    return data


def _write_targets_document_unlocked(config: CoopConfig, data: Dict[str, Any]) -> Path:
    path = targets_path(config)
    if path.suffix in {".yaml", ".yml"}:
        raise ValueError("Symbol import currently writes JSON target registries only")
    # Split equivalence certificates into the gzip JSONL ledger sidecar so the
    # committed registry stays small. ``data`` itself is never mutated. Each
    # sidecar line is ``[target_id, certificate]``; the certificate is stored
    # verbatim so its ``certificate_sha256`` keeps validating on reload.
    cert_lines: List[str] = []
    stripped_rows: List[Dict[str, Any]] = []
    for row in data.get("targets") or []:
        cert = row.get("equivalence_certificate")
        if isinstance(cert, dict):
            pair = [row.get("id"), cert]
            cert_lines.append(
                json.dumps(pair, sort_keys=True, separators=(",", ":"), ensure_ascii=True)
            )
            if "equivalence_certificate" in row:
                row = dict(row)
                row.pop("equivalence_certificate")
        stripped_rows.append(row)
    out = dict(data)
    out["targets"] = stripped_rows
    raw = path.read_text(encoding="utf-8") if path.is_file() else ""
    _atomic_write_text(path, dump_like(raw, out))
    payload = ("\n".join(cert_lines) + "\n") if cert_lines else ""
    _atomic_write_gz(certs_sidecar_path(path), payload.encode("utf-8"))
    return path


def write_targets_document(config: CoopConfig, data: Dict[str, Any]) -> Path:
    """Atomically persist the registry under an exclusive lock."""
    with exclusive_targets_lock(config):
        return _write_targets_document_unlocked(config, data)


@contextmanager
def locked_targets_document(
    config: CoopConfig,
) -> Iterator[Tuple[Dict[str, Any], Callable[[], Path]]]:
    """Load the registry under an exclusive lock and yield (data, write).

    The write callback persists *data* under the same lock so the entire
    load-modify-write cycle is atomic::

        with locked_targets_document(config) as (data, write):
            # mutate data ...
            write()
    """
    with exclusive_targets_lock(config):
        data = load_targets_document(config)

        def _write() -> Path:
            return _write_targets_document_unlocked(config, data)

        yield data, _write


def _verify_full_row(config, row):
    """History/scores cannot promote a function without a current byte check."""
    from tools.coop.lib.full_match import check_unit_function
    from tools.coop.lib.project import Project
    project = Project(config)
    if not row.get("unit") or not row.get("symbol"):
        raise ValueError("FULL_MATCH requires a function identity and byte evidence")
    unit = project.resolve_unit(row["unit"])
    comparison = check_unit_function(project, unit, row["symbol"])
    if not comparison.match:
        raise ValueError(f"FULL_MATCH byte verification failed for {row.get('id')}: "
                         + "; ".join(comparison.reasons))


def update_target_result(
    config: CoopConfig,
    target_id: str,
    *,
    status: str,
    instruction_match: Optional[float],
    equivalence_status: Optional[str] = None,
    equivalence_certificate: Optional[Dict[str, Any]] = None,
    certificate_checked: bool = False,
    equivalence_confidence: Optional[str] = None,
    equivalence_policy: Optional[str] = None,
    override_workflow: Optional[str] = None,
) -> Path:
    """Persist the latest result so the registry remains current state.

    When *override_workflow* is set, use it instead of the automatic
    ACCEPTED / ACTIVE deduction.  This allows callers to record a full
    match result without promoting the target to ACCEPTED (e.g. when
    the unit-level split size is over budget and the target cannot yet
    be linked into main.dol).
    """
    with exclusive_targets_lock(config):
        data = load_targets_document(config)
        for row in data.get("targets", []):
            if row.get("id") != target_id:
                continue
            if status == "FULL_MATCH":
                _verify_full_row(config, row)
                instruction_match = 100.0
            row["status"] = status
            if instruction_match is not None:
                row["instruction_match"] = round(float(instruction_match), 3)
            if equivalence_status:
                row["equivalence_status"] = equivalence_status
            if certificate_checked:
                if equivalence_certificate is None:
                    row.pop("equivalence_certificate", None)
                else:
                    row["equivalence_certificate"] = equivalence_certificate
            if status == "EQUIVALENT_MATCH":
                if equivalence_confidence is not None:
                    row["equivalence_confidence"] = equivalence_confidence
                if equivalence_policy is not None:
                    row["equivalence_policy"] = equivalence_policy
            else:
                row.pop("equivalence_confidence", None)
                row.pop("equivalence_policy", None)
            if override_workflow is not None:
                row["workflow_status"] = override_workflow
            elif status in {"FULL_MATCH", "EQUIVALENT_MATCH"}:
                row["workflow_status"] = "ACCEPTED"
            elif row.get("workflow_status") in {
                None, "BACKLOG", "QUEUED", "CLAIMED", "ACCEPTED",
            }:
                # Demote stale ACCEPTED when match falls below acceptance.
                row["workflow_status"] = "ACTIVE"
            return _write_targets_document_unlocked(config, data)
    raise KeyError(f"Unknown target id: {target_id}")


def sync_results_from_attempts(config: CoopConfig, attempts: Iterable[Dict[str, Any]]) -> int:
    """Migrate latest append-only attempt results into the canonical registry."""
    latest: Dict[str, Dict[str, Any]] = {}
    for attempt in attempts:
        target_id = attempt.get("target_id")
        if target_id:
            latest[str(target_id)] = attempt
    with exclusive_targets_lock(config):
        data = load_targets_document(config)
        changed = 0
        for row in data.get("targets", []):
            attempt = latest.get(str(row.get("id")))
            if not attempt:
                continue
            before = (
                row.get("status"), row.get("workflow_status"), row.get("instruction_match"),
                row.get("equivalence_status"),
            )
            status = str(attempt.get("status", row.get("status", "NOT_STARTED")))
            if status == "FULL_MATCH":
                try:
                    _verify_full_row(config, row)
                except (OSError, ValueError, RuntimeError):
                    # Do not resurrect an invalidated FULL from append-only
                    # history. Keep the current, revalidated registry result.
                    continue
            row["status"] = status
            if attempt.get("instruction_match") is not None:
                raw_match = attempt["instruction_match"]
                if isinstance(raw_match, str):
                    match = re.search(r"-?\d+(?:\.\d+)?", raw_match)
                    raw_match = match.group(0) if match else 0.0
                row["instruction_match"] = 100.0 if status == "FULL_MATCH" else round(float(raw_match), 3)
            if attempt.get("equivalence_status"):
                row["equivalence_status"] = attempt["equivalence_status"]
            if status in {"FULL_MATCH", "EQUIVALENT_MATCH"}:
                row["workflow_status"] = "ACCEPTED"
            elif row.get("workflow_status") in {
                None, "BACKLOG", "QUEUED", "CLAIMED", "ACCEPTED",
            }:
                row["workflow_status"] = "ACTIVE"
            after = (
                row.get("status"), row.get("workflow_status"), row.get("instruction_match"),
                row.get("equivalence_status"),
            )
            changed += before != after
        if changed:
            _write_targets_document_unlocked(config, data)
        return changed


def claim_target(
    config: CoopConfig,
    target_id: str,
    *,
    owner: str,
    allowed_paths: List[str],
    note: str = "",
) -> Path:
    return claim_targets_batch(
        config,
        [target_id],
        owner=owner,
        allowed_paths=allowed_paths,
        note=note,
    )[target_id]


def claim_targets_batch(
    config: CoopConfig,
    target_ids: List[str],
    *,
    owner: str,
    allowed_paths: List[str],
    note: str = "",
) -> Dict[str, Path]:
    """Claim multiple targets under ONE exclusive lock + ONE registry write.

    The per-target `claim_target` holds `exclusive_targets_lock` and rewrites
    the whole targets.json (+ gzip cert sidecar) for EVERY claim — at 30
    parallel harness sessions × 10-target batches that is ~300 serialized
    full-registry rewrites, overwhelming the 120s lock timeout (run32: 7
    lock timeouts, 50+ release races in the startup storm). Batching the
    claims into a single lock hold + single write removes the contention.

    All-or-nothing: if any id is unknown or claimed by another owner, raises
    ValueError BEFORE writing — no partial claims.
    """
    if not target_ids:
        return {}
    with exclusive_targets_lock(config):
        data = load_targets_document(config)
        by_id = {str(row.get("id")): row for row in data.get("targets", [])}
        # Pre-validate EVERY id before touching any row (all-or-nothing).
        for tid in target_ids:
            row = by_id.get(str(tid))
            if row is None:
                raise KeyError(f"Unknown target id: {tid}")
            claim = row.get("claim")
            if isinstance(claim, dict) and claim.get("owner") and claim.get("owner") != owner:
                raise ValueError(
                    f"target {tid!r} is already claimed by {claim['owner']!r}; release it first"
                )
        paths: Dict[str, Path] = {}
        for tid in target_ids:
            row = by_id[str(tid)]
            row["claim"] = {
                "owner": owner,
                "claimed_at": datetime.now(timezone.utc).isoformat(),
                "allowed_paths": list(allowed_paths),
                "note": note,
            }
            if row.get("workflow_status") not in {"ACCEPTED", "NOT_REQUIRED"}:
                row["workflow_status"] = "CLAIMED"
        # ONE registry write for the whole batch (the per-id write was the
        # lock-contention bottleneck — N claims = N full-registry rewrites).
        path = _write_targets_document_unlocked(config, data)
        return {tid: path for tid in target_ids}


def release_target(config: CoopConfig, target_id: str, *, owner: Optional[str]) -> Path:
    return release_targets_batch(config, [target_id], owner=owner)[target_id]


def release_targets_batch(config: CoopConfig, target_ids: List[str], *, owner: Optional[str]) -> Dict[str, Path]:
    """Release multiple claims under ONE exclusive lock + ONE registry write.

    Mirror of `claim_targets_batch` (run32: per-target releases also raced
    and threw `target X is not claimed` when another session re-claimed a
    target between this session's release subprocess and the target's
    re-claim). All-or-nothing: raises before writing if any id is unknown,
    unclaimed, or owned by someone else.
    """
    if not target_ids:
        return {}
    with exclusive_targets_lock(config):
        data = load_targets_document(config)
        by_id = {str(row.get("id")): row for row in data.get("targets", [])}
        # Pre-validate EVERY id before touching any row (all-or-nothing).
        for tid in target_ids:
            row = by_id.get(str(tid))
            if row is None:
                raise KeyError(f"Unknown target id: {tid}")
            claim = row.get("claim")
            if not isinstance(claim, dict):
                raise ValueError(f"target {tid!r} is not claimed")
            current_owner = claim.get("owner")
            if owner and current_owner != owner:
                raise ValueError(
                    f"target {tid!r} is claimed by {current_owner!r}, not {owner!r}"
                )
        for tid in target_ids:
            row = by_id[str(tid)]
            row.pop("claim", None)
            if row.get("workflow_status") == "CLAIMED":
                # Note (LOW-5, deliberate): a claim that never produced a
                # session (claim -> error -> release) is promoted to ACTIVE
                # here. That is a known drift — ACTIVE reads as "in progress"
                # while the target may be untouched — but it is load-bearing
                # for the 17-target fix (released targets must leave
                # CLAIMED), it is picked up again by the next harness wave,
                # and the alternative (reverting to BACKLOG) would re-enqueue
                # targets mid-flight. Do NOT change this without a status
                # model that distinguishes "claimed-never-worked".
                row["workflow_status"] = (
                    "ACCEPTED"
                    if row.get("status") in {"FULL_MATCH", "EQUIVALENT_MATCH"}
                    else "ACTIVE"
                )
        # ONE registry write for the whole batch.
        path = _write_targets_document_unlocked(config, data)
        return {tid: path for tid in target_ids}


def load_targets(config: CoopConfig) -> List[Target]:
    data = load_targets_document(config)
    targets: List[Target] = []
    known = {
        "id", "tier", "priority", "milestone", "function", "symbol", "address",
        "source", "unit", "required_level", "region", "kind", "workflow_status",
        "tracking", "notes", "status",
    }
    for item in data.get("targets", []):
        source = item.get("source")
        targets.append(
            Target(
                id=item["id"],
                milestone=item.get("milestone", "unassigned"),
                function=item.get("function", item.get("symbol", item["id"])),
                symbol=item.get("symbol"),
                address=item.get("address"),
                source=config.resolve(source) if source else None,
                unit=item.get("unit"),
                required_level=item.get(
                    "required_level",
                    data.get("default_required_level", config.default_required_level),
                ),
                region=item.get("region", config.region),
                kind=item.get("kind", "function"),
                workflow_status=item.get("workflow_status", item.get("tracking", "BACKLOG")),
                notes=item.get("notes", ""),
                status=item.get("status", "NOT_STARTED"),
                extra={key: value for key, value in item.items() if key not in known},
            )
        )
    return targets


def get_target(targets: List[Target], target_id: str) -> Target:
    for target in targets:
        if target.id == target_id:
            return target
    raise KeyError(f"Unknown target id: {target_id}")


def pending_targets(targets: List[Target]) -> List[Target]:
    done = {"FULL_MATCH", "EQUIVALENT_MATCH"}
    closed = {"ACCEPTED", "NOT_REQUIRED"}
    result = [
        target for target in targets
        if target.buildable
        and target.status not in done
        and target.workflow_status not in closed
    ]
    result.sort(key=lambda target: target.id)
    return result


def _target_registry_rows(targets: List[Target]) -> Dict[str, Dict[str, Any]]:
    """Build certificate-validation rows from loaded Target objects."""
    return {
        target.id: {
            "id": target.id,
            "status": target.status,
            "symbol": target.symbol,
            "unit": target.unit,
            "address": target.address,
            **target.extra,
        }
        for target in targets
    }


def _certified_target_ids(
    targets: List[Target],
    rows_by_id: Optional[Dict[str, Dict[str, Any]]] = None,
) -> set[str]:
    rows = rows_by_id if rows_by_id is not None else _target_registry_rows(targets)
    return set(
        target.id
        for target in targets
        if target.status == "FULL_MATCH"
        or (
            target.status == "EQUIVALENT_MATCH"
            and equivalence_certificate_error(rows[target.id], rows) is None
        )
    )


def _callgraph_blocks_certification(target: Target) -> Optional[str]:
    """Return why a target cannot safely receive a compositional certificate."""
    if target.extra.get("callgraph_status") != "complete":
        return "call graph incomplete"
    if target.extra.get("has_indirect_calls"):
        return "has unresolved indirect calls"
    unresolved = target.extra.get("unresolved_called_functions", [])
    if unresolved:
        return "has unresolved callees: " + ", ".join(str(item) for item in unresolved)
    called = target.extra.get("called_functions", [])
    if not isinstance(called, list) or not all(isinstance(item, str) for item in called):
        return "called_functions is not an array of target ids"
    return None


@dataclass(frozen=True)
class RecertifyPlan:
    """Bottom-up certificate refresh plan for accepted targets."""

    ordered: List[Target]
    blocked: List[Target]
    reasons: Dict[str, str]
    block_reasons: Dict[str, str]


def plan_recertify_bottom_up(
    targets: List[Target],
) -> RecertifyPlan:
    """Order accepted targets that lack a current semantic certificate.

    Leaves and targets whose direct callees are already certified come first.
    When projecting the dry-run order, each queued target is treated as becoming
    certified so dependents can appear later in the same plan. Targets that
    remain blocked (incomplete call graph, uncertified callees outside the
    queue, cycles) are returned separately.
    """
    rows_by_id = _target_registry_rows(targets)
    certified_ids = _certified_target_ids(targets, rows_by_id)
    reasons: Dict[str, str] = {}
    need: Dict[str, Target] = {}
    for target in targets:
        if target.status not in ACCEPTED_MATCH_STATUSES:
            continue
        if target.status == "FULL_MATCH":
            continue  # FULL_MATCH is intrinsically certified; no certificate needed
        if not target.buildable:
            continue
        cert_error = equivalence_certificate_error(rows_by_id[target.id], rows_by_id)
        if cert_error is None:
            continue
        need[target.id] = target
        reasons[target.id] = cert_error

    ordered: List[Target] = []
    remaining = dict(need)
    projected_certified = set(certified_ids)
    while remaining:
        wave = []
        for target in remaining.values():
            block = _callgraph_blocks_certification(target)
            if block:
                continue
            called = target.extra.get("called_functions", [])
            if all(callee_id in projected_certified for callee_id in called):
                wave.append(target)
        if not wave:
            break
        wave.sort(key=lambda item: item.id)
        for target in wave:
            ordered.append(target)
            del remaining[target.id]
            projected_certified.add(target.id)

    blocked: List[Target] = []
    block_reasons: Dict[str, str] = {}
    for target in sorted(remaining.values(), key=lambda item: item.id):
        block = _callgraph_blocks_certification(target)
        if block is None:
            called = target.extra.get("called_functions", [])
            missing = [
                callee_id for callee_id in called if callee_id not in projected_certified
            ]
            if missing:
                block = "waiting on uncertified callees: " + ", ".join(missing)
            else:
                block = "dependency cycle or ordering stuck"
        blocked.append(target)
        block_reasons[target.id] = block

    return RecertifyPlan(
        ordered=ordered,
        blocked=blocked,
        reasons=reasons,
        block_reasons=block_reasons,
    )


def recertify_ready_wave(
    targets: List[Target],
    *,
    skip_ids: Optional[set[str]] = None,
) -> List[Target]:
    """Return accepted targets that can be certified with the current registry."""
    skip = skip_ids or set()
    rows_by_id = _target_registry_rows(targets)
    certified_ids = _certified_target_ids(targets, rows_by_id)
    wave: List[Target] = []
    for target in targets:
        if target.id in skip:
            continue
        if target.status not in ACCEPTED_MATCH_STATUSES or not target.buildable:
            continue
        if target.status == "FULL_MATCH":
            continue  # FULL_MATCH is intrinsically certified; no certificate needed
        if equivalence_certificate_error(rows_by_id[target.id], rows_by_id) is None:
            continue
        if _callgraph_blocks_certification(target) is not None:
            continue
        called = target.extra.get("called_functions", [])
        if all(callee_id in certified_ids for callee_id in called):
            wave.append(target)
    wave.sort(key=lambda item: item.id)
    return wave


def harness_targets(
    targets: List[Target],
    *,
    selection: str,
) -> List[Target]:
    """Select a safe bottom-up call-graph frontier for the cycle harness."""
    rows_by_id = _target_registry_rows(targets)
    certified_ids = _certified_target_ids(targets, rows_by_id)
    candidates = [
        target
        for target in targets
        if target.buildable
        and target.status not in ACCEPTED_MATCH_STATUSES
        and target.workflow_status not in {"ACCEPTED", "NOT_REQUIRED", "BLOCKED"}
    ]
    def is_leaf(target: Target) -> bool:
        return (
            target.extra.get("callgraph_status") == "complete"
            and not target.extra.get("called_functions", [])
            and not target.extra.get("unresolved_called_functions", [])
            and not target.extra.get("has_indirect_calls", False)
        )

    def has_accepted_callees(target: Target) -> bool:
        called = target.extra.get("called_functions", [])
        return (
            target.extra.get("callgraph_status") == "complete"
            and bool(called)
            and not target.extra.get("unresolved_called_functions", [])
            and not target.extra.get("has_indirect_calls", False)
            and all(target_id in certified_ids for target_id in called)
        )

    if selection == "leaf":
        candidates = [target for target in candidates if is_leaf(target)]
    elif selection == "callees-accepted":
        candidates = [target for target in candidates if has_accepted_callees(target)]
    elif selection == "ready":
        candidates = [
            target for target in candidates if is_leaf(target) or has_accepted_callees(target)
        ]
    elif selection != "pending":
        raise ValueError(f"Unknown harness selection: {selection}")

    candidates.sort(key=lambda target: target.id)
    return candidates


def validate_targets(config: CoopConfig, *, check_certificates: bool = True) -> List[str]:
    """Validate registry schema and status vocabularies.

    ``check_certificates=False`` skips equivalence-certificate staleness
    checks (a separate revalidation concern; see
    ``equivalence_certificate_migration_report``) so the schema gate can run
    independently of certificate refreshes.
    """
    data = load_targets_document(config)
    errors: List[str] = []
    if not isinstance(data.get("schema_version"), int):
        errors.append("top-level schema_version must be an integer")
    rows = data.get("targets")
    if not isinstance(rows, list):
        return [*errors, "top-level targets must be an array"]

    ids: Dict[str, int] = {}
    identities: Dict[tuple[str, str, Optional[str]], int] = {}
    for index, row in enumerate(rows, start=1):
        label = f"targets[{index - 1}]"
        if not isinstance(row, dict):
            errors.append(f"{label} must be an object")
            continue
        for field_name in ("id", "symbol", "address"):
            if field_name not in row:
                errors.append(f"{label} is missing {field_name}")
        target_id = row.get("id")
        if isinstance(target_id, str):
            if target_id in ids:
                errors.append(f"duplicate id {target_id!r} at rows {ids[target_id]} and {index}")
            ids[target_id] = index
        region = str(row.get("region", config.region))
        symbol = row.get("symbol")
        if isinstance(symbol, str):
            identity = (region, symbol, row.get("address"))
            if identity in identities:
                errors.append(
                    f"duplicate symbol identity {region}:{symbol}@{row.get('address')} "
                    f"at rows {identities[identity]} and {index}"
                )
            identities[identity] = index
        status = row.get("status", "NOT_STARTED")
        if status not in MATCH_STATUSES:
            errors.append(f"{label} has unknown match status {status!r}")
        workflow = row.get("workflow_status", row.get("tracking", "BACKLOG"))
        if workflow not in WORKFLOW_STATUSES:
            errors.append(f"{label} has unknown workflow_status {workflow!r}")
    known_ids = set(ids)
    rows_by_id = {
        str(row.get("id")): row for row in rows
        if isinstance(row, dict) and isinstance(row.get("id"), str)
    }
    for index, row in enumerate(rows):
        if not isinstance(row, dict):
            continue
        called = row.get("called_functions", [])
        if not isinstance(called, list) or not all(isinstance(value, str) for value in called):
            errors.append(f"targets[{index}].called_functions must be an array of target IDs")
            continue
        for called_id in called:
            if called_id not in known_ids:
                errors.append(f"targets[{index}] calls unknown target id {called_id!r}")
    if not check_certificates:
        return errors
    # Certificates are acceptance evidence only for EQUIVALENT_MATCH.
    # FULL_MATCH / downgraded rows may retain historical certificates.
    for index, row in enumerate(rows):
        if not isinstance(row, dict):
            continue
        if row.get("status") == "EQUIVALENT_MATCH" and "equivalence_certificate" in row:
            error = equivalence_certificate_error(row, rows_by_id)
            if error:
                errors.append(f"targets[{index}].equivalence_certificate: {error}")
    return errors


def equivalence_certificate_staleness_error(
    row: Dict[str, Any],
    rows_by_id: Dict[str, Dict[str, Any]],
    *,
    reject_architecture_models: Iterable[str] = (),
) -> Optional[str]:
    """Return why an equivalence certificate is stale relative to live constants."""
    certificate = row.get("equivalence_certificate")
    if not isinstance(certificate, dict):
        return "missing equivalence_certificate"
    error = equivalence_certificate_error(row, rows_by_id)
    if error:
        return error
    architecture = certificate.get("architecture")
    if isinstance(architecture, str) and architecture in reject_architecture_models:
        return f"architecture model {architecture!r} is rejected"
    return None


def equivalence_certificate_migration_report(
    config: CoopConfig,
) -> Dict[str, Any]:
    """Enumerate EQUIVALENT_MATCH rows with stale or missing equivalence certificates.

    FULL_MATCH rows are counted separately and never listed as affected.
    """
    data = load_targets_document(config)
    rows: List[Dict[str, Any]] = list(data.get("targets", []))
    rows_by_id = {
        str(row["id"]): row
        for row in rows
        if isinstance(row, dict) and isinstance(row.get("id"), str)
    }
    reject_models = set(config.reject_architecture_models)

    valid: List[Dict[str, Any]] = []
    stale: List[Dict[str, Any]] = []
    no_certificate: List[Dict[str, Any]] = []
    skipped_full_match = 0
    skipped_full_match_stale_cert = 0

    for row in rows:
        if not isinstance(row, dict):
            continue
        status = row.get("status", "NOT_STARTED")
        target_id = str(row.get("id", ""))

        if status == "FULL_MATCH":
            skipped_full_match += 1
            certificate = row.get("equivalence_certificate")
            if isinstance(certificate, dict):
                reason = equivalence_certificate_staleness_error(
                    row, rows_by_id, reject_architecture_models=reject_models
                )
                if reason:
                    skipped_full_match_stale_cert += 1
            continue

        if status != "EQUIVALENT_MATCH":
            continue

        certificate = row.get("equivalence_certificate")
        if not isinstance(certificate, dict):
            no_certificate.append(
                {
                    "id": target_id,
                    "status": status,
                    "workflow_status": row.get("workflow_status", "unknown"),
                    "certificate_error": "missing equivalence_certificate",
                }
            )
            continue

        reason = equivalence_certificate_staleness_error(
            row, rows_by_id, reject_architecture_models=reject_models
        )
        entry = {
            "id": target_id,
            "status": status,
            "workflow_status": row.get("workflow_status", "unknown"),
            "certificate_error": reason,
            "architecture": certificate.get("architecture"),
            "result_format": certificate.get("result_format"),
            "certificate_version": certificate.get("version"),
        }
        if reason:
            stale.append(entry)
        else:
            valid.append(entry)

    return {
        "architecture_model": ARCHITECTURE_MODEL,
        "result_format": RESULT_FORMAT,
        "equivalence_certificate_version": EQUIVALENCE_CERTIFICATE_VERSION,
        "reject_architecture_models": sorted(reject_models),
        "valid_count": len(valid),
        "stale_count": len(stale),
        "no_certificate_count": len(no_certificate),
        "skipped_full_match_count": skipped_full_match,
        "skipped_full_match_stale_cert_count": skipped_full_match_stale_cert,
        "affected_count": len(stale) + len(no_certificate),
        "valid": valid,
        "stale": stale,
        "no_certificate": no_certificate,
    }


def audit_promotion_registry(
    config: CoopConfig,
    *,
    apply: bool = False,
) -> Dict[str, Any]:
    """Audit EQUIVALENT_MATCH rows; optionally mark stale proofs for revalidation.

    Does not downgrade FULL_MATCH. Idempotent: already-downgraded rows are skipped.
    Historical evidence is preserved in the append-only attempt log on apply.
    """
    from tools.coop.lib.attempts import AttemptRecord, append_attempt
    from tools.coop.lib.equivalence_policy import (
        PromotionPolicy,
        ValidationLedger,
        classify_for_promotion,
        default_validation_ledger_path,
        proof_result_from_certificate,
    )
    from tools.ppc_equivalence.result import ProofStatus

    data = load_targets_document(config)
    rows: List[Dict[str, Any]] = list(data.get("targets", []))
    rows_by_id = {
        str(row["id"]): row
        for row in rows
        if isinstance(row, dict) and isinstance(row.get("id"), str)
    }
    policy = PromotionPolicy.from_config(config)
    ledger = ValidationLedger.load(default_validation_ledger_path())
    affected: List[Dict[str, Any]] = []
    valid_count = 0
    skipped_full_match = 0

    for row in rows:
        if not isinstance(row, dict):
            continue
        status = row.get("status", "NOT_STARTED")
        if status == "FULL_MATCH":
            skipped_full_match += 1
            continue
        if status != "EQUIVALENT_MATCH":
            continue

        target_id = str(row["id"])
        cert_error = equivalence_certificate_error(row, rows_by_id)
        blockers: tuple[str, ...] = ()
        confidence: Optional[str] = None
        action = "require-revalidation"

        if cert_error:
            reason = cert_error
        else:
            certificate = row.get("equivalence_certificate")
            proof = proof_result_from_certificate(
                ProofStatus.EQUIVALENT,
                certificate if isinstance(certificate, dict) else None,
            )
            decision = classify_for_promotion(proof, policy, ledger)
            confidence = decision.confidence_tier
            if decision.allowed:
                valid_count += 1
                continue
            blockers = decision.blockers
            reason = ",".join(blockers) if blockers else "promotion-policy-rejected"

        affected.append(
            {
                "id": target_id,
                "status": status,
                "workflow_status": row.get("workflow_status", "unknown"),
                "certificate_error": reason,
                "blockers": list(blockers),
                "confidence_tier": confidence,
                "action": action,
                "instruction_match": row.get("instruction_match"),
            }
        )

    applied: List[Dict[str, Any]] = []
    if apply and affected:
        attempt_log = config.resolve(config.attempt_log)
        for entry in affected:
            row = rows_by_id[entry["id"]]
            prior_status = row.get("status")
            prior_workflow = row.get("workflow_status")
            prior_cert = row.get("equivalence_certificate")
            cert_hash = None
            if isinstance(prior_cert, dict):
                cert_hash = prior_cert.get("certificate_sha256")

            append_attempt(
                attempt_log,
                AttemptRecord(
                    target_id=entry["id"],
                    function=str(row.get("function") or row.get("symbol") or entry["id"]),
                    region=str(row.get("region") or config.region),
                    unit=str(row.get("unit") or ""),
                    symbol=row.get("symbol"),
                    status="CODE_MATCH",
                    instruction_match=(
                        float(row["instruction_match"])
                        if row.get("instruction_match") is not None
                        else None
                    ),
                    relocation_match=None,
                    code_match_percent=None,
                    data_match_percent=None,
                    hypothesis=(
                        "audit-promotion: revalidation required — "
                        + str(entry["certificate_error"])
                    ),
                    next_change="Re-prove under current architecture model and promotion policy",
                    equivalence_status=row.get("equivalence_status"),
                    equivalence_detail=(
                        f"prior_status={prior_status}; prior_workflow={prior_workflow}; "
                        f"certificate_sha256={cert_hash}"
                    ),
                    equivalence_confidence=row.get("equivalence_confidence"),
                    equivalence_policy=row.get("equivalence_policy"),
                ),
            )
            row["status"] = "CODE_MATCH"
            row["workflow_status"] = "REVALIDATION_REQUIRED"
            row.pop("equivalence_confidence", None)
            row.pop("equivalence_policy", None)
            applied.append(
                {
                    "id": entry["id"],
                    "from_status": prior_status,
                    "to_status": "CODE_MATCH",
                    "from_workflow": prior_workflow,
                    "to_workflow": "REVALIDATION_REQUIRED",
                    "reason": entry["certificate_error"],
                }
            )
        with exclusive_targets_lock(config):
            # Re-load under the lock and apply the same id→CODE_MATCH mutations so a
            # concurrent cycle update is not overwritten by a stale in-memory copy.
            fresh = load_targets_document(config)
            fresh_by_id = {
                str(row["id"]): row
                for row in fresh.get("targets", [])
                if isinstance(row, dict) and isinstance(row.get("id"), str)
            }
            for entry in affected:
                row = fresh_by_id.get(entry["id"])
                if row is None or row.get("status") != "EQUIVALENT_MATCH":
                    continue
                row["status"] = "CODE_MATCH"
                row["workflow_status"] = "REVALIDATION_REQUIRED"
                row.pop("equivalence_confidence", None)
                row.pop("equivalence_policy", None)
            _write_targets_document_unlocked(config, fresh)

    return {
        "architecture_model": ARCHITECTURE_MODEL,
        "result_format": RESULT_FORMAT,
        "equivalence_policy": EQUIVALENCE_PROMOTION_POLICY,
        "reject_architecture_models": list(config.reject_architecture_models),
        "automatic_promotion": config.automatic_promotion,
        "allowed_confidence_tiers": sorted(config.allowed_confidence_tiers),
        "valid_count": valid_count,
        "affected_count": len(affected),
        "skipped_full_match": skipped_full_match,
        "applied": apply,
        "applied_count": len(applied),
        "affected": affected,
        "mutations": applied,
    }


@dataclass(frozen=True)
class SplitRange:
    unit: str
    section: str
    start: int
    end: int


_SPLIT_UNIT_RE = re.compile(r"^(?P<unit>[^\s].*):$")
_SPLIT_RANGE_RE = re.compile(
    r"^\s*(?P<section>\S+)\s+start:0x(?P<start>[0-9A-Fa-f]+)\s+end:0x(?P<end>[0-9A-Fa-f]+)"
)


def load_split_ranges(path: Path) -> List[SplitRange]:
    ranges: List[SplitRange] = []
    current_unit: Optional[str] = None
    for line in path.read_text(encoding="utf-8").splitlines():
        unit_match = _SPLIT_UNIT_RE.match(line)
        if unit_match and not line.startswith((" ", "\t")) and line != "Sections:":
            current_unit = unit_match.group("unit")
            continue
        range_match = _SPLIT_RANGE_RE.match(line)
        if current_unit and range_match:
            ranges.append(
                SplitRange(
                    unit=current_unit,
                    section=range_match.group("section"),
                    start=int(range_match.group("start"), 16),
                    end=int(range_match.group("end"), 16),
                )
            )
    return ranges


def _unit_for_symbol(symbol: SymbolEntry, ranges: Iterable[SplitRange]) -> Optional[str]:
    for item in ranges:
        if item.section == symbol.section and item.start <= symbol.address < item.end:
            unit = str(Path(item.unit).with_suffix(""))
            return unit
    return None


def _display_name(symbol: str) -> str:
    info = demangle_symbol(symbol)
    function = info.function
    if info.is_ctor and info.class_name:
        function = info.class_name
    elif info.is_dtor and info.class_name:
        function = f"~{info.class_name}"
    parts = [part for part in (info.namespace, info.class_name, function) if part]
    if not parts or (len(parts) == 1 and parts[0] == symbol):
        return symbol
    return "::".join(parts) + (info.args or "")


def _source_maps(project: Any) -> tuple[Dict[str, str], Dict[str, str]]:
    source_by_unit: Dict[str, str] = {}
    objdiff_by_unit: Dict[str, str] = {}
    try:
        units = project.load_objdiff_units()
    except FileNotFoundError:
        return source_by_unit, objdiff_by_unit
    for unit in units:
        canonical = unit.name.removeprefix("main/")
        objdiff_by_unit[canonical] = canonical
        if unit.source_path:
            source_by_unit[canonical] = str(unit.source_path.relative_to(project.root))
    return source_by_unit, objdiff_by_unit


def import_symbols(
    project: Any,
    config: CoopConfig,
    *,
    kind: str = "function",
    _data: Optional[Dict[str, Any]] = None,
) -> tuple[Dict[str, Any], int, int]:
    """Return an updated registry plus (added, skipped) counts.

    Curated records are never replaced. Imported IDs are address-based so a later
    semantic rename does not create a second target.
    """
    data = load_targets_document(config) if _data is None else _data
    data.setdefault("schema_version", 2)
    rows = data.setdefault("targets", [])
    for row in rows:
        if row.get("origin") == "symbols.txt" and row.get("workflow_status") == "BACKLOG":
            row["workflow_status"] = "DISCOVERY"
    symbols_path = project.root / "config" / config.region / "symbols.txt"
    splits_path = project.root / "config" / config.region / "splits.txt"
    symbols = load_symbols(symbols_path)
    ranges = load_split_ranges(splits_path) if splits_path.is_file() else []
    source_by_unit, _ = _source_maps(project)

    existing_symbols: Dict[tuple[str, Any], set[Optional[str]]] = {}
    for row in rows:
        key = (str(row.get("region", config.region)), row.get("symbol"))
        existing_symbols.setdefault(key, set()).add(row.get("address"))
    existing_ids = {row["id"] for row in rows if isinstance(row, dict) and "id" in row}
    added = 0
    skipped = 0
    for entry in symbols:
        symbol_kind = entry.sym_type or "unknown"
        if kind != "all" and symbol_kind != kind:
            continue
        identity = (config.region, entry.name)
        known_addresses = existing_symbols.get(identity, set())
        if entry.address_hex in known_addresses or None in known_addresses:
            skipped += 1
            continue
        base_id = f"{config.region}-{entry.address:08x}"
        target_id = base_id
        suffix = 2
        while target_id in existing_ids:
            target_id = f"{base_id}-{suffix}"
            suffix += 1
        unit = _unit_for_symbol(entry, ranges)
        row: Dict[str, Any] = {
            "id": target_id,
            "region": config.region,
            "kind": symbol_kind,
            "milestone": "unassigned",
            "function": _display_name(entry.name),
            "symbol": entry.name,
            "address": entry.address_hex,
            "size": f"0x{entry.size:X}" if entry.size is not None else None,
            "unit": unit,
            "required_level": data.get("default_required_level", config.default_required_level),
            "workflow_status": "DISCOVERY" if symbol_kind == "function" else "NOT_REQUIRED",
            "status": "NOT_STARTED",
            "origin": "symbols.txt",
        }
        if unit and unit in source_by_unit:
            row["source"] = source_by_unit[unit]
        rows.append(row)
        existing_symbols.setdefault(identity, set()).add(entry.address_hex)
        existing_ids.add(target_id)
        added += 1
    rows.sort(key=lambda row: (str(row.get("region", config.region)), str(row.get("address") or ""), row["id"]))
    return data, added, skipped


def sync_symbol_names(
    project: Any,
    config: CoopConfig,
    *,
    _data: Optional[Dict[str, Any]] = None,
) -> tuple[Dict[str, Any], int, int, int]:
    """Re-sync imported registry symbol names from the current symbols.txt.

    Address-based rows imported from symbols.txt drift when symbol recovery
    renames a function afterwards: the row keeps the old placeholder name
    (e.g. ``func_80058714``) while symbols.txt (and the retail objects, and
    usually the decompiled source) now use the recovered name (e.g.
    ``getSubField78``).  This pass rewrites ``symbol`` / ``function`` /
    ``size`` for ``origin == symbols.txt`` rows whose address still maps to
    a current symbols.txt entry with a different name.

    Curated rows (origin != symbols.txt) are never touched.  Rows whose
    address no longer has a symbols.txt entry are left as-is.

    Returns (data, renamed, size_only, unchanged).
    """
    data = load_targets_document(config) if _data is None else _data
    rows = data.setdefault("targets", [])
    symbols_path = project.root / "config" / config.region / "symbols.txt"
    symbols = load_symbols(symbols_path)
    # address -> current SymbolEntries.  Labels can share an address with the
    # function that starts there (symbols.txt lists the function first, then
    # its entry labels); pick the entry matching the row's kind instead of
    # letting the trailing label overwrite the function name.
    by_address: Dict[str, List[Any]] = {}
    for entry in symbols:
        by_address.setdefault(entry.address_hex, []).append(entry)

    renamed = 0
    size_only = 0
    unchanged = 0
    for row in rows:
        if row.get("origin") != "symbols.txt":
            continue
        address = row.get("address")
        entries = by_address.get(address, ()) if address else ()
        kind = row.get("kind")
        entry = next((item for item in entries if item.sym_type == kind), None)
        if entry is None and kind == "function":
            entry = next((item for item in entries if item.sym_type == "function"), None)
        if entry is None:
            unchanged += 1
            continue
        symbol = row.get("symbol")
        new_symbol = entry.name
        changed = False
        if symbol != new_symbol:
            row["symbol"] = new_symbol
            row["function"] = _display_name(new_symbol)
            changed = True
        new_size = f"0x{entry.size:X}" if entry.size is not None else None
        if row.get("size") != new_size and new_size is not None:
            row["size"] = new_size
        if changed:
            renamed += 1
        elif row.get("size") != new_size and new_size is not None:
            size_only += 1
        else:
            unchanged += 1
    return data, renamed, size_only, unchanged


def dedupe_registry(
    config: CoopConfig,
    *,
    _data: Optional[Dict[str, Any]] = None,
) -> tuple[Dict[str, Any], int, int]:
    """Drop duplicate address rows (e.g. ``us-80058d7c-2`` alongside
    ``us-80058d7c``) keeping the canonical base row, and re-point callgraph
    references from the dropped ids to the kept id.

    Duplicates arise when ``import_symbols`` runs before a stale-name sync:
    a row carrying an old placeholder name causes the same address to be
    imported again under a ``-2`` suffix id.  Returns (data, removed, repointed).
    """
    data = load_targets_document(config) if _data is None else _data
    rows = data.setdefault("targets", [])
    region = str(data.get("region") or config.region)

    by_addr: Dict[str, list[Dict[str, Any]]] = {}
    for row in rows:
        by_addr.setdefault(row.get("address"), []).append(row)

    keep_ids: Dict[str, str] = {}  # dropped id -> kept id
    for addr, group in by_addr.items():
        if not addr or len(group) < 2:
            continue
        base_id = f"{region}-{addr[2:].lower()}" if str(addr).lower().startswith("0x") else None
        base = next((r for r in group if r.get("id") == base_id), None)
        if base is None:
            def _suffix(r: Dict[str, Any]) -> int:
                m = re.search(r"-(\d+)$", str(r.get("id", "")))
                return int(m.group(1)) if m else 0

            base = min(group, key=_suffix)
        for row in group:
            if row is base:
                continue
            # carry over fields the base row may lack (kept row is authoritative)
            for key in ("source_present", "size", "symbol", "function"):
                if key in row and key not in base:
                    base[key] = row[key]
            keep_ids[row["id"]] = base["id"]

    removed = len(keep_ids)
    if not removed:
        return data, 0, 0
    drop_ids = set(keep_ids)
    rows[:] = [row for row in rows if row.get("id") not in drop_ids]
    repointed = 0
    for row in rows:
        for key in ("called_functions", "unresolved_called_functions", "depends_on"):
            refs = row.get(key)
            if not isinstance(refs, list):
                continue
            rewritten = [keep_ids.get(r, r) for r in refs]
            if rewritten != refs:
                row[key] = rewritten
                repointed += sum(1 for a, b in zip(rewritten, refs) if a != b)
    return data, removed, repointed




@dataclass
class FunctionCalls:
    symbol: str
    address: Optional[int]
    # (operand, destination, kind) where kind is "bl" or tail "b"
    direct: List[tuple[Optional[str], int, str]] = field(default_factory=list)
    has_indirect: bool = False


_ASM_FN_RE = re.compile(r'^\.fn\s+"?(?P<symbol>[^",\s]+)"?\s*,')
_ASM_ENDFN_RE = re.compile(r"^\.endfn\b")
_ABI_HELPER_RE = re.compile(r"^_(?:save|rest)(?:gpr|fpr)_\d+$")
_ASM_INSN_RE = re.compile(
    r"^/\*\s*(?P<address>[0-9A-Fa-f]{8})\s+[0-9A-Fa-f]{8}\s+"
    r"(?P<bytes>(?:[0-9A-Fa-f]{2}\s+){3}[0-9A-Fa-f]{2})\s*\*/\s*"
    r"(?P<mnemonic>\S+)(?:\s+(?P<operand>\S+))?"
)


def _branch_destination(address: int, word: int) -> int:
    displacement = word & 0x03FFFFFC
    if displacement & 0x02000000:
        displacement -= 0x04000000
    if word & 0x2:  # AA: absolute address
        return displacement & 0xFFFFFFFF
    return (address + displacement) & 0xFFFFFFFF


def parse_asm_calls(path: Path) -> List[FunctionCalls]:
    functions: List[FunctionCalls] = []
    current: Optional[FunctionCalls] = None
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        fn_match = _ASM_FN_RE.match(line)
        if fn_match:
            current = FunctionCalls(symbol=fn_match.group("symbol"), address=None)
            continue
        if current is None:
            continue
        if _ASM_ENDFN_RE.match(line):
            functions.append(current)
            current = None
            continue
        instruction = _ASM_INSN_RE.match(line)
        if not instruction:
            continue
        address = int(instruction.group("address"), 16)
        if current.address is None:
            current.address = address
        mnemonic = instruction.group("mnemonic")
        if mnemonic in {"bl", "b"}:
            word = int(instruction.group("bytes").replace(" ", ""), 16)
            operand = (instruction.group("operand") or "").split("+")[0]
            # Tail calls are plain `b symbol` (LK=0) with a reloc; local labels
            # (`.L…` / `lbl_…`) stay intra-function control flow, not callees.
            if mnemonic == "b":
                if not operand or operand.startswith(".") or operand.startswith("lbl_"):
                    continue
            current.direct.append(
                (operand or None, _branch_destination(address, word), mnemonic)
            )
        elif mnemonic in {"bctrl", "blrl"}:
            current.has_indirect = True
    return functions


def sync_called_functions(
    project: Any,
    config: CoopConfig,
    *,
    _data: Optional[Dict[str, Any]] = None,
) -> tuple[Dict[str, Any], int, int, int]:
    """Populate direct call edges from generated retail assembly.

    Returns the updated document and counts for scanned functions, resolved
    direct edges, and unresolved direct edges.
    """
    data = load_targets_document(config) if _data is None else _data
    rows = data.get("targets", [])
    by_address: Dict[tuple[str, str], List[Dict[str, Any]]] = {}
    by_symbol: Dict[tuple[str, str], List[Dict[str, Any]]] = {}
    for row in rows:
        if row.get("kind", "function") != "function":
            continue
        region = str(row.get("region", config.region))
        address = row.get("address")
        symbol = row.get("symbol")
        if address:
            by_address.setdefault((region, str(address).upper()), []).append(row)
        if symbol:
            by_symbol.setdefault((region, str(symbol)), []).append(row)

    scanned = 0
    resolved_edges = 0
    unresolved_edges = 0
    asm_root = project.root / "build" / config.region / "asm"
    if not asm_root.is_dir():
        raise FileNotFoundError(
            f"Retail assembly not found: {asm_root}; run configure/baseline first"
        )
    for asm_path in sorted(asm_root.rglob("*.s")):
        for function in parse_asm_calls(asm_path):
            caller_rows = (
                by_address.get((config.region, f"0X{function.address:08X}"), [])
                if function.address is not None
                else []
            )
            if not caller_rows:
                caller_rows = by_symbol.get((config.region, function.symbol), [])
            if not caller_rows:
                continue
            called_ids: set[str] = set()
            unresolved: set[str] = set()
            abi_helpers: set[str] = set()
            for operand, destination, kind in function.direct:
                if operand and _ABI_HELPER_RE.match(operand):
                    abi_helpers.add(operand)
                    continue
                destination_rows = by_address.get(
                    (config.region, f"0X{destination:08X}"), []
                )
                if not destination_rows and operand:
                    destination_rows = by_symbol.get((config.region, operand), [])
                if operand and len(destination_rows) > 1:
                    exact = [row for row in destination_rows if row.get("symbol") == operand]
                    if exact:
                        destination_rows = exact
                if destination_rows:
                    called_ids.add(str(destination_rows[0]["id"]))
                    resolved_edges += 1
                elif kind == "bl":
                    # Tail `b` misses stay silent — many non-local names are not
                    # registry targets; only `bl` must fail closed as unresolved.
                    unresolved.add(operand or f"0x{destination:08X}")
                    unresolved_edges += 1
            for row in caller_rows:
                row["called_functions"] = sorted(called_ids)
                row["unresolved_called_functions"] = sorted(unresolved)
                row["abi_helper_calls"] = sorted(abi_helpers)
                row["has_indirect_calls"] = function.has_indirect
                row["callgraph_status"] = "complete"
                row["callgraph_source"] = str(asm_path.relative_to(project.root))
                scanned += 1
    data["callgraph"] = {
        "region": config.region,
        "source": f"build/{config.region}/asm",
        "format": 1,
        "direct_calls": "PPC bl destination + tail b to non-local symbol",
        "indirect_calls_are_unresolved": True,
    }
    return data, scanned, resolved_edges, unresolved_edges
