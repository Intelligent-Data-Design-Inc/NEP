/* This is part of the netCDF package.
   Copyright 2018 University Corporation for Atmospheric Research/Unidata
   See COPYRIGHT file for conditions of use.

   Test netcdf-4 group code.

   Ed Hartnett

   NEP port note (Sprint 1Z, issue #400): this file carries only the
   nc_rename_grp sections of upstream tst_grps.c — the read-only
   NC_EPERM check and the "simple group rename" block. nc_set_default_format
   is dropped for explicit NC_NXCDF create/open modes; the
   classic-model nc_def_grp rejection is expected as NC_ENOTNC4 (the
   nxCDF classic-model rejection) rather than upstream's NC_ESTRICTNC3.
*/

#include "nc_tests.h"
#include "err_macros.h"
#include "netcdf.h"
#include "nxcdf/nxcdf.h"

#define FILE_NAME "tst_grps_rename.nc"
#define FILE_NAME_CLASSIC_MODEL "tst_grps_rename_classic_model.nc"
#define HENRY_IV "Henry_IV"
#define HENRY_VII "Henry_VII"
#define HENRY_VIII "Henry_VIII"
#define MAX_SIBLING_GROUPS 10

int
main(int argc, char **argv)
{
   printf("\n*** Testing netcdf-4 group rename functions.\n");
   printf("*** testing group rename on a read-only file...");
   {
      int ncid;
      int henry_vii_id;
      int grpid_in[MAX_SIBLING_GROUPS];

      /* Create a file with one group. */
      if (nc_create(FILE_NAME, NC_NXCDF | NC_CLOBBER, &ncid)) ERR;
      if (nc_def_grp(ncid, HENRY_VII, &henry_vii_id)) ERR;
      if (nc_close(ncid)) ERR;

      /* Reopen read-only. */
      if (nc_open(FILE_NAME, NC_NXCDF, &ncid)) ERR;
      if (nc_inq_grps(ncid, NULL, grpid_in)) ERR;

      /* These should fail - file is read-only. */
      if (nc_def_grp(ncid, HENRY_VIII, &henry_vii_id) != NC_EPERM) ERR;
      if (nc_rename_grp(grpid_in[0], HENRY_VIII) != NC_EPERM) ERR;

      /* Close the file. */
      if (nc_close(ncid)) ERR;
   }
   SUMMARIZE_ERR;
   printf("*** testing simple group rename...");
   {
      int ncid, ncid2;
      int grpid_in;
      char name_in[NC_MAX_NAME + 1];
      int henry_vii_id;

      /* Create a classic model file. No groups will be allowed. */
      if (nc_create(FILE_NAME_CLASSIC_MODEL, NC_NXCDF | NC_CLASSIC_MODEL | NC_CLOBBER, &ncid2)) ERR;
      /* NEP port note: nxCDF rejects group creation on a classic-model
       * file with NC_ENOTNC4 (upstream returns NC_ESTRICTNC3). */
      if (nc_def_grp(ncid2, HENRY_VII, &henry_vii_id) != NC_ENOTNC4) ERR;
      if (nc_def_var(ncid2, HENRY_IV, NC_INT, 0, NULL, NULL)) ERR;
      if (nc_close(ncid2)) ERR;

      /* Create a file with one group, a group to contain data about
       * Henry VII. */
      if (nc_create(FILE_NAME, NC_NXCDF | NC_CLOBBER, &ncid)) ERR;
      if (nc_def_var(ncid, HENRY_IV, NC_INT, 0, NULL, NULL)) ERR;

      /* Turn off define mode. It will automatically be turned back on
       * when nc_def_grp is called. */
      if (nc_enddef(ncid)) ERR;
      if (nc_def_grp(ncid, HENRY_VII, &henry_vii_id)) ERR;

      /* Check it out. */
      if (nc_inq_grpname(henry_vii_id, name_in)) ERR;
      if (strcmp(name_in, HENRY_VII)) ERR;

      /* These will not work. */
      if (nc_rename_grp(henry_vii_id, BAD_NAME) != NC_EBADNAME) ERR;
      if (nc_rename_grp(henry_vii_id, HENRY_IV) != NC_ENAMEINUSE) ERR;
      if (nc_rename_grp(ncid, HENRY_IV) != NC_EBADGRPID) ERR;

      /* Rename the group. */
      if (nc_rename_grp(henry_vii_id, HENRY_VIII)) ERR;

      /* Check it out. */
      if (nc_inq_grpname(henry_vii_id, name_in)) ERR;
      if (strcmp(name_in, HENRY_VIII)) ERR;

      /* Close the file. */
      if (nc_close(ncid)) ERR;

      /* Re-open the file. */
      if (nc_open(FILE_NAME, NC_NXCDF | NC_WRITE, &ncid)) ERR;

      /* Check it out. */
      if (nc_inq_grps(ncid, NULL, &grpid_in)) ERR;
      if (nc_inq_grpname(grpid_in, name_in)) ERR;
      if (strcmp(name_in, HENRY_VIII)) ERR;

      /* Rename it. */
      if (nc_rename_grp(grpid_in, HENRY_VII)) ERR;
      if (nc_inq_grpname(grpid_in, name_in)) ERR;
      if (strcmp(name_in, HENRY_VII)) ERR;

      /* Close the file. */
      if (nc_close(ncid)) ERR;
   }
   SUMMARIZE_ERR;
   FINAL_RESULTS;
}
