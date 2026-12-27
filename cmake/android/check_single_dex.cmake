file(GLOB dex_files "${DEX_DIR}/classes*.dex")

if(NOT dex_files STREQUAL "${DEX_DIR}/classes.dex")
    message(FATAL_ERROR "Expected exactly one classes.dex, got: ${dex_files}")
endif()
