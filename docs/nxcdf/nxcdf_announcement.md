# nxCDF Announcement — Draft

Draft announcement text for the netCDF mailing list and LinkedIn, describing
the nxCDF backend in the NetCDF Expansion Pack (NEP) v4.3.0. Edit freely
before posting.

---

## Mailing List Post (netcdf mailing list)

**Subject:** ANN: nxCDF — a clean-room NetCDF-4/HDF5 backend with support for 16-bit floats, complex numbers, references (including to external files and cloud objects), SWMR, and fully-functional renames. (NEP v4.3.0)

Hello netCDF community,

I'd like to announce nxCDF, a new NetCDF-4/HDF5 backend shipping as part
of the NetCDF Expansion Pack (NEP) v4.3.0. nxCDF is a drop-in replacement for netCDF-4, with additional features and capabilities. It is not intended to replace netCDF-4, but coexists with it.


### What it provides

- Half-precision and sub-byte floating point: NC_FLOAT16, NC_BFLOAT16, and
  the new HDF5 2.x 8/6/4-bit floats (FP8 E4M3/E5M2, FP6, FP4) — directly
  relevant to AI/ML data exchange.
- HDF5 object, region, and attribute references as a first-class netCDF
  type — including dereferenceable references into external files via
  nc_ref_open_target(), so datasets can link across file boundaries.
- Remote file references stored inside the netCDF file: (URL, object
  path) string pairs that point into OPeNDAP (DAP2/DAP4) datasets and
  NCZarr stores on other servers — resolved by nc_ref_open_remote() into
  an ordinary read-only session, so a netCDF file can act as a catalog of
  remote data without copying a byte of it.
- SWMR (single-writer/multiple-reader) streaming for live data
  publication: one writer appends and flushes, independent readers
  refresh to see new records without reopening.
- MPI-IO parallel I/O with collective/independent access, tested on both
  Open MPI and MPICH.
- Full enhanced model support: groups, compound/enum/opaque/vlen types,
  strings, compression and filter plugins, quantization — plus a
  compatibility mode that produces files readable by unmodified netCDF-C.
- Backward and forward compatible and interoperable with netCDF-4.

### Requirements

- Unmodified NetCDF-C 4.10.1 or newer; both the released 10-slot UDF scheme
  and the pinned 64-slot development revision are supported, using UDF9
- HDF5 2.1.1 or newer
- CMake build: `cmake -B build -DNEP_ENABLE_NXCDF=ON`
  (add `-DNEP_ENABLE_NXCDF_PARALLEL=ON` for MPI-IO)

Because the HDF5 magic number belongs to the built-in backend, nxCDF
files are selected explicitly by passing `NC_NXCDF` to `nc_create`/`nc_open`.

```c
nc_create("example.nc", NC_NXCDF | NC_CLOBBER, &ncid);
```

### Status and feedback

nxCDF is under active development. Bug reports,
test results, and feedback are very welcome.

- Repository: https://github.com/Intelligent-Data-Design-Inc/NEP
- Documentation: `docs/nxcdf.md` (user guide), `docs/refs.md`
  (reference API), `docs/NXCDF_float16.md` (half-precision guide)

Edward Hartnett
Intelligent Data Design, Inc.

---

## LinkedIn Post

Excited to share nxCDF — a clean-room rewrite of the NetCDF-4/HDF5
backend, released in the NetCDF Expansion Pack (NEP) v4.3.0.

nxCDF plugs into the netCDF-C dispatch layer as a User Defined Format,
coexisting with the built-in NetCDF-4 backend while adding capabilities the
format has never had:

- Half-precision and sub-byte floating point: NC_FLOAT16, NC_BFLOAT16, and
  the new HDF5 2.x 8/6/4-bit floats (FP8 E4M3/E5M2, FP6, FP4) — directly
  relevant to AI/ML data exchange.
- HDF5 object, region, and attribute references as a first-class netCDF
  type — including dereferenceable references into external files via
  nc_ref_open_target(), so datasets can link across file boundaries.
- Remote file references stored inside the netCDF file: (URL, object
  path) string pairs that point into OPeNDAP (DAP2/DAP4) datasets and
  NCZarr stores on other servers — resolved by nc_ref_open_remote() into
  an ordinary read-only session, so a netCDF file can act as a catalog of
  remote data without copying it.
- SWMR (single-writer/multiple-reader) streaming for live data
  publication: one writer appends and flushes, independent readers
  refresh to see new records without reopening.
- MPI-IO parallel I/O with collective/independent access, tested on both
  Open MPI and MPICH.
- Full enhanced model support: groups, compound/enum/opaque/vlen types,
  strings, compression and filter plugins, quantization — plus a
  compatibility mode that produces files readable by unmodified netCDF-C.

Requires HDF5 >=2.1.1 and unmodified NetCDF-C >=4.10.1. Both released 10-slot
and development 64-slot UDF schemes are supported; nxCDF remains on UDF9.
Rebuild NEP and applications when switching dependency encodings. Feedback,
bug reports, and contributions welcome.

https://github.com/Intelligent-Data-Design-Inc/NEP

#netcdf #hdf5 #scientificdata #opensource #geoscience #dataformats

---

## Notes for the author

- The mailing-list post assumes the v4.3.0 tag exists; adjust the version if
  the announcement goes out before release.
- `nc_put_varm`/`nc_get_varm` (mapped I/O) are deliberately unimplemented —
  upstream has deprecated mapped I/O, so this may not need to be framed as a
  gap.
- If the target list is `netcdfgroup@unidata.ucar.edu`, keep the plain-text
  style; the markdown formatting above can be flattened for the email body.
