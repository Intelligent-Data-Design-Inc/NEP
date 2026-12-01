# Antigravity Survey: Candidate Binary Formats for NEP UDFs

This document compiles a cross-domain survey of **28 candidate binary formats** across Earth/geophysics, biomedical/life sciences, physics/HPC engineering, and industry/AI-ML for future **NEP (NetCDF Expansion Pack)** User-Defined Format (UDF) readers and read/writers.

It excludes NEP's existing UDF0–UDF9 backends (GeoTIFF/BigTIFF, GRIB2, FITS, NASA CDF, PDS4, DICOM, Legacy PDB, PDBx/mmCIF, and nxCDF) as well as V4.4.0's planned VOTable, Parquet, and VOParquet formats.

---

## Cross-Cutting Architectural Notes

1. **UDF Slot Allocation (`UDF10`–`UDF63`)**: NEP already occupies `UDF0`–`UDF9` (`include/nep.h`), filling all 10 slots of NetCDF-C 4.10.1. New format handlers target the 64-slot scheme (`UDF10`–`UDF63`) in NetCDF-C `main` / 4.10.2+.
2. **Magic-Byte Auto-Detection vs. Explicit `NC_UDFx`**: NetCDF-C's `.ncrc` magic matching checks up to 8 bytes at offset 0 (`NC_MAX_MAGIC_NUMBER_LEN = 8`) and is text-parsed (sensitive to embedded NULs and `\r`/`\n` characters).
   - **Clean `.ncrc` auto-detection**: `"LASF"`, `"BUFR"`, `"AR2V00"`, `"ENVI"` (on `.hdr`), `"MS\x03"` (MiniSEED v3), `"fgb\x03fgb\x00"`, `"0       "` (EDF), `"ZISRAWFI"`, `"CRAM"`, `"root"`, `"TDSm"`, `"MDF     "`, `"@(#)ADF "`, `"# vtk Da"`, `"#ASDF "`, `"VDB "`, `"GGUF"`, `"ARROW1"`, `"RF64"`.
   - **Requires explicit `NC_UDFx` (or programmatic / offset-aware magic)**: Formats with non-zero magic offsets (NIfTI-1 at 344, MRC2014 at 208, SEG-Y 3200B EBCDIC), dynamic headers (Safetensors), XML prolog collisions with PDS4 (`<?xml` in imzML, VTK XML), HDF5 collisions (`\x89HDF` in HDF5-CGNS), gzip/ZIP collisions (`\x1f\x8b` in BCF/NIfTI-gz, `PK\x03\x04` in `.npz`), or CR/LF bytes in `.ncrc` (`\x89MCAP0\r\n`, PCAPNG).
3. **nxCDF Type Showcase**: Several high-impact candidates directly leverage nxCDF's extended types (`NC_FLOAT16`, `NC_BFLOAT16`, `NC_FLOAT8_E4M3`, `NC_FLOAT8_E5M2`, `NC_COMPLEX`, `NC_DOUBLECOMPLEX`, `NC_COMPOUND`, `NC_VLEN`, `NC_ENUM`, `NC_OPAQUE`, `NC_STRING`).

---

## Domain 1: Earth Science, Climate, Remote Sensing & Geophysics

### Overview & Community

