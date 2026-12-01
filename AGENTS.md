# NEP Project Instructions

## Writing Conventions

Capitalize `nxCDF` as `NxCDF` at the start of a sentence (same convention as `netCDF`/`NetCDF`). Applies everywhere in the codebase: docs, comments, strings. Mid-sentence and code identifiers stay `nxCDF`/`NC_NXCDF`.

The C library is always `netcdf-c` — never `NetCDF-C` or `netCDF-C`. At the start of a sentence, write `The netcdf-c library ...` so the sentence can still begin with a capital letter. (`NetCDF-4` the format is unaffected.)

## Build Directory Convention

Always use the directory name `build` for local builds. If a `build` directory already exists, delete it before creating a new one. This keeps the workspace clean and ensures the existing `.gitignore` rules hide build artifacts.

## Local Verification

The development netcdf-c installation needs `PKG_CONFIG_PATH=/usr/local/netcdf-c/lib/pkgconfig` when CMake regenerates the existing build. For a fresh serial configure also set `HDF5_ROOT=/usr/local/hdf5-2.1.1`; otherwise CMake can find the MPI HDF5 in `/home/ed/local/hdf5-2.1.1_mpi` and nxCDF examples fail on `mpi.h`. With Fortran enabled, add a NetCDF-Fortran >=4.6.2 pkg-config directory built on the same stack, or pass `-DNEP_ENABLE_FORTRAN=OFF`. Run `cmake --build build --parallel 8`, `ctest --test-dir build --output-on-failure` and `cmake --build build --target docs` (zero warnings). Focused nxCDF controls use `ctest --test-dir build -L nxcdf_controls --output-on-failure`; all these tests also run in the existing normal/sanitizer CI full suites. Ed explicitly permits deleting `/fast/ed/NEP/build` whenever needed; it is always temporary. Ask before deleting any other existing build tree.

For MPI CI parity, configure a fresh build with `-DCMAKE_C_FLAGS="-Wall -Werror"` (and `-DCMAKE_Fortran_FLAGS="-Wall -Werror"` when Fortran is enabled). The parallel workflow treats unused declarations as build failures; a default local build does not catch them.

Focused SWMR writer verification uses `ctest --test-dir build -L nxcdf_swmr --output-on-failure --no-tests=error`. Its raw-HDF5 reader helper is a separate executable launched by the writer test; build both targets (or the full build) before running it. These tests run in existing normal/sanitizer full suites, including serial sessions with a parallel-built HDF5 library.

Focused dependency-compatibility verification uses `ctest --test-dir build -L nxcdf_compat --output-on-failure --no-tests=error`. Both unmodified NetCDF-C 4.10.1 (10 slots) and pinned development revision `5baa62e6966d3e505b895574dafbd531a4aed360` (64 slots) are supported; always configure a fresh `build` when switching schemes. The installed serial release uses `PKG_CONFIG_PATH=/usr/local/netcdf-c-4.10.1/lib/pkgconfig` together with `HDF5_ROOT=/usr/local/hdf5-2.1.1` and both matching library directories in `LD_LIBRARY_PATH`. Fortran needs its own pkg-config directory and must be built against the same C/HDF5 stack. Normal/sanitizer CI tests both schemes; both MPI CI jobs use released 4.10.1.

## Local MPI Dependencies

Parallel HDF5 2.1.1 is installed in `/home/ed/local/hdf5-2.1.1_mpi`; NetCDF-C main is installed in `/home/ed/local/netcdf-c_mpi`. Both use `/usr/bin/mpicc` (Open MPI). Select these together with `HDF5_DIR=/home/ed/local/hdf5-2.1.1_mpi/cmake` and `PKG_CONFIG_PATH=/home/ed/local/netcdf-c_mpi/lib/pkgconfig`. For isolated upstream dependency tests, use `NCRCENV_RC=/dev/null` to avoid stale user UDF autoload entries and `OMPI_MCA_rmaps_base_oversubscribe=1` for tests requesting 16 ranks on this machine.

For nxCDF MPI verification, configure with `-DNEP_ENABLE_NXCDF=ON -DNEP_ENABLE_NXCDF_PARALLEL=ON -DNEP_ENABLE_PARALLEL_TESTS=ON -DCMAKE_C_COMPILER=/usr/bin/mpicc`. Export the MPI `PKG_CONFIG_PATH` above during configuration and rebuilds and include both MPI dependency `lib` directories in `LD_LIBRARY_PATH`. Run `ctest --test-dir build -L nxcdf_parallel --output-on-failure`; `OMPI_MCA_rmaps_base_oversubscribe=1` also makes the four-rank tests independent of available slots. The tests use 180-second CTest timeouts.

## MPICH Coverage

`.github/workflows/ci-parallel-mpich.yml` runs the `nxcdf_parallel` label against a separate MPICH stack (MPICH + parallel HDF5 2.1.1 + unmodified NetCDF-C 4.10.1), cached under `hdf5-mpich-install`/`netcdf-c-mpich-install` prefixes so it never mixes with the Open MPI stack. A local MPICH verification needs the same three-piece stack built with `mpicc.mpich` — `/home/ed/local/netcdf-c_mpich` is a NetCDF-C 4.8.2-development install with the old 10-slot UDF scheme and cannot host nxCDF. Configure as for Open MPI but with `-DCMAKE_C_COMPILER=mpicc.mpich` (add to `PATH` via `/usr/bin`) and the MPICH-stack `PKG_CONFIG_PATH`/`LD_LIBRARY_PATH`; no oversubscribe variable is needed.

## Conda

- The conda recipe lives in `conda/recipe/` and mirrors
  `conda-forge/nep-feedstock`, which publishes the package. Recipe
  changes go to the feedstock first and are mirrored back (except the
  `source:` block and version). `docs/conda-plan.md` describes upkeep.

## Releasing

1. Set `version.txt` and write `docs/releases/vX.Y.Z.md`.
2. Tag and publish the GitHub release.
3. Deploy the docs with `gh workflow run deploy-docs.yml --ref main --repo Intelligent-Data-Design-Inc/NEP`; the `github-pages` environment only allows `main`, so the workflow has no release trigger.
4. Add the Spack `version()` with its sha256 (confirm with `spack checksum`), move `url` to the new tarball, and update the upstream PR per `docs/spack.md` "Updating the upstream PR".
5. Make conda recipe changes on the autotick bot's version-bump PR in `conda-forge/nep-feedstock`, then mirror them to `conda/recipe/`.
6. Set the next `.dev0` `context.version` in `conda/recipe/recipe.yaml`.
