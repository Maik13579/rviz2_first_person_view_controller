// Copyright 2026 Maik Knof
// SPDX-License-Identifier: Apache-2.0

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <pluginlib/class_loader.hpp>
#include <rviz_common/view_controller.hpp>

TEST(PluginExports, FirstPersonViewControllerIsDeclared) {
  pluginlib::ClassLoader<rviz_common::ViewController> loader(
      "rviz_common", "rviz_common::ViewController");

  const auto classes = loader.getDeclaredClasses();
  EXPECT_NE(std::find(classes.begin(), classes.end(),
                      "rviz2_first_person_view_controller/FirstPerson"),
            classes.end());
}
