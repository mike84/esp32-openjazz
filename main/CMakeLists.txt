set(oj "${CMAKE_CURRENT_LIST_DIR}/../.deps/engine")
if(NOT EXISTS "${oj}/src/main.cpp")
    message(FATAL_ERROR "From the project root run python prepare.py before idf.py")
endif()
set(src_dirs ".")
foreach(dir src src/io src/io/gfx src/game src/jj1 src/jj1/level src/jj1/level/event
            src/jj1/bonuslevel src/jj1/planet src/jj1/scene src/jj1/save src/level
            src/player src/menu ext/stb ext/xmp/src ext/xmp/src/loaders)
    list(APPEND src_dirs "${oj}/${dir}")
endforeach()
idf_component_register(SRC_DIRS ${src_dirs}
    INCLUDE_DIRS "." "${oj}/src" "${oj}/ext/stb" "${oj}/ext/miniz" "${oj}/ext/xmp"
    REQUIRES driver fatfs sdmmc esp_timer esp_psram)
target_compile_definitions(${COMPONENT_LIB} PRIVATE PORTABLE FULLSCREEN_ONLY
    LIBXMP_STATIC LIBXMP_CORE_PLAYER LIBXMP_CORE_DISABLE_IT HAVE_POWF)
if(OJ_BOARD STREQUAL "generic")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE OJ_GENERIC=1)
endif()
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error -Wno-missing-field-initializers)
