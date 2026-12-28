#pragma once
#include "platform/overlay_native.hpp"
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <memory>

class QEvent;
class QQuickWindow;
class QScreen;
class QWindow;

namespace beatglass::desktop {
/** Shared GUI-thread overlay controller across Linux, Windows, and macOS.
 * Owns geometry clamping, screen tracking, ``QSettings`` persistence, and click-through
 * escape-window invariants; delegates OS window-system details to ``beatglass::platform::OverlayNative``. */
class OverlayController final : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool clickThrough READ clickThrough NOTIFY clickThroughChanged)
  Q_PROPERTY(bool available READ available NOTIFY availableChanged)
  Q_PROPERTY(bool visible READ visible NOTIFY visibleChanged)
  Q_PROPERTY(QStringList screenNames READ screenNames NOTIFY screenNamesChanged)
  Q_PROPERTY(int screenIndex READ screenIndex NOTIFY screensChanged)
  Q_PROPERTY(qreal opacity READ opacity NOTIFY opacityChanged)
  Q_PROPERTY(QRect geometry READ geometry NOTIFY geometryChanged)
  Q_PROPERTY(QString displayName READ displayName NOTIFY geometryChanged)
  Q_PROPERTY(QString backendName READ backendName NOTIFY availableChanged)
  Q_PROPERTY(bool clickThroughSupported READ clickThroughSupported NOTIFY availableChanged)
  Q_PROPERTY(bool positioningSupported READ positioningSupported NOTIFY availableChanged)
  Q_PROPERTY(QString diagnostic READ diagnostic NOTIFY availableChanged)
public:
  /** Construct on the GUI thread, using ``make_overlay_native()`` when ``native`` is null. */
  explicit OverlayController(std::unique_ptr<beatglass::platform::OverlayNative> native = {},
                             QObject* parent = nullptr,
                             std::unique_ptr<QSettings> settings = {});
  ~OverlayController() override;

  /** Attach distinct caller-owned overlay and control windows. Returns true when native overlay is available. */
  Q_INVOKABLE bool attach(QQuickWindow* overlay, QWindow* control);
  /** Show the overlay after clamping geometry to an available display. */
  Q_INVOKABLE bool showOverlay();
  /** Hide the overlay and clear click-through state. */
  Q_INVOKABLE bool hideOverlay();
  /** Set whole-window opacity, clamped to [0.2, 1.0]. */
  Q_INVOKABLE bool setOpacity(qreal value);
  qreal opacity() const;
  QRect geometry() const;
  QString displayName() const;
  /** Enable click-through only when supported by the OS backend and the distinct control window is visible. */
  Q_INVOKABLE bool setClickThrough(bool enabled);
  bool clickThrough() const;
  bool available() const;
  /** Return true while an attached overlay window is currently visible. */
  bool visible() const;
  QString backendName() const { return capabilities_.backend_name; }
  bool clickThroughSupported() const { return capabilities_.click_through_supported; }
  bool positioningSupported() const { return capabilities_.positioning_supported; }
  QString diagnostic() const { return capabilities_.diagnostic; }
  /** Clamp the overlay into an available display's geometry. */
  Q_INVOKABLE void keepOnScreen();
  /** Return current display labels in Qt screen order. */
  QStringList screenNames() const;
  /** Return the current display index, or -1 when unattached. */
  int screenIndex() const;
  /** Move and center the overlay onto the selected display, clamped to its available work area. */
  Q_INVOKABLE bool moveToScreen(int index);
  /** Resize the overlay to positive logical dimensions, clamped to its display. */
  Q_INVOKABLE bool resizeOverlay(int width, int height);
  /** Begin a GUI-thread interactive drag. */
  Q_INVOKABLE bool beginDrag();
  /** Update an active drag using native cursor tracking when applicable. */
  Q_INVOKABLE void dragToCursor();
  /** End an active drag and persist updated geometry. */
  Q_INVOKABLE void endDrag();

signals:
  void clickThroughChanged();
  void availableChanged();
  /** Emitted when the attached overlay window is shown, hidden, or detached. */
  void visibleChanged();
  void screensChanged();
  void screenNamesChanged();
  void opacityChanged();
  void geometryChanged();

protected:
  /** Unlock click-through when the control window is hidden, minimized, or closed. */
  bool eventFilter(QObject* watched, QEvent* event) override;

private:
  void setCapabilities(beatglass::platform::OverlayCapabilities next);
  void detach();
  QScreen* resolveScreen() const;
  void clampToScreen();
  bool applyNative();
  void saveSettings();
  void scheduleSave();
  void observeScreen(QScreen* screen);
  void scheduleScreenUpdate();

  std::unique_ptr<beatglass::platform::OverlayNative> native_;
  std::unique_ptr<QSettings> settings_;
  beatglass::platform::OverlayCapabilities capabilities_;
  QTimer save_timer_;
  QTimer screen_timer_;
  QTimer drag_timer_;
  QPointer<QQuickWindow> overlay_;
  QPointer<QWindow> control_;
  QRect saved_geometry_;
  qreal saved_opacity_{0.9};
  bool click_through_{false};
  bool dragging_{false};
  bool restoring_{false};
  bool attaching_{false};
  bool applying_native_{false};
  bool have_snapshot_{false};
  bool updating_screens_{false};
  bool overlay_visible_{false};
};
} // namespace beatglass::desktop
