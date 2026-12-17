include(GNUInstallDirs)

add_library(nos-loader STATIC)
add_library(nos::loader ALIAS nos-loader)
set_target_properties(nos-loader PROPERTIES EXPORT_NAME loader)

target_sources(nos-loader
  PRIVATE
    cpp/loader.cpp
)

target_link_libraries(nos-loader
  PRIVATE
    libauxid-core
    nos::base
)

install(TARGETS nos-loader
  EXPORT nos-loader-targets
  ARCHIVE  DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(EXPORT nos-loader-targets
  NAMESPACE   nos::
  FILE        nos-loader-targets.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nos-loader
)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/nos-loader-config.cmake" [=[
include(CMakeFindDependencyMacro)
find_dependency(Auxid)
include("${CMAKE_CURRENT_LIST_DIR}/nos-loader-targets.cmake")
]=])
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/nos-loader-config.cmake"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nos-loader
)
