# Native client: build, catalogue and console validation
Status: PARTIAL, reviewed 2026-12-28.

## Requirements and installation boundary
Use the public SDK and pinned tools described in BUILD-CONTRACT.md. A desktop
binary or ELF cross-build alone is not an installable console title. Finalize the
native executable, verify its digest and package layout, and use the existing
separate QA title workflow in frontend/qa/console_qa.py. Read its --help and
transport.example.json before preparing an owner-configured transport.
The example adapter/title/hash placeholders are not a working console connection.
Do not replace an installed production title or infer a firmware support list.

## Build and local tests
From the repository root, follow the CMake host commands in README.md, then:
```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s frontend/tests -v
```
Review skips separately. Native SDK build/finalization commands are in README.md;
the currently linked shelf has six cores and ten system routes. That count is
a build composition, not ten physically validated systems.

## Connect a library
Start SERVER-EMUS-PS5 with libraries supplied by the owner. Check its
/api/v1/health capabilities before use. From the client repository:
```sh
python3 frontend/tools/sync_server_catalog.py http://server:8787 library.tsv --system nes --authority server:8787
```
Use a hostname/address reachable from the PS5, not localhost. An optional bearer
is read from EMUS_SERVER_TOKEN; never put tokens in URIs or committed TSV files.
The sync tool atomically replaces its output: preserve a hand-edited catalogue
first and inspect the reported rejected-row count. Copy the reviewed TSV through
the existing authorized console file workflow to /data/NATIVE-EMUS-PS5/library.tsv.

The shelf consumes system, stable ID, title, URI and optional cover. emus:// is
translated by ps5rt to HTTP byte-range access; it does not provide video streaming.
Server cover URLs are not proof that the native bounded PPM renderer can decode
remote PNG/JPEG artwork. Preview layout and Enhanced preferences are not applied
engine graphics features unless an adapter explicitly acknowledges them.

## Diagnose and validate
An empty shelf can mean the system filter or TSV validation rejected rows.
Connection failure: check host/port, LAN reachability, health capabilities and
authentication. A launch gate is expected for an unvalidated adapter. Do not
enable it merely because catalog sync or a host test passed.
A stale ETag should abort the session and reopen the resource; never combine bytes
from different revisions. Sidecars stay anchored to the parent game ID.

For each physical case record revision, executable/package hashes, console/firmware,
core, original test content identity, audio/input, frame count, save/load, exit and
re-entry. Distinguish PASS, FAIL and SKIP. NES smoke does not close the other cores
or sustained gameplay gates. See ECOSYSTEM-REVIEW-2026-12-28.md for current evidence.
