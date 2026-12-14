vcpkg_check_linkage(ONLY_DYNAMIC_LIBRARY)

set(VCPKG_BUILD_TYPE release)

vcpkg_from_sourceforge(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO ngspice/ng-spice-rework
    REF old-releases/${VERSION}
    FILENAME "ngspice-${VERSION}.tar.gz"
    SHA512 4090e9433457c0b49dc1e7561bc630a5c6a340391f26be8142c6bd514ae13b72137589964fe9ae5a01069c9de7d8457bd41b0811a335b2c93a3c6e07044b35b1
    PATCHES
        fix-external-source-leak.patch
)

vcpkg_configure_make(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        --with-ngshared
        --disable-maintainer-mode
        --disable-xspice
        --disable-osdi
        --disable-openmp
        --with-readline=no
        --with-fftw3=no
        --without-x
)

vcpkg_install_make()
vcpkg_fixup_pkgconfig()

file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/ngspice-config.cmake.in"
    DESTINATION "${CURRENT_PACKAGES_DIR}/share/ngspice"
    RENAME ngspice-config.cmake)
configure_file("${CMAKE_CURRENT_LIST_DIR}/ngspice-config-version.cmake.in"
    "${CURRENT_PACKAGES_DIR}/share/ngspice/ngspice-config-version.cmake" @ONLY)
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")

set(HISIM_NOTICES)
foreach(MODEL_SOURCE IN ITEMS hisim2/hsm2eval.c hisimhv1/hsmhveval.c hisimhv2/hsmhv2eval.c)
    file(READ "${SOURCE_PATH}/src/spicelib/devices/${MODEL_SOURCE}" MODEL_TEXT)
    string(REGEX MATCH "/\\*+\n\\* Memorandum on programming" NOTICE_END "${MODEL_TEXT}")
    if(NOT NOTICE_END)
        message(FATAL_ERROR "HiSIM notice not found in ${MODEL_SOURCE}")
    endif()
    string(FIND "${MODEL_TEXT}" "${NOTICE_END}" NOTICE_LENGTH)
    string(SUBSTRING "${MODEL_TEXT}" 0 ${NOTICE_LENGTH} NOTICE_TEXT)
    get_filename_component(MODEL_NAME "${MODEL_SOURCE}" DIRECTORY)
    set(NOTICE_FILE "${CURRENT_BUILDTREES_DIR}/${MODEL_NAME}-notice.txt")
    file(WRITE "${NOTICE_FILE}" "${NOTICE_TEXT}")
    list(APPEND HISIM_NOTICES "${NOTICE_FILE}")
endforeach()

vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/COPYING" ${HISIM_NOTICES})
