# NEP (NetCDF Expansion Pack) - Product Requirements Document

## 1. Executive Summary

### 1.1 nxCDF headline features
- Backward and forward compatible and interoperable with netCDF-4
- Provides 16-bit float types
- Single Write Multiple Read (SWMR) capability
- Correct renaming in all cases
- Support for HDF5 reference types, including references to contents of other files
- Full support for all netCDF-4 features and data
- Remote access references allowing references to OPeNDAP and ncZarr datasets
- Parallel I/O over MPI (Open MPI and MPICH verified)
- New atomic types: small floats (FP8/FP6/FP4), complex, bitfields, `NC_STD_REF`

### 1.2 Business Objectives
- Provide scientific format readers; point LZ4/BZIP2 users to nep-compress
- Enable seamless access to multiple scientific data formats without conversion
- Support meteorological, geospatial, and space physics workflows
- Preserve format-reader and nxCDF behavior; document the v4.2.0 compression package/API migration
- Simplify installation and deployment in HPC environments

### 1.3 Success Metrics
- Preserve NEP format APIs; v4.2.0 moves LZ4/BZIP2 calls to a separately linked library — document the exception in release notes. nxCDF stores `NC_COMPLEX`/`NC_DOUBLECOMPLEX` as native HDF5 `H5T_COMPLEX` types, so a user compound with `{r, i}` members is never reinterpreted
- Compression is independently tested in nep-compress
- Successful integration with scientific data workflows
- Comprehensive test coverage and CI validation

---

## nxCDF Fortran requirements (v4.3.0 Sprint 1R)

When nxCDF and Fortran are ON, install `nep_nxcdf.mod` under `include/nep`
and `libnepnxcdff` in the configured library directory; export
`NEP::nepnxcdff`. Require NetCDF-Fortran >=4.6.2 and a compatible compiler/module
instead of silently omitting this binding. Supply explicit initialization,
mode/new-type constants and scalar–rank-7 `nf90_{get,put}_var_{float16,bfloat16}`
generics using raw `integer(c_int16_t)` bits, one-based indices/variable IDs and
Fortran-order optional start/count/stride. Preserve completed-I/O range warnings
and unselected read elements. Test focused I/O/types/reopen and an installed
consumer in normal nxCDF CI; retain C sanitizer coverage and warning-free docs.
Spack reuses existing variants with version-gated dependencies/install checks;
conda disables nxCDF and is unchanged. Reference wrappers and broader
enhanced-type value interfaces are deferred beyond v4.3.0, explicitly narrowing
the original same-release parity goal. See [Fortran binding](nxcdf/nxcdf_fortran.md).

## nxCDF internal conversion requirement

nxCDF uses the private, NEP-owned `nxcdf_convert_type()` engine for all supported variable, attribute and quantized-write numeric conversions, made permanent in Sprint 1H after measured comparison with the HDF5 engine. The temporary `NEP_INTERNAL_CONVERT` option and `NEP_HAS_INTERNAL_CONVERT` marker were removed; setting the option fails at configure time, and a single nxCDF CI job covers correctness. Conversion uses nearest/even bfloat16 and IEEE float16 narrowing; float16 joined the engine in Sprint 1J (v4.3.0) and its `H5Tconvert` path was removed. Unsupported FP8/FP6/FP4 conversions and the public bfloat16-wrapper contract remain unchanged. The engine reports completed-conversion `NC_ERANGE` for overflow/integer range errors (including nonfinite-to-integer), not precision loss, fractional truncation or floating underflow. Range-warning writes finish all values and may replace attributes/extend dimensions; structural and I/O errors take precedence. No Spack variant or new public conversion API is required.

## nxCDF string requirements (v4.3.0 Sprint 1P)

Native and `NC_NETCDF4_MODEL` files support standalone and recursively nested strings in variables and attributes, with close/reopen, upstream interchange and updates to upstream-created files. Applications retain write buffers and own successful read results; nested reclamation requires live file/type context. Standalone NULL inputs become empty strings, default string fill is empty, and standalone string `NC_NOFILL` is rejected. Custom fill inquiries return independent payloads. New UTF-8 and existing ASCII storage tags are handled without transcoding. Dynamic filled datasets allocate early for safe read-only fills under HDF5 2.1.1, with increased sparse storage costs. Preserve `NC_CHAR`, classic-model restrictions and reference-nesting rejection; wider fixed-length HDF5 strings remain out of scope. The focused string test and three two-mode upstream ports run in existing normal/sanitizer full suites. No dependency, build-option, installed-interface or package-recipe changes are required.

## nxCDF session-control requirements (v4.3.0 Sprint 1O)

- File-level `nc_set_fill` starts at `NC_FILL` per open session and affects only subsequently defined eligible atomic variables. Preserve existing variable settings, explicit `nc_def_var_fill` overrides and dynamic user-type/reference fill safety; reject read-only changes. File-default changes do not recreate datasets or persist a hidden attribute.
- Per-variable cache setters apply actual HDF5 DAPL settings, including on already-open datasets and coordinate-scale aliases, with no data loss or storage recreation. Getters report effective chunked settings; nonchunked variables report stored requests. Allow read-only/data-mode tuning, zero bytes/slots and finite preemption in [0,1]; reset overrides to global defaults on reopen.
- Support populated group creation/rename in native and `NC_NETCDF4_MODEL`, preserving IDs, descendants and upstream interchange. Flush renames, validate normalized names and parent namespace collisions, reject root/read-only/classic-model rename, and keep descendant path inquiry accurate.
- Reject unsupported create/open flags before filesystem changes: `NC_DISKLESS`, `NC_INMEMORY`, `NC_MPIIO`/`NC_MPIPOSIX`, `NC_SHARE`, `NC_PERSIST`, `NC_MMAP` return backend `NC_EINVAL`; upstream may preempt invalid combinations. File-level nxCDF parallel I/O landed in Sprint 1V1 (`NEP_ENABLE_NXCDF_PARALLEL`, `nc_create_par`/`nc_open_par`); Sprint 1V2 adds `nc_var_par_access`, collective-safe empty selections and negotiated unlimited growth for fixed-size data; Sprint 1V3 ports the upstream `nc_test4` parallel tests (both native and `NC_NETCDF4_MODEL` mode), verifies interchange with upstream NetCDF-C in both directions, covers external zstd/bzip2 filter plugins in parallel via `HDF5_PLUGIN_PATH`, adds a dedicated MPICH CI job (`ci-parallel-mpich.yml`) alongside Open MPI, and adds the disk-bound `parallel_perf` benchmark with committed reference artifacts; parallel dynamic/string/reference variable transfers return `NC_ENOTBUILT`. General NEP MPI tests use upstream NetCDF and are not nxCDF support. Image files remain deferred. Native serial SWMR writers and readers are supported as specified below.
- Focused control regressions run in existing normal and sanitizer full-suite CI; keep all CTest tests passing and documentation warning-free. New upstream ports and string support remain outside Sprint 1O. No packaging-contract change.

