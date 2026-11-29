/**
 * Fun with renames.
 *
 * Some coordinate-variable and dimension renames fail in netcdf-c —
 * netcdf-c's own nc_test4/tst_rename3 leaves them commented out as
 * "should work but does not (yet)". nxCDF performs them correctly,
 * and the results are fully netCDF-4 compatible.
 *
 * This program creates a netCDF-4 file with the netcdf-c
 * backend, opens it with nxCDF, performs a sequence of tricky renames
 * (breaking a coordinate variable, reforming another variable into
 * the coordinate variable, and exchanging two coordinate-variable
 * names across unrelated dimensions), closes the file, and reopens it
 * with plain netcdf-c to confirm everything reads correctly — with no
 * phantom dimensions left behind.
 *
 * @author Edward Hartnett 12/18/26
 */

#include <netcdf.h>
#include <nep.h>
#include "nxcdf/nxcdf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILENAME "fun_renames.nc"
#define NDIM1 1
#define NDIM2 2
#define NX 4
#define NY 4
#define DIM_X_NAME "x"
#define DIM_Y_NAME "y"
#define OLD_X_NAME "old_x"
#define V_NAME "v"
#define TMP_NAME "tmp"
#define DATA_NAME "data"

#define ERRCODE 2
#define ERR(e) {printf("Error: %s\n", nc_strerror(e)); exit(ERRCODE);}

