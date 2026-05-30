// Copyright 2026 Maik Knof
// SPDX-License-Identifier: Apache-2.0

#include "rviz2_first_person_view_controller/first_person_view_controller.hpp"

#include <algorithm>
#include <cmath>

#include <OgreCamera.h>
#include <OgreQuaternion.h>
#include <OgreSceneNode.h>
#include <OgreVector.h>

#include <QApplication>
#include <QEvent>
#include <QKeyEvent>

#include <pluginlib/class_list_macros.hpp>
#include <rviz_common/properties/float_property.hpp>
#include <rviz_common/properties/vector_property.hpp>
#include <rviz_common/render_panel.hpp>
#include <rviz_common/viewport_mouse_event.hpp>

namespace rviz2_first_person_view_controller {
namespace {

constexpr float kDefaultSpeed = 1.0F;
constexpr float kMinSpeed = 0.01F;
constexpr float kMaxSpeed = 20.0F;
constexpr float kDefaultMouseSensitivity = 0.003F;
constexpr float kMinMouseSensitivity = 0.0005F;
constexpr float kMaxMouseSensitivity = 0.02F;
constexpr float kMinPitch = -1.55F;
constexpr float kMaxPitch = 1.55F;
constexpr float kMaxMovementDt = 0.05F;
constexpr float kPi = 3.14159265358979323846F;

float normalizeYaw(float yaw) {
  while (yaw > kPi) {
    yaw -= 2.0F * kPi;
  }
  while (yaw < -kPi) {
    yaw += 2.0F * kPi;
  }
  return yaw;
}

} // namespace

FirstPersonViewController::FirstPersonViewController() {
  setName("First Person");

  position_property_ = new rviz_common::properties::VectorProperty(
      "Position", Ogre::Vector3(0.0F, -5.0F, 2.0F),
      "Camera position relative to the target frame.", this,
      SLOT(updateCameraFromProperties()), this);
  yaw_property_ = new rviz_common::properties::FloatProperty(
      "Yaw", kPi / 2.0F, "Horizontal camera angle in radians.", this,
      SLOT(updateCameraFromProperties()), this);
  pitch_property_ = new rviz_common::properties::FloatProperty(
      "Pitch", -0.2F, "Vertical camera angle in radians.", this,
      SLOT(updateCameraFromProperties()), this);
  speed_property_ = new rviz_common::properties::FloatProperty(
      "Speed", kDefaultSpeed, "Movement speed in meters per second.", this,
      SLOT(emitViewConfigChanged()), this);
  mouse_sensitivity_property_ = new rviz_common::properties::FloatProperty(
      "Mouse Sensitivity", kDefaultMouseSensitivity,
      "Radians of camera rotation per mouse pixel.", this,
      SLOT(emitViewConfigChanged()), this);

  speed_property_->setMin(kMinSpeed);
  speed_property_->setMax(kMaxSpeed);
  mouse_sensitivity_property_->setMin(kMinMouseSensitivity);
  mouse_sensitivity_property_->setMax(kMaxMouseSensitivity);
}

FirstPersonViewController::~FirstPersonViewController() { detachFromPanel(); }

void FirstPersonViewController::onInitialize() {
  rviz_common::FramePositionTrackingViewController::onInitialize();
  setCursor(Default);
  updateCamera();
}

void FirstPersonViewController::onActivate() {
  rviz_common::FramePositionTrackingViewController::onActivate();
  clearInputState();
  installApplicationEventFilter();
  updateCamera();
}

void FirstPersonViewController::update(const float dt, const float ros_dt) {
  rviz_common::FramePositionTrackingViewController::update(dt, ros_dt);

  const auto mouse_delta = input_.takePendingMouseDelta();
  const int mouse_dx = mouse_delta.dx;
  const int mouse_dy = mouse_delta.dy;
  const bool rotated = mouse_dx != 0 || mouse_dy != 0;

  if (rotated) {
    rotateByPixels(mouse_dx, mouse_dy);
  }

  const Ogre::Vector3 movement = input_.movementStep(
      yaw_property_->getFloat(), speed_property_->getFloat(), dt,
      kMaxMovementDt);
  if (movement.squaredLength() > 0.0F) {
    position_property_->setVector(
        position_property_->getVector() + movement);
    updateCamera();
  }
  if (movement.squaredLength() > 0.0F || rotated) {
    emitConfigChanged();
  }
}

void FirstPersonViewController::handleMouseEvent(
    rviz_common::ViewportMouseEvent &event) {
  attachToPanel(event.panel);

  if (event.type == QEvent::Wheel && event.wheel_delta != 0) {
    const float factor = event.wheel_delta > 0 ? 1.1F : 1.0F / 1.1F;
    speed_property_->setFloat(
        std::clamp(speed_property_->getFloat() * factor, kMinSpeed, kMaxSpeed));
    emitConfigChanged();
    return;
  }

  if (event.leftDown()) {
    input_.startMouseLook(event.x, event.y);
    return;
  }

  if (event.leftUp()) {
    input_.stopMouseLook();
    return;
  }

  if (event.type == QEvent::MouseMove &&
      (event.buttons_down & Qt::LeftButton)) {
    input_.addMouseMove(event.x, event.y);
    return;
  }

  rviz_common::FramePositionTrackingViewController::handleMouseEvent(event);
}

void FirstPersonViewController::handleKeyEvent(
    QKeyEvent *event, rviz_common::RenderPanel *panel) {
  attachToPanel(panel);
  if (event != nullptr && FirstPersonInputState::isMovementKey(event->key())) {
    setKeyState(event->key(), event->type() != QEvent::KeyRelease);
    event->accept();
    return;
  }
  rviz_common::FramePositionTrackingViewController::handleKeyEvent(event, panel);
}

void FirstPersonViewController::lookAt(const Ogre::Vector3 &point) {
  const auto delta = point - position_property_->getVector();
  if (delta.squaredLength() <= 0.000001F) {
    return;
  }
  const auto planar_length =
      std::sqrt(delta.x * delta.x + delta.y * delta.y);
  yaw_property_->setFloat(std::atan2(delta.y, delta.x));
  pitch_property_->setFloat(std::atan2(delta.z, planar_length));
  updateCamera();
  emitConfigChanged();
}

void FirstPersonViewController::reset() {
  position_property_->setVector(Ogre::Vector3(0.0F, -5.0F, 2.0F));
  yaw_property_->setFloat(kPi / 2.0F);
  pitch_property_->setFloat(-0.2F);
  speed_property_->setFloat(kDefaultSpeed);
  mouse_sensitivity_property_->setFloat(kDefaultMouseSensitivity);
  clearInputState();
  updateCamera();
  emitConfigChanged();
}

void FirstPersonViewController::mimic(rviz_common::ViewController *source_view) {
  rviz_common::FramePositionTrackingViewController::mimic(source_view);
  if (source_view == nullptr || source_view->getCamera() == nullptr) {
    return;
  }
  auto *source_camera = source_view->getCamera();
  position_property_->setVector(source_camera->getDerivedPosition());
  const auto direction = source_camera->getDerivedDirection();
  const auto planar_length =
      std::sqrt(direction.x * direction.x + direction.y * direction.y);
  yaw_property_->setFloat(std::atan2(direction.y, direction.x));
  pitch_property_->setFloat(std::atan2(direction.z, planar_length));
  updateCamera();
  emitConfigChanged();
}

bool FirstPersonViewController::eventFilter(QObject *watched, QEvent *event) {
  if (event == nullptr) {
    return rviz_common::FramePositionTrackingViewController::eventFilter(
        watched, event);
  }

  if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
    auto *key_event = static_cast<QKeyEvent *>(event);
    if (FirstPersonInputState::isMovementKey(key_event->key())) {
      if (key_event->isAutoRepeat()) {
        key_event->accept();
        return true;
      }
      setKeyState(key_event->key(), event->type() == QEvent::KeyPress);
      key_event->accept();
      return true;
    }
  } else if (event->type() == QEvent::ApplicationDeactivate) {
    clearInputState();
  } else if ((event->type() == QEvent::FocusOut ||
              event->type() == QEvent::Leave) &&
             watched == panel_) {
    input_.stopMouseLook();
  }