## nxCDF SWMR writer requirements (v4.3.0 Sprint 1V4)

Provide `NC_SWMR_WRITE` at create/open and `nc_start_swmr_write(int ncid)` in
`libncnxcdf`, declared with full API documentation in installed `nxcdf.h`.
Creates defer activation until schema commitment; writable opens activate after
metadata load. Require native serial sessions, actual superblock v3 and a
SWMR-capable driver. Reject compatibility/MPI sessions and old files without
upgrading. Allow fixed-size atomic variables including small floats/complex/
bitfields; exclude strings, references, user-defined variables and all declared
user types. Freeze schema and attributes once active while preserving ordinary
data/conversion and session-cache operations. `nc_swmr_flush(int ncid)`, active
`nc_sync` and close publish the entire file via dataset/scale/file flushes; no
atomic-record, rollback or power-loss durability promise. Separate-process
raw-HDF5-reader tests run in existing normal/sanitizer/coverage full suites.
No build-option, dependency or package-layout change. See
[nxCDF](nxcdf/nxcdf.md).

## nxCDF SWMR reader requirements (v4.3.0 Sprint 1V5)

Provide `NC_SWMR_READ` for `nc_open` and `nc_swmr_refresh(int ncid)` in
`libncnxcdf`, declared with full API documentation in installed `nxcdf.h`.
Open read-only with HDF5 SWMR reader flags, requiring a superblock v3 file —
native and `NC_NETCDF4_MODEL` both qualify. Reject `NC_WRITE`, classic model,
create-mode use and MPI/parallel sessions. Refresh calls `H5Drefresh` on all
variable and dimension-scale datasets and updates cached `nc_inq_dimlen`
lengths. Support multiple independent readers and either close order.
Separate-process NEP-reader tests run in existing normal/sanitizer/coverage
full suites. No build-option, dependency or package-layout change.

## nxCDF external reference requirements (v4.3.0 Sprint 1V6)

Provide `nc_ref_open_target(int ncid, const nc_std_ref_t *ref,
int *target_ncidp)` in `libncnxcdf`, declared with full API documentation
in installed `nxcdf.h`. It opens the file an external token points into as a
caller-owned nxCDF session (`NC_NXCDF|NC_WRITE`); each call returns an
independent session even for tokens into the same file, and token lifetime
(`nc_ref_free`) is independent of the session's. The existing `nc_deref_*`
calls resolve variables, groups, committed datatypes and attributes against
the returned session, rejecting a session that is not the token's target
file with `NC_EINVAL`. Datatype-attribute references return the owner
`typeid` and attribute name only; their values are read through the raw HDF5
API. Stored filenames must be absolute (relative → `NC_EINVAL`) and the
target must be writable by the application, because HDF5 2.1.1 reopens
external tokens read-write. Preserve the `H5T_STD_REF` on-disk format and
resolve by HDF5 reference identity, not the stored path. Errors: in-file
token → `NC_EINVAL`; a target that is not nxCDF-readable → `NC_ENOTNC4`;
any failure leaves `*target_ncidp` at `-1`. While tokens live, HDF5 holds
the target file open internally, so a plain `nc_open` on it may fail until
`nc_ref_free`. Covered by `tst_nxcdf_ref_external` under the
`nxcdf_ref` label in existing full suites. No build-option, dependency or
package-layout change. Out of scope: read-only targets, relative/portable
filenames and relocation, legacy reference datatypes, nested references,
irregular selections, and parallel/SWMR/Fortran reference access. See
[references](nxcdf/refs.md).

## nxCDF remote reference requirements (v4.3.0 Sprint 1V7)

Provide `nc_ref_open_remote(int ncid, const char *url, const char *path,
int *target_ncidp, int *kindp, int *objidp, char *att_name,
size_t att_name_size)` and `nc_ref_resolve(int ncid, const char *path,
int *kindp, int *objidp, char *att_name, size_t att_name_size)` in
`libncnxcdf`, declared with full API documentation in installed
`nep.h`. Remote references are a stored `(URL, object path)` string
convention — no HDF5 token and no reserved attribute names.
`nc_ref_open_remote` opens the URL with `nc_open(NC_NOWRITE)` so any
remote-capable NetCDF-C dispatch answers (DAP2, DAP4, NCZarr
file/byte-range; `s3://` requires `NC_HAS_S3`), resolves the path, and
returns a caller-owned upstream session per call; resolution failure
closes the session and leaves `*target_ncidp` -1. `nc_ref_resolve`
maps additional paths on the same session: `/`-separated group path,
leaf resolved as variable, then group, then committed type, optional
`#attname` suffix reported as `NC_REF_OBJ_ATT` with the attribute name
(variable/group owner attributes verified; type-owner attributes are
unverifiable and returned unchecked). All access is read-only; no
constraint expressions, subsetting, caching or writes. The feature is
gated on `NEP_ENABLE_REMOTE_REFS` (requires nxCDF and NetCDF-C
with `NC_HAS_DAP2`, `NC_HAS_DAP4` or `NC_HAS_BYTERANGE`), emits
`NEP_HAS_REMOTE_REFS`, and returns `NC_ENOTBUILT` when off. Covered by
`tst_nxcdf_remote_ref` under the `nxcdf_ref` label — CI runs the
storage and `NC_ENOTBUILT` paths; live URLs only via the
`NEP_REMOTE_TEST_URL`/`NEP_REMOTE_TEST_PATH` environment variables,
never in CI. Spack gains a `+remoterefs` variant gated `@4.3.0:` with
`depends_on("netcdf-c+dap")`. See [references](nxcdf/refs.md).

## 2. Core Architecture

### 2.1 NetCDF User Defined Format (UDF) System
- **Dispatch Layer**: Format handlers implement `NC_Dispatch` structure with function pointers
- **Format Registration**: Handlers register via `nc_def_user_format(NC_UDFx, &dispatcher, magic_number)`
- **Magic Numbers**: Automatic format detection using file header signatures
- **File Operations**: Standard NetCDF API (`nc_open()`, `nc_close()`) with UDF mode flags
- **Error Handling**: Native NetCDF error codes for consistent error reporting

