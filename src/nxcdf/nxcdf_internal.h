/**
 * @file nxcdf_internal.h
 * @brief Private state and shared helpers for the nxCDF backend.
 *
 * @author Edward Hartnett
 * @date 2026-08-28
 * @copyright Intelligent Data Design, Inc. All rights reserved.
 */
#ifndef NXCDF_INTERNAL_H
#define NXCDF_INTERNAL_H

#include <hdf5.h>
#include "nep_nc4.h"
#include "nep.h"
#include "nxcdf/nxcdf.h"
#include "nxcdf_err.h"

#ifdef HAVE_NXCDF_PARALLEL
#include <mpi.h>
#include <netcdf_par.h>
/** @brief MPI comm/info passed to `nc_create_par()`/`nc_open_par()`.
 *
 * ABI-identical to netcdf-c's internal `NC_MPI_INFO`
 * (`include/ncdispatch.h`), which is not installed; libdispatch hands
 * a pointer to this layout in the create/open `parameters` argument. */
typedef struct NXCDF_MPI_INFO
{
    MPI_Comm comm;
    MPI_Info info;
} NXCDF_MPI_INFO;
#endif /* HAVE_NXCDF_PARALLEL */

/** @brief Private open-mode bit for `nc_ref_open_target()`: open the
 * HDF5 file with the default FAPL close degree instead of
 * H5F_CLOSE_STRONG. HDF5's internal reopen of an external reference
 * token pins the target file with a default FAPL, so a session that
 * must coexist with such tokens has to use the matching close degree
 * or H5Fopen fails with "file close degree doesn't match". Never set
 * by user code; stripped before the mode is recorded. */
#define NXCDF_CLOSE_WEAK 0x40000000

/** @brief Validate unsupported create/open flags; return NC_EINVAL if present. */
int NXCDF_check_mode(int mode);
int NXCDF_var_par_access(int ncid, int varid, int par_access);
/** @brief Set the session fill default for subsequently defined variables. */
int NXCDF_set_fill(int ncid, int fillmode, int *old_modep);
/** @brief Rename a non-root enhanced-model group and flush its link. */
int NXCDF_rename_grp(int grpid, const char *name);
/** @brief Set session cache parameters and reopen an existing dataset. */
int NXCDF_set_var_chunk_cache(int ncid, int varid, size_t size,
                                size_t nelems, float preemption);
/** @brief Inquire effective live chunk-cache settings or pending requests. */
int NXCDF_get_var_chunk_cache(int ncid, int varid, size_t *sizep,
                                size_t *nelemsp, float *preemptionp);

/** @brief Dispatch-table entry behind `nc_create()` with
 * `NC_NXCDF`: creates the HDF5 file and writes the backend marker
 * attributes.
 */
extern int NXCDF_create(const char *path, int cmode, size_t initialsz, int basepe,
                           size_t *chunksizehintp, void *parameters,
                           const NC_Dispatch *dispatch, int ncid);

/** @brief Dispatch-table entry behind `nc_open()` with `NC_NXCDF`:
 * opens the HDF5 file, validates the marker attributes and loads all
 * metadata.
 */
extern int NXCDF_open(const char *path, int mode, int basepe,
                         size_t *chunksizehintp, void *parameters,
                         const NC_Dispatch *dispatch, int ncid);

/** @brief Dispatch-table entry behind `nc_abort()`: releases the
 * file's resources; shares the close path.
 */
extern int NXCDF_abort(int ncid);

/** @brief Dispatch-table entry behind `nc_close()`: ends define mode
 * if needed, flushes, closes all HDF5 objects and frees state.
 */
extern int NXCDF_close(int ncid, void *parameters);

/** @brief Dispatch-table entry behind `nc_sync()`: flushes a
 * writable file to storage.
 */
extern int NXCDF_sync(int ncid);

