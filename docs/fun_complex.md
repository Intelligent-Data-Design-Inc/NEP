# Fun with Complex Numbers {#fun_complex}

nxCDF maps `NC_COMPLEX` and `NC_DOUBLECOMPLEX` onto HDF5's native
complex datatypes — an 8-byte pair of floats or a 16-byte pair of
doubles, stored as real then imaginary. A complex variable behaves
like any other: define it, write it, read it back.

The example `examples/nxcdf/fun_complex.c` is the whole story:

- `nc_def_var(ncid, "signal", NC_COMPLEX, 1, &dimid, &varid)` defines
  the variable; values move through `nc_put_var()`/`nc_get_var()` as
  raw buffers where each element is a consecutive real/imaginary
  pair — `float z[2]` for `NC_COMPLEX`, `double w[2]` for
  `NC_DOUBLECOMPLEX`.
- Types, chunking, fill values, and all the usual variable machinery
  work unchanged.

One subtlety: a user compound type that happens to have real and
imaginary members is still a compound, not a complex number. Only
`NC_COMPLEX`/`NC_DOUBLECOMPLEX` get the native HDF5 complex storage —
which matters for interchange, because HDF5 tools recognize the
native type.