### 2.2 HDF5 Filter Plugin System
- **Ownership**: LZ4/BZIP2 plugins and wrappers live in [nep-compress](https://github.com/captainkirk99/nep-compress)
- **NEP**: nxCDF retains generic HDF5 filter handling; NEP builds no compression plugin

---

## 3. Compression (moved to nep-compress in v4.2.0)

LZ4/BZIP2 filter plugins, the `nc_def_var_lz4`/`nc_def_var_bzip2` C APIs,
their `nf90_*` Fortran wrappers, compression tests, benchmarks and the
`NEP_BUILD_LZ4`/`NEP_BUILD_BZIP2` options moved to
[nep-compress](https://github.com/captainkirk99/nep-compress) in v4.2.0.
Applications that used those APIs install nep-compress and update their
include/module and link settings; file format compatibility is unchanged.
NEP's nxCDF backend still supports generic HDF5 filters through
`nc_def_var_filter()` using plugins supplied by the environment.

---

## 4. CDF Format Support (v1.3.0)

### 4.1 Overview
NASA Common Data Format (CDF) support via UDF handler enables transparent access to CDF files through the standard NetCDF API.

### 4.2 Features
- **File Operations**: `NC_CDF_open()` and `NC_CDF_close()` with proper resource management
- **Metadata Mapping**: CDF zVariables, attributes, and types mapped to NetCDF equivalents
- **Type System**: Complete mapping of CDF types to NetCDF types (CDF_INT4→NC_INT, CDF_REAL8→NC_DOUBLE, CDF_TIME_TT2000→NC_INT64)
- **Attribute Conventions**: FILLVAL attributes automatically renamed to _FillValue
- **Data Reading**: `NC_CDF_get_vara()` supporting scalars and multi-dimensional arrays

### 4.3 Build Configuration
**CMake:**
- `NEP_ENABLE_CDF=ON/OFF` - Enable/disable CDF support (default: OFF)

**Note on UDF slots:** Before v2.2.0, CDF and GRIB2 shared UDF slot 2 and were mutually exclusive. v2.2.0 moves CDF to UDF slot 4, removing the mutual-exclusivity restriction.

### 4.4 Dependencies
- NASA CDF Library v3.9.x (required when enabled)

### 4.5 Known Limitations
- Read-only access (NC_NOWRITE mode only)
- zVariables only (rVariables not supported)
- No write support

---

## 5. Spack Package Manager Support (v1.4.0)

### 5.1 Overview
Spack package recipes enable simplified installation and dependency management in HPC environments.

### 5.2 Features
- **NEP Spack Package**: CMake-based package with format and Fortran test variants
- **CDF Spack Package**: Standalone package for NASA CDF library v3.9.1
- **Automatic Dependencies**: Resolves NetCDF-C, HDF5, optional format libraries and NetCDF-Fortran
- **Variant Support**: `+fortran/-fortran`, format-reader variants, `+docs/-docs`

### 5.3 Installation
```bash
# Install NEP with all features
spack install nep

# Install with minimal features
spack install nep~docs~fortran

# Install CDF library
spack install cdf
```

### 5.4 CI Integration
- Dedicated workflows for NEP and CDF packages
- Style validation with upstream ruff/vermin checks and `spack audit`
- Installation testing on every push and pull request: a pinned
  `spack/ci` environment (Spack v1.2.2, spack-packages v2026.10.0)
  builds the checked-out source with `spack install --test=root`
- The NEP recipe offers only `main` and `4.2.0` (pre-4.2.0 releases
  bundled compression filters that now live in nep-compress); the CDF
  and DICOM readers are not available through Spack

### 5.5 Conda Package (v4.2.0, GeoTIFF from v4.3.0)
- **In-repo recipe**: `conda/recipe/recipe.yaml` (v1 rattler-build format) builds the checkout; `conda/recipe/build.sh` passes the CMake options for the Conda package; local CMake builds are unchanged
- **Feedstock**: `conda-forge/nep-feedstock` publishes the package; recipe changes go there first and are mirrored to `conda/recipe/`; upkeep is described in `docs/conda-plan.md`
- **Enabled features**: PDB, mmCIF, FITS, PDS4 and GeoTIFF (from the 4.3.0 package, with `geotiff`/`libtiff` host deps and `libncgeotiff` tests) readers, Fortran tests, and the `share/.ncrc` that registers the readers with conda-forge's `libnetcdf`
- **Excluded**: DICOM, GRIB2, CDF and nxCDF (need packages or versions conda-forge does not provide); Linux only
- **CI workflow**: `.github/workflows/conda.yml` builds and tests the recipe against conda-forge pinnings on every push and PR
- **Publication**: published on conda-forge from the feedstock (4.2.0 on 2026-11-06 via staged-recipes PR #34309; 4.3.0 through the feedstock's version-bump PR)

---

## 6. GeoTIFF Format Support (v1.5.0)

### 6.1 Overview
GeoTIFF geospatial raster data support via UDF handler enables transparent access to GeoTIFF files through the standard NetCDF API.

### 6.2 Features
- **File Operations**: `NC_GEOTIFF_open()` and `NC_GEOTIFF_close()` for lifecycle management
- **Format Detection**: Automatic TIFF magic number validation and GeoTIFF tag detection
- **Metadata Extraction**: Dimensions, variables, attributes from GeoTIFF structure
- **Data Access**: `NC_GEOTIFF_get_vara()` for reading raster data with type conversion
- **Endianness Support**: Handles little-endian and big-endian TIFF files
- **Security Hardening**: Validation against malformed files with bounds checking

### 6.3 Data Organization
- **Dimension Mapping**: GeoTIFF bands, rows, columns mapped to NetCDF dimensions
- **Variable Structure**: Raster data exposed as NetCDF variables
- **Attribute Preservation**: GeoTIFF tags and metadata as NetCDF attributes
- **Coordinate Systems**: Geospatial reference information preserved

### 6.4 Build Configuration
**CMake:**
- `NEP_ENABLE_GEOTIFF=ON/OFF` - Enable/disable GeoTIFF support (default: OFF)

### 6.5 Dependencies
- libgeotiff (required when enabled)
- libtiff (transitive dependency)

### 6.6 Usage Example
```c
#include <netcdf.h>

int ncid, varid;
size_t width, height, bands;
float *data;

/* Open GeoTIFF file using NetCDF API */
nc_open("example.tif", NC_NOWRITE, &ncid);

/* Query dimensions */
nc_inq_dimlen(ncid, 0, &bands);
nc_inq_dimlen(ncid, 1, &height);
nc_inq_dimlen(ncid, 2, &width);

/* Read raster data */
data = malloc(width * height * sizeof(float));
nc_inq_varid(ncid, "raster", &varid);
nc_get_var_float(ncid, varid, data);

/* Close file */
nc_close(ncid);
```

### 6.7 Known Limitations
- Read-only access
- Single Image Directory (first IFD only for multi-page TIFF)
- Some exotic TIFF compression schemes may not be supported

---

## 7. GRIB2 Format Support (v1.7.0)

### 7.1 Overview
GRIB2 (General Regularly-distributed Information in Binary form, Edition 2) support via UDF handler enables transparent access to GRIB2 meteorological and oceanographic data files through the standard NetCDF API, using the NOAA NCEPLIBS-g2c library (`g2c_*` API).

### 7.2 Features
- **File Operations**: `NC_GRIB2_open()` and `NC_GRIB2_close()` with proper resource management
- **Format Detection**: Automatic GRIB2 magic number detection (`GRIB`) via UDF slot 2
- **Product Mapping**: Each GRIB2 product (one per message for single-product messages) exposed as a named `NC_FLOAT` NetCDF variable with shared `[y, x]` dimensions
- **Metadata Extraction**: Variable names from `g2c_param_abbrev()`; duplicate names uniquified with `_2`, `_3`, ... suffixes
- **Variable Attributes**: `long_name` (from parameter abbreviation), `_FillValue = 9.999e20f`, `GRIB2_discipline`, `GRIB2_category`, `GRIB2_param_number`
- **Global Attributes**: `Conventions = "GRIB2"`, `GRIB2_edition = 2`
- **Data Reading**: `NC_GRIB2_get_vara()` with `start`/`count` slicing; bitmap-masked (land) points filled with `_FillValue`
- **UDF Self-Loading**: `NC_GRIB2_initialize()` supports both manual registration and `.ncrc` autoload

### 7.3 Build Configuration
**CMake:**
- `NEP_ENABLE_GRIB2=ON/OFF` - Enable/disable GRIB2 support (default: OFF)

**Note on UDF slots:** GRIB2 uses UDF slot 2. Before v2.2.0, CDF shared this slot and the two formats were mutually exclusive. v2.2.0 moves CDF to UDF slot 4, allowing both formats to be enabled together.

### 7.4 Dependencies
- **NOAA NCEPLIBS-g2c** >= 2.1.0 (required when enabled); user supplies install path at configure time
- **libjasper** >= 3.0.0 (transitive dependency of g2c for JPEG2000 compression)
- g2c repo: https://github.com/NOAA-EMC/NCEPLIBS-g2c/
- g2c docs: https://noaa-emc.github.io/NCEPLIBS-g2c/

### 7.5 Known Limitations
- Read-only access (`NC_NOWRITE` mode only)
- Single shared grid assumed: all products in a file must share the same `nx`/`ny` (taken from the first product)
- 2D grids only (`[y, x]`); no time, level, or ensemble dimensions
- No coordinate variables: `x`/`y` dimensions have no associated lat/lon arrays
- `units` attribute not available: NCEPLIBS-g2c has no API to retrieve units strings
- One NetCDF variable per GRIB2 product; multi-product-per-message files use `prod_index` 0 only in Sprint 4

---

## 8. Example Programs (v3.5.1)

### 8.1 Overview
Example programs exercising NEP features: the nxCDF backend, the UDF format readers, and the disk-bound performance benchmarks. The generic NetCDF teaching examples (classic NetCDF, NetCDF-4, NcZarr, OPeNDAP, parallel I/O, and all Fortran versions) moved to the [NetCDF Developer's Handbook](https://github.com/captainkirk99/NetCDF_Developers_Handbook) repository in v4.3.0.

### 8.2 Features
- **Read and Write Operations**: Each example creates a NetCDF file and reads it back to demonstrate both operations
- **Test Integration**: Examples run as automated tests to ensure correctness
- **Disk-Bound Benchmarks**: Performance timing includes `fsync` on writes and a page-cache drop before reads (`examples/perf_disk.h`)

### 8.3 Example Categories

#### nxCDF Examples (C)
Located in `examples/nxcdf/` (built when `-DNEP_ENABLE_NXCDF=ON`):
- `bfloat16.c` / `float16.c` - Store real GDAS temperature data as `NC_BFLOAT16` / `NC_FLOAT16`
- `make_bfloat16_sample.c` / `make_float16_sample.c` - Convert the GDAS sample to small-float files
- `bfloat16_perf.c`, `bfloat16_io_perf.c`, `float16_perf.c`, `float16_io_perf.c`, `conversion_perf.c` - Size and I/O benchmarks with CSV output

#### Performance Examples (C)
Located in `examples/performance/`:
- `cache_tuning.c` - Chunk cache configuration: default vs enlarged cache, file-level vs variable-level settings, cache thrashing detection
- `chunking.c` - Chunk shape selection: time-optimized vs column-optimized chunks across time-slab and column-profile access patterns; outputs CSV (`chunk_shape,access_pattern,elapsed_s,MB_per_s`) suitable for plotting
- `chunking_performance.c` - Chunking strategies across contiguous, time-optimized, spatial-optimized, and balanced layouts (moved from `examples/netcdf-4/` in v4.3.0)
- `deflate.c` - Deflate compression: zlib levels 0–9 with and without the shuffle filter across all 20 combinations; outputs CSV (`deflate_level,shuffle,compressed_bytes,ratio,write_s,read_s`) with compressed file size, compression ratio, write time, and read time
- `zstandard.c` - Zstandard compression benchmarking via the HDF5 plugin
- `szip.c` - SZIP compression benchmarking (built only when an SZIP library is found)
- `fill_values.c` - Fill value handling performance: demonstrates fill mode NC_FILL vs NC_NOFILL across classic and NetCDF-4 formats; outputs CSV (`format,fill_mode,write_s,read_s,file_bytes`) with write time, read time, and file size
- `endianness.c` - Endianness handling performance: demonstrates byte order (NC_ENDIAN_NATIVE, NC_ENDIAN_LITTLE, NC_ENDIAN_BIG) effects on write/read performance in NetCDF-4/HDF5 files; outputs CSV (`endian_mode,write_s,read_s,file_bytes`) with write time, read time, and file size

**Note**: Performance examples are excluded from regular CI. They are built and run only when `NEP_ENABLE_BENCHMARKS=ON` is specified.

#### UDF Reader Examples (C)
- `examples/dicom/dicom_read.c` - Read a DICOM file through the DICOM UDF handler (built when `-DNEP_ENABLE_DICOM=ON`)
- `examples/pdb/pdb_read.c` - Read a PDB file through the PDB UDF handler (built when `-DNEP_ENABLE_PDB=ON`)

#### Visualization Examples (v2.7.0)

Located in `examples/viz/`, optional Python visualization examples open enabled NEP UDF formats through `netCDF4.Dataset` and build-tree `.ncrc` autoload. They generate black-and-white, 150-DPI PNG plots with required companion `_metadata.txt` files for FITS, CDF, GeoTIFF, GRIB2, and PDS4 mission products. Outputs remain in the build tree and are not installed. `netCDF4` must be built from source against the same NetCDF-C installation used by NEP; bundled-library wheels are unsupported.

### 8.4 Build Configuration
**CMake:**
- `NEP_BUILD_EXAMPLES=ON/OFF` - Enable/disable example programs (default: OFF)
- `NEP_ENABLE_BENCHMARKS=ON/OFF` - Enable/disable performance benchmark programs (default: OFF)
- `NEP_ENABLE_VIZ_EXAMPLES=ON/OFF` - Enable/disable Python visualization examples (default: OFF)

### 8.5 Dependencies
- NetCDF-C library
- C99 compiler
- Python 3 virtual environment with NumPy, Matplotlib, and source-built `netCDF4` (for visualization examples)

### 8.6 Usage
Examples are automatically built and run as tests:

```bash
# CMake
cmake -B build -DNEP_BUILD_EXAMPLES=ON
cmake --build build
ctest --test-dir build

```

### 8.7 Output Validation
Example output is validated to ensure correctness across code changes. Each example creates NetCDF files demonstrating the features being illustrated. `examples/expected_output/` holds expected CDL for the `cache_tuning` and `chunking_performance` validation tests.

---

## 9. Parallel I/O Support (v1.9.0)

### 9.1 Overview
Parallel I/O support enables NEP to build and run test programs with MPI for high-performance computing environments. This provides the foundation for parallel NetCDF-4/HDF5 I/O operations.

### 9.2 Build Configuration

**CMake:**
- `NEP_ENABLE_PARALLEL_TESTS=ON/OFF` - Enable parallel I/O test programs (default: OFF)
- `NEP_ENABLE_NXCDF_PARALLEL=ON/OFF` - Enable nxCDF MPI-IO file access via `nc_create_par`/`nc_open_par` (default: OFF; requires `NEP_ENABLE_NXCDF`, MPI, parallel HDF5 and `NC_HAS_PARALLEL4`; reports `NEP_HAS_NXCDF_PARALLEL` in `nep_meta.h`)
- `MPIEXEC_EXECUTABLE=PATH` - Specify path to mpiexec/mpirun

### 9.3 Dependencies
- MPI implementation (OpenMPI or MPICH)
- NetCDF-C built with parallel support (`NC_HAS_PARALLEL4`)
- NetCDF-Fortran (for Fortran parallel tests)

### 9.4 Configure Output
The configure step displays parallel I/O status:
```
Parallel I/O:
  Parallel tests enabled: yes
  Parallel NetCDF-C: yes (NC_HAS_PARALLEL4)
  mpiexec: /usr/bin/mpiexec
```

### 9.5 Example Programs

The parallel I/O example programs (`square16_par.c`, `f_square16_par.f90`) moved to the [NetCDF Developer's Handbook](https://github.com/captainkirk99/NetCDF_Developers_Handbook) repository in v4.3.0. `NEP_ENABLE_PARALLEL_TESTS` still builds and runs NEP's own MPI test programs under `test/`/`ftest/`.

### 9.6 CI Integration
Parallel I/O builds are tested in a separate CI workflow (`ci-parallel.yml`) with:
- CMake build with OpenMPI
- All dependencies (HDF5, NetCDF-C, NetCDF-Fortran) built with MPI compilers
- Parallel test programs run via `mpiexec`
- ncdump verification of parallel output files

---

## 10. Build Systems

### 10.1 CMake
- Minimum version: 3.19+
- Full feature support with configurable options
- Documentation generation with Doxygen
- Comprehensive test suite integration

### 10.2 Build Options
- `NEP_BUILD_DOCUMENTATION=ON/OFF`
- Doxygen-generated API documentation
- Zero-warning builds enforced

### 10.3 Test Integration
- CTest runs the complete test suite from the CMake build directory

---

## 11. Documentation (v1.2.0)

### 11.1 Features
- **Version-Driven**: All documentation derives version from `version.txt`
- **API Documentation**: Complete Doxygen coverage of C and Fortran APIs
- **Build Options**: Comprehensive documentation of configuration flags
- **GitHub Pages**: Automated deployment on releases

### 11.2 Documentation Structure
- Main page: Overview and installation
- API reference: Generated from source code
- Build options: Configuration guide
- Design documentation: Architecture details

---

## 12. Testing and Quality Assurance

### 12.1 Test Coverage
- **Compression Tests**: C, HDF5 and Fortran tests for LZ4/BZIP2 run in nep-compress
- **CDF Tests**: Basic file operations and IMAP MAG L1B calibration data
- **GeoTIFF Tests**: 10 comprehensive test programs covering edge cases, errors, performance
- **Example Programs**: All examples run as tests to validate correctness
- **Visualization Examples**: CMake validates generated PNG/metadata pairs, grayscale pixels, size limits, and metadata schema; dedicated CI builds source-linked `netCDF4` before exercising enabled UDF readers
- **CI Integration**: GitHub Actions with multiple build configurations

### 12.2 CI Matrix
- CMake builds
- Format-reader combinations; compression combinations are in nep-compress CI
- Fortran on/off configurations
- Documentation validation
- Format-specific tests (CDF, GeoTIFF, GRIB2)

### 12.3 Quality Gates
- Zero-warning builds
- All tests pass before merge
- Documentation builds without errors
- Style validation for Spack packages

---

## 13. Dependencies

### 13.1 Core Dependencies
- Unmodified NetCDF-C v4.10.1+ (required, including nxCDF; released 10-slot and pinned development 64-slot UDF schemes supported)
- HDF5 v1.14+ (required for format readers; nxCDF requires HDF5 2.1.1)
- CMake v3.19+ (build)

### 13.2 Optional Dependencies
- NetCDF-Fortran v4.6.2+ (for optional Fortran format tests/examples)
- NASA CDF Library v3.9.x (for CDF support)
- libgeotiff (for GeoTIFF support)
- libtiff (transitive, for GeoTIFF support)
- NOAA NCEPLIBS-g2c (for GRIB2 support)
- CFITSIO >= 3.0 (for FITS support)
- libxml2 (for PDS4 support, v2.2.0)
- Doxygen and Graphviz (for documentation)

---

## 14. PDS4 Format Support (v2.2.0)

### 14.1 Overview

PDS4 (Planetary Data System version 4) support via UDF handler enables transparent
access to NASA/ESA Planetary Data System 4 label files through the standard NetCDF
API. PDS4 is used to archive and distribute planetary science data from missions
such as Mars Reconnaissance Orbiter, Curiosity, Perseverance, Cassini, OSIRIS-REx,
New Horizons, and many others.

### 14.2 Features

- **Format Detection**: Automatic `<?xml` magic-number detection; root namespace
  verified against `http://pds.nasa.gov/pds4/pds/v1`
- **UDF Registration**: PDS4 assigned to UDF slot 5 (`NC_UDF5`), permanently
  separate from all other NEP format slots
- **Metadata Mapping**: Full label-to-netCDF model mapping (see §14.3)
- **Array Support**: `Array`, `Array_1D`, `Array_2D`, `Array_2D_Image`,
  `Array_3D`, and `Array_3D_Image` objects are dispatched to a generic N-axis
  reader; `scaling_factor` and `value_offset` string attributes are preserved
  from `Element_Array`
- **Table Support**: `Table_Binary`, `Table_Character`, and `Table_Delimited`
  tables are supported, including scalar fields, 2D string fields, and
  `Group_Field_Binary` repeated fields up to depth-2 nesting
- **Data Reading**: `NC_PDS4_get_vara()` reads array hyperslabs and table field
  values with automatic byte-order conversion for MSB/LSB binary types and text
  parsing for ASCII fields
- **libxml2 Integration**: XML parsing uses libxml2 with `XML_PARSE_NONET` to
  avoid network access

### 14.3 netCDF Model Mapping

The PDS4 XML label is mapped into the netCDF-4 in-memory model as follows:

- **Root group**: `Identification_Area` and `Observation_Area` elements become
  global string attributes
- **Child groups**: Each `File_Area_Observational` becomes a child group named
  from `File/file_name`
- **Array objects**: Dimensions from `Axis_Array` entries (sorted by
  `sequence_number`); `axis_name` → dimension name; `elements` → dimension length;
  `Last Index Fastest` maps to C-order. Variable type from `Element_Array/data_type`;
  variable name from `<name>` or defaults to `"data"`. `scaling_factor` and
  `value_offset` are stored as raw string attributes when present.
- **Table_Binary / Table_Character / Table_Delimited**: `record` dimension from
  `<records>`; one netCDF variable per `Field_*` with name from `<name>` (spaces
  replaced by underscores), type from `<data_type>`, optional `units` attribute
  from `<unit>`
- **Group_Field_Binary**: Repeated fields become additional trailing dimensions.
  Depth-1 groups produce 2D variables `[record, <name>_rep]`; depth-2 nested
  groups produce 3D variables `[record, <name>_outer_rep, <name>_inner_rep]`.
  When multiple tables in the same file group define fields with the same name,
  duplicates are prefixed with the table's `<local_identifier>`.

### 14.4 Public API

**Initializer / Finalizer** (in `src/pds4dispatch.c`):
- `NC_PDS4_initialize(void)` — Registers the PDS4 dispatch table for UDF slot 5
  via `nc_def_user_format()`. Returns `NC_NOERR` on success or `NC_EINVAL` if
  already registered (safe to call repeatedly; `.ncrc` autoload also registers it).
- `NC_PDS4_finalize(void)` — No-op; returns `NC_NOERR`.

**File Operations** (in `src/pds4file.c`):
- `NC_PDS4_open()` — Parses the XML label, validates PDS4 namespace, maps label
  to netCDF-4 in-memory model. Read-only (`NC_NOWRITE` only).
- `NC_PDS4_close()` — Frees XML document and per-file PDS4 state.
- `NC_PDS4_abort()` — Releases partial-open resources.
- `NC_PDS4_inq_format()` — Returns `NC_FORMAT_NETCDF4`.
- `NC_PDS4_inq_format_extended()` — Returns `NC_FORMATX_NC_PDS4`
  (`NC_FORMATX_UDF5`) and `NC_NOWRITE`.
- `NC_PDS4_get_vara()` — Reads array hyperslabs, including `Array_2D_Spectrum`, or table field records from
  the referenced data file; byte-swaps binary types as needed; parses ASCII types
  via `strtod()`/`strtoll()`.

**Per-Variable Layout Struct** (`NC_PDS4_VAR_INFO_T` in `src/pds4internal.h`):

Stored in `var->format_var_info` for every PDS4 variable. Fields:

| Field | Description |
|-------|-------------|
| `data_offset` | Byte offset of the Array or Table start in the data file |
| `record_length` | Record length in bytes (tables only) |
| `field_offset` | Field byte offset within each record, 0-based (tables only) |
| `field_length` | Field byte length (tables only) |
| `is_table_field` | 1 if this variable is a table field; 0 if it is an array |
| `is_ascii` | 1 if the field is ASCII text (needs parsing); 0 if binary |

### 14.5 Build Configuration

**CMake:**
- `NEP_ENABLE_PDS4=ON/OFF` — Enable/disable PDS4 support (default: OFF)
- Requires `find_package(LibXml2 REQUIRED)` when enabled

### 14.6 Dependencies

- libxml2 (`libxml2-dev` on Ubuntu/Debian; `libxml2-devel` on RHEL/Fedora)

### 14.7 UDF Slot

PDS4 is assigned UDF slot 5 (`NC_FORMATX_UDF5`). Permanent slot map:

| Slot | Format |
|------|--------|
| UDF0 | GeoTIFF (BigTIFF) |
| UDF1 | GeoTIFF (standard) |
| UDF2 | GRIB2 |
| UDF3 | FITS |
| UDF4 | CDF |
| UDF5 | PDS4 |

### 14.8 Known Limitations

- `nc_get_vars()` and `nc_get_varm()` rely on default dispatch fallbacks (no
  native strided reads)
- Type conversion between `memtype` and the file type is not yet performed; the
  caller must request the native type
- `Group_Field_Binary` nesting is supported up to depth 2; deeper nesting is
  skipped silently
- `Packed_Data_Fields` are not supported
- Only `Product_Observational` root element type is validated; other PDS4 product
  classes are not checked
- Delimited table row count is derived from the label `<records>` element only
  (no file scanning)

---

## 15. DICOM Format Support (v3.0.0)

### 15.1 Overview

DICOM (Digital Imaging and Communications in Medicine) support via a UDF handler enables transparent access to single-frame and multi-frame medical imaging objects through the standard NetCDF API.

### 15.2 Features

- **File Operations**: `NC_DICOM_open()` and `NC_DICOM_close()` with proper resource management
- **Format Detection**: Explicit `NC_UDF6` mode; autoload registration via `.ncrc` once NetCDF-C supports magic offsets
- **Metadata Mapping**: DICOM tags mapped to NetCDF dimensions, variables, and attributes
- **Data Reading**: `NC_DICOM_get_vara()` reads uncompressed and encapsulated JPEG Baseline pixel data
- **Multi-frame Support**: Frame, row, column, and sample dimensions expose multi-frame images
- **Type Mapping**: `BitsAllocated` and `PixelRepresentation` determine the NetCDF type

### 15.3 Data Organization

- **Dimensions**: `frame`, `row`, `column`, and optional `sample`
- **Variable**: `pixel_data`
- **Global Attributes**: `PatientName`, `PatientID`, `Modality`, `PhotometricInterpretation`, `TransferSyntaxUID`, `StudyInstanceUID`, `SeriesInstanceUID`, `SOPClassUID`, `SOPInstanceUID`
- **Variable Attributes**: `NumberOfFrames`, `SamplesPerPixel`, `BitsAllocated`, `BitsStored`, `HighBit`, `PixelRepresentation`, `PlanarConfiguration`

### 15.4 Build Configuration

**CMake:**
- `-DNEP_ENABLE_DICOM=ON/OFF` - Enable/disable DICOM support (default: OFF)

### 15.5 Dependencies

- libdicom (https://github.com/ImagingLib/libdicom)
- libjpeg or libjpeg-turbo

### 15.6 UDF Slot

DICOM is assigned UDF slot 6 (`NC_UDF6`).

### 15.7 Known Limitations

- Read-only access (`NC_NOWRITE` mode only)
- Supported transfer syntaxes are limited to uncompressed Explicit VR Little Endian, Implicit VR Little Endian, and encapsulated JPEG Baseline
- Other transfer syntaxes may be rejected cleanly

---

## 16. Performance Examples (v1.10.0)

Performance benchmark programs gated by `NEP_ENABLE_BENCHMARKS=ON`. Not run in regular CI. Dataset for all
examples: 500×180×360 NC_FLOAT temperature (~129 MB uncompressed), chunk
shape 10×45×90. All benchmark numbers are disk-bound: write time includes
`fsync`, and each read starts with the file dropped from the page cache;
reference results are measured with `-DCMAKE_BUILD_TYPE=RelWithDebInfo` (-O2).

- `cache_tuning.c` — HDF5 chunk cache configuration: demonstrates
  `nc_set_chunk_cache()` and `nc_set_var_chunk_cache()` with measurable
  performance differences; outputs CSV (`cache_config,access_pattern,elapsed_s,MB_per_s`)
- `chunking.c` — Chunk shape performance: demonstrates how chunk shape selection
  affects I/O performance across time-slab and column-profile access patterns;
  outputs CSV (`chunk_shape,access_pattern,elapsed_s,MB_per_s`)
- `deflate.c` — Deflate compression performance: zlib levels 0–9 with and without
  the shuffle filter (20 combinations); outputs CSV
  (`deflate_level,shuffle,compressed_bytes,ratio,write_s,read_s`)
- `fill_values.c` — Fill value performance: demonstrates fill mode ON vs OFF
  overhead across classic and NetCDF-4 formats (4 combinations); outputs CSV
  (`format,fill_mode,write_s,read_s,file_bytes`)
- `endianness.c` — Endianness handling performance: demonstrates byte order
  (`NC_ENDIAN_NATIVE`, `NC_ENDIAN_LITTLE`, `NC_ENDIAN_BIG`) effects on write/read
  performance in NetCDF-4/HDF5 files; outputs CSV
  (`endian_mode,write_s,read_s,file_bytes`)
- `zstandard.c` — Zstandard compression performance: demonstrates zstd levels
  (-7 to 22, representative subset of 12) with and without the shuffle filter
  (24 combinations); outputs CSV
  (`zstd_level,shuffle,compressed_bytes,ratio,write_s,read_s`)
- `szip.c` — SZIP compression performance: demonstrates NC_SZIP_NN and
  NC_SZIP_EC coding methods across pixels_per_block {2, 4, 8, 16, 32} (10
  combinations); outputs CSV
  (`coding,pixels_per_block,compressed_bytes,ratio,write_s,read_s`)
- LZ4/BZIP2 benchmarks and their CSV/plot scripts are maintained in
  [nep-compress](https://github.com/captainkirk99/nep-compress).
  General NetCDF performance examples remain in NEP.

---

## 17. nxCDF Backend (v4.0.0)

### 18.1 Overview

nxCDF is a clean-room rewrite of the NetCDF-4/HDF5 backend delivered as a NEP User Defined Format (UDF) expansion pack. It implements the full enhanced NetCDF-4 data model and adds new atomic types while leaving netcdf-c's built-in HDF5 backend unchanged. nxCDF feature coverage is incomplete and under active development.

### 18.2 Features

- **UDF Backend**: Registered on UDF slot 9 (`NC_UDF9`) with public alias `NC_NXCDF`; selectable via `.ncrc` autoload.
- **File Lifecycle**: `nc_create`, `nc_open`, `nc_close`, and `nc_abort` for native, classic-model, and `NC_NETCDF4_MODEL` files.
- **Core Metadata Model**: Dimensions, variables, global/variable attributes, groups, and user-defined types.
- **Variable I/O and Dimension Scales**: `nc_put_vara`/`nc_get_vara`, `nc_put_var`/`nc_get_var`, `nc_put_var1`/`nc_get_var1`, and `nc_put_vars`/`nc_get_vars`; `nc_put_varm`/`nc_get_varm` are intentionally unimplemented.
- **Storage Features**: Chunking, fill values, deflate+shuffle, Fletcher32, endianness, quantization, and generic HDF5 filters (`nc_def_var_filter`, including plugin filters such as bzip2 and zstd).
- **Interoperability**: Open files written by nxCDF and upstream `NC_NETCDF4` files with dimension-scale fallback discovery.
- **New Atomic Types**:
  - Small floating-point: `NC_FLOAT16`, `NC_BFLOAT16`, `NC_FLOAT8_E4M3`, `NC_FLOAT8_E5M2`, `NC_FLOAT6_E2M3`, `NC_FLOAT6_E3M2`, `NC_FLOAT4_E2M1`.
  - Complex: `NC_COMPLEX`, `NC_DOUBLECOMPLEX`.
  - Bitfields: `NC_BITFIELD8`, `NC_BITFIELD16`, `NC_BITFIELD32`, `NC_BITFIELD64`.
  - References: `NC_STD_REF` (HDF5 `H5T_STD_REF`, `H5R_ref_t` tokens).

### 18.3 Selection and Compatibility

- Files are selected explicitly with `NC_NXCDF`; there is no magic-number dispatch because HDF5 files are owned by the built-in backend.
- Native nxCDF files use HDF5 Superblock v3.
- `NC_NETCDF4_MODEL` files use HDF5 Superblock v1 and remain readable by upstream netcdf-c linked against HDF5 1.10.x or later.
- `NC_CLASSIC_MODEL` files use HDF5 Superblock v3 and enforce the NetCDF-3 data model.
- New atomic types are forbidden in `NC_NETCDF4_MODEL` and `NC_CLASSIC_MODEL`.

### 18.4 Build Configuration

**CMake:**
```bash
cmake -B build -DNEP_ENABLE_NXCDF=ON
```

### 18.5 Dependencies

- Unmodified NetCDF-C >=4.10.1 with UDF plugin and `NC_Dispatch` support (`NC_UDF9`). Support covers released 4.10.1's 10-slot scheme and development revision `5baa62e6966d3e505b895574dafbd531a4aed360`'s 64-slot scheme, preserving existing feature and ownership contracts. Rebuild NEP, its Fortran module and applications when changing encodings; binaries are scheme-specific.
- HDF5 2.1.1 (required).

### 18.6 Public API Additions

- Format-selection flag: `NC_NXCDF`.
- Model flag: `NC_NETCDF4_MODEL`.
- New atomic `nc_type` constants: `NC_FLOAT16`, `NC_BFLOAT16`, `NC_FLOAT8_E4M3`, `NC_FLOAT8_E5M2`, `NC_FLOAT6_E2M3`, `NC_FLOAT6_E3M2`, `NC_FLOAT4_E2M1`, `NC_COMPLEX`, `NC_DOUBLECOMPLEX`, `NC_BITFIELD8`, `NC_BITFIELD16`, `NC_BITFIELD32`, `NC_BITFIELD64`, and `NC_STD_REF`.
- Reference functions: `nc_ref_object`, `nc_ref_region`, `nc_ref_attr` (plus `nc_ref_*_ext` external-file variants), `nc_deref_object`, `nc_deref_region`, `nc_deref_attr`, `nc_ref_open_target`, `nc_ref_get_type`, `nc_ref_get_file_name`, `nc_ref_get_obj_name`, and `nc_ref_free`; plus remote-reference functions `nc_ref_open_remote` and `nc_ref_resolve` (gated on `NEP_ENABLE_REMOTE_REFS`).
- bfloat16 I/O functions: `nc_get_var_bfloat16`, `nc_put_var_bfloat16`, `nc_get_var1_bfloat16`, `nc_put_var1_bfloat16`, `nc_get_vara_bfloat16`, `nc_put_vara_bfloat16`, `nc_get_vars_bfloat16`, `nc_put_vars_bfloat16`, and the `nc_bfloat16_t` memory type.
- float16 I/O functions: `nc_get_var_float16`, `nc_put_var_float16`, `nc_get_var1_float16`, `nc_put_var1_float16`, `nc_get_vara_float16`, `nc_put_vara_float16`, `nc_get_vars_float16`, `nc_put_vars_float16`, and the `nc_float16_t` memory type (`_Float16` where the compiler supports it, `NEP_HAVE_NATIVE_FLOAT16`).

### 18.7 Known Limitations

- `NC_NXCDF` remains an explicit selection; there is no magic-number dispatch for HDF5 files.
- `nc_put_varm`/`nc_get_varm` are not implemented.
- Typed calls on FP8/FP6/FP4 variables, and integer/text/string typed calls on any small float, return `NC_EBADTYPE` (`NC_ECHAR` for text).
- Conversion engines can produce different exceptional output values; `NC_ERANGE` reports completed conversion, not transactional rejection (#381).
- Object, region, and attribute references round-trip as opaque tokens; external-file targets resolve only through `nc_ref_open_target` (absolute, writable targets) and cannot be followed implicitly by `nc_deref_*`.
- Fortran bindings are limited to the `nep_nxcdf` module (initialization, constants, float16/bfloat16 I/O); general enhanced-type value wrappers are deferred.
- Tools (`nextcopy`, `nextdump`), memory-image files remain deferred. Native serial SWMR writers and readers are supported (`NC_SWMR_WRITE`/`nc_start_swmr_write`/`nc_swmr_flush`; `NC_SWMR_READ`/`nc_swmr_refresh`). With `NEP_ENABLE_NXCDF_PARALLEL`, `nc_create_par`/`nc_open_par` and `nc_var_par_access` support fixed-size parallel data I/O. Preferences start/reset independent, filters defined in parallel force collective mode, and reopened filtered variables need explicit collective selection before filtered writes (independent filtered reads are allowed, matching upstream's HDF5 rule). Collective calls include empty ranks; collective unlimited growth negotiates maximum extents, while independent growth returns `NC_ECANTEXTEND`. Dynamic/string/reference variable transfers return `NC_ENOTBUILT`; serial enhanced-type support is unchanged. Preserve rank-local completed-I/O `NC_ERANGE`, matching collective call order and existing build/packaging contracts. Four-rank correctness tests run in the Open MPI parallel CI job and the dedicated MPICH `ci-parallel-mpich` job; the `nxcdf_parallel` label includes the eight ported upstream `nc_test4` parallel tests in both native and `NC_NETCDF4_MODEL` modes, a bidirectional interchange test, and an external-plugin (zstd, bzip2 when installed) parallel test via `HDF5_PLUGIN_PATH`. A disk-bound four-rank collective benchmark (`examples/nxcdf/parallel_perf.c`, `NEP_ENABLE_BENCHMARKS`) ships committed reference artifacts.

---

## 19. PDB and mmCIF Format Support (v3.3.0, v3.4.0)

### 19.1 Overview

Two UDF handlers give read access to macromolecular structure files: the
legacy fixed-column Protein Data Bank format (UDF7, `NEP_ENABLE_PDB`,
default ON) and the modern PDBx/mmCIF format (UDF8,
`NEP_ENABLE_MMCIF`, default OFF). Both use built-in parsers — no external
library dependency.

### 19.2 Features

- **PDB**: RECORD-type parsing (ATOM/HETATM, HEADER, TITLE, SEQRES,
  REMARK) mapped to NetCDF dimensions, variables and attributes.
- **mmCIF**: CIF/STAR syntax loop and category/item mapping to NetCDF
  groups, variables and attributes.
- Read-only (`NC_NOWRITE`) access through `nc_open()` after
  initialization or `.ncrc` autoload.

---

## 18. Release History

- **v0.1.3** (Nov 2025): Architecture shift from HDF5 VOL to NetCDF UDF, Doxygen documentation
- **v1.0.0**: LZ4 and BZIP2 compression filters
- **v1.1.0**: Fortran wrappers for compression functions
- **v1.2.0**: Documentation improvements and GitHub Pages deployment
- **v1.3.0**: NASA CDF format support via UDF handler
- **v1.4.0**: Spack package manager support for NEP and CDF
- **v1.5.0** (Jan 2026): GeoTIFF read support via UDF handler
- **v1.7.0** (March 2026): GRIB2 read support via UDF handler
- **v1.9.0** (May 2026): Parallel I/O build system support and parallel test examples
- **v2.5.0** (July 2026): Complete Spack variant coverage for all optional format readers (GeoTIFF, GRIB2, CDF, FITS, PDS4, parallel, examples, benchmarks); all-variants CI integration testing; comprehensive README Spack installation section
- **v2.6.0** (July 2026): Further PDS4 reader testing and robustness — Maven NGIMS delimited-table support, `Group_Field_Binary` repeated fields up to depth-2 nesting, table field-name collision resolution, `Array_3D_Image` and generic `Array_*` dispatch, `scaling_factor`/`value_offset` attribute preservation; Spack package bumped to v2.5.0
- **v2.7.1** (July 2026): Documentation cleanup — per-format reference pages extracted from `docs/formats.md`, README PDS4 Tests section moved to `docs/pds4.md`, and design/prd/prfaq updated with New Horizons and v2.7.1 metadata
- **v2.8.0** (July 2026): Optional Python visualization examples for enabled NEP readers, producing validated grayscale PNG and metadata outputs
- **v3.0.0** (July 2026): DICOM reader via UDF6 with uncompressed single-frame, JPEG Baseline, and multi-frame pixel-data support
- **v3.3.0**: Legacy PDB reader via UDF7
- **v3.4.0**: PDBx/mmCIF reader via UDF8
- **v4.0.0** (Aug 2026): nxCDF optional NetCDF-4/HDF5 backend (UDF9) with full enhanced data model and new atomic types
- **v4.1.0**: nxCDF documentation suite and NEP logging; satellite-mission examples moved out of tree
- **v4.2.0**: LZ4/BZIP2 compression moved to nep-compress; first conda-forge package (PDB, mmCIF, FITS, PDS4 readers)
- **v4.3.0** (Nov 2026): nxCDF maturation — strings and full user-type nesting, 16-bit float typed I/O and conversion engine, `NC_STD_REF` references, generic HDF5 filters, provenance attributes, fill/cache/group-rename, `nep_nxcdf` Fortran module; CMake >= 3.19 with improved HDF5 detection; GeoTIFF in the conda package; CI code-coverage job

---

*Document Version: 4.3.0*
*Last Updated: November 2026*  
*Status: Reflects features through v4.3.0*
