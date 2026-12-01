# CMakeLists.txt for nxCDF examples
# Edward Hartnett, Intelligent Data Design, Inc.

foreach(_target bfloat16 bfloat16_perf bfloat16_io_perf make_bfloat16_sample float16 float16_perf float16_io_perf make_float16_sample fun_float16 fun_renames fun_swmr_writer fun_swmr_reader fun_refs fun_remote_refs fun_complex conversion_perf external_refs remote_refs)
    add_executable(${_target} ${_target}.c)
    target_include_directories(${_target} PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_BINARY_DIR}/include ${CMAKE_SOURCE_DIR}/examples ${NETCDF_INCLUDE_DIRS})
    target_link_libraries(${_target} PRIVATE nep ${NETCDF_LIBRARIES} m)
    add_dependencies(${_target} ncnxcdf)
    set_target_properties(${_target} PROPERTIES BUILD_RPATH "${CMAKE_BINARY_DIR}/src;${NEP_HDF5_LIBRARY_DIR};${NETCDF_LIBRARY_DIRS}")
endforeach()
target_include_directories(conversion_perf PRIVATE ${CMAKE_SOURCE_DIR}/src/nxcdf ${CMAKE_BINARY_DIR} ${HDF5_INCLUDE_DIRS})
target_link_libraries(external_refs PRIVATE ncnxcdf ${NEP_HDF5_LIBRARIES})
target_link_libraries(remote_refs PRIVATE ncnxcdf ${NEP_HDF5_LIBRARIES})
target_link_libraries(fun_swmr_writer PRIVATE ncnxcdf ${NEP_HDF5_LIBRARIES})
target_link_libraries(fun_swmr_reader PRIVATE ncnxcdf ${NEP_HDF5_LIBRARIES})
target_link_libraries(fun_refs PRIVATE ncnxcdf ${NEP_HDF5_LIBRARIES})
target_link_libraries(fun_remote_refs PRIVATE ncnxcdf ${NEP_HDF5_LIBRARIES})

# Fortran mirror of the small-float fun example, when the nxCDF
# Fortran module is built.
if(TARGET nepnxcdff)
    add_executable(fun_float16_f90 fun_float16.F90)
    target_link_libraries(fun_float16_f90 PRIVATE nepnxcdff)
endif()

# Parallel benchmark: needs MPI and the nxCDF parallel build.
if(NEP_ENABLE_NXCDF_PARALLEL)
    add_executable(parallel_perf parallel_perf.c)
    target_include_directories(parallel_perf PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_BINARY_DIR}/include ${CMAKE_SOURCE_DIR}/examples ${NETCDF_INCLUDE_DIRS})
    target_link_libraries(parallel_perf PRIVATE nep ${NETCDF_LIBRARIES} m)
    add_dependencies(parallel_perf ncnxcdf)
    set_target_properties(parallel_perf PROPERTIES BUILD_RPATH "${CMAKE_BINARY_DIR}/src;${NEP_HDF5_LIBRARY_DIR};${NETCDF_LIBRARY_DIRS}")
endif()

