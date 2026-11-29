/**
 * @file nxcdf_dispatch.c
 * @brief UDF9 dispatch table registration for the nxCDF backend.

 * @author Edward Hartnett
 * @date 2026-08-28
 * @copyright Intelligent Data Design, Inc. All rights reserved.
 */
#include "config.h"
#include "nxcdf/nxcdf.h"
#include "nc4dispatch.h"
#include "hdf5dispatch.h"
#include "netcdf_filter.h"
#include "nxcdf_internal.h"

#if NC_MAX_UDF_FORMATS == 10
#define NXCDF_DISPATCH_MODEL NC_FORMATX_NC_HDF5
#else
#define NXCDF_DISPATCH_MODEL NC_FORMATX_NXCDF
#endif

/**
 * @brief The complete netCDF dispatch table for nxCDF.
 *
 * A dispatch table is a struct of function pointers, one per netCDF
 * API operation; netcdf-c routes every `nc_*` call through the table
 * of the file it was called on. Entries fall into three groups:
 * functions implemented by nxCDF itself (`NXCDF_*`), shared
 * netcdf-c helpers that work on the common `NC_*_INFO_T` metadata
 * (`NC4_*`), and stubs for unsupported operations (`NC_NOTNC4_*`,
 * `NC_NOOP_*`). Fill defaults, group rename and chunk-cache settings
 * use nxCDF entries rather than unsupported-operation stubs.
 *
 * The struct has no designated initializers, so entries must appear
 * in the exact positional order netcdf-c defines. See
 * @ref nxcdf_architecture.
 */
static const NC_Dispatch NXCDF_dispatcher = {
    NXCDF_DISPATCH_MODEL,
    NC_DISPATCH_VERSION,
    NXCDF_create,
    NXCDF_open,
    NXCDF_redef,
    NXCDF__enddef,
    NXCDF_sync,
    NXCDF_abort,
    NXCDF_close,
    NXCDF_set_fill,
    NXCDF_inq_format,
    NXCDF_inq_format_extended,
    NC4_inq,
    NC4_inq_type,
    NXCDF_def_dim,
    NC4_inq_dimid,
    NXCDF_inq_dim,
    NC4_inq_unlimdim,
    NXCDF_rename_dim,
    NXCDF_inq_att,
    NXCDF_inq_attid,
    NC4_inq_attname,
    NXCDF_rename_att,
    NXCDF_del_att,
    NXCDF_get_att,
    NXCDF_put_att,
    NXCDF_def_var,
    NC4_inq_varid,
    NXCDF_rename_var,
    NXCDF_get_vara,
    NXCDF_put_vara,
    NXCDF_get_vars,
    NXCDF_put_vars,
    NXCDF_get_varm,
    NXCDF_put_varm,
    NXCDF_inq_var_all,
    NXCDF_var_par_access,
    NXCDF_def_var_fill,
    NC4_show_metadata,
    NC4_inq_unlimdims,
    NXCDF_inq_ncid,
    NXCDF_inq_grps,
    NXCDF_inq_grpname,
    NXCDF_inq_grpname_full,
    NXCDF_inq_grp_parent,
    NXCDF_inq_grp_full_ncid,
    NC4_inq_varids,
    NC4_inq_dimids,
    NXCDF_inq_typeids,
    NXCDF_inq_type_equal,
    NXCDF_def_grp,
    NXCDF_rename_grp,
    NXCDF_inq_user_type,
    NXCDF_inq_typeid,
    NXCDF_def_compound,
    NXCDF_insert_compound,
    NXCDF_insert_array_compound,
    NXCDF_inq_compound_field,
    NXCDF_inq_compound_fieldindex,
    NXCDF_def_vlen,
    NXCDF_put_vlen_element,
    NXCDF_get_vlen_element,
    NXCDF_def_enum,
    NXCDF_insert_enum,
    NXCDF_inq_enum_member,
    NXCDF_inq_enum_ident,
    NXCDF_def_opaque,
    NXCDF_def_var_deflate,
    NXCDF_def_var_fletcher32,
    NXCDF_def_var_chunking,
    NXCDF_def_var_endian,
    NXCDF_def_var_filter,
    NXCDF_set_var_chunk_cache,
    NXCDF_get_var_chunk_cache,
    NXCDF_inq_var_filter_ids,
    NXCDF_inq_var_filter_info,
    NXCDF_def_var_quantize,
    NC4_inq_var_quantize,
    NXCDF_inq_filter_avail
};

/**
 * @brief The active nxCDF dispatch table.
 *
 * Set by NC_NXCDF_initialize(); `NULL` until the backend has been
 * registered.
 */
const NC_Dispatch *NXCDF_dispatch_table = NULL;

/**
 * @brief Register the nxCDF dispatch table with netcdf-c.
 *
 * Installs #NXCDF_dispatcher into UDF slot 9 by calling
 * netcdf-c's `nc_def_user_format()`. Applications must call this once
 * before using `NC_NXCDF` (unless the backend is autoloaded via
 * `.ncrc`). Also reads the `NEP_LOG_LEVEL` environment variable to
 * set the initial log level when logging is compiled in.
 *
 * @return Pointer to the nxCDF dispatch table.
 */
NC_Dispatch *
NC_NXCDF_initialize(void)
{
    NXCDF_dispatch_table = &NXCDF_dispatcher;
    nc_def_user_format(NEP_UDF_NXCDF, (NC_Dispatch *)NXCDF_dispatch_table, NULL);

#ifdef NEP_LOGGING
    {
        const char *env = getenv("NEP_LOG_LEVEL");
        if (env) {
            int level = atoi(env);
            if (level >= -1)
                nep_set_log_level(level);
        }
    }
#endif /* NEP_LOGGING */

    return (NC_Dispatch *)&NXCDF_dispatcher;
}

/**
 * @brief Finalize process-wide nxCDF dispatch state.
 *
 * nxCDF currently keeps no state that needs teardown, so this is
 * a placeholder for symmetry with NC_NXCDF_initialize() and the
 * other NEP backends.
 *
 * @return `NC_NOERR`.
 */
int
NC_NXCDF_finalize(void)
{
    return NC_NOERR;
}
