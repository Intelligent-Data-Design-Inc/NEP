add_library(ncnxcdf SHARED
    nxcdf_dispatch.c
    nxcdf_create.c
    nxcdf_open.c
    nxcdf_file.c
    nxcdf_meta.c
    nxcdf_filter.c
    nxcdf_provenance.c
    nxcdf_io.c
    nxcdf_ref.c
    nxcdf_remoteref.c
    nxcdf_convert.c
    nxcdf_group.c
    nxcdf_type.c
)
target_include_directories(ncnxcdf PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_BINARY_DIR}
    ${CMAKE_BINARY_DIR}/include
    ${NETCDF_INCLUDE_DIRS}
    ${HDF5_INCLUDE_DIRS}
)
target_link_libraries(ncnxcdf PRIVATE ${NETCDF_LIBRARIES} ${NEP_HDF5_LIBRARIES} m PUBLIC nep)
if(HAVE_NXCDF_PARALLEL)
    target_link_libraries(ncnxcdf PRIVATE MPI::MPI_C)
endif()
set_target_properties(ncnxcdf PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/src"
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}"
    INSTALL_RPATH_USE_LINK_PATH TRUE
)
install(TARGETS ncnxcdf
    EXPORT NEPTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(FILES "${CMAKE_SOURCE_DIR}/include/nxcdf/nxcdf.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
