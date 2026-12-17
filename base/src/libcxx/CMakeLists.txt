add_library(nos-base-libcxx STATIC)
add_library(nos::base::libcxx ALIAS nos-base-libcxx)

target_sources(nos-base-libcxx
  PRIVATE
    imp/cpp/runtime.cpp
    imp/cpp/sort.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS inc
)

target_link_libraries(nos-base-libcxx
  PUBLIC
    libauxid-core
)