| Format | Purpose | Community Size | Mode | Parser / License |
|---|---|---|---|---|
| **ASPRS LAS / LAZ / COPC** | Airborne/terrestrial LiDAR 3D point clouds and octrees | **Very large** — USGS 3DEP, OpenTopography, NEON, forestry, hydrology, GIS | **Reader** | Standalone C99 (LAS); `LASzip` / `laz-perf` (Apache-2.0) |
| **WMO BUFR** | Operational weather/ocean point, profile, and satellite observations | **Large (institutional)** — WMO global standard at NOAA/NCEP, ECMWF, Met Office, Argo | **Reader** | `ecCodes` (C, Apache-2.0) or `NCEPLIBS-bufr` (Apache-2.0) |
| **NEXRAD Level II** | Dual-pol Doppler weather radar sweep volumes (`REF`, `VEL`, `ZDR`) | **Large (regional/research)** — multi-petabyte NOAA NCEI / AWS open archive | **Reader** | Standalone C99 + `libbz2` (~900–1200 LOC) |
| **FlatGeobuf** | Spatially indexed single-file vector GIS geometries | **Medium–Large (growing)** — OGC standard in GDAL, QGIS, PostGIS, GeoPandas | **R/W** | `flatcc` (C99, Apache-2.0) |
| **ENVI Standard Raster** | Hyperspectral imaging cubes and complex SAR rasters | **Medium–Large** — NASA EMIT/AVIRIS-NG, EnMAP, PRISMA, NEON AOP | **Reader** | Standalone C99 (~400–600 LOC, 0 deps) |
| **MiniSEED v2 / v3** | Steim-compressed continuous seismic and acoustic waveforms | **Large (domain-wide)** — global FDSN/EarthScope/IRIS & USGS waveform standard | **Reader** | `libmseed` (C99, Apache-2.0, 0 deps) |
| **SEG-Y rev 0/1/2** | 2D/3D/4D reflection seismic traces and subsurface surveys | **Very large** — energy/CCS, marine geophysics, IODP, USGS | **Reader** | Standalone C99 (~500 LOC, 0 deps) or `segyio` (LGPL-3.0) |

### Technical Mapping & UDF Detection

| Format | Extensions & Magic (Offset 0) | NetCDF / CF Data Model Mapping |
|---|---|---|
| **ASPRS LAS / LAZ / COPC** | `.las`, `.laz`, `.copc.laz` · `"LASF"` (clean) | CF DSG `point` dim; `x/y/z`, `intensity`, `classification` (`NC_ENUM`), `gps_time`, RGB/NIR; CF-1.8 `crs` (GeoTIFF reuse); `/vlr` & `/copc` groups |
| **WMO BUFR** | `.bufr`, `.bfr` · `"BUFR"` (clean; GTS prefix caveat) | `/message_N` groups; CF DSG (`point`/`profile`/`trajectory`); `NC_VLEN` replications; Table B vars + `NC_ENUM` |
| **NEXRAD Level II** | `.ar2v`, raw NCEI · `"AR2V00"` / `"ARCHIVE2."` (clean) | CfRadial `/sweep_N` groups (`time`, `range`, `DBZH`, `VRADH`, `WRADH`, `ZDR`, `RHOHV`, `PHIDP`) |
| **FlatGeobuf** | `.fgb` · `"fgb\x03fgb\x00"` (8B, clean) | CF-1.8 Simple Geometries (`feature`, `node`, `part`, `x/y/z/m`, `crs`) or `NC_VLEN` of `(x, y)` `NC_COMPOUND` |
| **ENVI Standard Raster** | `.hdr` + `.bsq`/`.bil`/`.bip` · `"ENVI"` on `.hdr` | `(band, y, x)` `data`; `wavelength(band)`, `fwhm(band)`, `bbl(band)`; nxCDF `NC_COMPLEX`/`NC_DOUBLECOMPLEX` for SAR; `crs` |
| **MiniSEED v2 / v3** | `.mseed`, `.ms` · v3: `"MS\x03"` (clean); v2: `NC_UDFx` | CF DSG `timeSeries`; groups per SEED source ID; `time`, `amplitude` (Steim-1/2 unpacked to `NC_INT`/`NC_FLOAT`/`NC_DOUBLE`) |
| **SEG-Y rev 0/1/2** | `.sgy`, `.segy` · `NC_UDFx` (3200B EBCDIC header) | `(trace, sample)` or `(inline, crossline, sample)`; IBM-360/IEEE decoded to `NC_FLOAT`; trace header `NC_COMPOUND` |

