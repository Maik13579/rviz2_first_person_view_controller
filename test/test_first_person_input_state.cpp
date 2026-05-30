// Copyright 2026 Maik Knof
// SPDX-License-Identifier: Apache-2.0

#include "rviz2_first_person_view_controller/first_person_input_state.hpp"

#include <cmath>

#include <gtest/gtest.h>

namespace {

constexpr float kTolerance = 1.0e-5F;
constexpr float kPi = 3.14159265358979323846F;

void expectVectorNear(const Ogre::Vector3 &actual, const Ogre::Vector3 &expected) {
  EXPECT_NEAR(actual.x, expected.x, kTolerance);
  EXPECT_NEAR(actual.y, expected.y, kTolerance);
  EXPECT_NEAR(actual.z, expected.z, kTolerance);
}

} // namespace

TEST(FirstPersonInputState, ForwardRightMovementIsNormalized) {
  rviz2_first_person_view_controller::FirstPersonInputState input;
  input.setKey(Qt::Key_W, true);
  input.setKey(Qt::Key_D, true);

  const auto movement = input.movementDirection(kPi / 2.0F);
  const float inv_sqrt_two = 1.0F / std::sqrt(2.0F);

  expectVectorNear(movement,
                   Ogre::Vector3(inv_sqrt_two, inv_sqrt_two, 0.0F));
  EXPECT_NEAR(movement.length(), 1.0F, kTolerance);
}

TEST(FirstPersonInputState, MouseLookDoesNotChangeHeldMovementKeys) {
  rviz2_first_person_view_controller::FirstPersonInputState input;
  input.setKey(Qt::Key_W, true);
  input.setKey(Qt::Key_D, true);

  const auto before_mouse_look = input.movementDirection(kPi / 2.0F);
  input.startMouseLook(10, 20);
  const auto during_mouse_look = input.movementDirection(kPi / 2.0F);

  expectVectorNear(during_mouse_look, before_mouse_look);
}

TEST(FirstPersonInputState, ReleasingStrafeDuringMouseLookStopsStrafe) {
  rviz2_first_person_view_controller::FirstPersonInputState input;
  input.setKey(Qt::Key_W, true);
  input.setKey(Qt::Key_D, true);
  input.startMouseLook(10, 20);

  input.setKey(Qt::Key_D, false);

  expectVectorNear(input.movementDirection(kPi / 2.0F),
                   Ogre::Vector3(0.0F, 1.0F, 0.0F));
}

TEST(FirstPersonInputState, ForwardMovementIgnoresPitchAndDoesNotChangeZ) {
  rviz2_first_person_view_controller::FirstPersonInputState input;
  input.setKey(Qt::Key_W, true);

  expectVectorNear(input.movementDirection(kPi / 4.0F),
                   Ogre::Vector3(std::sqrt(0.5F), std::sqrt(0.5F), 0.0F));
}

TEST(FirstPersonInputState, SpaceAndShiftAreOnlyVerticalContributors) {
  rviz2_first_person_view_controller::FirstPersonInputState input;
  input.setKey(Qt::Key_W, true);
  EXPECT_NEAR(input.movementDirection(0.0F).z, 0.0F, kTolerance);

  input.setKey(Qt::Key_Space, true);
  EXPECT_GT(input.movementDirection(0.0F).z, 0.0F);

  input.setKey(Qt::Key_Space, false);
  input.setKey(Qt::Key_Shift, true);
  EXPECT_LT(input.movementDirection(0.0F).z, 0.0F);
}

TEST(FirstPersonInputState, MovementStepUsesMetersPerSecondUntilClamp) {
  rviz2_first_person_view_controller::FirstPersonInputState input;
  input.setKey(Qt::Key_W, true);

  expectVectorNear(input.movementStep(0.0F, 1.0F, 1.0F, 1.0F),
                   Ogre::Vector3(1.0F, 0.0F, 0.0F));
  expectVectorNear(input.movementStep(0.0F, 2.0F, 0.1F, 1.0F),
                   Ogre::Vector3(0.2F, 0.0F, 0.0F));
  expectVectorNear(input.movementStep(0.0F, 1.0F, 2.0F, 1.0F),
                   Ogre::Vector3(1.0F, 0.0F, 0.0F));
}
