/**
 * Fun with HDF5 references.
 *
 * An NC_STD_REF variable stores 64-byte reference tokens: little
 * pointers that can identify a variable, a region of a variable, a
 * group, a committed datatype, or an attribute - including objects in
 * entirely different files. This program makes a few references,
 * stores them like ordinary data, reads them back, and follows them.
 *
 * Two lifetimes to keep straight:
 * - A live token is released with nc_ref_free().
 * - A target session from nc_ref_open_target() is released with
 *   nc_close(). Neither affects the other.
 *
 * @author Edward Hartnett, Intelligent Data Design, Inc.
 */

#include <netcdf.h>
#include <nep.h>
#include "nxcdf/nxcdf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define FILENAME "fun_refs.nc"
#define TARGET_FILE "fun_refs_target.nc"
#define DIM_N_NAME "n"
#define NN 4
#define DIM_NREF_NAME "nref"
#define NREFS 2
#define VAR_DATA_NAME "temperature"
#define VAR_REFS_NAME "refs"
#define ATT_UNITS_NAME "units"
#define UNITS_TEXT "K"

#define ERRCODE 2
#define ERR(e) {printf("Error: %s\n", nc_strerror(e)); exit(ERRCODE);}

int
main(void)
{
    int ncid, tncid, dimid, refdimid, varid, refid;
    int obj_type, grpid, target_varid;
    nc_std_ref_t refs[NREFS];
    float data[NN] = {273.15f, 280.0f, 290.5f, 300.1f};
    char cwd[1024], target_abs[1200];
    size_t start[1] = {0}, count[1] = {NREFS};
    int i, ret;

    printf("Having fun with references...\n");

    /* A second file to point into. External references need an
     * absolute filename, because a stored relative name would be
     * reinterpreted against whatever directory the reader happens to
     * be in. */
    if (!getcwd(cwd, sizeof(cwd)))
        return ERRCODE;
    snprintf(target_abs, sizeof(target_abs), "%s/%s", cwd, TARGET_FILE);

    /* First the target file, so the external reference has something
     * real to point at. */
    {
        int pdimid, pvarid;
        float pdata[NN] = {1013.2f, 1010.0f, 1005.7f, 998.4f};

        if ((ret = nc_create(TARGET_FILE, NC_NXCDF | NC_CLOBBER,
                             &tncid)))
            ERR(ret);
        if ((ret = nc_def_dim(tncid, DIM_N_NAME, NN, &pdimid)))
            ERR(ret);
        if ((ret = nc_def_var(tncid, "pressure", NC_FLOAT, 1, &pdimid,
                              &pvarid)))
            ERR(ret);
        if ((ret = nc_put_var_float(tncid, pvarid, pdata)))
            ERR(ret);
        if ((ret = nc_close(tncid)))
            ERR(ret);
    }

    /* --- Make a file containing some data and two reference
     *     tokens: one to our own variable, one to a variable in the
     *     other file. --- */
    printf("\nCreating %s with local and external references...\n",
           FILENAME);
    if ((ret = nc_create(FILENAME, NC_NXCDF | NC_CLOBBER, &ncid)))
        ERR(ret);
    if ((ret = nc_def_dim(ncid, DIM_N_NAME, NN, &dimid)))
        ERR(ret);
    if ((ret = nc_def_var(ncid, VAR_DATA_NAME, NC_FLOAT, 1, &dimid,
                          &varid)))
        ERR(ret);
    if ((ret = nc_put_att_text(ncid, varid, ATT_UNITS_NAME,
                               strlen(UNITS_TEXT), UNITS_TEXT)))
        ERR(ret);

    /* A dimension of reference tokens - NC_STD_REF is an ordinary
     * variable type, so tokens are stored just like floats or ints. */
    if ((ret = nc_def_dim(ncid, DIM_NREF_NAME, NREFS, &refdimid)))
        ERR(ret);
    if ((ret = nc_def_var(ncid, VAR_REFS_NAME, NC_STD_REF, 1, &refdimid,
                          &refid)))
        ERR(ret);
    if ((ret = nc_enddef(ncid)))
        ERR(ret);
    if ((ret = nc_put_var_float(ncid, varid, data)))
        ERR(ret);

    /* Token 0: an object reference to our own temperature variable.
     * The object is identified to HDF5, not just named - the
     * reference still resolves if the variable is later renamed. */
    if ((ret = nc_ref_object(ncid, NC_REF_OBJ_VAR, varid, &refs[0])))
        ERR(ret);

    /* Token 1: an object reference to a variable named "pressure" in
     * the other file. The token stores the absolute filename and the
     * target's identity inside that file. */
    if ((ret = nc_ref_object_ext(ncid, target_abs, "/pressure",
                                 &refs[1])))
        ERR(ret);

    if ((ret = nc_put_vara(ncid, refid, start, count, refs)))
        ERR(ret);
    for (i = 0; i < NREFS; i++)
        if ((ret = nc_ref_free(&refs[i])))
            ERR(ret);
    if ((ret = nc_close(ncid)))
        ERR(ret);

    /* --- Reopen the index file, read the tokens back, and follow
     *     each one to its data. --- */
    printf("\nOpening %s and following the references...\n", FILENAME);
    if ((ret = nc_open(FILENAME, NC_NXCDF | NC_NOWRITE, &ncid)))
        ERR(ret);
    if ((ret = nc_inq_varid(ncid, VAR_REFS_NAME, &refid)))
        ERR(ret);
    memset(refs, 0, sizeof(refs));
    if ((ret = nc_get_vara(ncid, refid, start, count, refs)))
        ERR(ret);

    for (i = 0; i < NREFS; i++)
    {
        int kind;
        float values[NN];
        char vname[NC_MAX_NAME + 1];

        if ((ret = nc_ref_get_type(&refs[i], &kind)))
            ERR(ret);
        printf("token %d: type %d ", i, kind);

        if (i == 0)
        {
            /* Local reference: resolve it on this same session. */
            if ((ret = nc_deref_object(ncid, &refs[i], &obj_type,
                                       &grpid, &target_varid)))
                ERR(ret);
        }
        else
        {
            /* External reference: open the token's file first. This
             * returns a brand-new, caller-owned session - resolve the
             * token against it, then close it separately. */
            if ((ret = nc_ref_open_target(ncid, &refs[i], &tncid)))
                ERR(ret);
            if ((ret = nc_deref_object(tncid, &refs[i], &obj_type,
                                       &grpid, &target_varid)))
                ERR(ret);
        }

        if (obj_type == NC_REF_OBJ_VAR)
        {
            if ((ret = nc_inq_varname(grpid, target_varid, vname)))
                ERR(ret);
            if ((ret = nc_get_var_float(grpid, target_varid, values)))
                ERR(ret);
            printf("-> var %s, first value %.2f\n", vname, values[0]);
        }

        if (i == 1 && (ret = nc_close(tncid)))
            ERR(ret);
        if ((ret = nc_ref_free(&refs[i])))
            ERR(ret);
    }

    if ((ret = nc_close(ncid)))
        ERR(ret);
    printf("SUCCESS!\n");
    return 0;
}
