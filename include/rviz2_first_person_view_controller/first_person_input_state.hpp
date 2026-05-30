// Copyright 2026 Maik Knof
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <algorithm>
#include <cmath>

#include <OgreVector.h>

#include <Qt>

namespace rviz2_first_person_view_controller {

class FirstPersonInputState {
public:
  struct MouseDelta {
    int dx{0};
    int dy{0};
  };

  static bool isMovementKey(int key) {
    return key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S ||
           key == Qt::Key_D || key == Qt::Key_Space || key == Qt::Key_Shift;
  }

  void clear() {
    forward = false;
    back = false;
    left = false;
    right = false;
    up = false;
    down = false;
    stopMouseLook();
  }

  void setKey(int key, bool pressed) {
    switch (key) {
    case Qt::Key_W:
      forward = pressed;
      break;
    case Qt::Key_S:
      back = pressed;
      break;
    case Qt::Key_A:
      left = pressed;
      break;
    case Qt::Key_D:
      right = pressed;
      break;
    case Qt::Key_Space:
      up = pressed;
      break;
    case Qt::Key_Shift:
      down = pressed;
      break;
    default:
      break;
    }
  }

  void startMouseLook(int x, int y) {
    mouse_look_active = true;
    last_mouse_x = x;
    last_mouse_y = y;
    clearPendingMouseDelta();
  }

  void addMouseMove(int x, int y) {
    if (!mouse_look_active) {
      startMouseLook(x, y);
      return;
    }
    pending_mouse_dx += x - last_mouse_x;
    pending_mouse_dy += y - last_mouse_y;
    last_mouse_x = x;
    last_mouse_y = y;
  }

  void stopMouseLook() {
    mouse_look_active = false;
    clearPendingMouseDelta();
  }

  MouseDelta takePendingMouseDelta() {
    const MouseDelta delta{pending_mouse_dx, pending_mouse_dy};
    clearPendingMouseDelta();
    return delta;
  }

  Ogre::Vector3 movementDirection(float yaw) const {
    Ogre::Vector3 movement = Ogre::Vector3::ZERO;
    const Ogre::Vector3 forward_direction(std::cos(yaw), std::sin(yaw), 0.0F);
    const Ogre::Vector3 right_direction =
        forward_direction.crossProduct(Ogre::Vector3::UNIT_Z);

    if (forward) {
      movement += forward_direction;
    }
    if (back) {
      movement -= forward_direction;
    }
    if (right) {
      movement += right_direction;
    }
    if (left) {
      movement -= right_direction;
    }
    if (up) {
      movement += Ogre::Vector3::UNIT_Z;
    }
    if (down) {
      movement -= Ogre::Vector3::UNIT_Z;
    }

    if (movement.squaredLength() > 0.0F) {
      movement.normalise();
    }
    return movement;
  }

  Ogre::Vector3 movementStep(float yaw, float speed, float dt,
                             float max_dt) const {
    return movementDirection(yaw) * speed * std::clamp(dt, 0.0F, max_dt);
  }

  bool forward{false};
  bool back{false};
  bool left{false};
  bool right{false};
  bool up{false};
  bool down{false};
  bool mouse_look_active{false};
  int last_mouse_x{0};
  int last_mouse_y{0};

private:
  void clearPendingMouseDelta() {
    pending_mouse_dx = 0;
    pending_mouse_dy = 0;
  }

  int pending_mouse_dx{0};
  int pending_mouse_dy{0};
};

} // namespace rviz2_first_person_view_controller
