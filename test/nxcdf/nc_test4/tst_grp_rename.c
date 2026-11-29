/*! \file

Copyright 2018 University Corporation for Atmospheric Research/Unidata.
See \ref copyright file for more info.

*/

/*
 * Test group renaming in nxCDF. This is a port of upstream
 * nc_test4's renamegroup utility and run_grp_rename.sh script,
 * folded into a single C test so it needs no ncgen/ncdump utilities.
 *
 * The script built tst_grp_rename.nc (root vlen var v1(d2); group
 * "inner" holding compound type c_t, dim d3=3, var vc(d3), and child
 * group "inner_inner" with dim d3=4), renamed inner/inner_inner and
 * then inner, compared ncdump output with a reference CDL, and
 * checked that renaming "/" fails. This test builds the same
 * structure in code, performs the same renames, and verifies the
 * post-rename tree — types, dims, vars, and data — through the
 * NetCDF API.
 *
 * Ed Hartnett
 */

/* NEP port note: opens and creates use NC_NXCDF; the reference-CDL
 * diff is replaced by API assertions. */

#include "nxcdf/nxcdf.h"
#include "nc_tests.h"

#define TEST_NAME "tst_grp_rename"
#define FILE_NAME "tst_grp_rename.nc"

/* Compound type matching c_t { int f1; float f2; }. */
typedef struct {
   int f1;
   float f2;
} c_t;

int
main(int argc, char **argv)
{
   fprintf(stderr,"*** Testing group renames (port of run_grp_rename).\n");

   fprintf(stderr,"*** renaming nested groups holding committed types...");
   {
      int ncid, grpid, inner, inner_inner, dimid;
      nc_type vlen_t, c_t_type;
      int v1id, vcid;
      nc_vlen_t v1_data[2] = {{0, NULL}, {0, NULL}};
      nc_vlen_t v1_in[2];
      c_t vc_data[3] = {{0, 0.0f}, {0, 0.0f}, {0, 0.0f}};
      c_t vc_in[3];
      nc_type type_in;
      size_t len_in;
      int i;

      /* Build the structure the script described in CDL. */
      if (nc_create(FILE_NAME, NC_NXCDF | NC_CLOBBER, &ncid)) ERR;
      if (nc_def_vlen(ncid, "vlen_t", NC_INT, &vlen_t)) ERR;
      if (nc_def_dim(ncid, "d2", 2, &dimid)) ERR;
      if (nc_def_var(ncid, "v1", vlen_t, 1, &dimid, &v1id)) ERR;
      if (nc_def_grp(ncid, "inner", &inner)) ERR;
      if (nc_def_compound(inner, sizeof(c_t), "c_t", &c_t_type)) ERR;
      if (nc_insert_compound(inner, c_t_type, "f1", NC_COMPOUND_OFFSET(c_t, f1), NC_INT)) ERR;
      if (nc_insert_compound(inner, c_t_type, "f2", NC_COMPOUND_OFFSET(c_t, f2), NC_FLOAT)) ERR;
      if (nc_def_dim(inner, "d3", 3, &dimid)) ERR;
      if (nc_def_var(inner, "vc", c_t_type, 1, &dimid, &vcid)) ERR;
      if (nc_def_grp(inner, "inner_inner", &inner_inner)) ERR;
      if (nc_def_dim(inner_inner, "d3", 4, &dimid)) ERR;
      if (nc_enddef(ncid)) ERR;
      if (nc_put_var(ncid, v1id, v1_data)) ERR;
      if (nc_put_var(inner, vcid, vc_data)) ERR;
      if (nc_close(ncid)) ERR;

      /* Rename the second-level group, then the first-level group,
       * exactly as the script did through the renamegroup utility. */
      if (nc_open(FILE_NAME, NC_NXCDF | NC_WRITE, &ncid)) ERR;
      if (nc_inq_grp_full_ncid(ncid, "inner/inner_inner", &grpid)) ERR;
      if (nc_rename_grp(grpid, "inner_renamed")) ERR;
      if (nc_inq_grp_full_ncid(ncid, "inner", &grpid)) ERR;
      if (nc_rename_grp(grpid, "renamed")) ERR;
      if (nc_close(ncid)) ERR;

      /* Verify the post-rename tree — replaces the script's ncdump
       * diff against ref_grp_rename.cdl. */
      if (nc_open(FILE_NAME, NC_NXCDF | NC_NOWRITE, &ncid)) ERR;
      if (nc_inq_grp_full_ncid(ncid, "/renamed/inner_renamed", &inner_inner)) ERR;
      if (nc_inq_dimid(inner_inner, "d3", &dimid)) ERR;
      if (nc_inq_dimlen(inner_inner, dimid, &len_in)) ERR;
      if (len_in != 4) ERR;
      if (nc_inq_grp_full_ncid(ncid, "/renamed", &inner)) ERR;
      if (nc_inq_dimid(inner, "d3", &dimid)) ERR;
      if (nc_inq_dimlen(inner, dimid, &len_in)) ERR;
      if (len_in != 3) ERR;

      /* The compound type and its var ride along with the rename. */
      if (nc_inq_varid(inner, "vc", &vcid)) ERR;
      if (nc_inq_vartype(inner, vcid, &type_in)) ERR;
      if (nc_inq_compound(inner, type_in, NULL, NULL, NULL)) ERR;
      if (nc_get_var(inner, vcid, vc_in)) ERR;
      for (i = 0; i < 3; i++)
         if (vc_in[i].f1 != 0 || vc_in[i].f2 != 0.0f) ERR;

      /* The root vlen type and var are untouched; data intact. */
      if (nc_inq_varid(ncid, "v1", &v1id)) ERR;
      if (nc_inq_vartype(ncid, v1id, &type_in)) ERR;
      if (nc_inq_vlen(ncid, type_in, NULL, NULL, NULL)) ERR;
      if (nc_get_var(ncid, v1id, v1_in)) ERR;
      for (i = 0; i < 2; i++) {
         if (v1_in[i].len != 0) ERR;
         if (nc_free_vlen(&v1_in[i])) ERR;
      }
      if (nc_close(ncid)) ERR;
   }
   SUMMARIZE_ERR;

   fprintf(stderr,"*** renaming the root group fails...");
   {
      int ncid;

      /* NEP port note: upstream resolves "/" through
       * nc_inq_grp_full_ncid; here the file ncid is used directly,
       * matching the NC_EBADGRPID check in tst_nxcdf_rename. */
      if (nc_open(FILE_NAME, NC_NXCDF | NC_WRITE, &ncid)) ERR;
      if (nc_rename_grp(ncid, "rootgroup") != NC_EBADGRPID) ERR;
      if (nc_close(ncid)) ERR;
   }
   SUMMARIZE_ERR;
   FINAL_RESULTS;
}
