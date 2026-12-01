/**
 * Fun with remote references.
 *
 * A remote reference is not an HDF5 token at all: it is a convention.
 * You store two strings - a URL and an object path - and
 * nc_ref_open_remote() resolves the pair into an ordinary, read-only
 * NetCDF session on the remote dataset. The file acts as a catalog of
 * remote data without copying a byte of it.
 *
 * The URL can be anything the installed netcdf-c can open: an OPeNDAP
 * DAP2 or DAP4 dataset, or an NCZarr store. Pass a URL as the first
 * argument to resolve a real remote object; with no arguments the
 * program demonstrates the storage convention only.
 *
 * @author Edward Hartnett, Intelligent Data Design, Inc.
 */

#include <netcdf.h>
#include <nep.h>
#include "nxcdf/nxcdf.h"
#include "nep_meta.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILENAME "fun_remote_refs.nc"
#define DIM_NREF_NAME "nref"
#define NREFS 1
#define VAR_URL_NAME "ref_url"
#define VAR_PATH_NAME "ref_path"

#define ERRCODE 2
#define ERR(e) {printf("Error: %s\n", nc_strerror(e)); exit(ERRCODE);}

int
main(int argc, char **argv)
{
    const char *url = argc > 1 ? argv[1] : "";
    const char *path = argc > 2 ? argv[2] : "/";
    int ncid, dimid, urlid, pathid;
    char *url_in[1] = {NULL}, *path_in[1] = {NULL};
    int ret;

    printf("Having fun with remote references...\n");

    /* Store the (URL, object path) pair as two NC_STRING variables.
     * Any string-carrying variables or attributes work; no names are
     * reserved. */
    printf("\nStoring a remote reference in %s...\n", FILENAME);
    if ((ret = nc_create(FILENAME, NC_NXCDF | NC_CLOBBER, &ncid)))
        ERR(ret);
    if ((ret = nc_def_dim(ncid, DIM_NREF_NAME, NREFS, &dimid)))
        ERR(ret);
    if ((ret = nc_def_var(ncid, VAR_URL_NAME, NC_STRING, 1, &dimid,
                          &urlid)))
        ERR(ret);
    if ((ret = nc_def_var(ncid, VAR_PATH_NAME, NC_STRING, 1, &dimid,
                          &pathid)))
        ERR(ret);
    if ((ret = nc_enddef(ncid)))
        ERR(ret);
    {
        const char *u[1] = {url};
        const char *p[1] = {path};

        if ((ret = nc_put_var_string(ncid, urlid, u)))
            ERR(ret);
        if ((ret = nc_put_var_string(ncid, pathid, p)))
            ERR(ret);
    }
    if ((ret = nc_close(ncid)))
        ERR(ret);

    /* Reopen and read the pair back. */
    printf("\nReading the reference back...\n");
    if ((ret = nc_open(FILENAME, NC_NXCDF | NC_NOWRITE, &ncid)))
        ERR(ret);
    if ((ret = nc_inq_varid(ncid, VAR_URL_NAME, &urlid)))
        ERR(ret);
    if ((ret = nc_inq_varid(ncid, VAR_PATH_NAME, &pathid)))
        ERR(ret);
    if ((ret = nc_get_var_string(ncid, urlid, url_in)))
        ERR(ret);
    if ((ret = nc_get_var_string(ncid, pathid, path_in)))
        ERR(ret);
    printf("URL: %s\nobject path: %s\n", url_in[0], path_in[0]);

#if NEP_HAS_REMOTE_REFS
    if (strlen(url_in[0]))
    {
        /* Resolve the reference: open the URL and find the object in
         * one call. The returned session is an ordinary NetCDF ID -
         * keep it open to read data or resolve more paths on it, and
         * close it yourself when done. */
        int target_ncid, kind, objid;
        char att_name[NC_MAX_NAME + 1] = "";

        printf("\nResolving the remote reference...\n");
        if ((ret = nc_ref_open_remote(ncid, url_in[0], path_in[0],
                                      &target_ncid, &kind, &objid,
                                      att_name, sizeof(att_name))))
            ERR(ret);
        if (kind == NC_REF_OBJ_VAR)
            printf("resolved a variable, varid %d\n", objid);
        else if (kind == NC_REF_OBJ_GRP)
            printf("resolved a group, ncid %d\n", objid);
        else if (kind == NC_REF_OBJ_ATT)
            printf("resolved attribute '%s' (owner id %d)\n",
                   att_name, objid);
        if ((ret = nc_close(target_ncid)))
            ERR(ret);
    }
    else
    {
        printf("\nNo URL given; storage convention verified. Pass a "
               "DAP or NCZarr URL to resolve a remote object.\n");
    }
#else
    printf("\nNEP was built without NEP_ENABLE_REMOTE_REFS; remote "
           "resolution is unavailable. The stored (URL, path) pair "
           "still works as a catalog convention.\n");
#endif

    /* String reads hand back caller-owned buffers. */
    if ((ret = nc_free_string(1, url_in)))
        ERR(ret);
    if ((ret = nc_free_string(1, path_in)))
        ERR(ret);
    if ((ret = nc_close(ncid)))
        ERR(ret);
    printf("SUCCESS!\n");
    return 0;
}
