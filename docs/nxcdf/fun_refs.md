# Fun with HDF5 References {#fun_refs}

An `NC_STD_REF` variable stores 64-byte reference tokens — little
pointers that identify a variable, a region of a variable, a group, a
committed datatype, or an attribute, including objects in entirely
different files. A reference binds the HDF5 *object*, not its path,
so it still resolves if the target is renamed later.

The example `examples/nxcdf/fun_refs.c` walks the lifecycle:

- Define an `NC_STD_REF` variable — tokens store like ordinary
  variable data with `nc_put_vara()`.
- `nc_ref_object()` creates a token for a local variable;
  `nc_ref_region()` and `nc_ref_attr()` cover regions and attributes.
- `nc_ref_object_ext()` (and the `_region`/`_attr` variants) creates a
  token pointing into another file, identified by absolute filename —
  a relative name would be reinterpreted against the reader's working
  directory.
- After reopen, read tokens back with `nc_get_vara()` and inspect
  them with `nc_ref_get_type()`, `nc_ref_get_file_name()`, and
  `nc_ref_get_obj_name()`.
- Local tokens resolve on the same session with `nc_deref_object()`
  (or `nc_deref_region`/`nc_deref_attr`), which return ordinary
  NetCDF ids you can read and inquire through.
- External tokens need their file open first:
  `nc_ref_open_target()` returns a new, caller-owned nxCDF session;
  resolve the token against that session, then `nc_close()` it.

Two lifetimes: release each token with `nc_ref_free()`, and each
target session with `nc_close()`. Neither affects the other. HDF5 may
reopen external targets read-write, so target files must be writable
even for read-only use.

See @ref nxcdf_refs for the full API contract, and
`examples/nxcdf/external_refs.c` for a larger two-file demonstration.
