# The NetCDF Expansion Pack (NEP) - Extending the Capabilities of NetCDF

Edward Hartnett, Intelligent Data Design, Inc.
2026-12-01

# Abstract

The NetCDF Expansion Pack (NEP) extends the netCDF scientific-data library with read-only User Defined Format (UDF) handlers for common scientific binary formats, and nxCDF, an interoperable, drop-in replacement for NetCDF-4, with additional features. NEP registers UDF dispatch tables through the NC_Dispatch extension layer in the netCDF C library, mapping GeoTIFF, GRIB2, FITS, NASA CDF, NASA/ESA PDS4, DICOM, PDB, and PDBx/mmCIF files into the netCDF in-memory model. Existing netCDF applications can open these files with `nc_open()` and read them with `nc_get_vara()` without modification: netcdf-c selects the dispatch table from the file's magic number, or the application can select it directly with a mode flag passed to `nc_open()`/`nc_create()`, as with nxCDF, which has no magic number of its own. Native metadata are translated to netCDF attributes, preferably following the CF convention. The same dispatch layer carries nxCDF, which coexists with the built-in NetCDF-4 implementation while adding half-precision and sub-byte floats, complex numbers, HDF5 object/region/attribute references (including references into external files), remote-data references to OPeNDAP and NCZarr datasets, SWMR streaming, correct coordinate dimension and variable renames, and MPI-IO parallel access. A compatibility mode produces files readable by unmodified NetCDF. NEP builds with CMake, installs through Spack or Conda, and is released as open source.

# Introduction

The netCDF C library (netcdf-c) has become the basis for many scientific and operational workflows. The netcdf-c library is maintained at NSF Unidata/UCAR and is free and open source.

The netCDF C library can read and write several different binary formats, including CDF-1, CDF2, and CDF-5 (all based on the original netCDF binary format), HDF5, etc. Internally, the netCDF library uses a dispatch layer to allow the same netCDF API to work with various binary backend files. 

This capability can be expanded by the user with User Defined Formats (UDF). By providing the functions which meet the needs of the netCDF API, users can cause netCDF to read/write any binary format, as long as it can be mapped to the netCDF data model.

The NetCDF Expansion Pack (NEP) uses the UDF feature to expand the capabilities of the netCDF C library by adding:
* format readers for GeoTIFF, GRIB2, FITS, NASA CDF, NASA/ESA PDS4, DICOM, PDB, and PDBx/mmCIF files.
* nxCDF, a clean-room rewrite of NetCDF-4/HDF5 backend, with additional numeric types, HDF5 references, remote-data references, SWMR streaming, and MPI-IO parallel access.

The NEP is free and open source, maintained by the author at Intelligent Data Design, Inc.