---

## Domain 2: Biomedical, Neuroimaging, Microscopy & Genomics

### Overview & Community

| Format | Purpose | Community Size | Mode | Parser / License |
|---|---|---|---|---|
| **MRC2014 / CCP4 Map** | 3D cryo-EM/cryo-ET density maps and particle stacks | **Large (structural bio)** — universal EMDB/EMPIAR cryo-EM format | **R/W** | Standalone C (~150–200 LOC, 0 deps) |
| **EDF / EDF+ / BDF / BDF+** | Multi-channel clinical EEG, ECG, sleep, and BCI time series | **Very large (clinical/neuro)** — global hospital, sleep-lab, and neurophysiology standard | **Reader** | `edflib` (2-file C, BSD-3-Clause, 0 deps) |
| **NIfTI-1 / NIfTI-2** | 3D/4D/5D MRI, fMRI, dMRI, and PET volumes with affines | **Large (neuroimaging)** — core BIDS, UK Biobank, and ABCD standard | **Reader** | `nifti_clib` (Public Domain C) |
| **Zeiss CZI** | 5D/6D tiled and pyramidal fluorescence/spatial-omics microscopy | **Large (microscopy/pharma)** — major confocal & light-sheet imaging container | **Reader** | `libCZI` (C++11, LGPL-3.0) |
| **BCF & CRAM** | Compact binary genomic variant calls and aligned reads | **Very large (genomics)** — biobanks (gnomAD, UK Biobank, All of Us) & sequencing | **Reader** | `htslib` (C, MIT/BSD) |
| **POD5** | Raw Oxford Nanopore electrical current traces & metadata | **Medium–Large (growing)** — official Nanopore replacement for FAST5 | **Reader** | `lib_pod5` (C++, MPL-2.0; Arrow/FlatBuffers) |
| **imzML** | Mass spectrometry imaging (MALDI/DESI) tissue cubes | **Medium (specialized)** — spatial metabolomics, proteomics, pharma imaging | **Reader** | Standalone C (`libxml2`/`expat` + `.ibd` I/O) |
| **FCS 3.0–3.2** *(honorable mention)* | Single-cell flow and CyTOF mass cytometry event matrices | **Large (immunology/biotech)** — standard across clinical & academic cytometry cores | **Reader** | Standalone C (~300 LOC, 0 deps) |

### Technical Mapping & UDF Detection

| Format | Extensions & Magic (Offset 0) | NetCDF / CF Data Model Mapping |
|---|---|---|
| **MRC2014 / CCP4 Map** | `.mrc`, `.mrcs`, `.map`, `.rec` · `"MAP "` at 208 (`NC_UDFx`) | `(nz, ny, nx)` / stack dims; `MODE` 12 → `NC_FLOAT16`, 3/4 → nxCDF complex, 0/1/2/6 → byte/short/float/ushort |
| **EDF / EDF+ / BDF / BDF+** | `.edf`, `.bdf` · `"0       "` / `\xffBIOSEMI` (clean) | `/signals/<ch>` groups (per-channel rates) + `/annotations` EDF+ TALs; 16/24-bit unpacked with scale attrs |
| **NIfTI-1 / NIfTI-2** | `.nii`, `.nii.gz`, `.hdr`/`.img` · offset 344 / 4 / gzip (`NC_UDFx`) | Up to 7D `(x, y, z, t, ...)`; numeric + nxCDF complex; `pixdim`, `qform`/`sform` 4x4 affine attrs |
| **Zeiss CZI** | `.czi` · `"ZISRAWFI"` (8B ASCII prefix, clean) | `/scene_N` groups; `(time, channel, z, y, x)` per pyramid level; XML microscopy metadata attrs |
| **BCF & CRAM** | `.bcf`, `.cram` · CRAM: `"CRAM"` (clean); BCF: BGZF (`NC_UDFx`) | BCF: `(variant, sample, ploidy)` `GT`/`DP`/`GQ` tensors; CRAM: `/alignments` columnar/vlen vars |
| **POD5** | `.pod5` · `\x8bPOD\r\n\x1a\n` (CR/LF `.ncrc` caveat) | `/reads`, `/signal` (`NC_VLEN` of `NC_SHORT` raw picoamps), `/run_info` |
| **imzML** | `.imzML` + `.ibd` · `<?xml` (PDS4 conflict) / 16B UUID | Continuous: `(z, y, x, mz)`; Processed: `NC_VLEN` `mz_arrays`/`intensity_arrays` per pixel |
| **FCS 3.0–3.2** | `.fcs` · `"FCS3.0"` / `"FCS3.1"` (clean) | `(event, channel)` matrix + `TEXT` segment metadata as attributes |

