/**
 * @file tst_nxcdf_dispatch.c
 * @brief Tests nxCDF UDF9 dispatch registration and lifecycle callbacks.
 * @author Edward Hartnett
 * @date 2026-08-28
 */
#include <stdio.h>
#include <netcdf.h>
#include <netcdf_dispatch.h>
#include "nxcdf/nxcdf.h"
#include "nep_meta.h"

/** @return Zero when all dispatch registration checks pass. */
int
main(void)
{
    NC_Dispatch *dispatch = NULL;
    NC_Dispatch *registered = NULL;
    int ret;

    if (NEP_HAS_NXCDF != 1) {
        fprintf(stderr, "NEP_HAS_NXCDF is not enabled\n");
        return 1;
    }

    dispatch = NC_NXCDF_initialize();
    if (!dispatch || dispatch->model !=
#if NC_MAX_UDF_FORMATS == 10
        NC_FORMATX_NC_HDF5 ||
#else
        NC_FORMATX_UDF9 ||
#endif
        dispatch->dispatch_version != NC_DISPATCH_VERSION) {
        fprintf(stderr, "nxCDF returned an invalid dispatch table\n");
        return 1;
    }

    ret = nc_inq_user_format(NEP_UDF_NXCDF, &registered, NULL);
    if (ret != NC_NOERR || registered != dispatch) {
        fprintf(stderr, "UDF9 registration failed: %s\n", nc_strerror(ret));
        return 1;
    }

    if (NC_NXCDF_initialize() != dispatch) {
        fprintf(stderr, "repeated initialization changed the dispatch table\n");
        return 1;
    }

    if (!dispatch->create || !dispatch->open || !dispatch->close ||
        !dispatch->abort || !dispatch->sync) {
        fprintf(stderr, "nxCDF lifecycle dispatch is incomplete\n");
        return 1;
    }

    ret = NC_NXCDF_finalize();
    if (ret != NC_NOERR || NC_NXCDF_finalize() != NC_NOERR) {
        fprintf(stderr, "nxCDF finalization failed\n");
        return 1;
    }

    printf("OK: nxCDF UDF9 dispatch foundation\n");
    return 0;
}
