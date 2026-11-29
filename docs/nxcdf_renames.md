# nxCDF Renames {#nxcdf_renames}

Renaming dimensions, variables, attributes, and groups is one of the
subtler parts of the netCDF-4 data model: a rename can change which
datasets are dimension scales, which variables are coordinate
variables, and how names resolve. The upstream netCDF-c HDF5 backend
has several known rename defects — some documented only by
commented-out test code in `nc_test4`. This page records what is
broken upstream and what nxCDF does instead.

## Rename operations

| API call | nxCDF behavior |
|----------|----------------|
| `nc_rename_dim` | Renames the dimension; a coordinate variable linked to it keeps its own name and the link is broken (upstream semantics). Renaming a dim onto an existing variable name merges them — the variable becomes the coordinate variable of the renamed dimension. |
| `nc_rename_var` | Renames the variable; a coordinate variable that no longer shares its dimension's name becomes a plain variable (link broken). Varids are stable across renames and reopen. |
| `nc_rename_att` | Renames the attribute in place. |
| `nc_rename_grp` | Renames a non-root group with a flush per rename (Sprint 1O). Works on native and `NC_NETCDF4_MODEL` files, including files written by upstream netcdf-c; `NC_ENAMEINUSE` for a name already in use (including committed type names), `NC_EBADNAME` for names containing `/`, `NC_EBADGRPID` for the root group, `NC_EPERM` on read-only opens. |

## Cases broken in upstream netcdf-c that work in nxCDF

The upstream test files `nc_test4/tst_rename.c`, `tst_rename2.c`, and
`tst_rename3.c` contain code commented out as "should work but does
not (yet)". Their nxCDF ports in `test/nxcdf/nc_test4/` enable those
blocks:

- **Variable IDs are stable across rename.** Upstream's
  `varid_in != varid1` assertions are commented out in `tst_rename3`;
  nxCDF keeps varids stable (`tst_rename3`).
- **Renaming a coordinate variable onto an existing dimension name.**
  After `d1`'s coord var is renamed away, renaming another var to
  `d1` makes it the coordinate var of `d1` — the block upstream
  disabled in `tst_rename3` runs in the nxCDF port.
- **Exchanging coordinate-variable names.** The three-rename
  sequence `d1 → t1`, `d2 → d1`, `t1 → d2` (disabled upstream in
  `tst_rename3`) completes correctly in nxCDF; the port's final
  assertions are corrected for the true end state (no var `t1`
  remains).
- **`nc_sync` mid-rename.** The `nc_sync` between renames commented
  out in `tst_rename2` is enabled in the port.
- **Nested group renames carrying types.** Groups holding committed
  vlen and compound types, dimensions, and child groups rename
  cleanly; the upstream shell test `run_grp_rename` is ported as the
  self-contained `tst_grp_rename` (no `ncgen`/`ncdump` needed).

## Cases still broken in nxCDF

- **Phantom dimscale after coordinate-variable rename**
  (issue [#398](https://github.com/Intelligent-Data-Design-Inc/NEP/issues/398)).
  Renaming a coordinate variable leaves a dim-scale-only dataset
  named after the variable's *new* name on disk. nxCDF's own
  `nc_inq_ndims` hides it, but the dataset exists: `nc_inq_dimid`
  resolves the new name, and upstream readers see an extra dimension.
  The `nc_inq_dimid(TMP_NAME) != NC_EBADDIM` assertions in
  `tst_rename2`/`tst_rename3` are commented out pending the fix.
- **`nc_rename_dim` onto a name squatted by that phantom**
  (issue [#399](https://github.com/Intelligent-Data-Design-Inc/NEP/issues/399)).
  When the phantom dimscale occupies the target name, `nc_rename_dim`
  returns `NC_ENAMEINUSE` instead of merging. Renaming a dim onto an
  existing *plain* variable name works correctly; this failure is a
  downstream symptom of #398 and is re-verified once that issue is
  fixed.

## Test coverage

| Test | Source | Notes |
|------|--------|-------|
| `tst_rename` | upstream `nc_test4/tst_rename.c` | Ported in Sprint 1L2; Charlie Zender's coord-dim/coord-var rename cases. |
| `tst_rename2` | upstream `nc_test4/tst_rename2.c` | Sprint 1Y; dim renames, dim/var name collisions, varid stability; two assertions commented for #398/#399. |
| `tst_rename3` | upstream `nc_test4/tst_rename3.c` | Sprint 1Y; upstream-disabled blocks enabled; `nc_inq_dimid(TMP_NAME)` checks commented for #398. |
| `tst_grp_rename` | upstream `renamegroup.c` + `run_grp_rename.sh` | Sprint 1Y; folded into a self-contained C test — nested group renames with committed vlen/compound types, root-rename rejection. |
| `tst_nxcdf_rename` | NEP | Group/dim/coord-var renames, long names, `NC_ENAMEINUSE`/`NC_EBADNAME`/`NC_EBADGRPID`/`NC_EPERM`, upstream-written files. |

Rename calls also appear inside upstream feature tests not yet ported
(`tst_rehash`, `tst_grps`, `tst_vars2`, `tst_utf8`, `tst_dims`) —
tracked by issue [#400](https://github.com/Intelligent-Data-Design-Inc/NEP/issues/400).