/** @brief Dispatch-table entry behind `nc_inq_format()`: reports
 * `NC_FORMAT_NETCDF4` — nxCDF files are in the NetCDF-4/HDF5
 * family.
 */
extern int NXCDF_inq_format(int ncid, int *formatp);

/** @brief Dispatch-table entry behind `nc_inq_format_extended()`:
 * reports `NC_FORMATX_NXCDF` and the effective mode flags.
 */
extern int NXCDF_inq_format_extended(int ncid, int *formatp, int *modep);

/** @brief Active nxCDF dispatch table, or `NULL` before
 * initialization. */
extern const NC_Dispatch *NXCDF_dispatch_table;

/** @brief Hidden root attribute identifying a nxCDF-created file.
 *
 * Written at create; checked by NXCDF_read_markers() at open to
 * distinguish nxCDF files from upstream netCDF-4/HDF5 files. */
#define NXCDF_BACKEND_ATT "_NxcdfBackend"
/** @brief Hidden root attribute marking `NC_NETCDF4_MODEL`
 * compatibility mode, so the mode survives reopen. */
#define NXCDF_MODEL_ATT "_NxcdfModel"
/** @brief Backend version string stored in #NXCDF_BACKEND_ATT. */
#define NXCDF_BACKEND_VALUE "nxCDF/1.0"

/** @brief Hidden attribute on a dimension scale storing its stable
 * NetCDF dimid, so ids survive reopen independent of link order. */
#define NXCDF_DIMID_ATT "_Netcdf4Dimid"
/** @brief Hidden attribute on a variable dataset storing its stable
 * NetCDF varid. */
#define NXCDF_VARID_ATT "_NxcdfVarid"
/** @brief Hidden attribute on a variable dataset storing its dimid
 * list — the fast path for recovering a variable's dimensions at
 * open; attached dimension scales are the fallback. */
#define NXCDF_VARDIMIDS_ATT "_Netcdf4Coordinates"
/** @brief HDF5 dimension scale class marker written on every
 * dimension's scale dataset. */
#define NXCDF_DIMCLASS "DIMENSION_SCALE"
/** Optional dimension scale name attribute. */
#define NXCDF_DIMNAME_ATT "NAME"
/** @brief Upstream-compatible link prefix on a dataset whose netCDF
 * variable name collides with a dimension it is not the coordinate
 * variable of — the variable keeps its name, the dataset is stored as
 * `_nc4_non_coord_<name>` (upstream `NON_COORD_PREPEND`). */
#define NXCDF_NON_COORD_PREPEND "_nc4_non_coord_"

/** @brief Per-file state owned by the nxCDF dispatch layer.
 *
 * Hung off netcdf-c's `NC_FILE_INFO_T::format_file_info` by
 * NXCDF_add_file(); holds the open HDF5 handles and the mode flags
 * the dispatch entries consult. See @ref nxcdf_architecture. */
typedef struct NXCDF_FILE_INFO
{
    hid_t hdfid;        /**< Open HDF5 file identifier, or a negative value. */
    hid_t rootid;       /**< Open HDF5 root-group identifier, or a negative value. */
    char *path;         /**< Owned copy of the file-system path. */
    int mode;           /**< Effective NetCDF create/open mode. */
    int no_write;       /**< Nonzero when the HDF5 file is read-only. */
    int define_mode;    /**< Nonzero while the file is in define mode. */
    int swmr_requested; /**< Session requests activation after schema commitment. */
    int swmr_active;    /**< HDF5 SWMR writing successfully started this session. */
    int swmr_read;      /**< Read-only session opened with H5F_ACC_SWMR_READ
                             (NC_SWMR_READ); gates nc_swmr_refresh(). Mutually
                             exclusive with swmr_requested/swmr_active. */
    int netcdf4_model;  /**< Nonzero for `NC_NETCDF4_MODEL` compatibility mode. */
    int backend_marked; /**< Nonzero when the nxCDF backend marker is present. */
    int created_by_us;  /**< Nonzero when this session created the file;
                         * only such files get a fresh `_NCProperties`
                         * stamp — an opened file keeps whatever
                         * provenance it already carried. */
    char *ncproperties; /**< Owned `_NCProperties` value: built at create,
                         * read from the file at open, or NULL when the
                         * file has none. */
#ifdef HAVE_NXCDF_PARALLEL
    int parallel;       /**< Nonzero when the file uses the MPI-IO driver. */
    MPI_Comm comm;      /**< Owned duplicate of the caller's communicator;
                         * freed by NXCDF_free_file(). */
    MPI_Info info;      /**< Owned duplicate of the caller's info handle
                         * (or `MPI_INFO_NULL`); freed by
                         * NXCDF_free_file() when duplicated. */
    int comm_duped;     /**< Nonzero when `comm` holds a duplicate to free. */
    int info_duped;     /**< Nonzero when `info` holds a duplicate to free. */
#endif /* HAVE_NXCDF_PARALLEL */
} NXCDF_FILE_INFO_T;

