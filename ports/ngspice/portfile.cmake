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
        remove-restricted-models.patch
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

vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/COPYING")
