---
name: rule-compliance-auditor
description: >-
  Executes and interprets the automated constitutional compliance verifier script
  (verify_compliance.ps1) to guarantee zero comments, <= 300 lines per file, 1:1 .h/.c pairing,
  zero magic literals, SDL3 backend isolation, zero banned C APIs, and 1:1 unit test coverage.
---

# Rule Compliance Auditor Skill

Activate this skill before completing any file creation, refactoring, or bug-fix task, and whenever diagnosing a failure from the `compliance_audit` Ninja target or `.agents/hooks.json` `Stop` gate.

---

## 1. Running the Automated Verifier

Execute the workspace verifier script from the repository root:

```powershell
powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File .agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1
```

- **Exit Code `0`**: All workspace files satisfy constitutional structural invariants.
- **Exit Code `1`**: One or more violations were detected. Every violation prints its exact `CheckId`, relative file path, line number, and remediation requirement.

---

## 2. Violation Remediation Runbook

| Check ID | Root Cause | Mandatory Fix |
| :--- | :--- | :--- |
| `CHK-LINES` | File exceeds `300` physical lines | Split the file along Single Responsibility boundaries into focused sibling `.h`/`.c` pairs (`<= 240` lines each). Never cram multiple statements onto one line. |
| `CHK-MAINCAP` | `src/main.c` exceeds `30` lines | Move all bootstrap and lifecycle logic into `src/core/engine_app.h` and `src/core/engine_app.c`. |
| `CHK-NOCOMMENT` | `//`, `/*`, `*/`, `#` comment, or HTML comment found | Delete the comment completely. Rename structs, functions, variables, or constants if code intent is unclear; move prose explanations to `docs/`. |
| `CHK-PAIRING` | `.c` file lacks matching `.h` (or non-`_defs`/`_types` `.h` lacks `.c`) | Create the matching `.h` or `.c` counterpart with the exact same basename in the same domain directory. |
| `CHK-TEST-MIRROR` | `src/<domain>/<mod>.c` lacks `tests/<domain>/test_<mod>.c` | Write the complete 4-tier unit test suite under `tests/<domain>/test_<mod>.h` and `.c`. |
| `CHK-MAGIC` | `#define`, quoted string, or raw numeric literal inside `.c` | Move constant definitions into `src/<domain>/<mod>_defs.h` with explicit type suffixes (`U`, `F`) and reference the named macro. Load tunable values from `@config://`. |
| `CHK-BANNED-API` | Raw `malloc`/`free` or unsafe CRT (`strcpy`, `sprintf`, `atoi`, `exit`) | Inject `Allocator *` for memory; use `StringView` / bounded `ByteSpan` operations; propagate `EngineResult` instead of `exit()`/`abort()`. |
| `CHK-SDL-LEAK` | `#include <SDL3/...>` outside designated backend folders | Encapsulate SDL3 calls inside `src/platform/backend_sdl3/`, `src/renderer/backend_sdl_gpu/`, `src/audio/backend_sdl3/`, or `src/vfs/backend_sdl3_storage/` behind engine VTables. |

---

## 3. Strict Non-Tampering Clause

You **MUST NEVER** weaken regexes, raise the `300`-line constant, whitelist non-compliant files, or disable `.agents/hooks.json` to make `verify_compliance.ps1` pass. Fix the violating code properly.
