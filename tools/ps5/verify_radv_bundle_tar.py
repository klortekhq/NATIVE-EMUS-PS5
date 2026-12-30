#!/usr/bin/env python3
"""Verify a frozen PS5 RADV tarball via clean restoration, confinement, and inventory."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import posixpath
import re
import stat
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

EXPECTED_ROOT = "radv-bundle"
REQUIRED_EXECUTABLES = (
    "sdk/bin/prospero-clang",
    "sdk/bin/prospero-clang++",
    "sdk/bin/prospero-lld",
)
SHA256_LINE_RE = re.compile(r"^([0-9a-fA-F]{64})\s+\*?(.+)$")


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_sha256_file(sha_path: Path, expected_name: str) -> str:
    lines = [ln.strip() for ln in sha_path.read_text(encoding="utf-8").splitlines() if ln.strip()]
    if len(lines) != 1:
        raise SystemExit(f"expected exactly 1 digest line in {sha_path}, got {len(lines)}")
    match = SHA256_LINE_RE.match(lines[0])
    if not match:
        raise SystemExit(f"malformed sha256sum line in {sha_path}: {lines[0]!r}")
    digest_hex, recorded_name = match.group(1).lower(), match.group(2).strip()
    if posixpath.basename(recorded_name) != expected_name:
        raise SystemExit(
            f"sha256 file target mismatch: recorded={recorded_name!r}, expected={expected_name!r}"
        )
    return digest_hex


def normalize_member_path(raw: str, *, is_dir: bool) -> str:
    if not raw or "\x00" in raw or "\\" in raw:
        raise SystemExit(f"invalid tar member path: {raw!r}")
    if raw.startswith("/"):
        raise SystemExit(f"absolute tar member path rejected: {raw!r}")
    if is_dir and raw.endswith("/"):
        trimmed = raw[:-1]
    elif raw.endswith("/"):
        raise SystemExit(f"non-directory tar member with trailing slash rejected: {raw!r}")
    else:
        trimmed = raw
    if not trimmed:
        raise SystemExit(f"empty tar member path rejected: {raw!r}")
    parts = trimmed.split("/")
    if any(part in ("", ".", "..") for part in parts):
        raise SystemExit(f"non-canonical or traversal tar member path rejected: {raw!r}")
    if parts[0] != EXPECTED_ROOT:
        raise SystemExit(f"tar member outside {EXPECTED_ROOT}/ rejected: {raw!r}")
    if len(parts) == 1 and not is_dir:
        raise SystemExit(f"unexpected root entry for non-directory member: {raw!r}")
    return "/".join(parts)


def check_internal_link(link_member_path: str, raw_target: str, *, is_hardlink: bool) -> str:
    if not raw_target or "\x00" in raw_target or "\\" in raw_target:
        raise SystemExit(f"invalid link target in {link_member_path!r}: {raw_target!r}")
    if raw_target.startswith("/"):
        raise SystemExit(f"absolute link target rejected for {link_member_path!r}: {raw_target!r}")

    if is_hardlink:
        return normalize_member_path(raw_target, is_dir=False)

    # Pre-extraction lexical check; real filesystem multi-hop resolution is enforced
    # by walk_and_inventory() before any validator or external consumer opens files.
    parent = posixpath.dirname(link_member_path)
    joined = posixpath.normpath(posixpath.join(parent, raw_target))
    if joined == ".." or joined.startswith("../"):
        raise SystemExit(
            f"symlink target escapes archive root for {link_member_path!r}: {raw_target!r}"
        )
    parts = joined.split("/")
    if parts[0] != EXPECTED_ROOT:
        raise SystemExit(
            f"symlink target escapes {EXPECTED_ROOT}/ for {link_member_path!r}: {raw_target!r}"
        )
    return joined


def ensure_no_symlink_ancestors(base: Path, rel_parts: list[str]) -> None:
    cur = base
    for part in rel_parts[:-1]:
        cur = cur / part
        if cur.is_symlink():
            raise SystemExit(f"refusing to traverse symlink ancestor during extract: {cur}")


def safe_extract_and_audit(tarball: Path, dest_dir: Path) -> None:
    seen_paths: dict[str, str] = {}
    hardlink_targets: list[tuple[str, str]] = []
    regular_paths: set[str] = set()

    with tarfile.open(tarball, "r:gz") as tf:
        members = tf.getmembers()
        if not members:
            raise SystemExit("empty tarball rejected")

        normalized_entries: list[tuple[tarfile.TarInfo, str]] = []
        for member in members:
            if not (member.isdir() or member.isreg() or member.issym() or member.islnk()):
                raise SystemExit(
                    f"unsupported special tar member type rejected: {member.name!r} (type={member.type!r})"
                )
            if (member.mode & 0o6000) != 0:
                raise SystemExit(f"setuid/setgid mode bits rejected: {member.name!r}")

            norm = normalize_member_path(member.name, is_dir=member.isdir())
            if norm in seen_paths:
                raise SystemExit(f"duplicate tar member rejected: {norm!r}")
            kind = (
                "dir"
                if member.isdir()
                else "reg"
                if member.isreg()
                else "sym"
                if member.issym()
                else "lnk"
            )
            seen_paths[norm] = kind

            if member.isreg():
                if (member.mode & 0o400) == 0:
                    raise SystemExit(f"unreadable regular file mode rejected: {norm!r}")
                regular_paths.add(norm)
            elif member.issym():
                check_internal_link(norm, member.linkname, is_hardlink=False)
            elif member.islnk():
                target_norm = check_internal_link(norm, member.linkname, is_hardlink=True)
                hardlink_targets.append((norm, target_norm))

            normalized_entries.append((member, norm))

        if f"{EXPECTED_ROOT}/manifest.json" not in regular_paths:
            raise SystemExit(f"tarball missing regular file {EXPECTED_ROOT}/manifest.json")

        for link_path, target_norm in hardlink_targets:
            if target_norm not in regular_paths:
                raise SystemExit(
                    f"hardlink {link_path!r} does not target an internal regular file: {target_norm!r}"
                )

        dir_modes: list[tuple[Path, int]] = []
        deferred_links: list[tuple[tarfile.TarInfo, str]] = []

        for member, norm in normalized_entries:
            rel_parts = norm.split("/")
            ensure_no_symlink_ancestors(dest_dir, rel_parts)
            target_path = dest_dir.joinpath(*rel_parts)

            if member.isdir():
                target_path.mkdir(parents=True, exist_ok=True)
                if target_path.is_symlink():
                    raise SystemExit(f"directory destination is a symlink: {norm!r}")
                dir_modes.append((target_path, member.mode & 0o777))
            elif member.isreg():
                target_path.parent.mkdir(parents=True, exist_ok=True)
                ensure_no_symlink_ancestors(dest_dir, rel_parts)
                src = tf.extractfile(member)
                if src is None:
                    raise SystemExit(f"failed reading regular member from tar: {norm!r}")
                flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL
                if hasattr(os, "O_NOFOLLOW"):
                    flags |= os.O_NOFOLLOW
                fd = os.open(target_path, flags, 0o600)
                try:
                    with os.fdopen(fd, "wb") as out:
                        while True:
                            chunk = src.read(1024 * 1024)
                            if not chunk:
                                break
                            out.write(chunk)
                finally:
                    src.close()
                os.chmod(target_path, member.mode & 0o777)
            else:
                deferred_links.append((member, norm))

        for member, norm in deferred_links:
            rel_parts = norm.split("/")
            ensure_no_symlink_ancestors(dest_dir, rel_parts)
            target_path = dest_dir.joinpath(*rel_parts)
            target_path.parent.mkdir(parents=True, exist_ok=True)
            if member.islnk():
                target_norm = normalize_member_path(member.linkname, is_dir=False)
                src_path = dest_dir.joinpath(*target_norm.split("/"))
                st = os.lstat(src_path)
                if not stat.S_ISREG(st.st_mode):
                    raise SystemExit(f"hardlink source is not a regular file: {target_norm!r}")
                os.link(src_path, target_path)
            elif member.issym():
                os.symlink(member.linkname, target_path)

        # Restored directories are normalized with owner rwx (| 0o700) so the extracting
        # owner can traverse and verify the restored tree deterministically.
        for dpath, raw_mode in sorted(dir_modes, key=lambda item: len(item[0].parts), reverse=True):
            os.chmod(dpath, raw_mode | 0o700)


def is_within_root(resolved: Path, root_real: Path) -> bool:
    try:
        resolved.relative_to(root_real)
        return True
    except ValueError:
        return False


def resolve_confined_symlink(link_path: Path, rel: str, root_real: Path) -> tuple[str, str]:
    raw_target = os.readlink(link_path)
    if os.path.isabs(raw_target):
        raise SystemExit(f"absolute symlink rejected post-restore: {rel!r} -> {raw_target!r}")
    try:
        resolved = link_path.resolve(strict=True)
    except (FileNotFoundError, RuntimeError, OSError) as exc:
        raise SystemExit(
            f"dangling or cyclic symlink rejected post-restore: {rel!r} -> {raw_target!r}"
        ) from exc
    if not is_within_root(resolved, root_real):
        raise SystemExit(f"escaping symlink rejected post-restore: {rel!r} -> {raw_target!r}")
    return raw_target, resolved.relative_to(root_real).as_posix()


def walk_and_inventory(restored_root: Path) -> tuple[list[dict], list[str], dict[str, int]]:
    root_real = restored_root.resolve(strict=True)
    entries: list[dict] = []
    sha_lines: list[str] = []
    counts = {"dirs": 0, "regular_files": 0, "symlinks": 0}

    for dirpath, dirnames, filenames in os.walk(root_real, topdown=True, followlinks=False):
        dirnames.sort()
        filenames.sort()
        cur_dir = Path(dirpath)
        rel_dir = cur_dir.relative_to(root_real).as_posix()
        st_dir = os.lstat(cur_dir)
        if not stat.S_ISDIR(st_dir.st_mode):
            raise SystemExit(f"expected directory during walk: {rel_dir!r}")
        if rel_dir != ".":
            counts["dirs"] += 1
            entries.append(
                {
                    "path": rel_dir,
                    "type": "dir",
                    "mode": f"{stat.S_IMODE(st_dir.st_mode):04o}",
                }
            )

        kept_dirnames: list[str] = []
        for dname in dirnames:
            dpath = cur_dir / dname
            st = os.lstat(dpath)
            rel = dpath.relative_to(root_real).as_posix()
            if stat.S_ISLNK(st.st_mode):
                raw_target, resolved_rel = resolve_confined_symlink(dpath, rel, root_real)
                counts["symlinks"] += 1
                entries.append(
                    {
                        "path": rel,
                        "type": "symlink",
                        "mode": f"{stat.S_IMODE(st.st_mode):04o}",
                        "link_target": raw_target,
                        "resolved_target": resolved_rel,
                    }
                )
            else:
                kept_dirnames.append(dname)
        dirnames[:] = kept_dirnames

        for fname in filenames:
            fpath = cur_dir / fname
            st = os.lstat(fpath)
            rel = fpath.relative_to(root_real).as_posix()
            if stat.S_ISLNK(st.st_mode):
                raw_target, resolved_rel = resolve_confined_symlink(fpath, rel, root_real)
                counts["symlinks"] += 1
                entries.append(
                    {
                        "path": rel,
                        "type": "symlink",
                        "mode": f"{stat.S_IMODE(st.st_mode):04o}",
                        "link_target": raw_target,
                        "resolved_target": resolved_rel,
                    }
                )
            elif stat.S_ISREG(st.st_mode):
                resolved = fpath.resolve(strict=True)
                if not is_within_root(resolved, root_real):
                    raise SystemExit(f"regular file resolves outside bundle root: {rel!r}")
                digest_hex = sha256_file(fpath)
                counts["regular_files"] += 1
                entries.append(
                    {
                        "path": rel,
                        "type": "file",
                        "mode": f"{stat.S_IMODE(st.st_mode):04o}",
                        "size": st.st_size,
                        "sha256": digest_hex,
                    }
                )
                sha_lines.append(f"{digest_hex}  {EXPECTED_ROOT}/{rel}")
            else:
                raise SystemExit(f"unsupported non-regular filesystem entry rejected: {rel!r}")

    entries.sort(key=lambda item: item["path"])
    sha_lines.sort()
    return entries, sha_lines, counts


def verify_required_executables(restored_root: Path) -> None:
    root_real = restored_root.resolve(strict=True)
    for rel in REQUIRED_EXECUTABLES:
        p = restored_root / rel
        if not p.exists():
            raise SystemExit(f"required executable missing post-restore: {rel}")
        resolved = p.resolve(strict=True)
        if not is_within_root(resolved, root_real):
            raise SystemExit(f"required executable resolves outside bundle root: {rel}")
        st = os.stat(resolved)
        if not stat.S_ISREG(st.st_mode):
            raise SystemExit(f"required executable is not a regular file: {rel}")
        mode = stat.S_IMODE(st.st_mode)
        if (mode & stat.S_IXUSR) == 0 or not os.access(resolved, os.X_OK):
            raise SystemExit(
                f"required executable lacks owner/effective execute permission: {rel} (mode={mode:04o})"
            )


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Restore and validate a frozen PS5 RADV bundle tarball in a clean directory."
    )
    parser.add_argument("--tarball", required=True, type=Path)
    parser.add_argument("--sha256-file", required=True, type=Path)
    parser.add_argument("--source-manifest", required=True, type=Path)
    parser.add_argument("--validator", required=True, type=Path)
    parser.add_argument("--inventory-out", required=True, type=Path)
    parser.add_argument("--sums-out", required=True, type=Path)
    args = parser.parse_args()

    tarball = args.tarball.resolve(strict=True)
    sha_file = args.sha256_file.resolve(strict=True)
    source_manifest = args.source_manifest.resolve(strict=True)
    validator = args.validator.resolve(strict=True)

    expected_tar_sha = parse_sha256_file(sha_file, tarball.name)
    actual_tar_sha = sha256_file(tarball)
    if actual_tar_sha != expected_tar_sha:
        raise SystemExit(
            f"tarball sha256 mismatch: actual={actual_tar_sha} != expected={expected_tar_sha}"
        )

    with tempfile.TemporaryDirectory(prefix="radv-bundle-restore-") as tmp:
        tmp_path = Path(tmp)
        os.chmod(tmp_path, 0o700)
        safe_extract_and_audit(tarball, tmp_path)

        restored_root = tmp_path / EXPECTED_ROOT
        if not restored_root.is_dir() or restored_root.is_symlink():
            raise SystemExit(f"restored root missing or invalid: {restored_root}")

        # Enforce complete real-path symlink confinement and owner executability BEFORE
        # invoking validate_radv_bundle.py (which opens files following symlinks).
        entries, sha_lines, counts = walk_and_inventory(restored_root)
        verify_required_executables(restored_root)

        restored_manifest = restored_root / "manifest.json"
        if restored_manifest.is_symlink() or not restored_manifest.is_file():
            raise SystemExit("restored manifest.json is missing or not a regular file")

        src_bytes = source_manifest.read_bytes()
        dst_bytes = restored_manifest.read_bytes()
        if src_bytes != dst_bytes:
            raise SystemExit("restored manifest.json does not match source manifest.json byte-for-byte")

        proc = subprocess.run(
            [sys.executable, str(validator), str(restored_root)],
            capture_output=True,
            text=True,
            check=False,
        )
        if proc.returncode != 0:
            raise SystemExit(
                f"validate_radv_bundle.py failed on restored bundle (rc={proc.returncode}): "
                f"{proc.stdout.strip()} {proc.stderr.strip()}"
            )

        manifest_obj = json.loads(dst_bytes.decode("utf-8"))

        inventory = {
            "schema_version": 1,
            "tarball_name": tarball.name,
            "tarball_sha256": actual_tar_sha,
            "tarball_size_bytes": tarball.stat().st_size,
            "manifest_sha256": hashlib.sha256(dst_bytes).hexdigest(),
            "revisions": manifest_obj.get("revisions", {}),
            "validator_output": proc.stdout.strip(),
            "counts": counts,
            "mode_normalization_note": (
                "Restored directories are normalized with owner rwx (mode | 0o700) during extraction; "
                "inventory modes describe the restored filesystem state rather than exact raw tar directory modes."
            ),
            "reproducibility_note": (
                "Normalized tar metadata yields deterministic archive packaging for identical inputs, "
                "not proof of bit-for-bit reproducible upstream Mesa/Clang binary compilation."
            ),
            "entries": entries,
        }

        args.inventory_out.parent.mkdir(parents=True, exist_ok=True)
        args.sums_out.parent.mkdir(parents=True, exist_ok=True)
        args.inventory_out.write_text(json.dumps(inventory, indent=2) + "\n", encoding="utf-8")
        args.sums_out.write_text("\n".join(sha_lines) + "\n", encoding="utf-8")

    print(
        "RADV tarball restore PASS "
        f"tar_sha256={actual_tar_sha[:12]} "
        f"files={counts['regular_files']} dirs={counts['dirs']} symlinks={counts['symlinks']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
