if(NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a"
   OR NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
    message(FATAL_ERROR "APK packaging currently requires Android ARM64 Debug.")
endif()

set(CB_ANDROID_BUILD_TOOLS_VERSION "35.0.0" CACHE STRING "SDK Build-Tools")
set(CB_ANDROID_COMPILE_SDK "35" CACHE STRING "Compile SDK")
set(CB_ANDROID_JAVAC_VERSION "" CACHE STRING "Exact local JDK version")
set(CB_ANDROID_DEBUG_KEYSTORE "" CACHE FILEPATH "Local debug PKCS12 key")
set(CB_ANDROID_VALIDATION_LAYER "" CACHE FILEPATH "Optional ARM64 Debug VVL")

set(sdk "$ENV{ANDROID_HOME}")
set(bt "${sdk}/build-tools/${CB_ANDROID_BUILD_TOOLS_VERSION}")
set(android_jar "${sdk}/platforms/android-${CB_ANDROID_COMPILE_SDK}/android.jar")
set(jdk "$ENV{JAVA_HOME}")

set(exe "")
if(CMAKE_HOST_WIN32)
    set(exe ".exe")
endif()

set(aapt2 "${bt}/aapt2${exe}")
set(zipalign "${bt}/zipalign${exe}")

set(java "${jdk}/bin/java${exe}")
set(javac "${jdk}/bin/javac${exe}")
set(jar "${jdk}/bin/jar${exe}")

set(d8_jar "${bt}/lib/d8.jar")
set(apksigner_jar "${bt}/lib/apksigner.jar")

find_program(CB_ANDROID_PYTHON NAMES python3 python
    NO_CMAKE_FIND_ROOT_PATH REQUIRED)

execute_process(
    COMMAND "${CB_ANDROID_PYTHON}" -c
        "import sys; sys.exit(0 if sys.version_info >= (3,11) else 1)"
    COMMAND_ERROR_IS_FATAL ANY
)

execute_process(
    COMMAND "${javac}" -version
    OUTPUT_VARIABLE jdk_ver
    ERROR_VARIABLE jdk_err
    COMMAND_ERROR_IS_FATAL ANY
)

if(NOT "${jdk_ver}${jdk_err}" MATCHES "javac 17([.]|[ \r\n])")
    message(FATAL_ERROR "Use JDK 17.")
endif()

string(STRIP "${jdk_ver}${jdk_err}" detected_javac)

if(NOT detected_javac STREQUAL "javac ${CB_ANDROID_JAVAC_VERSION}")
    message(FATAL_ERROR "JDK pin mismatch: '${CB_ANDROID_JAVAC_VERSION}'; select exact recorded JDK 17.")
endif()

set(android_src "${CMAKE_CURRENT_SOURCE_DIR}/android")
set(apk_root "${CMAKE_CURRENT_BINARY_DIR}/apk")
set(payload_root "${apk_root}/payload")

set(resource_src "${android_src}/res/values/strings.xml")
set(manifest "${android_src}/AndroidManifest.xml")
set(activity "${android_src}/java/com/cylinderbank/sandbox/SandboxActivity.java")

foreach(input IN ITEMS "${android_jar}" "${aapt2}" "${zipalign}" "${java}"
    "${javac}" "${jar}" "${d8_jar}" "${apksigner_jar}"
    "${CB_ANDROID_DEBUG_KEYSTORE}" "${resource_src}" "${manifest}" "${activity}")

    if(NOT EXISTS "${input}")
        message(FATAL_ERROR "Missing APK build input: ${input}")
    endif()
endforeach()

file(STRINGS "${bt}/source.properties" bt_revision REGEX "^Pkg.Revision[ ]*=")

if(NOT bt_revision MATCHES "35[.]0[.]0$")
    message(FATAL_ERROR "Expected Build-Tools 35.0.0.")
endif()

file(STRINGS "${sdk}/ndk/28.2.13676358/source.properties" ndk_revision
    REGEX "^Pkg.Revision[ ]*=")

if(NOT ndk_revision MATCHES "28[.]2[.]13676358$")
    message(FATAL_ERROR "Expected NDK r28c.")
endif()

file(REAL_PATH "${CMAKE_TOOLCHAIN_FILE}" active_toolchain)
file(REAL_PATH "${sdk}/ndk/28.2.13676358/build/cmake/android.toolchain.cmake"
    pinned_toolchain)

if(NOT active_toolchain STREQUAL pinned_toolchain)
    message(FATAL_ERROR "Active Android toolchain is not the pinned NDK.")
endif()

message(STATUS "APK: ${bt}, ${android_jar}, ${jdk_ver}${jdk_err}")

set(flat_dir "${apk_root}/compiled-res")
set(flat "${flat_dir}/values_strings.arsc.flat")
set(generated_java "${apk_root}/generated-java")
set(r_java "${generated_java}/com/cylinderbank/sandbox/R.java")
set(linked_apk "${apk_root}/resources.apk")

cmake_path(NATIVE_PATH resource_src resource_src_native)
cmake_path(NATIVE_PATH flat_dir flat_dir_native)

add_custom_command(
    OUTPUT "${flat}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${flat_dir}"
    COMMAND "${aapt2}" compile -o "${flat_dir_native}" "${resource_src_native}"
    DEPENDS "${resource_src}" "${aapt2}"
    VERBATIM
)

add_custom_command(
    OUTPUT "${linked_apk}" "${r_java}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${generated_java}"
    COMMAND "${aapt2}" link -o "${linked_apk}"
        -I "${android_jar}"
        --manifest "${manifest}"
        --java "${generated_java}"
        --min-sdk-version 33
        --target-sdk-version 35
        --version-code 1
        --version-name "0.1"
        --debug-mode
        -0 arsc
        "${flat}"
    DEPENDS "${flat}" "${manifest}" "${android_jar}" "${aapt2}"
    VERBATIM
)

add_custom_target(
    cylinderbank_android_resources
    DEPENDS "${linked_apk}" "${r_java}"
)

if(NOT EXISTS "${CB_SDL_ANDROID_JAVA_DIR}/org/libsdl/app/SDLActivity.java")
    message(FATAL_ERROR "Missing matching SDL Java sources.")
endif()

file(GLOB_RECURSE sdl_java CONFIGURE_DEPENDS
    "${CB_SDL_ANDROID_JAVA_DIR}/org/libsdl/app/*.java")

set(classes_dir "${apk_root}/classes")
set(classes_jar "${apk_root}/sandbox.jar")
set(dex_dir "${apk_root}/dex")
set(dex "${dex_dir}/classes.dex")

set(check_dex "${PROJECT_SOURCE_DIR}/cmake/android/check_single_dex.cmake")

add_custom_command(
    OUTPUT "${classes_jar}"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${classes_dir}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${classes_dir}"
    COMMAND "${javac}"
        -encoding UTF-8
        -source 8
        -target 8
        -bootclasspath "${android_jar}"
        -d "${classes_dir}"
        ${sdl_java}
        "${r_java}"
        "${activity}"
    COMMAND "${jar}"
        --create
        --file "${classes_jar}"
        -C "${classes_dir}" .
    DEPENDS ${sdl_java} "${r_java}" "${activity}" "${android_jar}" "${javac}" "${jar}"
    VERBATIM
)

add_custom_target(
    cylinderbank_android_java
    DEPENDS "${classes_jar}"
)

add_custom_command(
    OUTPUT "${dex}"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${dex_dir}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${dex_dir}"
    COMMAND "${java}" -cp "${d8_jar}" com.android.tools.r8.D8
        --debug
        --min-api 33
        --lib "${android_jar}"
        --output "${dex_dir}"
        "${classes_jar}"
    COMMAND "${CMAKE_COMMAND}" "-DDEX_DIR=${dex_dir}" -P "${check_dex}"
    DEPENDS "${classes_jar}" "${android_jar}" "${d8_jar}" "${java}" "${check_dex}"
    VERBATIM
)

add_custom_target(
    cylinderbank_android_dex
    DEPENDS "${dex}"
)

set(payload_files)
set(payload_inventory "")

function(cb_stage_apk_entry source entry)
    set(out "${payload_root}/${entry}")

    get_filename_component(dir "${out}" DIRECTORY)

    add_custom_command(
        OUTPUT "${out}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${dir}"
        COMMAND "${CMAKE_COMMAND}" -E copy "${source}" "${out}"
        DEPENDS "${source}" ${ARGN}
        VERBATIM
    )

    list(APPEND payload_files "${out}")
    string(APPEND payload_inventory "${entry}\n")

    set(payload_files "${payload_files}" PARENT_SCOPE)
    set(payload_inventory "${payload_inventory}" PARENT_SCOPE)
endfunction()

set(lib_dir "lib/${ANDROID_ABI}")

cb_stage_apk_entry(
    "$<TARGET_FILE:cylinderbank_sandbox>"
    "${lib_dir}/libmain.so"
    cylinderbank_sandbox
)

cb_stage_apk_entry(
    "$<TARGET_FILE:SDL3::SDL3-shared>"
    "${lib_dir}/libSDL3.so"
    SDL3-shared
)

# NDK target library, NOT host libc++.
set(cxx_runtime "${CMAKE_SYSROOT}/usr/lib/aarch64-linux-android/libc++_shared.so")

if(NOT EXISTS "${cxx_runtime}")
    message(FATAL_ERROR "Missing NDK C++ runtime: ${cxx_runtime}")
endif()

cb_stage_apk_entry(
    "${cxx_runtime}"
    "${lib_dir}/libc++_shared.so"
)

cb_stage_apk_entry("${dex}" "classes.dex")

foreach(shader IN ITEMS 01triangle.vert.spv 01triangle.frag.spv)
    cb_stage_apk_entry(
        "${CB_TRIANGLE_SHADER_DIR}/${shader}"
        "assets/shaders/triangle/${shader}"
        cylinderbank_triangle_shaders
    )
endforeach()

if(CB_ANDROID_VALIDATION_LAYER)
    if(NOT EXISTS "${CB_ANDROID_VALIDATION_LAYER}")
        message(FATAL_ERROR "Invalid Android validation layer path")
    endif()

    cb_stage_apk_entry(
        "${CB_ANDROID_VALIDATION_LAYER}"
        "${lib_dir}/libVkLayer_khronos_validation.so"
    )

    target_compile_definitions(
        cylinderbank_sandbox PRIVATE
        CB_ANDROID_REQUIRE_VALIDATION=1
    )
endif()

set(inventory "${apk_root}/payload.list")

file(GENERATE OUTPUT "${inventory}" CONTENT "${payload_inventory}")

add_custom_target(
    cylinderbank_android_stage
    DEPENDS ${payload_files}
)

set(payload_script "${PROJECT_SOURCE_DIR}/scripts/apk_payload.py")

set(unsigned "${apk_root}/unsigned.apk")
set(aligned "${apk_root}/aligned.apk")
set(signed "${apk_root}/cylinderbank-sandbox-debug.apk")

add_custom_command(
    OUTPUT "${unsigned}"
    COMMAND "${CB_ANDROID_PYTHON}" "${payload_script}" assemble
        "${linked_apk}" "${unsigned}" "${payload_root}" "${inventory}"
    DEPENDS
        "${linked_apk}"
        ${payload_files}
        "${inventory}"
        "${payload_script}"
        "${CB_ANDROID_PYTHON}"
        cylinderbank_android_stage
    VERBATIM
)

add_custom_target(
    cylinderbank_android_unsigned
    DEPENDS "${unsigned}"
)

add_custom_command(
    OUTPUT "${aligned}"
    COMMAND "${zipalign}" -P 16 -f -v 4 "${unsigned}" "${aligned}"
    DEPENDS "${unsigned}" "${zipalign}"
    VERBATIM
)

add_custom_target(
    cylinderbank_android_aligned
    DEPENDS "${aligned}"
)

add_custom_command(
    OUTPUT "${signed}"
    COMMAND "${java}" -jar "${apksigner_jar}" sign
        --ks "${CB_ANDROID_DEBUG_KEYSTORE}"
        --ks-type PKCS12
        --ks-key-alias androiddebugkey
        --ks-pass pass:android
        --key-pass pass:android
        --v4-signing-enabled false
        --out "${signed}"
        "${aligned}"
    DEPENDS
        "${aligned}"
        "${CB_ANDROID_DEBUG_KEYSTORE}"
        "${apksigner_jar}"
        "${java}"
    VERBATIM
)

# An intentionally always-run verification target: no APK mutation.
add_custom_target(
    cylinderbank_android_apk
    COMMAND "${CB_ANDROID_PYTHON}" "${payload_script}" audit
        "${signed}" "${payload_root}" "${inventory}"
    COMMAND "${zipalign}" -c -P 16 -v 4 "${signed}"
    COMMAND "${java}" -jar "${apksigner_jar}" verify
        --verbose --print-certs "${signed}"
    DEPENDS "${signed}" "${payload_script}"
    VERBATIM
)