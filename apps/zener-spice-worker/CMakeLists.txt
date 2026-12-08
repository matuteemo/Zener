add_executable(zener-spice-worker main.cpp)
target_link_libraries(zener-spice-worker PRIVATE zener_options sim_worker)
