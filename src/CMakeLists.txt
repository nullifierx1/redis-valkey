add_library(${PROJECT_NAME}_lib STATIC 
    handlers/command_handler.cpp
    handlers/parser.cpp
    handlers/printer.cpp

    handlers/list_operation_handlers.cpp
    handlers/string_operation_handlers.cpp
    handlers/common_operation_handlers.cpp
    handlers/set_operation_handlers.cpp
    handlers/geo_operation_handlers.cpp
    
    database/db_helper_methods.cpp
    database/geo_parser.cpp
)

target_include_directories(${PROJECT_NAME}_lib
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include
)