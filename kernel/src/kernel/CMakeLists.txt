include(GNUInstallDirs)

add_library(nos-kernel STATIC)
add_library(nos::kernel ALIAS nos-kernel)
set_target_properties(nos-kernel PROPERTIES EXPORT_NAME kernel)

target_sources(nos-kernel
  PRIVATE
    cpp/kernel.cpp
)

target_link_libraries(nos-kernel
  PRIVATE
    libauxid-core
    nos::base
)

install(TARGETS nos-kernel
  EXPORT nos-kernel-targets
  ARCHIVE  DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(EXPORT nos-kernel-targets
  NAMESPACE   nos::
  FILE        nos-kernel-targets.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nos-kernel
)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/nos-kernel-config.cmake" [=[
include(CMakeFindDependencyMacro)
find_dependency(Auxid)
include("${CMAKE_CURRENT_LIST_DIR}/nos-kernel-targets.cmake")
]=])
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/nos-kernel-config.cmake"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nos-kernel
)
