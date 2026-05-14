cmake_minimum_required(VERSION 3.16) 

project(CROUL)

set(CMAKE_CXX_STANDARD 23)

find_package(CURL REQUIRED)

add_executable(fn_scraper
    main.cpp
    scraper.cpp
    curl.cpp
    argparse.cpp
)

target_link_libraries(fn_scraper PRIVATE CURL::libcurl)

set_target_properties(fn_scraper PROPERTIES
    OUTPUT_NAME "croul"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
