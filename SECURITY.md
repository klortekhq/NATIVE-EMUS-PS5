# Security Policy

## Reporting a Vulnerability

Please report suspected security issues, unsafe packaging paths, or licensing
concerns privately through GitHub Security Advisories instead of opening a
public issue:

- Advisory URL: <https://github.com/klortekhq/NATIVE-EMUS-PS5/security/advisories>

## Security and Legal Boundaries

`NATIVE-EMUS-PS5` enforces strict boundaries by design:

1. **No proprietary content or private keys:** Copyrighted firmware, BIOS dumps,
   commercial game images, proprietary Sony SDK files, and cryptographic keys
   (`prod.keys`, `title.keys`, `console.keys`) are prohibited.
   `frontend/tools/package_exfat.py` explicitly rejects private key filenames
   before generating any `.exfat` image.
2. **Read-only library discovery:** `frontend/tools/import_library.py` scans
   user-selected directories in read-only mode, writes exclusively to a new
   catalogue file without overwriting existing files, and never modifies game
   media or fetches BIOS/keys/ROMs.
3. **Explicit SELF and tool verification:** `frontend/tools/package_exfat.py`
   requires verified SHA-256 digests for both the finalized native `eboot.bin`
   SELF binary (`0x1D3D154F` header) and the trusted `MkPFS` packaging tool.
4. **Isolated console QA boundary:** `frontend/qa/console_qa.py`,
   `frontend/qa/transport_runner.py`, and `frontend/src/ps5_qa.cpp` require a
   separate QA title ID distinct from production, perform one launch only with
   no retry loop, and never expose credentials, network discovery, or remote
   payload delivery inside the repository.
5. **Zero telemetry:** Neither the native shelf, `ps5rt`, nor the host tools
   phone home or collect user telemetry.