int nxcdf_swmr_validate(NC_FILE_INFO_T *h5, NXCDF_FILE_INFO_T *file);
int nxcdf_swmr_activate(NC_FILE_INFO_T *h5, NXCDF_FILE_INFO_T *file);
int nxcdf_swmr_flush(NC_FILE_INFO_T *h5, NXCDF_FILE_INFO_T *file);
int nxcdf_swmr_refresh(NC_FILE_INFO_T *h5, NXCDF_FILE_INFO_T *file);
int nxcdf_swmr_read_aliases(NC_GRP_INFO_T *grp);

/** @brief nxCDF-private state hung off
 * `NC_GRP_INFO_T::format_grp_info`: the group's open HDF5 handle. */
typedef struct NXCDF_GRP_INFO
{
    hid_t hdf_group;    /**< Open HDF5 group identifier, or a negative value. */
    int atts_pending;   /**< Nonzero when one or more group attributes could
                         * not be written yet (their datatype is an
                         * uncommitted user type); they are materialized at
                         * `_enddef` in index order. */
} NXCDF_GRP_INFO_T;

/** @brief nxCDF-private state hung off
 * `NC_DIM_INFO_T::format_dim_info`: the dimension's scale dataset
 * handle. */
typedef struct NXCDF_DIM_INFO
{
    hid_t hdf_dataset;  /**< HDF5 dimension scale dataset identifier. */
} NXCDF_DIM_INFO_T;

/** @brief nxCDF-private state hung off
 * `NC_VAR_INFO_T::format_var_info`: the variable's dataset handle
 * plus status flags. Filter state itself lives on the shared
 * `NC_VAR_INFO_T::filters` list, exactly as in upstream netcdf-c. */
typedef struct NXCDF_VAR_INFO
{
    hid_t hdf_dataset;  /**< HDF5 variable dataset identifier. */
    int parallel_access; /**< Session-only transfer preference: independent (0)
                          * or collective (1); not stored in the file. */
    int flags;          /**< Bitmask; bit `NC_HDF5_VAR_FILTER_MISSING` (from
                         * `hdf5internal.h`) is set when a mandatory filter
                         * plugin was missing at open and the variable's
                         * data is unreadable. */
    int dcpl_dirty;     /**< Nonzero when a def-var setter changed storage
                         * properties that require the dataset to be
                         * rebuilt; the rebuild happens once at
                         * `_enddef`. */
    int atts_pending;   /**< Nonzero when one or more variable attributes
                         * could not be written yet (the dataset is
                         * deferred or their datatype is an uncommitted
                         * user type); they are materialized at
                         * `_enddef` in index order. */
} NXCDF_VAR_INFO_T;

/** @brief nxCDF-private state hung off
 * `NC_TYPE_INFO_T::format_type_info`: the user-defined type's HDF5
 * datatype handle (transient until committed). */
