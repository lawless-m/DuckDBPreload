cmake_minimum_required(VERSION 3.15)
project(SimpleODBC C)

# Create the ODBC driver DLL
add_library(simple_odbc SHARED simple_odbc.c simple_odbc.def)

target_link_libraries(simple_odbc PRIVATE odbc32)

set_target_properties(simple_odbc PROPERTIES
    OUTPUT_NAME "simple_odbc"
    PREFIX ""
    SUFFIX ".dll"
)