  if (watched == panel_) {
    return rviz_common::FramePositionTrackingViewController::eventFilter(
        watched, event);
  }
  return false;
}

void FirstPersonViewController::onTargetFrameChanged(
    const Ogre::Vector3 &old_reference_position,
    const Ogre::Quaternion &old_reference_orientation) {
  (void)old_reference_position;
  (void)old_reference_orientation;
  updateCamera();
}

void FirstPersonViewController::updateCameraFromProperties() {
  updateCamera();
  emitConfigChanged();
}

void FirstPersonViewController::emitViewConfigChanged() { emitConfigChanged(); }

void FirstPersonViewController::attachToPanel(rviz_common::RenderPanel *panel) {
  if (panel == nullptr || panel_ == panel) {
    return;
  }
  detachFromPanel();
  panel_ = panel;
  panel_->installEventFilter(this);
  panel_->setFocusPolicy(Qt::StrongFocus);
  installApplicationEventFilter();
}

void FirstPersonViewController::detachFromPanel() {
  if (panel_ != nullptr) {
    panel_->removeEventFilter(this);
    panel_.clear();
  }
  removeApplicationEventFilter();
  clearInputState();
}

void FirstPersonViewController::installApplicationEventFilter() {
  if (application_event_filter_installed_ || qApp == nullptr) {
    return;
  }
  qApp->installEventFilter(this);
  application_event_filter_installed_ = true;
}

