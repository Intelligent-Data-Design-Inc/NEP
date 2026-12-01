---
name: nxcdf
description: Working on the nxCDF backend in src/nxcdf/ — the clean-room NetCDF-4/HDF5 rewrite delivered as a NEP UDF slot-9 expansion pack. Covers dispatch table wiring, per-file/per-group/per-var state, hidden marker attributes, compatibility modes, new atomic types, and the ELOG/EBAIL diagnostics conventions.
metadata:
  author: netcdf-analysis
  version: "1.0"
  date: "2026-11-10"
---

# nxCDF Skill

This skill covers the nxCDF backend: a clean-room rewrite of netcdf-c's `libhdf5/` backend, implemented in `src/nxcdf/` and delivered as a User Defined Format (UDF) expansion pack occupying netcdf-c UDF slot 9 (`NC_UDF9`). Use it when reading, modifying, or debugging any code under `src/nxcdf/`, or when reasoning about HDF5 storage behavior of nxCDF files.

> NetCDF-C previously provided 10 UDF slots (UDF0–UDF9). As of netcdf-c `main` (in the next release after 4.10.x) this was expanded to **64 UDF slots (UDF0–UDF63)**. NEP's slot assignments are unchanged — nxCDF remains on UDF9 — but slots 10–63 are now available for new formats.

**Status: experimental and under active development.** nxCDF is only partially implemented — not all NetCDF-4 features work yet (see Known Limitations). Its headline new features beyond upstream netcdf-c are:

- **HDF5 reference types** — `NC_STD_REF` variables and attributes storing unified `H5T_STD_REF` (`H5R_ref_t`) tokens, plus the `nc_ref_*`/`nc_deref_*` APIs for object, region, and attribute references including external-file targets.
- **New floating-point types** — `NC_FLOAT16`, `NC_BFLOAT16`, and the HDF5 2.x small floats (`NC_FLOAT8_E4M3/E5M2`, `NC_FLOAT6_E2M3/E3M2`, `NC_FLOAT4_E2M1`).

Related skills: `hdf5` (HDF5 feature details — superblock v3, small floats, references, bitfields), `netcdf-architecture` (dispatch tables and format plumbing), `netcdf` (filters, chunking, quantization).

## Architecture

### Source Layout

| File | Role |
|------|------|
| `src/nxcdf/nxcdf_dispatch.c` | Static `NC_Dispatch` table; `NC_NXCDF_initialize()` registers it via `nc_def_user_format(NEP_UDF_NXCDF, ...)`. |
| `src/nxcdf/nxcdf_create.c` | `NXCDF_create` — file creation, mode validation, superblock/libver setup. |
| `src/nxcdf/nxcdf_open.c` | `NXCDF_open` — opens the HDF5 file, reads markers, triggers metadata load. |
| `src/nxcdf/nxcdf_file.c` | Per-file state (`NXCDF_add_file`/`get_file`/`free_file`), close/abort/sync, `_enddef`/`redef`, marker attributes. |
| `src/nxcdf/nxcdf_meta.c` | Metadata loader and writer — the largest file (~3.3k lines). Walks HDF5 groups/datasets/attributes into `NC_*_INFO_T` structures; materializes pending metadata on `_enddef`. |
| `src/nxcdf/nxcdf_group.c` | Group operations: `def_grp`, `inq_ncid`, `inq_grps`, group name/parent inquiry. |
| `src/nxcdf/nxcdf_type.c` | User-defined types: compound, vlen, enum, opaque; atomic type mapping (`NXCDF_map_hdf_type`). |
| `src/nxcdf/nxcdf_io.c` | `get/put_vara`, `get/put_vars`, `get/put_varm` hyperslab I/O. |
| `src/nxcdf/nxcdf_internal.h` | Private state structs, hidden-attribute name macros, and all internal prototypes. |
| `src/nxcdf/nxcdf_err.h` | `EBAIL`/`EBAIL2` error macros (see below). |
| `include/nxcdf/nxcdf.h` | Installed public dispatch header (no `config.h`): `NC_FORMATX_NXCDF`, `NC_NXCDF_initialize`/`finalize`, create/open/close/sync/inq-format entries, `NXCDF_dispatch_table`. |
| `include/nep.h` | Defines `NC_NXCDF` (= `NEP_UDF_NXCDF` = `NC_UDF9`) and reference APIs. |

