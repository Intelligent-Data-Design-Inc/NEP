/* This is part of the netCDF package.
   Copyright 2018 University Corporation for Atmospheric Research/Unidata
   See COPYRIGHT file for conditions of use.

   Test netcdf-4 variables.
   Ed Hartnett

   NEP port note (Sprint 1Z, issue #400): this file carries only the
   rename sections of upstream tst_vars2.c — the read-only rename
   rejection (adapted from the fill-value block), the "simple variable
   renaming" block and the "dimension and variable renaming" block.
   nc_set_default_format is dropped for explicit NC_NXCDF create/open
   modes; NC_NETCDF4 create modes become NC_NXCDF | NC_CLOBBER and
   NC_CLASSIC_MODEL is retained. The upstream-#if 0'd
   rename-across-nc_redef block is enabled: nxCDF supports it.
*/

#include <string.h>
#include "nc_tests.h"
#include "err_macros.h"
#include "netcdf.h"
#include "nxcdf/nxcdf.h"

#define FILE_NAME "tst_vars2_rename.nc"
#define VAR_NAME "Battle_of_Marathon"
#define RANK_wind 1

int
main(int argc, char **argv)
{
    char too_long_name[NC_MAX_NAME + 2];

    /* Set up a name that is too long for netCDF. */
    memset(too_long_name, 'a', NC_MAX_NAME + 1);
    too_long_name[NC_MAX_NAME + 1] = 0;

    printf("\n*** Testing netcdf-4 variable renames.\n");
    printf("**** testing variable rename on a read-only file...");
    {
        /* NEP port note: adapted from upstream's fill-value block — the
         * rename NC_EPERM check carried over, the fill-value setup
         * reduced to a single variable. */
        int ncid, dimid, varid;

        if (nc_create(FILE_NAME, NC_NXCDF | NC_CLOBBER, &ncid)) ERR;
        if (nc_def_dim(ncid, "d", 4, &dimid)) ERR;
        if (nc_def_var(ncid, VAR_NAME, NC_BYTE, 1, &dimid, &varid)) ERR;
        if (nc_close(ncid)) ERR;

        /* Open the file and check. */
        if (nc_open(FILE_NAME, NC_NXCDF, &ncid)) ERR;

        /* This will not work because file was opened read-only. */
        if (nc_rename_var(ncid, 0, "something_very_new") != NC_EPERM) ERR;
        if (nc_close(ncid)) ERR;
    }
    SUMMARIZE_ERR;
    printf("**** testing simple variable renaming...");
    {
        /* This test contributed by Jeff Whitaker of NOAA - Thanks Jeff! */
        int  ncid, lat_dim, time_dim, lon_dim, wind_id;
        size_t lat_len = 73, time_len = 10, lon_len = 145;
        int cdf_goober[1];

        if (nc_create(FILE_NAME, NC_NXCDF | NC_CLOBBER, &ncid)) ERR;

        /* define dimensions */
        if (nc_def_dim(ncid, "a", lon_len, &lon_dim)) ERR;
        if (nc_def_dim(ncid, "b", lat_len, &lat_dim)) ERR;
        if (nc_def_dim(ncid, "c", time_len, &time_dim)) ERR;

        if (nc_put_att_text(ncid, NC_GLOBAL, "a", 3, "bar")) ERR;
        cdf_goober[0] = 2;
        if (nc_put_att_int(ncid, NC_GLOBAL, "b", NC_INT, 1, cdf_goober)) ERR;

        /* define variables */
        if (nc_def_var(ncid, "aa", NC_FLOAT, RANK_wind, &lon_dim, &wind_id)) ERR;
        if (nc_close(ncid)) ERR;

        if (nc_open(FILE_NAME, NC_NXCDF | NC_WRITE, &ncid)) ERR;

        /* These won't work. */
        if (nc_rename_var(ncid + TEST_VAL_42, 0, "az") != NC_EBADID) ERR;
        if (nc_rename_var(ncid + MILLION, 0, "az") != NC_EBADID) ERR;

        /* Rename the var. */
        if (nc_rename_var(ncid, 0, "az")) ERR;
        if (nc_close(ncid)) ERR;
    }

    SUMMARIZE_ERR;
    printf("**** testing dimension and variable renaming...");
    {
        /* This test based on code contributed by Jeff Whitaker of NOAA
         * - Thanks Jeff! */
        int  ncid, lat_dim, time_dim, lon_dim, wind_id, temp2_id;
        size_t lat_len = 73, time_len = 10, lon_len = 145;
        int wind_dims[RANK_wind], wind_slobber[1], cdf_goober[1];

        if (nc_create(FILE_NAME, NC_NXCDF | NC_CLASSIC_MODEL | NC_CLOBBER, &ncid)) ERR;

        /* define dimensions */
        if (nc_def_dim(ncid, "lon", lon_len, &lon_dim)) ERR;
        if (nc_def_dim(ncid, "lat", lat_len, &lat_dim)) ERR;
        if (nc_def_dim(ncid, "time", time_len, &time_dim)) ERR;

        if (nc_put_att_text(ncid, NC_GLOBAL, "foo", 3, "bar")) ERR;
        cdf_goober[0] = 2;
        if (nc_put_att_int(ncid, NC_GLOBAL, "goober", NC_INT, 1, cdf_goober)) ERR;

        /* define variables */
        wind_dims[0] = lon_dim;
        if (nc_def_var(ncid, "temp", NC_FLOAT, RANK_wind, wind_dims, &wind_id)) ERR;
        if (nc_def_var(ncid, "temp2", NC_FLOAT, RANK_wind, wind_dims, &temp2_id)) ERR;

        if (nc_put_att_text(ncid, wind_id, "bar", 3, "foo")) ERR;
        wind_slobber[0] = 3;
        if (nc_put_att_int(ncid, wind_id, "slobber", NC_INT, 1, wind_slobber)) ERR;
        if (nc_close(ncid)) ERR;

        /* re-open dataset*/
        if (nc_open(FILE_NAME, NC_NXCDF | NC_WRITE, &ncid)) ERR;
        if (nc_inq_dimid(ncid, "lon", &lon_dim)) ERR;

        /* THese won't work due to bad params. */
        if (nc_rename_dim(ncid + MILLION, lon_dim, "longitude") != NC_EBADID) ERR;
        if (nc_rename_dim(ncid + TEST_VAL_42, lon_dim, "longitude") != NC_EBADID) ERR;
        if (nc_rename_dim(ncid, lon_dim, NULL) != NC_EINVAL) ERR;

        /* rename dimension */
        if (nc_rename_dim(ncid, lon_dim, "longitude")) ERR;

        /* These will fail due to bad params. */
        if (nc_inq_varid(ncid + MILLION, "temp", &wind_id) != NC_EBADID) ERR;
        if (nc_inq_varid(ncid + TEST_VAL_42, "temp", &wind_id) != NC_EBADID) ERR;
        if (nc_inq_varid(ncid, NULL, &wind_id) != NC_EINVAL) ERR;
        if (nc_inq_varid(ncid, "not_a_real_name", &wind_id) != NC_ENOTVAR) ERR;
        if (nc_inq_varid(ncid, BAD_NAME, &wind_id) != NC_ENOTVAR) ERR;
        if (nc_inq_varid(ncid, too_long_name, &wind_id) != NC_EMAXNAME) ERR;

        /* Now get the variable ID. */
        if (nc_inq_varid(ncid, "temp", &wind_id)) ERR;

        /* THis also works, pointlessly. */
        if (nc_inq_varid(ncid, "temp", NULL)) ERR;

        /* These won't work due to bad parameters. */
        if (nc_rename_var(ncid + MILLION, wind_id, "wind") != NC_EBADID) ERR;
        if (nc_rename_var(ncid, wind_id + TEST_VAL_42, "wind") != NC_ENOTVAR) ERR;
        if (nc_rename_var(ncid, -TEST_VAL_42, "wind") != NC_ENOTVAR) ERR;
        if (nc_rename_var(ncid, wind_id, BAD_NAME) != NC_EBADNAME) ERR;
        if (nc_rename_var(ncid, wind_id, too_long_name) != NC_EMAXNAME) ERR;
        if (nc_rename_var(ncid, wind_id, "temp2") != NC_ENAMEINUSE) ERR;
        if (nc_rename_var(ncid, wind_id, "windy") != NC_ENOTINDEFINE) ERR;
        if (nc_rename_var(ncid, wind_id, NULL) != NC_EINVAL) ERR;

        /* NEP port note: enabled — upstream leaves this block under
         * "#if 0 ... until netCDF-4 variable renaming is fixed"; nxCDF
         * renames across nc_redef correctly. */
        /* rename variable */
        if (nc_rename_var(ncid, wind_id, "wind")) ERR;
        /* Enter define mode and rename it to something longer. */
        if (nc_redef(ncid)) ERR;
        if (nc_rename_var(ncid, wind_id, "windy")) ERR;
        if (nc_inq_varid(ncid, "windy", &wind_id)) ERR;
        if (nc_close(ncid)) ERR;

        /* Try again without classic. */
        if (nc_create(FILE_NAME, NC_NXCDF | NC_CLOBBER, &ncid)) ERR;

        /* define dimension */
        if (nc_def_dim(ncid, "lon", lon_len, &lon_dim)) ERR;

        /* define variable */
        wind_dims[0] = lon_dim;
        if (nc_def_var(ncid, "temp", NC_FLOAT, RANK_wind, wind_dims, &wind_id)) ERR;
        if (nc_enddef(ncid)) ERR;
        if (nc_rename_var(ncid, wind_id, "windy")) ERR;
        if (nc_close(ncid)) ERR;

    }
    SUMMARIZE_ERR;
    FINAL_RESULTS;
}