---

## Domain 3: Physics, HPC Simulation, CAD/CAE & Instrumentation

### Overview & Community

| Format | Purpose | Community Size | Mode | Parser / License |
|---|---|---|---|---|
| **NI TDMS** | High-speed LabVIEW/DAQ streams and test-bench waveforms | **Very large (labs & industry)** — national labs, accelerators, materials, aerospace test | **R/W** | Standalone C (~500–800 LOC, 0 deps) |
| **CERN ROOT (`RNTuple` / `TTree`)** | Columnar collision-event trees, jagged vectors, and histograms | **Large (exabyte-scale)** — mandatory across CERN LHC, Fermilab, nuclear physics | **Reader** | Standalone C/C++ for `RNTuple` + POD `TTree` (`xxhash`/`zstd`/`zlib`) |
| **ASAM MDF4** | Multi-rate EV/powertrain, ADAS, CAN/Ethernet, and flight-test logs | **Very large (industrial)** — global ISO/ASAM automotive, motorsport, aerospace standard | **Reader** | `ihedvall/mdflib` (C++17, MIT + `zlib`/`expat`) |
| **CGNS** | Structured, unstructured, and hybrid CFD meshes & solutions | **Large (aerospace/CAE)** — AIAA/ISO standard in NASA, ANSYS, SU2, turbomachinery | **Reader** | `libcgns` (C, zlib/libpng license) |
| **ASDF** | Schema-validated YAML metadata paired with raw N-D binary arrays | **Medium (growing)** — JWST pipelines, photon/neutron beamlines, materials science | **Reader** | `asdf-format/libasdf` (C, BSD-3-Clause + `libfyaml`) |
| **OpenVDB / NanoVDB** | Sparse hierarchical `8^3` 3D voxel grids for physics & CAD | **Medium–Large** — sparse Eulerian physics, additive manufacturing, robotics, VFX | **Reader** | Standalone C/C++ + `zlib`/`blosc`, or `CNanoVDB.h` (C99, Apache-2.0) |
| **VTK Legacy Binary & XML** | Structured/unstructured FEA, CFD, and materials mesh visualization | **Very large (HPC/CAE)** — lingua franca of ParaView, OpenFOAM, FEniCS, deal.II | **Reader** | Standalone C (`libxml2`/`expat` + `zlib`/`lz4`) |

### Technical Mapping & UDF Detection

