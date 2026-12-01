# Fun with SWMR {#fun_swmr}

SWMR — Single Writer, Multiple Readers — is HDF5's concurrency mode
for live data publication. One process holds the file open for
writing and appends new records; any number of readers hold the same
file open read-only and watch the records appear, with no file locks
and nobody re-opening anything.

SWMR is demonstrated by two small programs,
`examples/nxcdf/fun_swmr_writer.c` and
`examples/nxcdf/fun_swmr_reader.c`, run together by
`examples/nxcdf/fun_swmr.sh`.

## The writer

`fun_swmr_writer.c` creates the file with
`NC_NXCDF | NC_CLOBBER | NC_SWMR_WRITE`, defines an unlimited `time`
dimension and a float `temp` variable, and calls `nc_enddef()` —
which is when the SWMR writer actually activates. It then appends
one record per second and publishes each with `nc_swmr_flush()`
(`nc_sync()` is equivalent on an active writer).

The writer rules:

- Serial sessions only, native nxCDF mode — no MPI-IO, no
  compatibility modes.
- The schema must be finished before publishing: after activation,
  variables, dimensions, groups, and attributes are frozen.
- Variables must be fixed-size atomic types — no strings, references,
  or user-defined types.
- Readers see nothing until a flush: `nc_swmr_flush()` is what
  publishes.

An existing file can instead be opened with `NC_WRITE` and converted
with `nc_start_swmr_write()` — useful when the schema lives in an
older native nxCDF file.

## The reader

`fun_swmr_reader.c` opens with `NC_NXCDF | NC_SWMR_READ` — read-only
by definition — and loops: `nc_swmr_refresh()`, `nc_inq_dimlen()`,
then reads whatever records are new with `nc_get_vara_float()`.
Without the refresh call the reader would see the file frozen as it
was at open.

The reader rules:

- Refresh shows new data, never new schema.
- The file needs HDF5 superblock v3 (native-mode nxCDF files always
  have it).
- Refresh is not a re-open — the session stays live the whole time.

SWMR gives readers visibility of published data. It is not a
power-loss durability guarantee and not an atomic multi-variable
timestep.
