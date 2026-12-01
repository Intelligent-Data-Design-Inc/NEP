# Fun with 16-Bit Floats {#fun_float16}

Half-precision floating point squeezes real numbers into two bytes:
half the storage of `float` at the price of range and precision.
nxCDF offers both of the 16-bit flavors in common use. IEEE binary16
(`NC_FLOAT16`) has a 5-bit exponent and 10 fraction bits — about 3
decimal digits, max ~65504. Google's bfloat16 (`NC_BFLOAT16`) keeps an
8-bit exponent like `float` and only 7 fraction bits — same range as
float32, barely 2 decimal digits. HDF5 also defines 8-, 6-, and 4-bit
floats for AI/ML data exchange, available in nxCDF through raw-bit I/O.

The example `examples/nxcdf/fun_float16.c` shows the whole lifecycle:

- Create with `nc_create(name, NC_NXCDF, &ncid)` and define ordinary
  dimensions — 16-bit float variables need no special setup.
- Define one `NC_BFLOAT16` and one `NC_FLOAT16` variable with
  `nc_def_var()`, exactly like any other type.
- Write with `nc_put_var_float()`: nxCDF's conversion engine narrows
  the floats with round-to-nearest-even.
- Reopen and read back with `nc_get_var_float()`, then check within
  the tolerance of each type — the program uses `1.0f/16` for
  bfloat16 (7 fraction bits) and `1.0f/128` for float16 (10 fraction
  bits). Not every value survives a 16-bit round trip.

For raw bit patterns — useful for FP8/FP6/FP4, which have no typed
conversion — nxCDF provides the `nc_get_var_float16`,
`nc_put_var_float16`, `nc_get_var_bfloat16`, and
`nc_put_var_bfloat16` families in both C and Fortran
(`nf90_get_var_float16` and friends in module `nep_nxcdf`). A Fortran
mirror of this example lives in `examples/nxcdf/fun_float16.F90`.

See the [half-precision guide](NXCDF_float16.md) for conversion rules, fill values, and measured
storage/precision trade-offs.
