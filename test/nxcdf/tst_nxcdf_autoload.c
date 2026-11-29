/**
 * @file tst_nxcdf_autoload.c
 * @brief Tests `.ncrc` autoload and public lifecycle calls for nxCDF.
 * @author Edward Hartnett
 * @date 2026-08-28
 */
#include <stdio.h>
#include <unistd.h>
#include <netcdf.h>
#include <netcdf_dispatch.h>
#include "nep.h"
#include "nxcdf/nxcdf.h"

/** @return Zero when autoload registration and lifecycle checks pass. */
int
main(void)
{
    NC_Dispatch *dispatch = NULL;
    int ncid;
    int ret;

    ret = nc_initialize();
    if (ret != NC_NOERR) {
        fprintf(stderr, "nc_initialize failed: %s\n", nc_strerror(ret));
        return 1;
    }

    ret = nc_inq_user_format(NEP_UDF_NXCDF, &dispatch, NULL);
    if (ret != NC_NOERR || !dispatch || dispatch->model !=
#if NC_MAX_UDF_FORMATS == 10
        NC_FORMATX_NC_HDF5) {
#else
        NC_FORMATX_UDF9) {
#endif
        fprintf(stderr, "nxCDF UDF9 autoload failed: %s\n", nc_strerror(ret));
        return 1;
    }

    unlink("tst_nxcdf_autoload.h5");
    ret = nc_create("tst_nxcdf_autoload.h5", NC_NXCDF | NC_CLOBBER, &ncid);
    if (ret != NC_NOERR) {
        fprintf(stderr, "autoload create failed: %s\n", nc_strerror(ret));
        return 1;
    }
    int format, mode;
    if (nc_inq_format_extended(ncid, &format, &mode) ||
        format != NC_FORMATX_NXCDF || (mode & NC_NXCDF) != NC_NXCDF)
        return 1;
    if (nc_close(ncid) != NC_NOERR ||
        nc_open("tst_nxcdf_autoload.h5", NC_NXCDF, &ncid) != NC_NOERR ||
        nc_close(ncid) != NC_NOERR) {
        fprintf(stderr, "autoload lifecycle failed\n");
        return 1;
    }
    unlink("tst_nxcdf_autoload.h5");

    printf("OK: nxCDF UDF9 autoload lifecycle\n");
    return 0;
}
