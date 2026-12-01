/**
 * Fun with SWMR: the writer half.
 *
 * SWMR means Single Writer, Multiple Readers. One writer publishes
 * new records while any number of readers watch, without file locks
 * and without anyone re-opening the file. This program is the writer.
 * Run fun_swmr_reader in another process (or use fun_swmr.sh, which
 * launches both) to see the records appear live.
 *
 * The rules for a SWMR writer:
 * - Serial sessions only (no MPI-IO), native nxCDF mode.
 * - The schema must be finished before publishing starts. After
 *   nc_start_swmr_write() the schema and attributes are frozen.
 * - Variables must be fixed-size atomic types: no strings,
 *   references, or user-defined types.
 * - nc_swmr_flush() (or plain nc_sync()) publishes data to readers.
 *   Without a flush, readers see nothing new.
 *
 * @author Edward Hartnett, Intelligent Data Design, Inc.
 */

#include <netcdf.h>
#include <nep.h>
#include "nxcdf/nxcdf.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define FILENAME "fun_swmr.nc"
#define DIM_TIME_NAME "time"
#define VAR_TEMP_NAME "temp"
#define NRECORDS 10
#define SECONDS_BETWEEN_RECORDS 1

#define ERRCODE 2
#define ERR(e) {printf("Error: %s\n", nc_strerror(e)); exit(ERRCODE);}

int
main(int argc, char **argv)
{
    const char *filename = argc > 1 ? argv[1] : FILENAME;
    int ncid, dimid, varid;
    int i, ret;

    printf("Having fun with SWMR: writer starting...\n");

    /* Create the file. Passing NC_SWMR_WRITE at create time means the
     * file becomes a SWMR writer automatically at nc_enddef(), once
     * the schema is committed. */
    if ((ret = nc_create(filename, NC_NXCDF | NC_CLOBBER | NC_SWMR_WRITE,
                         &ncid)))
        ERR(ret);

    /* Define the schema: one unlimited time dimension and one float
     * variable growing along it. This is everything the file will ever
     * contain - after SWMR starts, no new variables or attributes are
     * allowed. */
    if ((ret = nc_def_dim(ncid, DIM_TIME_NAME, NC_UNLIMITED, &dimid)))
        ERR(ret);
    if ((ret = nc_def_var(ncid, VAR_TEMP_NAME, NC_FLOAT, 1, &dimid,
                          &varid)))
        ERR(ret);
    if ((ret = nc_enddef(ncid)))
        ERR(ret);

    /* Publish some records. Each nc_swmr_flush() makes the new record
     * visible to any reader that calls nc_swmr_refresh(). The sleep
     * simulates a real instrument producing data over time. */
    for (i = 0; i < NRECORDS; i++)
    {
        size_t start = (size_t)i, count = 1;
        float value = 98.6f + (float)i / 10;

        if ((ret = nc_put_vara_float(ncid, varid, &start, &count,
                                     &value)))
            ERR(ret);
        if ((ret = nc_swmr_flush(ncid)))
            ERR(ret);
        printf("Published record %d: temp = %.1f\n", i, value);
        sleep(SECONDS_BETWEEN_RECORDS);
    }

    if ((ret = nc_close(ncid)))
        ERR(ret);
    printf("SUCCESS!\n");
    return 0;
}