### Dispatch Wiring

`NXCDF_dispatcher` implements the NetCDF dispatch table using nxCDF entries, shared `NC4_*` metadata helpers and unsupported-operation stubs (`var_par_access` remains `NC_ENOTNC4`). Sprint 1O implements `NXCDF_set_fill`, `NXCDF_rename_grp` and `NXCDF_set/get_var_chunk_cache`; filter availability also has a real implementation. Fill defaults live in shared `h5->fill_mode`, start at `NC_FILL` per session and affect subsequently defined eligible atomic variables, not existing variables or user-type/string/reference fill rules. Real DAPL cache settings use `var->chunkcache`; live changes close all token-matched owned dataset aliases, including coordinate scales, before reopening. Overrides reset to global NetCDF defaults at reopen. Group creation/rename work in native and `NC_NETCDF4_MODEL`; classic groups remain unsupported. Create/open reject `NC_DISKLESS`, `NC_INMEMORY`, `NC_MPIIO`/`NC_MPIPOSIX`, `NC_SHARE`, `NC_PERSIST`, `NC_MMAP` with backend `NC_EINVAL` before side effects. Parallel I/O, image files and SWMR are deferred beyond v4.3.0. Use `nc_open_mem` for memory-image rejection tests: bare `nc_open(...NC_INMEMORY...)` may assert in upstream inference before backend dispatch.

When adding a dispatch entry, follow the table's positional order exactly — the struct has no designated initializers.

### Per-Object State

nxCDF hangs format-private state off the netcdf-c `NC_*_INFO_T` structures (see `nxcdf_internal.h`):

- `NXCDF_FILE_INFO_T` — `hdfid`, `rootid`, `path`, `mode`, `no_write`, `define_mode`, `netcdf4_model`, `backend_marked`. Allocated by `NXCDF_add_file`, resolved by `NXCDF_get_file`.
- `NXCDF_GRP_INFO_T` — open `hid_t` for the HDF5 group.
- `NXCDF_DIM_INFO_T` — `hid_t` of the dimension-scale dataset.
- `NXCDF_VAR_INFO_T` — `hid_t` of the variable dataset plus cached `deflate_level`, `shuffle`, `fletcher32`.
- `NXCDF_TYPE_INFO_T` — committed HDF5 datatype `hid_t`.

### Hidden Attributes

Defined in `nxcdf_internal.h`; filtered from user-visible attribute lists:

| Macro | Attribute | Location |
|-------|-----------|----------|
| `NXCDF_BACKEND_ATT` | `_NxcdfBackend` = `"nxCDF/1.0"` | root group |
| `NXCDF_MODEL_ATT` | `_NxcdfModel` | root group (`NC_NETCDF4_MODEL` mode only) |
| `NXCDF_DIMID_ATT` | `_Netcdf4Dimid` | dimension scale |
| `NXCDF_VARID_ATT` | `_NxcdfVarid` | variable |
| `NXCDF_VARDIMIDS_ATT` | `_Netcdf4Coordinates` | variable |
| `NXCDF_DIMCLASS` | `CLASS` = `"DIMENSION_SCALE"` | dimension scale |

Dimensions are stored as HDF5 dimension scales; `_Netcdf4Coordinates` provides fast dimid mapping at open, with dimension-scale matching as fallback for files lacking it.

## Backend Selection and Modes

