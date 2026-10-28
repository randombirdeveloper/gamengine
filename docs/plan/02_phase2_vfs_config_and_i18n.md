# Phase 2 Tasklist: Virtual File System (VFS), Schema Config, Logging & Multi-Language `i18n`

## Phase 2 Objective

Eliminate all possibility of hardcoded paths, hardcoded runtime numbers, or hardcoded natural-language strings before a single window, renderer, or gameplay module is written.

---

## Track A — Responsibility: `ROLE-DATA` (VFS, Config, Logging & `i18n` Engineer)

- [x] **`P2-T01` — VFS URI Sanitizer & Logical Mount Registry**
  - **Deliverables**:
    - `src/vfs/vfs_defs.h`
    - `src/vfs/vfs_path.h` & `src/vfs/vfs_path.c`
    - `src/vfs/vfs_backend.h` & `src/vfs/vfs_backend.c`
    - `src/vfs/vfs_context.h` & `src/vfs/vfs_context.c`
  - **Dependencies**: `P1-T09`.
  - **Responsibility Scope**: Parse `@scheme://relative/resource` URIs, normalize separators, block `".."` traversal, drive letters, and null-byte attacks, and dispatch `read_entire_file`, `open_stream`, `write_atomic`, and `stat_entry` across prioritized `VfsBackend` mounts.
  - **Mandatory Tests**: `tests/vfs/test_vfs_path.h` & `.c`, `tests/vfs/test_vfs_context.h` & `.c`.

- [x] **`P2-T02` — VFS Backends: In-Memory Mock, Host OS Directory & Binary Archive**
  - **Deliverables**:
    - `src/vfs/vfs_backend_mock.h` & `src/vfs/vfs_backend_mock.c`
    - `src/vfs/vfs_backend_os.h` & `src/vfs/vfs_backend_os.c`
    - `src/vfs/vfs_backend_archive.h` & `src/vfs/vfs_backend_archive.c`
  - **Dependencies**: `P2-T01`.
  - **Responsibility Scope**: Isolate standard OS file I/O strictly inside `vfs_backend_os.c`; provide deterministic RAM filesystem + I/O fault injection in `vfs_backend_mock.c`; support packed read-only `.pak` archives with magic header/CRC validation in `vfs_backend_archive.c`.
  - **Mandatory Tests**: `tests/vfs/test_vfs_backend_mock.c`, `test_vfs_backend_os.c`, `test_vfs_backend_archive.c` (with `.h` pairs).

- [x] **`P2-T03` — Structured Configuration Lexer, Parser & `ConfigStore`**
  - **Deliverables**:
    - `src/config/config_defs.h`
    - `src/config/config_lexer.h` & `src/config/config_lexer.c`
    - `src/config/config_parser.h` & `src/config/config_parser.c`
    - `src/config/config_store.h` & `src/config/config_store.c`
  - **Dependencies**: `P2-T02`.
  - **Responsibility Scope**: Tokenize and parse UTF-8 configuration streams from `@config://` into interned `StringId` hierarchical keys supporting `bool`, `int64`, `float64`, `StringView`, 2D/3D vector tuples, and typed lists, plus CLI/environment override layering.
  - **Mandatory Tests**: `tests/config/test_config_lexer.c`, `test_config_parser.c`, `test_config_store.c` (with `.h` pairs; testing malformed syntax, numeric overflow, OOM sweeps).

- [x] **`P2-T04` — Declarative `ConfigSchema` Validator & Live Hot-Reload Watcher**
  - **Deliverables**:
    - `src/config/config_schema.h` & `src/config/config_schema.c`
    - `src/config/config_watcher.h` & `src/config/config_watcher.c`
    - External baseline files under `data/bootstrap/mounts.cfg` and `data/configs/*.cfg`.
  - **Dependencies**: `P2-T03`.
  - **Responsibility Scope**: Enforce required keys, value types, and `[min, max]` range invariants prior to subsystem boot; notify registered callbacks on VFS modification timestamps without leaking previous arenas.
  - **Mandatory Tests**: `tests/config/test_config_schema.h` & `.c`, `tests/config/test_config_watcher.h` & `.c`.

