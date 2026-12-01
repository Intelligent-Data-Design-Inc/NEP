/**
 * Fun with complex numbers.
 *
 * nxCDF maps NC_COMPLEX and NC_DOUBLECOMPLEX onto HDF5's native
 * complex datatypes: 8-byte and 16-byte pairs of floats. A netCDF
 * variable of one of these types reads and writes like any other -
 * the only new part is the C layout of the values.
 *
 * Note: a user compound type that happens to have real and imaginary
 * members is still a compound, not a complex number. Only the
 * NC_COMPLEX types get the native HDF5 complex storage.
 *
 * @author Edward Hartnett, Intelligent Data Design, Inc.
 */

#include <netcdf.h>
#include <nep.h>
#include "nxcdf/nxcdf.h"
#include <stdio.h>
#include <stdlib.h>

#define FILENAME "fun_complex.nc"
#define DIM_N_NAME "n"
#define NN 4
#define VAR_Z_NAME "signal"
#define VAR_W_NAME "spectrum"

#define ERRCODE 2
#define ERR(e) {printf("Error: %s\n", nc_strerror(e)); exit(ERRCODE);}

int
main(void)
{
    int ncid, dimid, varid_z, varid_w;
    /* An NC_COMPLEX value is two consecutive floats: real, imaginary. */
    float z[NN][2] = {{1.0f, 2.0f}, {3.0f, -1.0f},
                      {0.0f, 4.5f}, {-2.0f, 0.25f}};
    /* NC_DOUBLECOMPLEX is two consecutive doubles. */
    double w[NN][2] = {{1.0, 0.5}, {2.0, 1.5},
                       {3.0, 2.5}, {4.0, 3.5}};
    float z_in[NN][2];
    int i, ret;

    printf("Having fun with complex types...\n");

    /* Create the file with one var of each complex type. */
    printf("\nCreating %s with complex vars...\n", FILENAME);
    if ((ret = nc_create(FILENAME, NC_NXCDF | NC_CLOBBER, &ncid)))
        ERR(ret);
    if ((ret = nc_def_dim(ncid, DIM_N_NAME, NN, &dimid)))
        ERR(ret);
    if ((ret = nc_def_var(ncid, VAR_Z_NAME, NC_COMPLEX, 1, &dimid,
                          &varid_z)))
        ERR(ret);
    if ((ret = nc_def_var(ncid, VAR_W_NAME, NC_DOUBLECOMPLEX, 1,
                          &dimid, &varid_w)))
        ERR(ret);
    if ((ret = nc_enddef(ncid)))
        ERR(ret);

    /* Write the data as raw byte buffers: each element is a
     * real/imaginary pair. */
    if ((ret = nc_put_var(ncid, varid_z, z)))
        ERR(ret);
    if ((ret = nc_put_var(ncid, varid_w, w)))
        ERR(ret);
    if ((ret = nc_close(ncid)))
        ERR(ret);

    /* Reopen and read back. */
    printf("\nReading the complex data back...\n");
    if ((ret = nc_open(FILENAME, NC_NXCDF | NC_NOWRITE, &ncid)))
        ERR(ret);
    if ((ret = nc_inq_varid(ncid, VAR_Z_NAME, &varid_z)))
        ERR(ret);
    if ((ret = nc_get_var(ncid, varid_z, z_in)))
        ERR(ret);
    for (i = 0; i < NN; i++)
    {
        printf("signal[%d] = %.2f %+.2fi\n", i, z_in[i][0], z_in[i][1]);
        if (z_in[i][0] != z[i][0] || z_in[i][1] != z[i][1])
            return ERRCODE;
    }

    if ((ret = nc_close(ncid)))
        ERR(ret);
    printf("SUCCESS!\n");
    return 0;
}
