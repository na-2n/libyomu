cmake_minimum_required(VERSION 3.14)

project(libyomu
        VERSION 0.1.0
        DESCRIPTION "C++ library for loading Yomitan dictionaries"
        LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(is_root_project ON)
else()
    set(is_root_project OFF)
endif()

if(is_root_project)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    endif()
endif()

option(LIBYOMU_BUILD_TESTAPP "Build smoke test application" ${is_root_project})

if(LIBYOMU_BUILD_TESTAPP)
    add_subdirectory(app)
endif()

add_subdirectory(vendor)

add_library(yomu)
add_library(libyomu::yomu ALIAS yomu)

set(LIBYOMU_SOURCES
    ./src/util.cpp
    ./src/Term.cpp
    ./src/Dictionary.cpp
    ./src/DictionaryBank.cpp
    ./src/Glossary.cpp
    ./src/Frequency.cpp
    ./src/TermMeta.cpp
    ./src/Kanji.cpp
    ./src/Tag.cpp
    ./src/Image.cpp
    ./src/StructuredContent.cpp
)

set(LIBYOMU_HEADERS
    ./include/libyomu/Term.hpp
    ./include/libyomu/Glossary.hpp
    ./include/libyomu/Dictionary.hpp
    ./include/libyomu/DictionaryBank.hpp
    ./include/libyomu/BankView.hpp
    ./include/libyomu/Error.hpp
    ./include/libyomu/Frequency.hpp
    ./include/libyomu/TermMeta.hpp
    ./include/libyomu/Kanji.hpp
    ./include/libyomu/Tag.hpp
    ./include/libyomu/Image.hpp
    ./include/libyomu/StructuredContent.hpp
)

target_sources(yomu
    PRIVATE
        ${LIBYOMU_SOURCES}
    PUBLIC
        FILE_SET HEADERS
        FILES
        ${LIBYOMU_HEADERS}
)

target_include_directories(yomu
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(yomu
    PUBLIC
        nlohmann_json::nlohmann_json
        libzippp::libzippp
)

target_compile_features(yomu PRIVATE cxx_std_20)

