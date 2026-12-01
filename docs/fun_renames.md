# Fun with Renames {#fun_renames}

Renaming looks trivial until it meets coordinate variables. In
netCDF-4 a coordinate variable is an HDF5 dataset that doubles as a
dimension scale, and a rename can change which side of that link a
name belongs to. The upstream netcdf-c backend gets several of these
cases wrong — its own `nc_test4/tst_rename3` carries commented-out
assertions marked "should work but does not (yet)". nxCDF performs
them correctly, and the results are plain, readable netCDF-4 files.

The example `examples/nxcdf/fun_renames.c` creates a file with
**netcdf-c**, opens it with **nxCDF**, and then performs three
renames that upstream cannot do:

1. `nc_rename_var(x → old_x)` — breaks the coordinate-variable link:
   dimension `x` keeps its name and a standalone dimension scale;
   `old_x` becomes a plain variable.
2. `nc_rename_var(v → x)` — reforms the link the other way: the
   variable takes the dimension's name and becomes its coordinate
   variable.
3. Exchanging two coordinate-variable names (`x ↔ y`) across
   unrelated dimensions, via a temporary name.

The program then reopens the file with plain **netcdf-c** and
verifies the outcome: exactly two dimensions, no phantom dimscales
left under old names, all variables resolvable, and the data intact.

Varids stay stable across renames, and data and dimension
relationships are preserved throughout. See @ref nxcdf_renames for
the full catalog of upstream rename defects and how nxCDF handles
each case.