| Format | Extensions & Magic (Offset 0) | NetCDF / CF Data Model Mapping |
|---|---|---|
| **NI TDMS** | `.tdms` · `"TDSm"` (4B ASCII, clean) | 1:1 Root attrs + Group hierarchy + 1D Channel vars (`wf_increment`, `unit_string`, `sample` dim) |
| **CERN ROOT** | `.root` · `"root"` (4B ASCII, clean) | `TDirectory` → groups; `entry` dim, jagged `NC_VLEN`, `NC_COMPOUND`, `Float16_t` → `NC_FLOAT16`, histograms |
| **ASAM MDF4** | `.mf4`, `.mdf` · `"MDF     "` (8B ASCII, clean) | `DG`/`CG` → groups (`record` dim); 16-bit floats → `NC_FLOAT16`, VLSD → `NC_VLEN`/`NC_STRING`, CAN → `NC_OPAQUE` |
| **CGNS** | `.cgns` · ADF: `"@(#)ADF "` (clean); HDF5: `NC_UDFx` | `/Base/Zone` groups; structured `(i,j,k)` & unstructured `node`/`element`/`NC_VLEN` connectivity + solutions |
| **ASDF** | `.asdf` · `"#ASDF "` (6B ASCII, clean) | YAML hierarchy → groups; `core/ndarray` → N-D vars incl. `NC_FLOAT16`, `NC_COMPLEX`/`NC_DOUBLECOMPLEX`, `NC_COMPOUND` |
| **OpenVDB / NanoVDB** | `.vdb`, `.nvdb` · `"VDB "` (clean) | Per-grid groups; dense bbox hyperslab view or `8x8x8` active-leaf tile view; `half` → `NC_FLOAT16` |
| **VTK Legacy & XML** | `.vtk`, `.vti`, `.vtu`, `.vtp`, `.vtr`, `.vts` · `"# vtk Da"` / `<?xml` | `.vti`/`.vtr`/`.vts` → `(nz, ny, nx)` structured grids; `.vtu`/`.vtp` → `Points`, `connectivity`, `PointData`/`CellData` |

---

## Domain 4: Industry, AI/ML Tensors, Robotics & Telemetry

### Overview & Community

| Format | Purpose | Community Size | Mode | Parser / License |
|---|---|---|---|---|
| **GGUF** | Self-contained quantized/mixed-precision LLM weights & metadata | **Very large (millions)** — `llama.cpp`, Ollama, GGML, edge/local AI inference | **Reader** | Standalone C (~400 LOC) or `gguflib` (MIT) |
| **Apache Arrow IPC / Feather v2** | Zero-copy columnar interchange tables with nested types & bitmasks | **Massive (cross-industry)** — Polars, DuckDB, PyArrow, Spark, Ray, HF Datasets | **R/W** | `apache/arrow-nanoarrow` (pure C + `flatccrt`, Apache-2.0) |
| **Safetensors** | Safe, zero-copy neural-network weight checkpoints (replaces `pickle`) | **Massive (millions)** — default on Hugging Face, PyTorch, JAX, vLLM, diffusers | **R/W** | Standalone C (~300 LOC) + `yyjson`/`cJSON` (MIT) |
| **NumPy `.npy` / `.npz`** | Single or archived multi-dimensional numerical arrays | **Massive (multi-million)** — universal across SciPy, NumPy, PyTorch/JAX, academia | **R/W** (`.npy`) | Standalone C (~250 LOC) + `miniz` (MIT) for `.npz` |
| **ROS 2 MCAP** | Time-indexed multi-modal robotics logs (LiDAR, IMU, CAN, cameras) | **Large (robotics/AV)** — default bag format for ROS 2, Foxglove, drones, AVs | **Reader** | `foxglove/mcap` (header-only C++, Apache-2.0) + `zstd`/`lz4` |
| **WAV / BWF / RF64** | Uncompressed PCM/float waveforms, large (over 4 GB) RF I/Q, and sonar | **Massive (cross-industry)** — SDR/RF engineering, bioacoustics, vibration, audio | **R/W** | Standalone C (~250 LOC, 0 deps) |
| **PCAPNG / PCAP** | Nanosecond-timestamped network, Ethernet LiDAR/radar, & DAQ packets | **Massive (networking/DAQ)** — Wireshark/tcpdump, automotive Ethernet, sensor DAQs | **Reader** | Standalone C (~350 LOC, 0 deps) or `libpcap` (BSD-3-Clause) |

### Technical Mapping & UDF Detection

