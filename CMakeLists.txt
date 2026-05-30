# Copyright 2026 Maik Knof
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.8)
project(rviz2_first_person_view_controller)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(pluginlib REQUIRED)
find_package(rviz_common REQUIRED)
find_package(rviz_default_plugins REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Widgets)

add_library(${PROJECT_NAME} SHARED
  include/rviz2_first_person_view_controller/first_person_input_state.hpp
  include/rviz2_first_person_view_controller/first_person_view_controller.hpp
  src/first_person_view_controller.cpp
)

target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(${PROJECT_NAME}
  Qt5::Widgets
)

ament_target_dependencies(${PROJECT_NAME}
  pluginlib
  rviz_common
  rviz_default_plugins
)

pluginlib_export_plugin_description_file(rviz_common plugin_description.xml)

install(
  TARGETS ${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(
  DIRECTORY include/
  DESTINATION include
)

install(
  FILES plugin_description.xml
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)

  ament_add_gtest(test_plugin_exports
    test/test_plugin_exports.cpp
    ENV QT_QPA_PLATFORM=offscreen
  )
  if(TARGET test_plugin_exports)
    target_link_libraries(test_plugin_exports ${PROJECT_NAME} Qt5::Widgets)
    ament_target_dependencies(test_plugin_exports pluginlib rviz_common)
  endif()

  ament_add_gtest(test_first_person_input_state
    test/test_first_person_input_state.cpp
  )
  if(TARGET test_first_person_input_state)
    target_link_libraries(test_first_person_input_state ${PROJECT_NAME} Qt5::Widgets)
  endif()
endif()

ament_export_include_directories(include)
ament_export_dependencies(pluginlib rviz_common rviz_default_plugins)
ament_package()
