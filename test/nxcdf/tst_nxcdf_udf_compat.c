/* UDF9 selection and public recursive copy/reclaim compatibility.
 * Author: Edward Hartnett, Intelligent Data Design, Inc.
 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netcdf.h>
#include <netcdf_dispatch.h>
#include "nxcdf/nxcdf.h"

#define CHECK(call) do { int status = (call); if (status) { \
    fprintf(stderr, "%s:%d: %s: %s\n", __FILE__, __LINE__, #call, nc_strerror(status)); \
    ret = 1; goto done; } } while (0)
#define REQUIRE(expr) do { if (!(expr)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); \
    ret = 1; goto done; } } while (0)

struct record {
    char *names[2];
    nc_vlen_t nested;
};

static int
same_record(const struct record *a, const struct record *b)
{
    if (strcmp(a->names[0], b->names[0]) || strcmp(a->names[1], b->names[1]) ||
        a->nested.len != b->nested.len)
        return 0;
    for (size_t i = 0; i < a->nested.len; i++) {
        const nc_vlen_t *x = (const nc_vlen_t *)a->nested.p + i;
        const nc_vlen_t *y = (const nc_vlen_t *)b->nested.p + i;
        if (x->len != y->len || (x->len && memcmp(x->p, y->p, x->len * sizeof(int))))
            return 0;
    }
    return 1;
}

static int
roundtrip(int mode)
{
    int ret = 0, n = -1, upstream = -1, g = -1, v, format, flags, dims[1] = {2};
    int numbers[3] = {17, -4, 93}, value = 7, result = 0;
    nc_type base = NC_NAT, nested, record = NC_NAT, enumeration, opaque, fixed;
    nc_vlen_t leaves[2] = {{3, numbers}, {0, NULL}};
    struct record source = {{"first", "second"}, {2, leaves}};
    struct record copy = {0}, got = {0}, fill = {0};
    void *allocated = NULL, *flat = NULL;
    unsigned char blob[3] = {1, 2, 3}, blob_out[3] = {0};
    float point[2] = {1.5f, -2.5f}, point_out[2] = {0};
    int enum_out = 0;
    unsigned short half = 0x3c00;

    CHECK(nc_create("upstream.nc", NC_NETCDF4, &upstream));
    CHECK(nc_def_opaque(upstream, 3, "different_first_type", &opaque));
    CHECK(nc_put_att(upstream, NC_GLOBAL, "blob", opaque, 1, blob));
    CHECK(nc_create("udf.nc", NC_NXCDF | mode, &n));
    CHECK(nc_inq_format(n, &format));
    REQUIRE(format == NC_FORMAT_NETCDF4);
    CHECK(nc_inq_format_extended(n, &format, &flags));
    REQUIRE(format == NC_FORMATX_NXCDF && (flags & NC_NXCDF) == NC_NXCDF);
    CHECK(nc_inq_format_extended(upstream, &format, NULL));
    REQUIRE(format == NC_FORMATX_NC_HDF5);
    CHECK(nc_def_grp(n, "child", &g));
    CHECK(nc_def_vlen(g, "ints", NC_INT, &base));
    CHECK(nc_def_vlen(g, "nested", base, &nested));
    CHECK(nc_def_compound(g, sizeof(struct record), "record", &record));
    CHECK(nc_insert_array_compound(g, record, "names", offsetof(struct record, names), NC_STRING, 1, dims));
    CHECK(nc_insert_compound(g, record, "nested", offsetof(struct record, nested), nested));
    CHECK(nc_def_var(g, "values", record, 0, NULL, &v));
    CHECK(nc_def_var_fill(g, v, 0, &source));
    CHECK(nc_put_att(g, NC_GLOBAL, "record", record, 1, &source));
    CHECK(nc_put_att(g, NC_GLOBAL, "record", record, 1, &source));
    CHECK(nc_rename_att(g, NC_GLOBAL, "record", "renamed"));
    CHECK(nc_del_att(g, NC_GLOBAL, "renamed"));
    CHECK(nc_put_att(g, NC_GLOBAL, "record", record, 1, &source));
    CHECK(nc_def_enum(g, NC_INT, "choice", &enumeration));
    CHECK(nc_insert_enum(g, enumeration, "seven", &value));
    CHECK(nc_def_opaque(g, 3, "blob", &opaque));
    CHECK(nc_def_compound(g, sizeof(point), "point", &fixed));
    CHECK(nc_insert_array_compound(g, fixed, "xy", 0, NC_FLOAT, 1, dims));
    CHECK(nc_enddef(n));
    CHECK(nc_copy_data(g, enumeration, &value, 1, &enum_out));
    REQUIRE(enum_out == value);
    CHECK(nc_reclaim_data(g, enumeration, &enum_out, 1));
    CHECK(nc_copy_data(g, opaque, blob, 1, blob_out));
    REQUIRE(!memcmp(blob, blob_out, sizeof(blob)));
    CHECK(nc_reclaim_data(g, opaque, blob_out, 1));
    CHECK(nc_copy_data_all(g, fixed, point, 1, &flat));
    memcpy(point_out, flat, sizeof(point_out));
    REQUIRE(!memcmp(point, point_out, sizeof(point)));
    CHECK(nc_reclaim_data_all(g, fixed, flat, 1));
    flat = NULL;
    CHECK(nc_copy_data(g, record, &source, 1, &copy));
    REQUIRE(same_record(&source, &copy));
    REQUIRE(copy.names[0] != source.names[0] && copy.nested.p != source.nested.p);
    ((int *)((nc_vlen_t *)copy.nested.p)[0].p)[0] = 99;
    REQUIRE(numbers[0] == 17);
    CHECK(nc_reclaim_data(g, record, &copy, 1));
    memset(&copy, 0, sizeof(copy));
    CHECK(nc_copy_data_all(g, record, &source, 1, &allocated));
    REQUIRE(same_record(&source, allocated));
    CHECK(nc_reclaim_data_all(g, record, allocated, 1));
    allocated = NULL;
    CHECK(nc_get_var(g, v, &fill));
    REQUIRE(same_record(&source, &fill));
    CHECK(nc_reclaim_data(g, record, &fill, 1));
    memset(&fill, 0, sizeof(fill));
    CHECK(nc_put_var(g, v, &source));
    CHECK(nc_close(n));
    n = -1;
    CHECK(nc_get_att(upstream, NC_GLOBAL, "blob", blob_out));
    REQUIRE(!memcmp(blob, blob_out, sizeof(blob)));
    CHECK(nc_close(upstream));
    upstream = -1;
    CHECK(nc_open("udf.nc", NC_NXCDF | NC_WRITE, &n));
    CHECK(nc_inq_format_extended(n, &format, &flags));
    REQUIRE(format == NC_FORMATX_NXCDF && (flags & NC_NXCDF) == NC_NXCDF);
    CHECK(nc_inq_ncid(n, "child", &g));
    CHECK(nc_inq_typeid(g, "record", &record));
    CHECK(nc_inq_varid(g, "values", &v));
    CHECK(nc_get_var(g, v, &got));
    REQUIRE(same_record(&source, &got));
    CHECK(nc_get_att(g, NC_GLOBAL, "record", &copy));
    REQUIRE(same_record(&source, &copy) && copy.names[0] != got.names[0]);
    CHECK(nc_inq_var_fill(g, v, NULL, &fill));
    REQUIRE(same_record(&source, &fill));
    CHECK(nc_put_att_int(g, NC_GLOBAL, "ordinary", NC_INT, 1, &value));
    CHECK(nc_get_att_int(g, NC_GLOBAL, "ordinary", &result));
    REQUIRE(result == value);
    if (!mode) {
        CHECK(nc_put_att(g, NC_GLOBAL, "half", NC_FLOAT16, 1, &half));
        CHECK(nc_put_att(g, NC_GLOBAL, "half", NC_FLOAT16, 1, &half));
        CHECK(nc_del_att(g, NC_GLOBAL, "half"));
        CHECK(nc_put_att(g, NC_GLOBAL, "half", NC_FLOAT16, 1, &half));
    }
done:
    if (n >= 0) {
        if (record != NC_NAT) {
            if (allocated) nc_reclaim_data_all(g, record, allocated, 1);
            nc_reclaim_data(g, record, &copy, 1);
            nc_reclaim_data(g, record, &got, 1);
            nc_reclaim_data(g, record, &fill, 1);
        }
        if (flat) nc_reclaim_data_all(g, fixed, flat, 1);
        if (nc_close(n)) ret = 1;
    }
    if (upstream >= 0 && nc_close(upstream)) ret = 1;
    return ret;
}

int
main(void)
{
    NC_Dispatch *registered = NULL, *other = NULL, *after = NULL;
    if (nc_initialize() || nc_inq_user_format(NC_UDF0, &other, NULL)) return 1;
    NC_Dispatch *dispatch = NC_NXCDF_initialize();
    if (!dispatch || nc_inq_user_format(NC_NXCDF, &registered, NULL) ||
        registered != dispatch || nc_inq_user_format(NC_UDF0, &after, NULL) || after != other)
        return 1;
    for (int repeat = 0; repeat < 3; repeat++)
        if (roundtrip(0) || roundtrip(NC_NETCDF4_MODEL)) return 1;
    puts("OK: UDF9 public format and recursive copy/reclaim compatibility");
    return 0;
}
