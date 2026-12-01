/**
 * Fun with SWMR: the reader half.
 *
 * This program watches fun_swmr.nc while fun_swmr_writer is still
 * appending to it. It opens with the NC_SWMR_READ flag and calls
 * nc_swmr_refresh() to see each new record the writer publishes, all
 * without re-opening the file.
 *
 * The rules for a SWMR reader:
 * - Open read-only with NC_SWMR_READ, in a serial session.
 * - The schema you see at open is the schema you get: refresh shows
 *   new data, never new variables.
 * - The file needs HDF5 superblock v3, which nxCDF native-mode files
 *   always have.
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
#define MAX_TRIES 30
#define SECONDS_BETWEEN_TRIES 1

#define ERRCODE 2
#define ERR(e) {printf("Error: %s\n", nc_strerror(e)); exit(ERRCODE);}

int
main(int argc, char **argv)
{
    const char *filename = argc > 1 ? argv[1] : FILENAME;
    int ncid = -1, dimid, varid;
    size_t seen = 0, nrecords;
    int try, ret;

    printf("Having fun with SWMR: reader starting...\n");

    /* The writer may take a moment to create the file and commit its
     * schema, so retry the open until the file appears. */
    for (try = 0; try < MAX_TRIES; try++)
    {
        ret = nc_open(filename, NC_NXCDF | NC_SWMR_READ, &ncid);
        if (ret == NC_NOERR)
            break;
        sleep(SECONDS_BETWEEN_TRIES);
    }
    if (ret)
        ERR(ret);

    if ((ret = nc_inq_dimid(ncid, DIM_TIME_NAME, &dimid)))
        ERR(ret);
    if ((ret = nc_inq_varid(ncid, VAR_TEMP_NAME, &varid)))
        ERR(ret);

    /* Poll until all the writer's records have shown up. Each
     * nc_swmr_refresh() pulls the latest published data into view;
     * without it we would see the file frozen as it was at open. */
    for (try = 0; try < MAX_TRIES && seen < NRECORDS; try++)
    {
        size_t start, count;

        if ((ret = nc_swmr_refresh(ncid)))
            ERR(ret);
        if ((ret = nc_inq_dimlen(ncid, dimid, &nrecords)))
            ERR(ret);

        /* Print the records that are new since last time. */
        for (start = seen; start < nrecords; start++)
        {
            float value;

            count = 1;
            if ((ret = nc_get_vara_float(ncid, varid, &start, &count,
                                         &value)))
                ERR(ret);
            printf("Saw record %d: temp = %.1f\n", (int)start, value);
        }
        seen = nrecords;
        if (seen < NRECORDS)
            sleep(SECONDS_BETWEEN_TRIES);
    }

    if (seen != NRECORDS)
    {
        printf("Expected %d records, saw %d\n", NRECORDS, (int)seen);
        return ERRCODE;
    }

    if ((ret = nc_close(ncid)))
        ERR(ret);
    printf("SUCCESS!\n");
    return 0;
}