if(BUILD_TESTING)
    set(_fun_env "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")
    foreach(_fun fun_float16 fun_renames fun_complex fun_refs fun_remote_refs)
        add_test(NAME nxcdf_${_fun} COMMAND ${_fun} WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(nxcdf_${_fun} PROPERTIES ENVIRONMENT "${_fun_env}" LABELS nxcdf)
    endforeach()
    set_tests_properties(nxcdf_fun_refs nxcdf_fun_remote_refs PROPERTIES LABELS "nxcdf;nxcdf_ref")

    # SWMR needs the reader and writer alive at once; a small driver
    # script launches both and waits for them.
    add_test(NAME nxcdf_fun_swmr COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/fun_swmr.sh ${CMAKE_CURRENT_BINARY_DIR} WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    set_tests_properties(nxcdf_fun_swmr PROPERTIES ENVIRONMENT "${_fun_env}" LABELS "nxcdf;nxcdf_swmr" TIMEOUT 60)

    if(TARGET fun_float16_f90)
        add_test(NAME nxcdf_fun_float16_f90 COMMAND fun_float16_f90 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(nxcdf_fun_float16_f90 PROPERTIES ENVIRONMENT "${_fun_env}" LABELS "nxcdf;nxcdf_fortran")
    endif()

    add_test(NAME nxcdf_external_refs COMMAND external_refs WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    set_tests_properties(nxcdf_external_refs PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}"
        LABELS "nxcdf;nxcdf_ref")

    # Storage convention runs always; remote resolution reports
    # "not built" cleanly when NEP_ENABLE_REMOTE_REFS is off.
    add_test(NAME nxcdf_remote_refs COMMAND remote_refs WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    set_tests_properties(nxcdf_remote_refs PROPERTIES
        ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}"
        LABELS "nxcdf;nxcdf_ref")

    if(NEP_ENABLE_BENCHMARKS)
        add_test(NAME nxcdf_conversion_perf COMMAND conversion_perf ${CMAKE_CURRENT_BINARY_DIR}/conversion_results.csv WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(nxcdf_conversion_perf PROPERTIES
            ENVIRONMENT "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}"
            LABELS "nxcdf;performance" TIMEOUT 900 RUN_SERIAL TRUE)

        # Four-rank collective write+read benchmark; no plugin needed,
        # so it lives before the NEP_ZSTD_PLUGIN_DIR early return.
        if(NEP_ENABLE_NXCDF_PARALLEL AND MPIEXEC_EXECUTABLE)
            set(_par_perf_env "NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH};OMPI_MCA_rmaps_base_oversubscribe=1")
            add_test(NAME nxcdf_parallel_perf COMMAND ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} 4 $<TARGET_FILE:parallel_perf> ${CMAKE_CURRENT_BINARY_DIR}/parallel_results.csv WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
            set_tests_properties(nxcdf_parallel_perf PROPERTIES ENVIRONMENT "${_par_perf_env}" PROCESSORS 4 LABELS "nxcdf;nxcdf_parallel;performance" TIMEOUT 900 RUN_SERIAL TRUE)
        endif()
    endif()
    if(NEP_ZSTD_PLUGIN_DIR STREQUAL "")
        message(STATUS "NEP_ZSTD_PLUGIN_DIR not set; skipping nxCDF bfloat16/float16 example tests")
        return()
    endif()
    if(NOT IS_DIRECTORY "${NEP_ZSTD_PLUGIN_DIR}")
        message(FATAL_ERROR "NEP_ZSTD_PLUGIN_DIR (${NEP_ZSTD_PLUGIN_DIR}) is not a directory")
    endif()

    set(_bf16_sample "${CMAKE_SOURCE_DIR}/test/data/netCDF-4/gdas_sfc_sample.nc")
    set(_bf16_env "HDF5_PLUGIN_PATH=${NEP_ZSTD_PLUGIN_DIR};NCRCENV_RC=${CMAKE_BINARY_DIR}/.ncrc;NETCDF_RC=${CMAKE_BINARY_DIR};LD_LIBRARY_PATH=${_nep_test_ld_path}:$ENV{LD_LIBRARY_PATH}")

    add_test(NAME nxcdf_bfloat16 COMMAND bfloat16 ${_bf16_sample} WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    set_tests_properties(nxcdf_bfloat16 PROPERTIES ENVIRONMENT "${_bf16_env}" LABELS nxcdf)

    add_test(NAME nxcdf_float16 COMMAND float16 ${_bf16_sample} WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    set_tests_properties(nxcdf_float16 PROPERTIES ENVIRONMENT "${_bf16_env}" LABELS nxcdf)

    if(NEP_ENABLE_BENCHMARKS)
        add_test(NAME nxcdf_bfloat16_perf COMMAND bfloat16_perf ${_bf16_sample} ${CMAKE_CURRENT_BINARY_DIR}/bfloat16_results.csv WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(nxcdf_bfloat16_perf PROPERTIES ENVIRONMENT "${_bf16_env}" LABELS "nxcdf;performance" TIMEOUT 900 RUN_SERIAL TRUE)

        add_test(NAME nxcdf_bfloat16_io_perf COMMAND bfloat16_io_perf ${_bf16_sample} ${CMAKE_SOURCE_DIR}/test/data/NXCDF/gdas_sfc_sample_bfloat16.nc ${CMAKE_CURRENT_BINARY_DIR}/bfloat16_io_results.csv WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(nxcdf_bfloat16_io_perf PROPERTIES ENVIRONMENT "${_bf16_env}" LABELS "nxcdf;performance" TIMEOUT 900 RUN_SERIAL TRUE)

        add_test(NAME nxcdf_float16_perf COMMAND float16_perf ${_bf16_sample} ${CMAKE_CURRENT_BINARY_DIR}/float16_results.csv WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(nxcdf_float16_perf PROPERTIES ENVIRONMENT "${_bf16_env}" LABELS "nxcdf;performance" TIMEOUT 900 RUN_SERIAL TRUE)

        add_test(NAME nxcdf_float16_io_perf COMMAND float16_io_perf ${_bf16_sample} ${CMAKE_SOURCE_DIR}/test/data/NXCDF/gdas_sfc_sample_float16.nc ${CMAKE_CURRENT_BINARY_DIR}/float16_io_results.csv WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(nxcdf_float16_io_perf PROPERTIES ENVIRONMENT "${_bf16_env}" LABELS "nxcdf;performance" TIMEOUT 900 RUN_SERIAL TRUE)
    endif()

endif()