typedef struct NXCDF_TYPE_INFO
{
    hid_t hdf_type;     /**< Open committed HDF5 datatype identifier, or a negative value. */
} NXCDF_TYPE_INFO_T;

/** Allocate and register per-file nxCDF state.
 */
int NXCDF_add_file(int ncid, const char *path, int mode,
                      NXCDF_FILE_INFO_T **filep);
/** Resolve registered nxCDF state from a NetCDF identifier.
 */
int NXCDF_get_file(int ncid, NC_FILE_INFO_T **h5p,
                      NXCDF_FILE_INFO_T **filep);
/** Map a public ncid to internal file state, rejecting non-nxCDF
 * files with NC_ENOTNC4 (shared by nxcdf_ref.c and nxcdf_remoteref.c).
 */
int nxcdf_ref_file(int ncid, NC_FILE_INFO_T **h5p,
                 NXCDF_FILE_INFO_T **filep);
/** Close HDF5 identifiers and free per-file state.
 */
int NXCDF_free_file(NXCDF_FILE_INFO_T *file);
/** Build the `_NCProperties` value for a newly created file. */
int nxcdf_build_ncproperties(char **out);
/** Read an existing `_NCProperties` attribute into file state. */
int nxcdf_read_ncproperties(NXCDF_FILE_INFO_T *file);
/** Write `_NCProperties`/`_nc3_strict` to a file created this session. */
int nxcdf_write_provenance(NXCDF_FILE_INFO_T *file);
/** Answer a name lookup for a stored or virtual provenance attribute. */
int nxcdf_get_att_special(NXCDF_FILE_INFO_T *file, const char *name,
                        nc_type *xtypep, nc_type mem_type, size_t *lenp,
                        int *attnump, void *data);

/** Write nxCDF provenance and compatibility markers.
 */
int NXCDF_write_markers(NXCDF_FILE_INFO_T *file);
/** Read and validate nxCDF provenance and compatibility markers.
 */
int NXCDF_read_markers(NXCDF_FILE_INFO_T *file);

/** Verify the file is in define mode and not read-only.
 */
int NXCDF_check_write_define(NC_FILE_INFO_T *h5, NXCDF_FILE_INFO_T *file);

/** Map a fixed-size NetCDF atomic type to its HDF5 datatype.
 */
int NXCDF_map_hdf_type(nc_type xtype, hid_t *typep);

/** Find a user-defined type visible from a group.
 */
/** Recursively close HDF5 objects and free per-group format info. */
void nxcdf_close_group_hdf(NC_GRP_INFO_T *grp);
void nxcdf_scrub_extended_atomic_data(NC_GRP_INFO_T *grp);

int nxcdf_find_type(NC_GRP_INFO_T *grp, nc_type xtype,
                  NC_TYPE_INFO_T **typep);
/** Resolve the in-memory size of an atomic or user-defined type.
 */
int nxcdf_type_size(NC_GRP_INFO_T *grp, nc_type xtype, size_t *sizep);
/** Produce an owned HDF5 file datatype for an atomic or user type.
 */
int nxcdf_file_type(NC_GRP_INFO_T *grp, nc_type xtype, hid_t *typep);
/** Produce an owned HDF5 memory datatype for an atomic or user type.
 */
int nxcdf_memory_type(NC_GRP_INFO_T *grp, nc_type xtype, hid_t *typep);
int nxcdf_storage_memory_type(hid_t memory, hid_t storage, hid_t *typep);
int nxcdf_copy_data(NC *nc, nc_type xtype, const void *src, size_t count, void *dst);
/** Resolve an HDF5 datatype to a registered committed user type by
 * object identity.
 */
int nxcdf_hdf_type_match(NC_GRP_INFO_T *grp, hid_t htype,
                       NC_TYPE_INFO_T **typep);
/** Release a type's nxCDF-private record and HDF5 datatype
 * handle.
 */
