# Fun with Remote References {#fun_remote_refs}

A remote reference is a convention, not an HDF5 token: you store a
URL and an object path as two strings, and `nc_ref_open_remote()`
resolves the pair into an ordinary read-only NetCDF session on the
remote dataset. A netCDF file can act as a catalog of remote data
without copying a byte of it.

The example `examples/nxcdf/fun_remote_refs.c` shows the convention:

- Two `NC_STRING` variables (any string-carrying variables or
  attributes work — no names are reserved) hold the URL and the
  object path.
- The path grammar is `/group/.../object`, where the object names a
  variable, group, or committed datatype, with an optional
  `#attname` suffix selecting one of its attributes.
- `nc_ref_open_remote()` opens the URL with `nc_open()` — so any
  remote-capable dispatch in the installed netcdf-c answers: OPeNDAP
  DAP2, DAP4, or NCZarr stores — resolves the path, and hands back a
  caller-owned session plus the object's kind and id.
- `nc_ref_resolve()` resolves further paths on the same session
  without paying a remote open per reference.

The resolver requires NEP built with `NEP_ENABLE_REMOTE_REFS` and a
netcdf-c with DAP or byte-range support; otherwise the API returns
`NC_ENOTBUILT` and the example degrades to demonstrating the storage
convention — which is still a useful catalog pattern on its own.
Remote sessions are always read-only.

See @ref nxcdf_refs for the full contract, and
`examples/nxcdf/remote_refs.c` for the fuller demonstration.