The current version of the NetCDF Expansion Pack is 4.3.0 (December, 2026). It requires the most recently released netcdf-c (4.10.1) and, for nxCDF, HDF5 2.1.1 or newer. The LZ4/BZIP2 compression filters formerly distributed with NEP moved to [nep-compress](https://github.com/captainkirk99/nep-compress) in v4.2.0.

The NEP uses CMake as its only build system, and provides Spack and Conda builds for user convenience. Complete and up-to-date instructions for building from source can be found in the README.

# Reading Other Formats with Existing NetCDF Applications

The netcdf-c library supports several binary formats:
* CDF1/2/5 (a.k.a. classic formats)
* HDF5 (a.k.a. NetCDF-4)
* Zarr (a.k.a. ncZarr)
* OPeNDAP DAP2/4
* HDF4 (optionally)

All of these binary formats are read and written with the same simple C API (with Fortran wrappers). This is accomplished with a C struct holding pointers to functions - each binary format gets its own set of function pointers for each critical netCDF function. This is known as the dispatch layer in NetCDF documentation.

The dispatch layer is exposed to users with the nc_def_user_format() function, which can be used to add a new binary format to those already known to netCDF.

The NetCDF Expansion Pack uses this feature to provide netCDF readers for several additional common formats. With these readers, files of the specified format appear to be netCDF files, to all netCDF codes and applications. (No code changes, not even relinking required).

In all cases the native metadata is converted to netCDF attributes, preferably attributes compliant with the CF convention.

## Using the netcdf-c Dispatch Layer

The dispatch layer is built around an `NC_Dispatch` structure that holds one function pointer for each netCDF API entry point. When `nc_open()` reads a file, netcdf-c selects the dispatch table in one of two ways: by comparing the file's leading bytes against the magic numbers registered for each UDF slot, or by honoring a format mode flag the application passes to `nc_open()` or `nc_create()`. The mode-flag path is what makes nxCDF usable — NxCDF files carry the HDF5 magic number, which belongs to the built-in NetCDF-4 backend, so applications select the backend explicitly with `NC_NXCDF`. The chosen dispatch table is then used for all subsequent calls. Functions that are meaningful for the format are implemented—open, close, variable inquiry, `nc_get_vara`, attribute inquiry, and dimension inquiry—while operations that do not make sense are replaced by stub functions such as `NC_RO_def_var` or `NC_RO_put_att`, which return an error because NEP's handlers are read-only.

![netcdf-c library architecture showing the dispatch layer, the nxCDF NetCDF-4/HDF5 backend, and NEP UDF handlers for GeoTIFF/GRIB2/FITS/CDF/PDS4](images/netcdf_c_library_architecture_expanded.png)

**Figure 1.** Architecture of the netcdf-c library with NEP extensions. The `NC_Dispatch` layer routes API calls to the native netCDF-4/HDF5 backend, to NEP's nxCDF backend (UDF slot 9), or to NEP read-only UDF handlers for GeoTIFF, GRIB2, FITS, NASA CDF, and PDS4.

Dispatch layers can be read/write, or read-only. Dummy functions like NC_RO_create() are provided by the library to be used in these cases, these functions will simply return an error.

A NEP handler registers itself by filling an `NC_Dispatch` table and calling `nc_def_user_format()`. For example, the NASA CDF handler contains:

```c
#include "nep.h"
#include "cdfdispatch.h"

static const NC_Dispatch CDF_dispatcher = {
    NC_FORMATX_NC_CDF,
    NC_DISPATCH_VERSION,
    NC_RO_create,      /* read-only: no create */
    NC_CDF_open,
    NC_RO_redef,       /* read-only */
    ...
    NC_CDF_get_vara,
    NC_RO_put_vara,    /* read-only */
    ...
};
```

This dispatch layer causes NC_RO_create() to be called when the user attempts to create a file in NASA CDF format. This will fail, as the CDF format reader is read-only. A call to nc_open() on a CDF file will call NC_CDF_open(), which uses the NASA CDF library to open the file, and then sets up internal netCDF metadata for the file, allowing other netCDF functions to work. The combination of internal metadata and custom functions such as NC_CDF_open allow the netcdf-c library to read CDF files as if they were netCDF.

The dispatch layer has to be initialized before attempting to open a CDF file. This can be done explicitly with a call to nc_def_user_format(), or it can be done with the .ncrc file.

```c
int NC_CDF_initialize(void) {
    return nc_def_user_format(NEP_UDF_CDF, &CDF_dispatcher, NEP_MAGIC_CDF);
}
```

Once `NC_CDF_initialize()` (or the equivalent `.ncrc` autoload entry) has run, any later `nc_open()` call on a CDF file routes through this dispatch table instead of the native netCDF-4 reader.

## Initialization File .ncrc

The netcdf-c library supports a run-time configuration file named `.ncrc` that can set defaults and register User Defined Format (UDF) handlers automatically. When `nc_open()` encounters a file whose magic number matches a UDF entry, netcdf-c loads the specified shared library and calls the registered initializer, then dispatches the file to that handler. Handlers selected by a mode flag rather than by magic number — such as nxCDF — are loaded the same way when their library and initializer are registered.

The `.ncrc` file is searched for in the user's home directory (`~/.ncrc`) or in the directory pointed to by the `NETCDF_RC` environment variable. `NETCDF_RC` must be set to a directory containing the `.ncrc` file, not to the file itself. NEP's CMake build generates a `.ncrc` in the build tree with the library paths needed for each enabled UDF handler.

Each UDF handler is registered in `.ncrc` with three entries per slot: `NETCDF.UDFx.MAGIC`, `NETCDF.UDFx.LIBRARY`, and `NETCDF.UDFx.INIT`, where `x` is the UDF slot number and `INIT` names the handler's initialize function (for example, `NC_GRIB2_initialize`). 

If an initialization file is not used, the same initialize functions can be called explicitly before `nc_open()`.

For example, a `/home/ed/.ncrc` file that enables all NEP UDF handlers would contain:

```ini
NETCDF.UDF0.LIBRARY=/usr/local/lib/libncgeotiff.so
NETCDF.UDF0.INIT=NC_GEOTIFF_initialize
NETCDF.UDF0.MAGIC=II+

NETCDF.UDF1.LIBRARY=/usr/local/lib/libncgeotiff.so
NETCDF.UDF1.INIT=NC_GEOTIFF_initialize
NETCDF.UDF1.MAGIC=II*

NETCDF.UDF2.LIBRARY=/usr/local/lib/libncgrib2.so
NETCDF.UDF2.INIT=NC_GRIB2_initialize
NETCDF.UDF2.MAGIC=GRIB

NETCDF.UDF3.LIBRARY=/usr/local/lib/libncfits.so
NETCDF.UDF3.INIT=NC_FITS_initialize
NETCDF.UDF3.MAGIC=SIMPLE

NETCDF.UDF4.LIBRARY=/usr/local/lib/libnccdf.so
NETCDF.UDF4.INIT=NC_CDF_initialize
NETCDF.UDF4.MAGIC=\xCD\xF3\x00\x01

NETCDF.UDF5.LIBRARY=/usr/local/lib/libncpds4.so
NETCDF.UDF5.INIT=NC_PDS4_initialize
NETCDF.UDF5.MAGIC=<?xml
```

With this file in place and `NETCDF_RC=/home/ed` exported, `nc_open()` will autoload the appropriate handler based on the file's leading magic bytes. The NxCDF backend occupies UDF slot 9; its `.ncrc` entry loads the library and calls `NC_NXCDF_initialize()`, but because the HDF5 magic number belongs to the built-in backend, nxCDF is always selected explicitly with `NC_NXCDF` rather than by autoload.

## GRIB2

GRIB2 is the WMO standard for gridded data. It is a complex format which consists of coded messages, each with its own decoding, identified by a myriad of integer codes. Tables of codes are required to be maintained with quarterly releases from the WMO. The situation may be confused by the use of local or temporary codes, undocumented at the WMO level but required to understand the data.

To read GRIB2 files the NEP uses the g2c library from NOAA. The g2c library is a C library used by NOAA to code and decode GRIB2 messages.

Each GRIB2 product maps to a separate `NC_FLOAT` netCDF variable. All variables in a file share the same `y` and `x` dimensions, whose sizes are taken from the first product. Variable names come from the GRIB2 parameter abbreviation, with duplicates disambiguated by `_2`, `_3`, and so on.

Variable attributes record the GRIB2 discipline, category, and parameter number, and a `_FillValue` marks missing grid points. Global attributes identify the file as GRIB2 edition 2. Data are read by expanding each GRIB2 message into a full grid; bitmap-masked points are replaced with `_FillValue`, and `start`/`count` slices select the requested region.

For example, `ncdump -hs` for `gdaswave.t00z.wcoast.0p16.f000.grib2` produces:

```
netcdf gdaswave.t00z.wcoast.0p16.f000 {
dimensions:
	x = 151 ;
	y = 241 ;
variables:
	float WIND(y, x) ;
		WIND:GRIB2_discipline = 0 ;
		WIND:GRIB2_category = 2 ;
		WIND:GRIB2_param_number = 1 ;
		WIND:long_name = "WIND" ;
		WIND:_FillValue = 9.999e+20f ;
		WIND:_Storage = "contiguous" ;
	float WDIR(y, x) ;
		WDIR:GRIB2_discipline = 0 ;
		WDIR:GRIB2_category = 2 ;
		WDIR:GRIB2_param_number = 0 ;
		WDIR:long_name = "WDIR" ;
		WDIR:_FillValue = 9.999e+20f ;
		WDIR:_Storage = "contiguous" ;
	float UGRD(y, x) ;
		UGRD:GRIB2_discipline = 0 ;
		UGRD:GRIB2_category = 2 ;
		UGRD:GRIB2_param_number = 2 ;
		UGRD:long_name = "UGRD" ;
		UGRD:_FillValue = 9.999e+20f ;
		UGRD:_Storage = "contiguous" ;
	float VGRD(y, x) ;
		VGRD:GRIB2_discipline = 0 ;
		VGRD:GRIB2_category = 2 ;
		VGRD:GRIB2_param_number = 3 ;
		VGRD:long_name = "VGRD" ;
		VGRD:_FillValue = 9.999e+20f ;
		VGRD:_Storage = "contiguous" ;
	float HTSGW(y, x) ;
		HTSGW:GRIB2_discipline = 10 ;
		HTSGW:GRIB2_category = 0 ;
		HTSGW:GRIB2_param_number = 3 ;
		HTSGW:long_name = "HTSGW" ;
		HTSGW:_FillValue = 9.999e+20f ;
		HTSGW:_Storage = "contiguous" ;
	float PERPW(y, x) ;
		PERPW:GRIB2_discipline = 10 ;
		PERPW:GRIB2_category = 0 ;
		PERPW:GRIB2_param_number = 11 ;
		PERPW:long_name = "PERPW" ;
		PERPW:_FillValue = 9.999e+20f ;
		PERPW:_Storage = "contiguous" ;
	float DIRPW(y, x) ;
		DIRPW:GRIB2_discipline = 10 ;
		DIRPW:GRIB2_category = 0 ;
		DIRPW:GRIB2_param_number = 10 ;
		DIRPW:long_name = "DIRPW" ;
		DIRPW:_FillValue = 9.999e+20f ;
		DIRPW:_Storage = "contiguous" ;
	float WVHGT(y, x) ;
		WVHGT:GRIB2_discipline = 10 ;
		WVHGT:GRIB2_category = 0 ;
		WVHGT:GRIB2_param_number = 5 ;
		WVHGT:long_name = "WVHGT" ;
		WVHGT:_FillValue = 9.999e+20f ;
		WVHGT:_Storage = "contiguous" ;
	float SWELL(y, x) ;
		SWELL:GRIB2_discipline = 10 ;
		SWELL:GRIB2_category = 0 ;
		SWELL:GRIB2_param_number = 8 ;
		SWELL:long_name = "SWELL" ;
		SWELL:_FillValue = 9.999e+20f ;
		SWELL:_Storage = "contiguous" ;
	float SWELL_2(y, x) ;
		SWELL_2:GRIB2_discipline = 10 ;
		SWELL_2:GRIB2_category = 0 ;
		SWELL_2:GRIB2_param_number = 8 ;
		SWELL_2:long_name = "SWELL" ;
		SWELL_2:_FillValue = 9.999e+20f ;
		SWELL_2:_Storage = "contiguous" ;
	float SWELL_3(y, x) ;
		SWELL_3:GRIB2_discipline = 10 ;
		SWELL_3:GRIB2_category = 0 ;
		SWELL_3:GRIB2_param_number = 8 ;
		SWELL_3:long_name = "SWELL" ;
		SWELL_3:_FillValue = 9.999e+20f ;
		SWELL_3:_Storage = "contiguous" ;
	float WVPER(y, x) ;
		WVPER:GRIB2_discipline = 10 ;
		WVPER:GRIB2_category = 0 ;
		WVPER:GRIB2_param_number = 6 ;
		WVPER:long_name = "WVPER" ;
		WVPER:_FillValue = 9.999e+20f ;
		WVPER:_Storage = "contiguous" ;
	float SWPER(y, x) ;
		SWPER:GRIB2_discipline = 10 ;
		SWPER:GRIB2_category = 0 ;
		SWPER:GRIB2_param_number = 9 ;
		SWPER:long_name = "SWPER" ;
		SWPER:_FillValue = 9.999e+20f ;
		SWPER:_Storage = "contiguous" ;
	float SWPER_2(y, x) ;
		SWPER_2:GRIB2_discipline = 10 ;
		SWPER_2:GRIB2_category = 0 ;
		SWPER_2:GRIB2_param_number = 9 ;
		SWPER_2:long_name = "SWPER" ;
		SWPER_2:_FillValue = 9.999e+20f ;
		SWPER_2:_Storage = "contiguous" ;
	float SWPER_3(y, x) ;
		SWPER_3:GRIB2_discipline = 10 ;
		SWPER_3:GRIB2_category = 0 ;
		SWPER_3:GRIB2_param_number = 9 ;
		SWPER_3:long_name = "SWPER" ;
		SWPER_3:_FillValue = 9.999e+20f ;
		SWPER_3:_Storage = "contiguous" ;
	float WVDIR(y, x) ;
		WVDIR:GRIB2_discipline = 10 ;
		WVDIR:GRIB2_category = 0 ;
		WVDIR:GRIB2_param_number = 4 ;
		WVDIR:long_name = "WVDIR" ;
		WVDIR:_FillValue = 9.999e+20f ;
		WVDIR:_Storage = "contiguous" ;
	float SWDIR(y, x) ;
		SWDIR:GRIB2_discipline = 10 ;
		SWDIR:GRIB2_category = 0 ;
		SWDIR:GRIB2_param_number = 7 ;
		SWDIR:long_name = "SWDIR" ;
		SWDIR:_FillValue = 9.999e+20f ;
		SWDIR:_Storage = "contiguous" ;
	float SWDIR_2(y, x) ;
		SWDIR_2:GRIB2_discipline = 10 ;
		SWDIR_2:GRIB2_category = 0 ;
		SWDIR_2:GRIB2_param_number = 7 ;
		SWDIR_2:long_name = "SWDIR" ;
		SWDIR_2:_FillValue = 9.999e+20f ;
		SWDIR_2:_Storage = "contiguous" ;
	float SWDIR_3(y, x) ;
		SWDIR_3:GRIB2_discipline = 10 ;
		SWDIR_3:GRIB2_category = 0 ;
		SWDIR_3:GRIB2_param_number = 7 ;
		SWDIR_3:long_name = "SWDIR" ;
		SWDIR_3:_FillValue = 9.999e+20f ;
		SWDIR_3:_Storage = "contiguous" ;

// global attributes:
		:Conventions = "GRIB2" ;
		:GRIB2_edition = 2 ;
		:_Format = "netCDF-4" ;
}
```

## GeoTIFF

GeoTIFF is the standard format for georeferenced raster imagery: an ordinary TIFF (or BigTIFF) file whose metadata tags embed map projections, coordinate reference systems, and geolocation transforms. It is widely used in remote sensing, GIS, and Earth observation — satellite imagery, digital elevation models, and land-surface products are commonly distributed as GeoTIFFs by USGS, ESA, NASA, and commercial imagery providers.

The GeoTIFF UDF handler reads standard TIFF and BigTIFF files through libgeotiff and libtiff. Image bands, rows, and columns map to netCDF dimensions; raster data are exposed as netCDF variables. Georeferencing information is converted to CF-1.8 `grid_mapping` attributes. The handler is read-only.

A single-band raster maps to a 2D netCDF variable `[y, x]`, while a multi-band raster maps to a 3D variable `[band, y, x]`. Coordinate variables are built from the GeoTransform tags: geographic CRS files get `lon[x]` and `lat[y]`, and projected CRS files get `x[x]` and `y[y]`. For pixel-as-area rasters, bounds variables are also created.

The CF-1.8 `crs` grid-mapping variable stores projection parameters such as `grid_mapping_name`, `semi_major_axis`, and `inverse_flattening`. The data variable carries `grid_mapping` and `coordinates` attributes linking it to the CRS and coordinate variables. If the GeoTIFF lacks usable CRS tags, the raster data remain accessible without a `crs` variable.

## NASA CDF

NASA CDF (Common Data Format, not to be confused with the netCDF classic formats) is a self-describing binary format developed at NASA Goddard Space Flight Center for storing multidimensional instrument data and their metadata. It is used throughout the heliophysics and space-physics community — missions such as THEMIS, MMS, Van Allen Probes, and Parker Solar Probe distribute science data as CDF files through NASA's SPDF archive.

The CDF UDF handler uses the NASA CDF library. CDF zVariables and attributes map to netCDF variables and attributes; `FILLVAL` becomes `_FillValue`. CDF data types are translated to the closest netCDF types. rVariables are not supported; write access is not implemented.

CDF zVariables map directly to netCDF variables, with CDF data types translated to the closest netCDF types and variable shapes taken from the CDF variable dimensions. CDF attributes become netCDF attributes; the CDF `FILLVAL` attribute is renamed to the CF-standard `_FillValue`.

Only zVariables are exposed; rVariables are not supported, and all access is read-only. The handler opens CDF files with the NASA CDF library and reads variable data through the standard `nc_get_vara()` interface.

## FITS

FITS (Flexible Image Transport System) is the standard data format of astronomy, maintained by the IAU FITS Working Group. A FITS file is a sequence of Header Data Units containing images and binary or ASCII tables with keyword metadata. It is used by essentially every astronomical observatory and archive — Hubble, JWST, and ground-based telescopes all distribute data as FITS, and it is also common in solar physics and planetary science.

The FITS UDF handler uses CFITSIO. Each Header Data Unit maps to a netCDF group: the primary HDU to the root group, and extension HDUs to child groups. Images become variables, and table columns become variables named from `TTYPEn`. Header keywords become group-level string attributes, with standard mappings such as `BUNIT` to `units` and `BLANK` to `_FillValue`. Read-only.

The primary HDU image maps to a netCDF variable named `image` in the root group; binary and ASCII table HDUs expose each column as a separate variable named from `TTYPEn`. Table row count becomes the record dimension, and vector columns map to 2D variables. FITS `TUNITn` values become `units` attributes.

FITS header keywords are preserved as group-level string attributes. Standard keywords are mapped to netCDF/CF equivalents: `BUNIT` to `units`, `BSCALE` to `scale_factor`, `BZERO` to `add_offset`, and `BLANK` to `_FillValue`. The FITS axis order is reversed so that the netCDF variable uses C-style row-major indexing.

## NASA/ESA PDS4

PDS4 is the current archive format of NASA's Planetary Data System, also used by ESA and other space agencies. Each product consists of an XML label describing the data structures plus one or more binary or ASCII data files. PDS4 is the mandatory format for archiving data from planetary missions — Cassini, MESSENGER, MAVEN, Mars 2020, and New Horizons among them — and for data curated by the PDS's discipline nodes.

The PDS4 UDF handler parses XML label files with libxml2 and reads the associated binary or ASCII data files. Array objects become netCDF variables with dimensions from `Axis_Array` elements; tables become variables with a `record` dimension. `Identification_Area` and `Observation_Area` metadata become global attributes. This is a read-only handler.

Each `File_Area_Observational` in the PDS4 label becomes a netCDF child group named from the data file. Array objects map to netCDF variables with dimensions derived from the label's `Axis_Array` entries; `axis_name` gives the dimension name and `elements` gives its length. Variable types are taken from `Element_Array/data_type`, and `scaling_factor`/`value_offset` are preserved as string attributes when present.

Table objects map to variables over a `record` dimension sized by the table's `<records>` element; each `Field_*` becomes a variable named from its `<name>`, with type from `<data_type>` and optional `units` from `<unit>`. Repeated fields in `Group_Field_Binary` introduce additional trailing dimensions. Global attributes capture `Identification_Area` and `Observation_Area` metadata.

The following real mission datasets have been used to validate the PDS4 reader:

| Mission | Data Description | Test Notes |
|---|---|---|
| Cassini-Huygens | HRD dust-detector engineering on/off log | `Table_Character` in `.tab`; verifies 11 records and two `NC_CHAR` fields |
| MESSENGER | Mercury thermal-neutron map | `Array_2D_Map` in `.img`; verifies 360×720 `NC_UBYTE` array and hyperslab reads |
| Deep Impact | Comet 9P/Tempel photometry table | `Table_Character` in `.tab`; verifies 8 `ASCII_Integer`/`ASCII_Real` variables and first-record values |
| MAVEN | NGIMS L1B housekeeping (324 fields) and L3 science (15 fields) tables; IUVS L2 corona and periapse FITS-backed tables | Exercises `Table_Delimited`, `Table_Binary` with `Group_Field_Binary` depth-1 and depth-2 nested groups |
| Mars 2020 / Perseverance | Mastcam-Z Sol 1737/1738 calibrated radiance images | `Array_3D_Image` in VICAR/ODL `.IMG`; verifies `NC_SHORT` `[3,1200,1648]` arrays and `SignedMSB2` pixel values |
| New Horizons | Alice ultraviolet spectrograph histogram/PHD/housekeeping products | `.lblx` labels with `.fit` containers; exercises `Array_2D_Spectrum`, `Array_1D`, and `Table_Binary` |

For example, `ncdump` output for the MESSENGER Mercury thermal-neutron map begins:

```
netcdf thermal_neutron_map {

// global attributes:
		:logical_identifier = "urn:nasa:pds:izenberg_pdart14_meap:data_tnmap:thermal_neutron_map" ;
		:version_id = "1.0" ;
		:title = "Mercury Thermal Neutron Map" ;
		:information_model_version = "1.11.0.0" ;
		:product_class = "Product_Observational" ;
		:Modification_History = "2017-02-09\n                1.0\n                Peer reviewed version of the Izenberg PDART 2014 MEAP Thermal Neutron Map Product" ;
		:start_date_time = "2004-08-13Z" ;
		:stop_date_time = "2015-04-30Z" ;
		:purpose = "Science" ;
		:processing_level = "Derived" ;
		:description = "MESSENGER Gamma-Ray Spectrometer (GRS) Anti-Coincidence Shield (ACS) data\n            have been used to map variations in thermal neutron absorbing elements across\n            Mercury\'s surface." ;
		:name = "MESSENGER" ;
		:type = "Mission" ;
		:lid_reference = "urn:nasa:pds:context:investigation:mission.messenger" ;
		:reference_type = "data_to_investigation" ;
		:Discipline_Area = "Image_Object\n                    display_settings_to_array\n                \n                \n                    Sample\n                    Left to Right\n                    Line\n                    Top to Bottom\n                \n            \n            \n            \n                \n                    \n                        -180.0\n                        180.0\n                        90.0\n                        -90.0\n                    \n                \n                \n                    \n                        \n                            \n                                Equirectangular\n                                \n                                    0.0\n                                    0.0\n                                \n                            \n                            \n                                Coordinate Pair\n                                \n                                    21\n                                    21\n                                    2\n                                    2\n                                \n                            \n                            \n                                -7560\n                                -3780\n                            \n                        \n                        \n                            planetocentric\n                            Mercury\n                            2440.\n                            2440.\n                            2440.\n                            Positive East" ;
		:_Format = "netCDF-4" ;

group: thermal_neutron_map.img {
  dimensions:
  	Line = 360 ;
  	Sample = 720 ;
  variables:
  	ubyte Mercury\ Thermal\ Neutron\ Map(Line, Sample) ;
  		Mercury\ Thermal\ Neutron\ Map:units = "10**-4 cm**2/g" ;
  		Mercury\ Thermal\ Neutron\ Map:scaling_factor = "0.222860" ;
  		Mercury\ Thermal\ Neutron\ Map:value_offset = "0" ;
  		Mercury\ Thermal\ Neutron\ Map:_Storage = "contiguous" ;

  // group attributes:
  } // group thermal_neutron_map.img
}
```

# nxCDF - A Clean-Room NetCDF-4/HDF5 Backend

New in NEP 4.3.0 is nxCDF, a clean-room rewrite of the NetCDF-4/HDF5 backend. NxCDF is delivered as a NEP UDF slot-9 expansion pack: it plugs into the netcdf-c dispatch layer and coexists with the built-in NetCDF-4 backend, using the familiar NetCDF API while adding capabilities the format has never had. It is not intended to replace netCDF-4, but to interoperate with it - a compatibility mode produces files readable by unmodified netcdf-c, while native mode enables the new nxCDF types and HDF5 features.

Because the HDF5 magic number belongs to the built-in backend, nxCDF files are selected explicitly by passing `NC_NXCDF` to `nc_create()`/`nc_open()`:

```c
nc_create("example.nc", NC_NXCDF | NC_CLOBBER, &ncid);
```

NxCDF requires HDF5 2.1.1 or newer and netcdf-c 4.10.1 or newer. Both the released 10-slot UDF scheme and the pinned 64-slot development revision are supported; nxCDF remains on UDF9 in both. Enable it at configure time with `-DNEP_ENABLE_NXCDF=ON` (add `-DNEP_ENABLE_NXCDF_PARALLEL=ON` for MPI-IO). nxCDF remains optional and under active development.

## New Numeric Types and Conversion

NxCDF adds half-precision and sub-byte floating point to the netCDF data model:

* `NC_FLOAT16` and `NC_BFLOAT16` provide half-size storage with typed float/double I/O and raw-bit APIs (`nc_*_float16`, `nc_*_bfloat16`) for whole-variable, single-element, hyperslab, and strided access.
* HDF5 2.x FP8 E4M3/E5M2, FP6 E2M3/E3M2, and FP4 E2M1 types are available through raw-bit I/O for scientific and AI/ML data exchange.
* Native HDF5 complex types (`NC_COMPLEX`, `NC_DOUBLECOMPLEX`) and 8/16/32/64-bit bitfields are supported.
* Conversion uses a permanent NEP-owned engine: binary16 and bfloat16 narrowing use round-to-nearest-even, and overflow or nonfinite-to-integer conversions report `NC_ERANGE` without rolling back completed I/O.

## HDF5 and Remote References

The unified `NC_STD_REF` type maps to HDF5's `H5T_STD_REF` and stores object, region, and attribute references as a first-class netCDF type. The `nc_ref_*` and `nc_deref_*` APIs create, inspect, and resolve references — including targets in external files resolved by object identity through `nc_ref_open_target()`, so datasets can link across file boundaries.

Remote references are `(URL, object path)` string pairs stored inside the netCDF file, pointing into OPeNDAP (DAP2/DAP4) datasets and NCZarr stores on other servers. `nc_ref_open_remote()` resolves them into an ordinary read-only session, so a netCDF file can act as a catalog of remote data without copying it. The resolver is enabled with `NEP_ENABLE_REMOTE_REFS=ON` and uses the DAP/byte-range capabilities of the linked netcdf-c library.

## SWMR Streaming and Parallel I/O

`NC_SWMR_WRITE` and `nc_start_swmr_write()` activate a single-writer/multiple-reader streaming session for live data publication: the writer appends and publishes updates with `nc_swmr_flush()` or `nc_sync()`, while independent readers refresh to see new records without reopening the file.

`nc_create_par()`, `nc_open_par()`, and `nc_var_par_access()` provide MPI-IO parallel access with collective and independent transfers, including collective unlimited-dimension growth and filtered writes. CI covers both Open MPI and MPICH.

## Renames and Enhanced-Model Support

NxCDF implements correctly working coordinate dimension and variable renames: `nc_rename_dim()` and `nc_rename_var()` preserve data and dimension relationships, and populated group renaming preserves IDs, descendants, and dimension links. Groups, compound, enum, opaque and variable-length types, strings, generic HDF5 filter plugins via `nc_def_var_filter()`, and quantization are supported.

## Fortran Binding

With nxCDF and Fortran enabled, the installed `nep_nxcdf` module provides initialization, mode/type constants, and binary16/bfloat16 bit-buffer I/O (`nf90_get_var_float16`, `nf90_put_var_float16`, `nf90_get_var_bfloat16`, `nf90_put_var_bfloat16`) for scalars through rank 7. The binding requires NetCDF-Fortran 4.6.2 or newer built against the same C/HDF5 stack.

## Compression Filters

NEP 4.3.0 no longer distributes compression filters. The LZ4 and BZIP2 HDF5 filter plugins and their `nc_def_var_lz4`/`nc_def_var_bzip2` wrappers moved to the separate [nep-compress](https://github.com/captainkirk99/nep-compress) package in v4.2.0. Generic HDF5 filters — including szip and external bzip2/zstd plugins — work in nxCDF through `nc_def_var_filter()` and the filter inquiry APIs; plugins are discovered through `HDF5_PLUGIN_PATH`.

# Summary

NEP extends netCDF-4 with:
* Transparent read access to major scientific data formats (without requiring changes to existing netCDF applications)
* nxCDF, a clean-room NetCDF-4/HDF5 backend adding small-float and complex types, HDF5 and remote references, SWMR streaming, working renames, and MPI-IO parallel access

# References

- Hartnett, E. *The NetCDF Developer's Handbook: The Authoritative Guide to Writing High-Performance Programs for Scientific Data Management, Second Edition*. Intelligent Data Design, 2026. https://www.amazon.com/dp/B0H7Q1Z75L
- NEP: NetCDF Expansion Pack. GitHub repository. https://github.com/Intelligent-Data-Design-Inc/NEP
- Unidata/UCAR. *netcdf-c*. https://www.unidata.ucar.edu/software/netcdf/
- Unidata/UCAR. *NetCDF Zarr (ncZarr)*. https://www.unidata.ucar.edu/software/netcdf/nczarr/
- Eaton, B., et al. *CF Metadata Conventions*. http://cfconventions.org/
- HDF Group. *HDF5*. https://www.hdfgroup.org/solutions/hdf5/
- HDF Group. *HDF5 Filter Plugins*. https://support.hdfgroup.org/HDF5/doc/Advanced/DynamicallyLoadedFilters/
- WMO. *FM 92 GRIB Edition 2 (GRIB2)*. https://community.wmo.int/activity-areas/wis/manual-codes
- NOAA/EMC. *NCEPLIBS-g2c*. https://github.com/NOAA-EMC/NCEPLIBS-g2c
- NASA/GSFC. *Common Data Format (CDF)*. https://cdf.gsfc.nasa.gov/
- NASA/ESA. *Planetary Data System (PDS4)*. https://pds.nasa.gov/
- NASA/HEASARC. *CFITSIO*. https://heasarc.gsfc.nasa.gov/fitsio/
- OGC. *GeoTIFF*. https://www.ogc.org/standards/geotiff
- OPeNDAP. *OPeNDAP Data Access Protocol*. https://www.opendap.org/
- nep-compress. *NEP Compression Filters (LZ4/BZIP2)*. https://github.com/captainkirk99/nep-compress
- Gallagher, James, Russ Rew, R. McQueary, D. Heimbigner, and Edward Hartnett. “Merging the Data Models of NetCDF and DAP: Design Choices and Benefits.” *AGU Fall Meeting Abstracts*, January 1, 2008.
- Hartnett, Edward, Charles Zender, Ward Fisher, et al. “Quantization and Next-Generation Zlib Compression for Fully Backward-Compatible, Faster, and More Effective Data Compression in NetCDF Files.” Paper presented at AGU, New Orleans, LA, December 13, 2021.
- Hartnett, Edward, and Charlie Zender. “Adding Quantization to the NetCDF C and Fortran Libraries to Enable Lossy Compression.” Paper presented at EGU, May 24, 2022.
- OPeNDAP. *OPENDAP/BES*. C++. November 7, 2014, released June 15, 2026. https://github.com/OPENDAP/bes
- “NCO Homepage.” Accessed July 5, 2026. https://nco.sourceforge.net/
- GitHub. “libaec/INSTALL.md at main · Deutsches-Klimarechenzentrum/libaec.” Accessed June 8, 2026. https://github.com/Deutsches-Klimarechenzentrum/libaec/blob/main/INSTALL.md
- GitLab. “DKRZ-SW / libaec · GitLab.” May 19, 2026. https://gitlab.dkrz.de/dkrz-sw/libaec
- “Szip Homepage.” Accessed June 8, 2026. http://www.compressconsult.com/szip/
- “PIO: Parallel I/O Libraries (PIO).” Accessed May 30, 2026. https://ncar.github.io/ParallelIO/
- “PnetCDF.” Accessed May 30, 2026. https://parallel-netcdf.github.io/
- Zarr. “Zarr.” Accessed May 30, 2026. https://zarr.dev/
- “UDUNITS | NSF Unidata.” Accessed May 30, 2026. https://www.unidata.ucar.edu/software/udunits