void nxcdf_free_type_info(NC_TYPE_INFO_T *type);
/** Materialize attributes deferred on pending types or datasets at
 * `_enddef`.
 */
int nxcdf_flush_pending_atts(NC_GRP_INFO_T *grp);

/** Return the in-memory size of a fixed-size NetCDF atomic type.
 */
int NXCDF_type_size(nc_type xtype, size_t *sizep);

/** Map an atomic memory type to HDF5. */
hid_t NXCDF_memory_type(nc_type type, int *closep);

/** Convert numeric buffers using the internal engine. */
int nxcdf_convert_type(const void *src, void *dest, nc_type src_type,
                     nc_type dest_type, size_t len, int *range_error,
                     const void *fill_value, int strict_nc3,
                     int quantize_mode, int nsd, int fill_on_overflow);

/** Return a display name for a fixed-size NetCDF atomic type.
 */
const char *NXCDF_type_name(nc_type xtype);

/** Validate a fixed-size atomic type for the active model.
 */
int NXCDF_check_atomic_type(NXCDF_FILE_INFO_T *file, nc_type xtype);

/** Load all root-group metadata from an open HDF5 file.
 */
int NXCDF_load_metadata(NXCDF_FILE_INFO_T *file, NC_FILE_INFO_T *h5);

/** Materialize pending root-group metadata to HDF5 and exit define mode.
 */
int NXCDF__enddef(int ncid, size_t h_minfree, size_t v_align,
                     size_t v_minfree, size_t r_align);

/** Return the file to define mode.
 */
int NXCDF_redef(int ncid);

/** Define a dimension in the root group.
 */
int NXCDF_def_dim(int ncid, const char *name, size_t len, int *idp);

/** Inquire a dimension by id.
 */
int NXCDF_inq_dim(int ncid, int dimid, char *name, size_t *lenp);

/** Define a fixed-size atomic variable in the root group.
 */
int NXCDF_def_var(int ncid, const char *name, nc_type xtype, int ndims,
                     const int *dimidsp, int *varidp);

/** Resolve a variable for a def-var setter, enforcing write +
 * define-mode access.
 */
int nxcdf_find_var_for_write(int ncid, int varid, NC_FILE_INFO_T **h5,
                           NXCDF_FILE_INFO_T **file, NC_GRP_INFO_T **grp,
                           NC_VAR_INFO_T **var);
/** Create or re-create the HDF5 dataset for a variable.
 */
int nxcdf_create_var_dataset(NC_VAR_INFO_T *var, NC_FILE_INFO_T *h5,
                           NXCDF_FILE_INFO_T *file, NC_GRP_INFO_T *grp);
/** Apply a variable's filter list to a dataset creation property list.
 */
int nxcdf_apply_filters(hid_t dcpl, NC_VAR_INFO_T *var);
/** Read a variable's filter pipeline from a dataset creation property
 * list into `var->filters`.
 */
int nxcdf_load_filters(hid_t dcpl, NC_VAR_INFO_T *var,
                     NXCDF_VAR_INFO_T *vinfo);

/** Variable storage-property dispatch callbacks. */
int NXCDF_def_var_chunking(int ncid, int varid, int storage,
                              const size_t *chunksizesp);
/** Set shuffle and deflate compression on a variable.
 */
int NXCDF_def_var_deflate(int ncid, int varid, int shuffle,
                             int deflate, int deflate_level);
/** Set the Fletcher32 checksum on a variable.
 */
int NXCDF_def_var_fletcher32(int ncid, int varid, int fletcher32);
/** Set fill behavior and the fill value on a variable.
 */
int NXCDF_def_var_fill(int ncid, int varid, int no_fill, const void *fill_value);
/** Set the endianness on a variable.
 */
int NXCDF_def_var_endian(int ncid, int varid, int endianness);
/** Set quantization on a variable.
 */
