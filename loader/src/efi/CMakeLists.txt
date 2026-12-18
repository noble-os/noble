add_library(nos-loader-efi STATIC)
add_library(nos::loader::efi ALIAS nos-loader-efi)

target_sources(nos-loader-efi
  PRIVATE
    imp/cpp/efi.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS inc
)

target_link_libraries(nos-loader-efi
  PUBLIC
    Auxid::libauxid-core
)
