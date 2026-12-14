add_library(Ngspice::Ngspice SHARED IMPORTED)
set_target_properties(Ngspice::Ngspice PROPERTIES
    IMPORTED_LOCATION "${CMAKE_CURRENT_LIST_DIR}/../../lib/libngspice.so")