int NXCDF_def_var_quantize(int ncid, int varid, int quantize_mode, int nsd);
/** Set an HDF5 filter on a variable.
 */
int NXCDF_def_var_filter(int ncid, int varid, unsigned int id, size_t nparams,
                            const unsigned int *params);

/** Inquire a variable by id.
 */
int NXCDF_inq_var(int ncid, int varid, char *name, nc_type *xtypep,
                     int *ndimsp, int *dimidsp, int *nattsp);
/** Inquire all metadata and storage properties of a variable.
 */
int NXCDF_inq_var_all(int ncid, int varid, char *name, nc_type *xtypep,
                         int *ndimsp, int *dimidsp, int *nattsp,
                         int *shufflep, int *deflatep, int *deflate_levelp,
                         int *fletcher32p, int *contiguousp, size_t *chunksizesp,
                         int *no_fillp, void *fill_valuep, int *endiannessp,
                         unsigned int *idp, size_t *nparamsp, unsigned int *params);
/** Get the filter IDs applied to a variable.
 */
int NXCDF_inq_var_filter_ids(int ncid, int varid, size_t *nfiltersp,
                                unsigned int *ids);
/** Get the parameters of one filter on a variable.
 */
int NXCDF_inq_var_filter_info(int ncid, int varid, unsigned int id,
                                 size_t *nparamsp, unsigned int *params);
/** Test whether an HDF5 filter is available.
 */
int NXCDF_inq_filter_avail(int ncid, unsigned int id);

/** Fixed-size atomic variable hyperslab I/O callbacks. */
int NXCDF_get_vara(int ncid, int varid, const size_t *startp, const size_t *countp, void *data, nc_type memtype);
/** Write a hyperslab of a variable.
 */
int NXCDF_put_vara(int ncid, int varid, const size_t *startp, const size_t *countp, const void *data, nc_type memtype);
/** Read a strided hyperslab of a variable.
 */
int NXCDF_get_vars(int ncid, int varid, const size_t *startp, const size_t *countp, const ptrdiff_t *stridep, void *data, nc_type memtype);
/** Write a strided hyperslab of a variable.
 */
int NXCDF_put_vars(int ncid, int varid, const size_t *startp, const size_t *countp, const ptrdiff_t *stridep, const void *data, nc_type memtype);
/** Read a mapped hyperslab of a variable.
 */
int NXCDF_get_varm(int ncid, int varid, const size_t *startp, const size_t *countp, const ptrdiff_t *stridep, const ptrdiff_t *imapp, void *data, nc_type memtype);
/** Write a mapped hyperslab of a variable.
 */
int NXCDF_put_varm(int ncid, int varid, const size_t *startp, const size_t *countp, const ptrdiff_t *stridep, const ptrdiff_t *imapp, const void *data, nc_type memtype);

/** Put an attribute on the root group or a variable.
 */
int NXCDF_put_att(int ncid, int varid, const char *name, nc_type xtype,
                     size_t len, const void *value, nc_type memtype);

/** Inquire about an attribute's type and length.
 */
int NXCDF_inq_att(int ncid, int varid, const char *name,
                     nc_type *xtypep, size_t *lenp);

/** Learn an attribute's index by name.
 */
int NXCDF_inq_attid(int ncid, int varid, const char *name, int *attnump);

/** Get an attribute from the root group or a variable.
 */
int NXCDF_get_att(int ncid, int varid, const char *name, void *value,
                     nc_type memtype);

/** Rename an attribute.
 */
int NXCDF_rename_att(int ncid, int varid, const char *name,
                        const char *newname);

/** Rename a dimension.
 */
int NXCDF_rename_dim(int ncid, int dimid, const char *name);

/** Rename a variable.
 */
int NXCDF_rename_var(int ncid, int varid, const char *name);

/** Delete an attribute.
 */
int NXCDF_del_att(int ncid, int varid, const char *name);