void FirstPersonViewController::removeApplicationEventFilter() {
  if (!application_event_filter_installed_ || qApp == nullptr) {
    application_event_filter_installed_ = false;
    return;
  }
  qApp->removeEventFilter(this);
  application_event_filter_installed_ = false;
}

void FirstPersonViewController::setKeyState(const int key, const bool pressed) {
  input_.setKey(key, pressed);
}

void FirstPersonViewController::clearInputState() {
  input_.clear();
}

void FirstPersonViewController::updateCamera() {
  if (camera_scene_node_ == nullptr) {
    return;
  }
  pitch_property_->setFloat(
      std::clamp(pitch_property_->getFloat(), kMinPitch, kMaxPitch));
  yaw_property_->setFloat(normalizeYaw(yaw_property_->getFloat()));

  camera_scene_node_->setPosition(position_property_->getVector());
  const Ogre::Quaternion robot_to_camera(
      Ogre::Vector3::NEGATIVE_UNIT_Y, Ogre::Vector3::UNIT_Z,
      Ogre::Vector3::NEGATIVE_UNIT_X);
  camera_scene_node_->setOrientation(
      Ogre::Quaternion(Ogre::Radian(yaw_property_->getFloat()),
                       Ogre::Vector3::UNIT_Z) *
      Ogre::Quaternion(Ogre::Radian(-pitch_property_->getFloat()),
                       Ogre::Vector3::UNIT_Y) *
      robot_to_camera);
}

void FirstPersonViewController::rotateByPixels(const int dx, const int dy) {
  if (dx == 0 && dy == 0) {
    return;
  }
  const float sensitivity = mouse_sensitivity_property_->getFloat();
  yaw_property_->setFloat(normalizeYaw(yaw_property_->getFloat() -
                                      static_cast<float>(dx) * sensitivity));
  pitch_property_->setFloat(std::clamp(
      pitch_property_->getFloat() - static_cast<float>(dy) * sensitivity,
      kMinPitch, kMaxPitch));
  updateCamera();
}

} // namespace rviz2_first_person_view_controller

PLUGINLIB_EXPORT_CLASS(
    rviz2_first_person_view_controller::FirstPersonViewController,
                       rviz_common::ViewController)
