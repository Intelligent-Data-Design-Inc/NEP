# Build file for the nxCDF test directory.

if(HAVE_NXCDF)
    add_executable(tst_nxcdf_udf_compat tst_nxcdf_udf_compat.c)
    target_link_libraries(tst_nxcdf_udf_compat PRIVATE ncnxcdf ${NETCDF_LIBRARIES})
    target_include_directories(tst_nxcdf_udf_compat PRIVATE ${NETCDF_INCLUDE_DIRS})
    file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/udf_compat)
    add_test(NAME tst_nxcdf_udf_compat COMMAND tst_nxcdf_udf_compat)
    set_tests_properties(tst_nxcdf_udf_compat PROPERTIES
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/udf_compat
        LABELS nxcdf_compat
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
    add_executable(tst_nxcdf_swmr tst_nxcdf_swmr.c)
    target_link_libraries(tst_nxcdf_swmr PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_swmr PRIVATE ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_executable(tst_nxcdf_swmr_reader tst_nxcdf_swmr_reader.c)
    add_dependencies(tst_nxcdf_swmr tst_nxcdf_swmr_reader)
    target_link_libraries(tst_nxcdf_swmr_reader PRIVATE ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_swmr_reader PRIVATE ${HDF5_INCLUDE_DIRS})
    add_executable(tst_nxcdf_swmr_nep_reader tst_nxcdf_swmr_nep_reader.c)
    add_dependencies(tst_nxcdf_swmr tst_nxcdf_swmr_nep_reader)
    target_link_libraries(tst_nxcdf_swmr_nep_reader PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_swmr_nep_reader PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/swmr)
    add_test(NAME tst_nxcdf_swmr COMMAND tst_nxcdf_swmr $<TARGET_FILE:tst_nxcdf_swmr_reader> $<TARGET_FILE:tst_nxcdf_swmr_nep_reader>)
    set_tests_properties(tst_nxcdf_swmr PROPERTIES
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/swmr
        LABELS nxcdf_swmr TIMEOUT 180
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
    add_executable(tst_nxcdf_string tst_nxcdf_string.c)
    target_link_libraries(tst_nxcdf_string PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_string PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/string)
    add_test(NAME tst_nxcdf_string COMMAND tst_nxcdf_string)
    set_tests_properties(tst_nxcdf_string PROPERTIES
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/string
        LABELS nxcdf_strings
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
    foreach(control IN ITEMS fill_mode cache provenance)
        set(target tst_nxcdf_${control})
        add_executable(${target} ${target}.c)
        target_link_libraries(${target} PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
        target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
        file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${control})
        add_test(NAME ${target} COMMAND ${target})
        set_tests_properties(${target} PROPERTIES
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${control}
            LABELS nxcdf_controls
            ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
    endforeach()
    add_executable(tst_nxcdf_range tst_nxcdf_range.c)
    target_link_libraries(tst_nxcdf_range PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES} m)
    target_include_directories(tst_nxcdf_range PRIVATE ${NETCDF_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_range COMMAND tst_nxcdf_range)
    set_tests_properties(tst_nxcdf_range PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
    add_executable(tst_nxcdf_internal_convert tst_nxcdf_internal_convert.c)
    target_link_libraries(tst_nxcdf_internal_convert PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES} m)
    target_include_directories(tst_nxcdf_internal_convert PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_internal_convert COMMAND tst_nxcdf_internal_convert)
    set_tests_properties(tst_nxcdf_internal_convert PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
    add_executable(tst_nxcdf_dispatch tst_nxcdf_dispatch.c)
    target_link_libraries(tst_nxcdf_dispatch PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_dispatch PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_dispatch COMMAND tst_nxcdf_dispatch)
    set_tests_properties(tst_nxcdf_dispatch PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_file tst_nxcdf_file.c)
    target_link_libraries(tst_nxcdf_file PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_file PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_file COMMAND tst_nxcdf_file)
    set_tests_properties(tst_nxcdf_file PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_autoload tst_nxcdf_autoload.c)
    target_link_libraries(tst_nxcdf_autoload PRIVATE ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_autoload PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_autoload COMMAND tst_nxcdf_autoload)
    set_tests_properties(tst_nxcdf_autoload PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_meta tst_nxcdf_meta.c)
    target_link_libraries(tst_nxcdf_meta PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_meta PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_meta COMMAND tst_nxcdf_meta)
    set_tests_properties(tst_nxcdf_meta PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_var tst_nxcdf_var.c)
    target_link_libraries(tst_nxcdf_var PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_var PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_var COMMAND tst_nxcdf_var)
    set_tests_properties(tst_nxcdf_var PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_group tst_nxcdf_group.c)
    target_link_libraries(tst_nxcdf_group PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_group PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_group COMMAND tst_nxcdf_group)
    set_tests_properties(tst_nxcdf_group PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_setters tst_nxcdf_setters.c)
    target_link_libraries(tst_nxcdf_setters PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_setters PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_setters COMMAND tst_nxcdf_setters)
    set_tests_properties(tst_nxcdf_setters PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_chunking tst_nxcdf_chunking.c)
    target_link_libraries(tst_nxcdf_chunking PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_chunking PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_chunking COMMAND tst_nxcdf_chunking)
    set_tests_properties(tst_nxcdf_chunking PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_filter tst_nxcdf_filter.c)
    target_link_libraries(tst_nxcdf_filter PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_filter PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_filter COMMAND tst_nxcdf_filter)
    set_tests_properties(tst_nxcdf_filter PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_open tst_nxcdf_open.c)
    target_link_libraries(tst_nxcdf_open PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_open PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_open COMMAND tst_nxcdf_open)
    set_tests_properties(tst_nxcdf_open PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_rename tst_nxcdf_rename.c)
    target_link_libraries(tst_nxcdf_rename PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_rename PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_rename COMMAND tst_nxcdf_rename)
    set_tests_properties(tst_nxcdf_rename PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_float16 tst_nxcdf_float16.c)
    target_link_libraries(tst_nxcdf_float16 PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_float16 PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_float16 COMMAND tst_nxcdf_float16)
    # These tests cover the legacy FILEINFOFLAGS reclaim assertion;
    # nxCDF's private metadata model supports released 10-slot headers
    # as well as the newer 64-slot UDF scheme.
    set_tests_properties(tst_nxcdf_float16 PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_conv tst_nxcdf_conv.c)
    target_link_libraries(tst_nxcdf_conv PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_conv PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_conv COMMAND tst_nxcdf_conv)
    set_tests_properties(tst_nxcdf_conv PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nep_bfloat16 tst_nep_bfloat16.c)
    target_link_libraries(tst_nep_bfloat16 PRIVATE nep ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nep_bfloat16 PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nep_bfloat16 COMMAND tst_nep_bfloat16)
    set_tests_properties(tst_nep_bfloat16 PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nep_float16 tst_nep_float16.c)
    target_link_libraries(tst_nep_float16 PRIVATE nep ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nep_float16 PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nep_float16 COMMAND tst_nep_float16)
    set_tests_properties(tst_nep_float16 PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_complex tst_nxcdf_complex.c)
    target_link_libraries(tst_nxcdf_complex PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_complex PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_complex COMMAND tst_nxcdf_complex)
    set_tests_properties(tst_nxcdf_complex PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_bitfield tst_nxcdf_bitfield.c)
    target_link_libraries(tst_nxcdf_bitfield PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_bitfield PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_bitfield COMMAND tst_nxcdf_bitfield)
    set_tests_properties(tst_nxcdf_bitfield PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_ref tst_nxcdf_ref.c)
    target_link_libraries(tst_nxcdf_ref PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_ref PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_ref COMMAND tst_nxcdf_ref)
    set_tests_properties(tst_nxcdf_ref PROPERTIES
        LABELS nxcdf_ref
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_ref_external tst_nxcdf_ref_external.c)
    target_link_libraries(tst_nxcdf_ref_external PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_ref_external PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/refext)
    add_executable(tst_nxcdf_remote_ref tst_nxcdf_remote_ref.c)
    target_link_libraries(tst_nxcdf_remote_ref PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_remote_ref PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/remote_ref)
    add_test(NAME tst_nxcdf_remote_ref COMMAND tst_nxcdf_remote_ref)
    set_tests_properties(tst_nxcdf_remote_ref PROPERTIES
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/remote_ref
        LABELS nxcdf_ref
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
    add_test(NAME tst_nxcdf_ref_external COMMAND tst_nxcdf_ref_external)
    set_tests_properties(tst_nxcdf_ref_external PROPERTIES
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/refext
        LABELS nxcdf_ref
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_vlen tst_nxcdf_vlen.c)
    target_link_libraries(tst_nxcdf_vlen PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_vlen PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_vlen COMMAND tst_nxcdf_vlen)
    set_tests_properties(tst_nxcdf_vlen PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_compound_arrays tst_nxcdf_compound_arrays.c)
    target_link_libraries(tst_nxcdf_compound_arrays PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_compound_arrays PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_compound_arrays COMMAND tst_nxcdf_compound_arrays)
    set_tests_properties(tst_nxcdf_compound_arrays PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_user_types tst_nxcdf_user_types.c)
    target_link_libraries(tst_nxcdf_user_types PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_user_types PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_user_types COMMAND tst_nxcdf_user_types)
    set_tests_properties(tst_nxcdf_user_types PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_nxcdf_logging tst_nxcdf_logging.c)
    target_link_libraries(tst_nxcdf_logging PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_nxcdf_logging PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_nxcdf_logging COMMAND tst_nxcdf_logging)
    set_tests_properties(tst_nxcdf_logging PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_explore tst_explore.c)
    target_link_libraries(tst_explore PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_explore PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_explore COMMAND tst_explore)
    set_tests_properties(tst_explore PROPERTIES
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_executable(tst_rename nc_test4/tst_rename.c)
    target_link_libraries(tst_rename PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
    target_include_directories(tst_rename PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/nc_test4 ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    add_test(NAME tst_rename COMMAND tst_rename)
    set_tests_properties(tst_rename PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    # Ported upstream nc_test4 tests (Sprint 1L2). The nc_test4 include
    # directory supplies the local nc_tests.h/err_macros.h shims.
    foreach(_nxcdf_port tst_camrun tst_atts3 tst_dims tst_vars tst_atts1)
        add_executable(${_nxcdf_port} nc_test4/${_nxcdf_port}.c)
        target_link_libraries(${_nxcdf_port} PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
        target_include_directories(${_nxcdf_port} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/nc_test4 ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
        add_test(NAME ${_nxcdf_port} COMMAND ${_nxcdf_port})
        set_tests_properties(${_nxcdf_port} PROPERTIES
            ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
    endforeach()

    # Ported upstream nc_test4 rename tests (Sprint 1Y). tst_rename2
    # and tst_rename3 use the nc_test4 shims; tst_grp_rename is the
    # renamegroup/run_grp_rename.sh pair folded into a self-contained
    # C test (no ncgen/ncdump needed) but kept in nc_test4/ since it
    # derives from upstream code.
    # Sprint 1Z (issue #400): tst_rehash plus the extracted rename
    # sections of tst_grps/tst_vars2/tst_utf8.
    foreach(_nxcdf_rn tst_rename2 tst_rename3 tst_grp_rename tst_rehash
        tst_grps_rename tst_vars2_rename tst_utf8_rename)
        add_executable(${_nxcdf_rn} nc_test4/${_nxcdf_rn}.c)
        target_link_libraries(${_nxcdf_rn} PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
        target_include_directories(${_nxcdf_rn} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/nc_test4 ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
        add_test(NAME ${_nxcdf_rn} COMMAND ${_nxcdf_rn})
        set_tests_properties(${_nxcdf_rn} PROPERTIES
            ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
    endforeach()

    # tst_dims reads the shipped upstream fixture ref_tst_dims.nc through
    # the srcdir environment variable, as automake does upstream.
    set_tests_properties(tst_dims PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};srcdir=${CMAKE_CURRENT_SOURCE_DIR}/nc_test4;LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    # Ported upstream user-type tests (Sprint 1N4). Each runs twice —
    # once in native mode and once in NC_NETCDF4_MODEL mode, selected by
    # NEP_NC_TEST4_MODEL via nep_nc_test4_create_mode() in nc_tests.h —
    # from a per-mode working directory so parallel runs never collide
    # on upstream file names. ref_tst_compounds.nc is a byte-for-byte
    # copy of netcdf-c nc_test4/ref_tst_compounds.nc at
    # 5baa62e6966d3e505b895574dafbd531a4aed360, sha256
    # ccf52cb2afefc3faca9d6e0e281f7d07a0297446efa3987fb2fcc592314cdddd,
    # read through srcdir by tst_compounds.
    foreach(_nxcdf_utype tst_enums tst_opaques tst_compounds
            tst_compounds2 tst_vl tst_vlen_unlim
            tst_strings tst_strings2 tst_atts_string_rewrite)
        add_executable(${_nxcdf_utype} nc_test4/${_nxcdf_utype}.c)
        target_link_libraries(${_nxcdf_utype} PRIVATE ncnxcdf ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES})
        target_include_directories(${_nxcdf_utype} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/nc_test4 ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
        foreach(_nxcdf_mode native netcdf4_model)
            file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/nc_test4/${_nxcdf_utype}/${_nxcdf_mode})
            add_test(NAME ${_nxcdf_utype}_${_nxcdf_mode}
                COMMAND ${_nxcdf_utype}
                WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/nc_test4/${_nxcdf_utype}/${_nxcdf_mode})
            if(_nxcdf_mode STREQUAL native)
                set(_nxcdf_selector native)
            else()
                set(_nxcdf_selector netcdf4)
            endif()
            if(_nxcdf_utype MATCHES "string")
                set(_nxcdf_label nxcdf_strings)
            else()
                set(_nxcdf_label nxcdf_user_types)
            endif()
            set_tests_properties(${_nxcdf_utype}_${_nxcdf_mode} PROPERTIES
                LABELS ${_nxcdf_label}
                ENVIRONMENT "NEP_NC_TEST4_MODEL=${_nxcdf_selector};NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};srcdir=${CMAKE_CURRENT_SOURCE_DIR}/nc_test4;LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
        endforeach()
    endforeach()
    set_tests_properties(tst_nxcdf_group tst_nxcdf_rename
        tst_nxcdf_file tst_nxcdf_open PROPERTIES LABELS nxcdf_controls)

    # nxCDF parallel I/O (v4.3.0 Sprint 1V1): an MPI program run by
    # mpiexec; NEP_ENABLE_PARALLEL_TESTS supplies MPIEXEC_EXECUTABLE.
    if(HAVE_PARALLEL_TESTS AND HAVE_NXCDF_PARALLEL)
        add_executable(tst_nxcdf_parallel tst_nxcdf_parallel.c)
        target_link_libraries(tst_nxcdf_parallel PRIVATE ncnxcdf
            ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES} MPI::MPI_C)
        target_include_directories(tst_nxcdf_parallel PRIVATE
            ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
        file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/parallel)
        add_test(NAME tst_nxcdf_parallel
            COMMAND ${MPIEXEC_EXECUTABLE} -n 4 $<TARGET_FILE:tst_nxcdf_parallel>)
        set_tests_properties(tst_nxcdf_parallel PROPERTIES
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/parallel
            PROCESSORS 4 TIMEOUT 180
            LABELS nxcdf_parallel
            ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
        add_executable(tst_nxcdf_parallel_access tst_nxcdf_parallel_access.c)
        target_link_libraries(tst_nxcdf_parallel_access PRIVATE ncnxcdf
            ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES} MPI::MPI_C)
        target_include_directories(tst_nxcdf_parallel_access PRIVATE
            ${CMAKE_SOURCE_DIR}/src/nxcdf ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
        file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/parallel_access)
        add_test(NAME tst_nxcdf_parallel_access
            COMMAND ${MPIEXEC_EXECUTABLE} -n 4 $<TARGET_FILE:tst_nxcdf_parallel_access>)
        set_tests_properties(tst_nxcdf_parallel_access PROPERTIES
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/parallel_access
            PROCESSORS 4 TIMEOUT 180
            LABELS nxcdf_parallel
            ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

        # Ported upstream nc_test4 parallel tests (v4.3.0 Sprint 1V3),
        # plus the dedicated interchange and external-plugin tests.
        # Each runs twice — native and NC_NETCDF4_MODEL, selected by
        # NEP_NC_TEST4_MODEL via nep_nc_test4_par_create_mode() in the
        # nc_tests.h shim — from a per-test working directory so mpiexec
        # runs never collide on upstream file names.
        foreach(_nxcdf_par tst_parallel tst_parallel3 tst_parallel4
                tst_parallel5 tst_parallel6 tst_parallel_zlib
                tst_parallel_compress tst_quantize_par
                tst_nxcdf_interchange)
            add_executable(${_nxcdf_par} nc_test4/${_nxcdf_par}.c)
            target_link_libraries(${_nxcdf_par} PRIVATE ncnxcdf
                ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES} MPI::MPI_C)
            target_include_directories(${_nxcdf_par} PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/nc_test4
                ${CMAKE_SOURCE_DIR}/src/nxcdf
                ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
            foreach(_nxcdf_mode native netcdf4_model)
                file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${_nxcdf_par}_work/${_nxcdf_mode})
                add_test(NAME ${_nxcdf_par}_${_nxcdf_mode}
                    COMMAND ${MPIEXEC_EXECUTABLE} -n 4 $<TARGET_FILE:${_nxcdf_par}>
                    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${_nxcdf_par}_work/${_nxcdf_mode})
                if(_nxcdf_mode STREQUAL native)
                    set(_nxcdf_selector native)
                else()
                    set(_nxcdf_selector netcdf4)
                endif()
                set_tests_properties(${_nxcdf_par}_${_nxcdf_mode} PROPERTIES
                    PROCESSORS 4 TIMEOUT 180
                    LABELS nxcdf_parallel
                    ENVIRONMENT "NEP_NC_TEST4_MODEL=${_nxcdf_selector};NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
            endforeach()
        endforeach()

        # The external-plugin parallel test runs only when a plugin
        # directory is configured; zstd must be present there (bzip2 is
        # runtime-gated inside the test).
        if(NEP_ZSTD_PLUGIN_DIR AND IS_DIRECTORY "${NEP_ZSTD_PLUGIN_DIR}")
            add_executable(tst_nxcdf_parallel_plugin nc_test4/tst_nxcdf_parallel_plugin.c)
            target_link_libraries(tst_nxcdf_parallel_plugin PRIVATE ncnxcdf
                ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES} MPI::MPI_C)
            target_include_directories(tst_nxcdf_parallel_plugin PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/nc_test4
                ${CMAKE_SOURCE_DIR}/src/nxcdf
                ${NETCDF_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
            file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/parallel_plugin)
            add_test(NAME tst_nxcdf_parallel_plugin
                COMMAND ${MPIEXEC_EXECUTABLE} -n 4 $<TARGET_FILE:tst_nxcdf_parallel_plugin>)
            set_tests_properties(tst_nxcdf_parallel_plugin PROPERTIES
                WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/parallel_plugin
                PROCESSORS 4 TIMEOUT 180
                LABELS nxcdf_parallel
                ENVIRONMENT "HDF5_PLUGIN_PATH=${NEP_ZSTD_PLUGIN_DIR};NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
        endif()
    endif()
endif()