- **Explicit selection only**: nxCDF does not register the HDF5 magic number (it belongs to netcdf-c's built-in backend). Files must be created/opened with `nc_create`/`nc_open` passing `NC_NXCDF`.
- `.ncrc` autoload is supported via `NETCDF.UDF9.LIBRARY`/`NETCDF.UDF9.INIT`, but only avoids calling `NC_NXCDF_initialize()` — `NC_NXCDF` is still required.
- Requires HDF5 2.1.1+ at build time (`-DNEP_ENABLE_NXCDF=ON`); availability advertised via `NEP_HAS_NXCDF` in `nep_meta.h`.

### Compatibility Modes

| Mode | Flag | Superblock |
|------|------|------------|
| Native | `NC_NXCDF` | v3 |
| Classic model | `NC_NXCDF \| NC_CLASSIC_MODEL` | v3 |
| NetCDF-4 model | `NC_NXCDF \| NC_NETCDF4_MODEL` | v1 |

- `NC_CLASSIC_MODEL`: NetCDF-3 data model only — root group, one unlimited dim, classic atomic types, no chunking/compression/filters/user types.
- `NC_NETCDF4_MODEL`: full enhanced model but **no** nxCDF-specific types; produces files readable by upstream netcdf-c linked against HDF5 1.10+.
- The two flags are mutually exclusive. Enforce type restrictions via `NXCDF_check_atomic_type`.

### Atomic Types

Standard `NC_BYTE`…`NC_UINT64`, `NC_FLOAT`, `NC_DOUBLE`, `NC_CHAR`, `NC_STRING` plus native-only types: `NC_FLOAT16`, `NC_BFLOAT16`, `NC_FLOAT8_E4M3/E5M2`, `NC_FLOAT6_E2M3/E3M2`, `NC_FLOAT4_E2M1`, `NC_COMPLEX`, `NC_DOUBLECOMPLEX`, `NC_BITFIELD8/16/32/64`, `NC_STD_REF`. See the `hdf5` skill for the full `nc_type` → HDF5 type mapping table.

Small floats and bitfields move as raw bit patterns through untyped calls; `NC_FLOAT16`/`NC_BFLOAT16` additionally support typed float/double calls via HDF5 conversion (see `docs/nxcdf/NXCDF_float16.md`). Typed calls on FP8/FP6/FP4 vars, and text/integer calls on small floats, return `NC_EBADTYPE`.

Reference APIs (`nc_ref_object`, `nc_ref_region`, `nc_ref_attr`, `nc_deref_*`, `nc_ref_*_ext`, `nc_ref_open_target`, `nc_ref_get_*`, `nc_ref_free`) are declared in `nep.h` and implemented in `src/nxcdf/nxcdf_ref.c`; `nc_std_ref_t` tokens round-trip through `NC_STD_REF` variables and attributes. External targets need absolute filenames and writable files; `nc_ref_open_target` returns a caller-owned session opened with the private `NXCDF_CLOSE_WEAK` mode bit (matching HDF5's default-FAPL internal reopen), and `nc_deref_*` verify the opened object's `H5O_info2_t.fileno` matches the session file. See `docs/nxcdf/refs.md`.

## Coding Conventions

### Error Handling — `nxcdf_err.h`

Functions use the local `ret` + `fail:` cleanup-label style (not upstream's BAIL directly):

- `EBAIL(e)` — logs the error, sets `ret = e`, `goto fail`. For non-HDF5 errors.
- `EBAIL2(e)` — same, plus `H5Eprint2(H5E_DEFAULT, stderr)` to dump the HDF5 error stack. Use after a failed HDF5 call. With logging disabled it degrades to `EBAIL`.

Every function using these macros must declare `int ret = NC_NOERR;` (or appropriate) and end with a `fail:` label before `return ret;`.

### Logging — `ELOG(())`

nxCDF uses `ELOG((level, fmt, ...))` (distinct from netcdf-c's `LOG`), defined via `nep_logging.h`. Levels: `0` errors only, `1` major messages, `2` lifecycle, `3` metadata operations. Controlled by `NEP_LOG_LEVEL` env var (read in `NC_NXCDF_initialize`) or `nep_set_log_level()`; `-1` disables. Output goes to `stderr`. Compiled in by default; `-DNEP_ENABLE_LOGGING=OFF` removes it (`NEP_HAS_LOGGING` in `nep_meta.h`).

Typical usage patterns in the code:

```c
ELOG((2, "%s", __func__));                       /* lifecycle */
ELOG((3, "%s: name=%s ncid=%d", __func__, name, ncid));  /* metadata ops */
```

### Comment/File Header Style

Doxygen file headers with `@file`, `@brief`, `@author Edward Hartnett`, `@date`, `@copyright Intelligent Data Design, Inc.` Match existing files when editing.

## Building and Testing

- CMake: `cmake -B build -DNEP_ENABLE_NXCDF=ON` (use the `build/` directory per AGENTS.md; delete an existing `build` first).
- Requires unmodified NetCDF-C ≥4.10.1 and HDF5 ≥2.1.1. Released 4.10.1 (10 slots) and pinned development revision `5baa62e6966d3e505b895574dafbd531a4aed360` (64 slots) are supported. Sprint 1X supersedes 1M's 64-slot-only configure policy and the prospective global 4.10.2 floor bump. CMake detects the scheme; no user switch or NetCDF-C patch is needed. The legacy `NXCDF_dispatcher.model` is `NC_FORMATX_NC_HDF5` solely for upstream shared-metadata copy/reclaim/teardown classification; on newer headers it remains UDF9. Registration and public extended-format inquiry are UDF9 in both cases. Preserve extended-atomic scrubbing before upstream cleanup. C flags come from the selected headers; `NEP_F_NXCDF_MODE` selects the Fortran parameter at compile time with a C static assertion. Rebuild NEP, its Fortran module and applications across UDF encodings. `ctest --test-dir build -L nxcdf_compat --output-on-failure --no-tests=error` exercises the public copy/reclaim regression; both versions run normal/sanitizer CI, while Open MPI and MPICH jobs use released 4.10.1.
- Examples live in `examples/nxcdf/` (bfloat16 I/O and performance benchmarks).
- Feature test macros in `nep_meta.h` are format/support flags only (`NEP_HAS_NXCDF`, `NEP_HAS_HDF5`, `NEP_HAS_NETCDF`, `NEP_HAS_LOGGING`); there are no per-type macros — detect type support via the `NC_*` constants in `nep.h`.

## Known Limitations

- `nc_put_varm`/`nc_get_varm` not implemented (mapped I/O deprecated).
- Reference-typed vars cannot be nested in compounds; external references use `nc_ref_open_target` + `nc_deref_*` on the returned session (absolute filename, writable target); tokens must be released with `nc_ref_free()` before `nc_close()`.
- Remote references are strings, not tokens: a stored `(URL, object path)` pair resolved by `nc_ref_open_remote`/`nc_ref_resolve` (`nxcdf_remoteref.c`). The remote session is an ordinary upstream ncid (DAP/NCZarr dispatch, read-only) — do not pass it to nxCDF-only APIs. Requires `NEP_ENABLE_REMOTE_REFS` (`NEP_HAS_REMOTE_REFS`); functions return `NC_ENOTBUILT` when off. Resolved attribute kind is `NC_REF_OBJ_ATT` (4), not `NC_STD_REF_ATTR` (3, collides with `NC_REF_OBJ_TYPE`).
- `NC_FLOAT6_E2M3`/`NC_FLOAT4_E2M1` have no default fill value.
- `NC_BFLOAT16` fill values work (`nc_def_var_fill` and `_FillValue` attributes store raw bf16 bits in the DCPL, survive reopen, and appear via `nc_inq_att`); fixed in Sprint 1M (#377).
- nxCDF does not return `NC_ERANGE` for out-of-range conversions (issue #381).
- Def-var setters (`def_var_fill`, `chunking`, `deflate`, `endian`, `fletcher32`, filters) mark the variable dirty and the dataset is rebuilt once at `_enddef`; committed variables reject all dataset-property setters with `NC_ELATEDEF`. Fixed in Sprint 1M (#382); each rebuild leaves one bounded orphaned object header.

## Documentation

- `docs/nxcdf/nxcdf.md` — user-facing backend doc (modes, types, reference API, limitations).
- `docs/nxcdf/NXCDF_float16.md` — float16/bfloat16 user guide and benchmarks.
- `docs/plan/NXCDF_plan.md` — full architecture, UDF slot assignment, compatibility contract.
- `docs/roadmap.md` — implementation sprints and acceptance criteria.