/* Group and type operations. */
/** Create a subgroup below a group.
 */
int NXCDF_def_grp(int ncid, const char *name, int *grpidp);
/** Get the ncid of a named subgroup.
 */
int NXCDF_inq_ncid(int ncid, const char *name, int *grpidp);
/** Get the ncids of all subgroups.
 */
int NXCDF_inq_grps(int ncid, int *numgrps, int *grpidsp);
/** Get a group's name.
 */
int NXCDF_inq_grpname(int ncid, char *name);
/** Get a group's full path name.
 */
int NXCDF_inq_grpname_full(int ncid, size_t *lenp, char *name);
/** Get a group's parent ncid.
 */
int NXCDF_inq_grp_parent(int ncid, int *parentidp);
/** Get the ncid of a group given its full path.
 */
int NXCDF_inq_grp_full_ncid(int ncid, const char *full_name, int *grpidp);
/** Get the typeids of user-defined types in a group.
 */
int NXCDF_inq_typeids(int ncid, int *ntypes, int *typeids);

/* User-defined type operations. */
/** Define a compound type.
 */
int NXCDF_def_compound(int ncid, size_t size, const char *name, nc_type *typeidp);
/** Insert a scalar field into a compound type.
 */
int NXCDF_insert_compound(int ncid, nc_type typeid, const char *name, size_t offset, nc_type xtype);
/** Insert an array field into a compound type.
 */
int NXCDF_insert_array_compound(int ncid, nc_type typeid, const char *name,
                                   size_t offset, nc_type xtype, int ndims, const int *dim_sizesp);
/** Inquire a field of a compound type.
 */
int NXCDF_inq_compound_field(int ncid, nc_type typeid, int fieldid, char *name,
                                size_t *offsetp, nc_type *fieldtypep, int *ndimsp, int *dim_sizesp);
/** Get a compound field's index by name.
 */
int NXCDF_inq_compound_fieldindex(int ncid, nc_type typeid, const char *name, int *fieldidxp);
/** Define a variable-length type.
 */
int NXCDF_def_vlen(int ncid, const char *name, nc_type base_typeid, nc_type *typeidp);
/** Write a vlen element value.
 */
int NXCDF_put_vlen_element(int ncid, int typeid, void *vlen_element,
                              size_t len, const void *data);
/** Read a vlen element value.
 */
int NXCDF_get_vlen_element(int ncid, int typeid, const void *vlen_element,
                              size_t *lenp, void *data);
/** Define an enum type.
 */
int NXCDF_def_enum(int ncid, nc_type base_typeid, const char *name, nc_type *typeidp);
/** Insert a member into an enum type.
 */
int NXCDF_insert_enum(int ncid, nc_type typeid, const char *name, const void *value);
/** Inquire an enum member by index.
 */
int NXCDF_inq_enum_member(int ncid, nc_type typeid, int idx, char *name, void *value);
/** Get an enum member name by value.
 */
int NXCDF_inq_enum_ident(int ncid, nc_type typeid, long long value, char *identifier);
/** Define an opaque type.
 */
int NXCDF_def_opaque(int ncid, size_t size, const char *name, nc_type *typeidp);
/** Commit all user-defined types to the file.
 */
int NXCDF_write_types(NC_FILE_INFO_T *h5);
/** Inquire a user-defined type.
 */
int NXCDF_inq_user_type(int ncid, nc_type typeid, char *name, size_t *sizep,
                           nc_type *base_typep, size_t *nfieldsp, int *classp);
/** Get a type's id by name.
 */
int NXCDF_inq_typeid(int ncid, const char *name, nc_type *typeidp);
/** Compare two types for equality.
 */
int NXCDF_inq_type_equal(int ncid1, nc_type typeid1, int ncid2, nc_type typeid2, int *equalp);

/* String and user-defined type I/O helpers. */
int NXCDF_get_type_size(nc_type xtype, size_t *sizep);

#endif