| Format | Extensions & Magic (Offset 0) | NetCDF / nxCDF Data Model Mapping |
|---|---|---|
| **GGUF** | `.gguf` · `"GGUF"` (4B ASCII, clean) | KV metadata → global attrs; tensors (reversed `ne[]`) → `NC_FLOAT16`, `NC_BFLOAT16`, `NC_FLOAT8_E4M3`, `NC_OPAQUE`/`NC_COMPOUND` quant blocks |
| **Apache Arrow IPC / Feather v2** | `.arrow`, `.feather`, `.ipc` · `"ARROW1"` (6B prefix, clean) | `row` dim; `HalfFloat` → `NC_FLOAT16`, `Utf8` → `NC_STRING`, `List` → `NC_VLEN`, `Struct` → `NC_COMPOUND`, `Dictionary` → `NC_ENUM` |
| **Safetensors** | `.safetensors` · `NC_UDFx` (dynamic `uint64` length at byte 0) | Tensors → vars/groups (`F16`→`NC_FLOAT16`, `BF16`→`NC_BFLOAT16`, `F8_E4M3`/`F8_E5M2`); `__metadata__` → global attrs |
| **NumPy `.npy` / `.npz`** | `.npy` (`\x93NUMPY` high-bit caveat); `.npz` (ZIP → `NC_UDFx`) | Single or multi-var arrays (`NC_FLOAT16`, `NC_COMPLEX`, `NC_COMPOUND`, Fortran-order stride handling) |
| **ROS 2 MCAP** | `.mcap` · `\x89MCAP0\r\n` (CR/LF `.ncrc` caveat) | Group per topic; `message` dim with `log_time`/`publish_time` (`NC_UINT64`), `payload` (`NC_VLEN` of `NC_UBYTE`) |
| **WAV / BWF / RF64** | `.rf64`, `.wav`, `.bwf` · `"RF64"` clean (`"RIFF"` collides) | `(sample, channel)` or `NC_COMPLEX` for 2-ch I/Q streams; `sample_rate_hz`, BWF `bext` provenance attrs |
| **PCAPNG / PCAP** | `.pcapng`, `.pcap` · `0x0A0D0D0A` / `0xA1B2C3D4` (programmatic/`NC_UDFx`) | Groups per interface; `packet` dim with `timestamp_ns` (`NC_UINT64`), `captured_len`, `payload` (`NC_VLEN` of `NC_UBYTE`) |

---

## Notable Exclusions (Why Omitted)

- **Exodus II** (`.exo`, `.e`): Already built directly on NetCDF-3/NetCDF-4.
- **OME-TIFF**: Uses standard TIFF/BigTIFF (`II*`/`II+`), directly colliding with NEP's GeoTIFF UDF0/UDF1 slots.
- **ADIOS2 BP4/BP5** (`.bp`) and **OME-Zarr**: Directory-backed stores rather than single files.
- **ODIM\_H5, FAST5, ICESat-2, LLNL Silo (modern)**: HDF5-based containers whose `\x89HDF` magic already routes to NetCDF-4/nxCDF.

---

## Suggested Prioritization

1. **Immediate High-ROI / Zero-or-Minimal-Dep Batch**
   - **GGUF** + **Arrow IPC (`nanoarrow`)** + **Safetensors**: Showcases nxCDF's `NC_FLOAT16`/`NC_BFLOAT16`/`NC_FLOAT8_*`, `NC_VLEN`, and `NC_COMPOUND` types for the AI/ML & data-engineering ecosystem.
   - **NI TDMS** (R/W), **MRC2014** (`NC_FLOAT16`), and **EDF/EDF+** (`edflib`): Tiny, dependency-free (or 2-file BSD) C implementations with immediate lab, cryo-EM, and clinical value.
2. **High-Impact Earth & Atmospheric Batch**
   - **ASPRS LAS/LAZ** + **WMO BUFR** (`ecCodes`) + **NEXRAD Level II**: Directly complements NEP's existing GeoTIFF and GRIB2 readers.
