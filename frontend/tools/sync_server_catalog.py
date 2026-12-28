#!/usr/bin/env python3
"""Fetch and strictly validate a read-only emus:// shelf catalog from SERVER-EMUS-PS5."""
import argparse
import os
import re
import sys
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

HEX64_RE = re.compile(r"^[0-9a-fA-F]{64}$")
SYS_RE = re.compile(r"^[a-z0-9_-]{1,32}$")


def validate_tsv(text: str) -> tuple[list[str], int]:
    """Validate 5-column SERVER-EMUS-PS5 shelf TSV rows matching model.cpp rules."""
    valid_rows: list[str] = []
    rejected = 0
    for raw in text.splitlines():
        line = raw.rstrip("\r")
        if not line or line.startswith("#"):
            continue
        if len(line) > 8192:
            rejected += 1
            continue
        fields = line.split("\t")
        if len(fields) < 4 or len(fields) > 5:
            rejected += 1
            continue
        system, gid, title, uri = fields[0], fields[1], fields[2], fields[3]
        cover = fields[4] if len(fields) == 5 else ""
        if not SYS_RE.fullmatch(system) or not HEX64_RE.fullmatch(gid):
            rejected += 1
            continue
        if not title or len(title) > 512 or any(ord(c) < 32 or ord(c) == 127 for c in title):
            rejected += 1
            continue
        if not uri.startswith("emus://") or len(uri) > 4096 or "\\" in uri or ".." in uri.split("/"):
            rejected += 1
            continue
        if any(ord(c) < 32 or ord(c) == 127 for c in uri):
            rejected += 1
            continue
        rest = uri[len("emus://"):]
        parts = rest.split("/")
        if len(parts) < 2 or not parts[0] or parts[1] != gid:
            rejected += 1
            continue
        if cover and (len(cover) > 4096 or not (cover.startswith("http://") or cover.startswith("https://"))):
            rejected += 1
            continue
        valid_rows.append("\t".join([system, gid, title, uri, cover]))
    return valid_rows, rejected


def fetch_catalog(server: str, system: str = "", authority: str = "", token: str = "") -> str:
    parsed = urllib.parse.urlparse(server.rstrip("/"))
    if parsed.scheme not in {"http", "https"} or not parsed.netloc:
        raise ValueError("server URL must be http(s)://host:port")
    query = {}
    if system:
        query["system"] = system
    if authority:
        query["authority"] = authority
    url = f"{server.rstrip('/')}/api/v1/shelf/library.tsv"
    if query:
        url += "?" + urllib.parse.urlencode(query)
    headers = {"User-Agent": "NATIVE-EMUS-PS5/1"}
    if token:
        headers["Authorization"] = f"Bearer {token}"
    req = urllib.request.Request(url, headers=headers, method="GET")
    with urllib.request.urlopen(req, timeout=30) as resp:
        return resp.read().decode("utf-8")


def write_atomic(output: Path, rows: list[str]) -> None:
    output.parent.mkdir(parents=True, exist_ok=True)
    tmp = output.with_suffix(output.suffix + ".tmp")
    content = "# synced from SERVER-EMUS-PS5 (emus:// read-only URIs)\n" + "\n".join(rows) + ("\n" if rows else "")
    tmp.write_text(content, encoding="utf-8")
    os.replace(tmp, output)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("server", help="Base URL of SERVER-EMUS-PS5 (e.g. http://host:8787)")
    parser.add_argument("output", type=Path, help="Destination library.tsv path")
    parser.add_argument("--system", default="", help="Optional canonical system ID filter")
    parser.add_argument("--authority", default="", help="Optional emus:// authority override")
    parser.add_argument("--token-env", default="EMUS_SERVER_TOKEN", help="Env var holding optional bearer token")
    args = parser.parse_args()

    token = os.environ.get(args.token_env, "").strip()
    raw = fetch_catalog(args.server, args.system, args.authority, token)
    rows, rejected = validate_tsv(raw)
    write_atomic(args.output, rows)
    print(f"synced={len(rows)} rejected={rejected} output={args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