- [x] **`P2-T05` — UTF-8 Codepoint Decoder & Validation Module**
  - **Deliverables**:
    - `src/i18n/i18n_defs.h`
    - `src/i18n/i18n_utf8.h` & `src/i18n/i18n_utf8.c`
  - **Dependencies**: `P1-T06`.
  - **Responsibility Scope**: Full RFC-3629 UTF-8 codepoint iteration, byte-length validation, overlong-encoding rejection, surrogate-pair rejection, and codepoint counting (explicitly supporting Turkish `ĞğÜüŞşİıÖöÇç` and full Unicode planes).
  - **Mandatory Tests**: `tests/i18n/test_i18n_utf8.h` & `.c` (valid multi-byte sequences, truncated sequences, illegal bytes `0xC0`/`0xF5`).

- [x] **`P2-T06` — `I18nCatalog`, Plural Rule Engine & Named Token Formatter**
  - **Deliverables**:
    - `src/i18n/i18n_plural.h` & `src/i18n/i18n_plural.c`
    - `src/i18n/i18n_formatter.h` & `src/i18n/i18n_formatter.c`
    - `src/i18n/i18n_catalog.h` & `src/i18n/i18n_catalog.c`
    - `src/i18n/i18n_context.h` & `src/i18n/i18n_context.c`
    - Initial catalogs: `data/locales/locale_manifest.cfg`, `data/locales/en-US.loc`, `data/locales/tr-TR.loc`.
  - **Dependencies**: `P2-T03`, `P2-T05`.
  - **Responsibility Scope**: `O(1)` `StringId` translation lookup, ordered locale fallback chain (`tr-TR` -> `en-US`), grammar-reordering `{param_name}` interpolation into `FrameArena` buffers, plural variant dispatch, and `locale_generation` tracking for zero-restart live language switching.
  - **Mandatory Tests**: `tests/i18n/test_i18n_plural.c`, `test_i18n_formatter.c`, `test_i18n_catalog.c`, `test_i18n_context.c` (with `.h` pairs).

- [x] **`P2-T07` — Structured Sink-Driven Diagnostic Logger**
  - **Deliverables**:
    - `src/log/log_defs.h`
    - `src/log/log_context.h` & `src/log/log_context.c`
    - `src/log/log_sink_vfs.h` & `src/log/log_sink_vfs.c`
    - `src/log/log_sink_memory.h` & `src/log/log_sink_memory.c`
  - **Dependencies**: `P2-T02`, `P2-T06`.
  - **Responsibility Scope**: Structured event logging keyed by diagnostic `StringId` codes and typed key-value fields (zero hardcoded English error strings in C), configurable minimum severity from `@config://engine.cfg`, writing to `@user://logs/` or ring-buffer memory sinks for tests.
  - **Mandatory Tests**: `tests/log/test_log_context.h` & `.c`, `tests/log/test_log_sinks.h` & `.c`.

---

## Track B — Responsibility: `ROLE-QA` (Phase 2 Integration & Fuzz Gate)

- [x] **`P2-T08` — Data Triad End-to-End Integration & Fuzz Suite**
  - **Deliverables**:
    - `tests/fixtures/fixture_vfs_config.h` & `.c`
    - `tests/integration/test_vfs_config_i18n_pipeline.h` & `.c`
  - **Dependencies**: `P2-T04`, `P2-T06`, `P2-T07`.
  - **Responsibility Scope**: Verify full bootstrap from `MockVfsBackend` -> schema validation -> switching active locale from `en-US` to `tr-TR` mid-run -> verifying reordered parameter formatting -> OOM sweep across entire triad with `0` leaked bytes.
