add_library(MLX90640
    src/MLX90640_I2C_Driver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../external/mlx90640-library/functions/MLX90640_API.c
)

target_include_directories(MLX90640 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../external/mlx90640-library/headers
)

target_link_libraries(MLX90640 PUBLIC mbed-os)
