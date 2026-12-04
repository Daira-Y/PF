file(GLOB_RECURSE GUI_SRCS "*.c" "*.cpp")

idf_component_register(
    SRCS ${GUI_SRCS}
    INCLUDE_DIRS "." "include"
    REQUIRES lvgl
)
