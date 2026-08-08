# Copyright (C) 2008-2016 TrinityCore <http://www.trinitycore.org/>
#
# This file is free software; as a special exception the author gives
# unlimited permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY, to the extent permitted by law; without even the
# implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

CollectSourceFiles(
  ${CMAKE_CURRENT_SOURCE_DIR}
  PRIVATE_SOURCES)

# The units under test are compiled into the test executable instead of linking
# against the common library. This keeps the test build free of the database,
# network and cryptography dependencies that are irrelevant for these tests and
# allows running them with -DSERVERS=0 -DTOOLS=0.
set(TESTED_SOURCES
  ${CMAKE_SOURCE_DIR}/src/common/Common.cpp
  ${CMAKE_SOURCE_DIR}/src/common/Debugging/Errors.cpp
  ${CMAKE_SOURCE_DIR}/src/common/Utilities/EventMap.cpp
  ${CMAKE_SOURCE_DIR}/src/common/Utilities/EventProcessor.cpp
  ${CMAKE_SOURCE_DIR}/src/common/Utilities/Random.cpp
  ${CMAKE_SOURCE_DIR}/src/common/Utilities/TaskScheduler.cpp
  ${CMAKE_SOURCE_DIR}/src/common/Utilities/Util.cpp)

GroupSources(${CMAKE_CURRENT_SOURCE_DIR})

add_definitions(-DTRINITY_API_EXPORT_COMMON)

add_executable(tests
  ${PRIVATE_SOURCES}
  ${TESTED_SOURCES})

CollectIncludeDirectories(
  ${CMAKE_SOURCE_DIR}/src/common
  COMMON_INCLUDES
  # Exclude
  ${CMAKE_SOURCE_DIR}/src/common/PrecompiledHeaders)

target_include_directories(tests
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${COMMON_INCLUDES})

target_link_libraries(tests
  PRIVATE
    catch2
    boost
    cppformat
    sfmt
    utf8cpp
    threads)

set_target_properties(tests
    PROPERTIES
      FOLDER
        "tests")

add_test(NAME tests COMMAND tests)
