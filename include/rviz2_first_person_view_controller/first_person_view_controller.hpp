// Copyright 2026 Maik Knof
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "rviz2_first_person_view_controller/first_person_input_state.hpp"

#include <QObject>
#include <QPointer>

#include <OgreVector.h>

#include <rviz_common/frame_position_tracking_view_controller.hpp>

namespace rviz_common {
namespace properties {
class FloatProperty;
class VectorProperty;
} // namespace properties
} // namespace rviz_common

namespace rviz2_first_person_view_controller {

class FirstPersonViewController
    : public rviz_common::FramePositionTrackingViewController {
  Q_OBJECT

public:
  FirstPersonViewController();
  ~FirstPersonViewController() override;

  void onInitialize() override;
  void onActivate() override;
  void update(float dt, float ros_dt) override;
  void handleMouseEvent(rviz_common::ViewportMouseEvent &event) override;
  void handleKeyEvent(QKeyEvent *event, rviz_common::RenderPanel *panel) override;
  void lookAt(const Ogre::Vector3 &point) override;
  void reset() override;
  void mimic(rviz_common::ViewController *source_view) override;

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;
  void onTargetFrameChanged(
      const Ogre::Vector3 &old_reference_position,
      const Ogre::Quaternion &old_reference_orientation) override;

private Q_SLOTS:
  void updateCameraFromProperties();
  void emitViewConfigChanged();

private:
  void attachToPanel(rviz_common::RenderPanel *panel);
  void detachFromPanel();
  void installApplicationEventFilter();
  void removeApplicationEventFilter();
  void setKeyState(int key, bool pressed);
  void clearInputState();
  void updateCamera();
  void rotateByPixels(int dx, int dy);

  rviz_common::properties::VectorProperty *position_property_{nullptr};
  rviz_common::properties::FloatProperty *yaw_property_{nullptr};
  rviz_common::properties::FloatProperty *pitch_property_{nullptr};
  rviz_common::properties::FloatProperty *speed_property_{nullptr};
  rviz_common::properties::FloatProperty *mouse_sensitivity_property_{nullptr};

  QPointer<rviz_common::RenderPanel> panel_;
  bool application_event_filter_installed_{false};
  FirstPersonInputState input_;
};

} // namespace rviz2_first_person_view_controller