int
main(int argc, char **argv)
{
    int ncid, dimid[NDIM2], varid_x, varid_y, varid_v, varid_data;
    float data[NY][NX], data_in[NY][NX];
    int ndims_in, nvars_in, dimid_in, varid_in;
    int dims_in[NDIM2];
    int x, y, ret;

    printf("Having fun with renames...\n");
    nep_set_log_level(4);
    for (y = 0; y < NY; y++)
        for (x = 0; x < NX; x++)
            data[y][x] = 100.0f + y * NX + x;

    /* Create a plain netCDF-4 file with the netcdf-c backend. */
    printf("\nCreating netCDF-4 file with netcdf-c...\n");
    if ((ret = nc_create(FILENAME, NC_NETCDF4 | NC_CLOBBER, &ncid)))
        ERR(ret);
    if ((ret = nc_def_dim(ncid, DIM_X_NAME, NX, &dimid[0])))
        ERR(ret);
    if ((ret = nc_def_dim(ncid, DIM_Y_NAME, NY, &dimid[1])))
        ERR(ret);

    /* Coordinate vars x and y, a plain var v over dim x, and a data
     * var over both dims. */
    if ((ret = nc_def_var(ncid, DIM_X_NAME, NC_FLOAT, NDIM1, &dimid[0], &varid_x)))
        ERR(ret);
    if ((ret = nc_def_var(ncid, DIM_Y_NAME, NC_FLOAT, NDIM1, &dimid[1], &varid_y)))
        ERR(ret);
    if ((ret = nc_def_var(ncid, V_NAME, NC_FLOAT, NDIM1, &dimid[0], &varid_v)))
        ERR(ret);
    if ((ret = nc_def_var(ncid, DATA_NAME, NC_FLOAT, NDIM2, dimid, &varid_data)))
        ERR(ret);
    if ((ret = nc_put_var_float(ncid, varid_data, &data[0][0])))
        ERR(ret);
    if ((ret = nc_close(ncid)))
        ERR(ret);

    /* Open the netcdf-c file with nxCDF and rename. Each of these
     * operations is disabled in netcdf-c's tst_rename3 as "should
     * work but does not (yet)". */
    printf("\nOpening file with nxCDF and performing tricky renames...\n");
    if ((ret = nc_open(FILENAME, NC_NXCDF | NC_WRITE, &ncid)))
        ERR(ret);
    if ((ret = nc_inq_varid(ncid, DIM_X_NAME, &varid_x)))
        ERR(ret);
    if ((ret = nc_inq_varid(ncid, DIM_Y_NAME, &varid_y)))
        ERR(ret);
    if ((ret = nc_inq_varid(ncid, V_NAME, &varid_v)))
        ERR(ret);

    /* Rename the coordinate var x away: dim x keeps its name and gets
     * a standalone dimension scale; old_x becomes a plain var. */
    printf("Renaming coord var x -> old_x (breaks the link)...\n");
    if ((ret = nc_rename_var(ncid, varid_x, OLD_X_NAME)))
        ERR(ret);
    if ((ret = nc_sync(ncid)))
        ERR(ret);

    /* Rename plain var v onto dim x's name: v becomes the coordinate
     * variable of dimension x. */
    printf("Renaming var v -> x (reforms the coord var)...\n");
    if ((ret = nc_rename_var(ncid, varid_v, DIM_X_NAME)))
        ERR(ret);
    if ((ret = nc_sync(ncid)))
        ERR(ret);

    /* Exchange the names of the two coordinate vars across their
     * unrelated dimensions. Each var keeps the other dim's name as a
     * plain var, via a hidden _nc4_non_coord_ HDF5 link. */
    printf("Exchanging coord var names x <-> y...\n");
    if ((ret = nc_rename_var(ncid, varid_v, TMP_NAME)))
        ERR(ret);
    if ((ret = nc_rename_var(ncid, varid_y, DIM_X_NAME)))
        ERR(ret);
    if ((ret = nc_sync(ncid)))
        ERR(ret);
    if ((ret = nc_rename_var(ncid, varid_v, DIM_Y_NAME)))
        ERR(ret);
    if ((ret = nc_close(ncid)))
        ERR(ret);

    /* Reopen with netcdf-c and check the result: two dims,
     * no phantom dimscales, all vars resolvable, data intact. */
    printf("\nReopening with netcdf-c and verifying...\n");
    if ((ret = nc_open(FILENAME, NC_NETCDF4, &ncid)))
        ERR(ret);

    /* netcdf-c readers must see exactly two dims — no phantom
     * dimension under a renamed var's link name. */
    if ((ret = nc_inq_ndims(ncid, &ndims_in)))
        ERR(ret);
    if (ndims_in != NDIM2) {
        printf("expected %d dims, got %d\n", NDIM2, ndims_in);
        return ERRCODE;
    }
    if ((ret = nc_inq_dimid(ncid, DIM_X_NAME, &dimid_in)))
        ERR(ret);
    if (dimid_in != dimid[0])
        return ERRCODE;
    if ((ret = nc_inq_dimid(ncid, DIM_Y_NAME, &dimid_in)))
        ERR(ret);
    if (dimid_in != dimid[1])
        return ERRCODE;
    if (nc_inq_dimid(ncid, TMP_NAME, &dimid_in) != NC_EBADDIM) {
        printf("phantom dim %s survives!\n", TMP_NAME);
        return ERRCODE;
    }
    if (nc_inq_dimid(ncid, OLD_X_NAME, &dimid_in) != NC_EBADDIM) {
        printf("phantom dim %s survives!\n", OLD_X_NAME);
        return ERRCODE;
    }

    /* Four vars: old_x, x (the former coord var y, still over dim y),
     * y (the former var v, still over dim x), and data. */
    if ((ret = nc_inq_nvars(ncid, &nvars_in)))
        ERR(ret);
    if (nvars_in != 4) {
        printf("expected 4 vars, got %d\n", nvars_in);
        return ERRCODE;
    }
    if ((ret = nc_inq_varid(ncid, OLD_X_NAME, &varid_in)))
        ERR(ret);
    if ((ret = nc_inq_vardimid(ncid, varid_in, dims_in)))
        ERR(ret);
    if (dims_in[0] != dimid[0])
        return ERRCODE;
    if ((ret = nc_inq_varid(ncid, DIM_X_NAME, &varid_in)))
        ERR(ret);
    if ((ret = nc_inq_vardimid(ncid, varid_in, dims_in)))
        ERR(ret);
    if (dims_in[0] != dimid[1])
        return ERRCODE;
    if ((ret = nc_inq_varid(ncid, DIM_Y_NAME, &varid_in)))
        ERR(ret);
    if ((ret = nc_inq_vardimid(ncid, varid_in, dims_in)))
        ERR(ret);
    if (dims_in[0] != dimid[0])
        return ERRCODE;
    if (nc_inq_varid(ncid, TMP_NAME, &varid_in) != NC_ENOTVAR) {
        printf("var %s should not exist\n", TMP_NAME);
        return ERRCODE;
    }
    if (nc_inq_varid(ncid, V_NAME, &varid_in) != NC_ENOTVAR) {
        printf("var %s should not exist\n", V_NAME);
        return ERRCODE;
    }

    /* Read the data var and check values. */
    printf("\nReading and checking data...\n");
    if ((ret = nc_inq_varid(ncid, DATA_NAME, &varid_in)))
        ERR(ret);
    if ((ret = nc_get_var_float(ncid, varid_in, &data_in[0][0])))
        ERR(ret);
    for (y = 0; y < NY; y++)
        for (x = 0; x < NX; x++)
            if (data_in[y][x] != data[y][x]) {
                printf("data mismatch at (%d, %d): got %g expected %g\n",
                       y, x, data_in[y][x], data[y][x]);
                return ERRCODE;
            }

    if ((ret = nc_close(ncid)))
        ERR(ret);
    printf("SUCCESS!\n");
    return 0;
}
