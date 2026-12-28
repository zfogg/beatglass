#pragma once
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

namespace beatglass::linux_platform {
/** Detected Linux display-server overlay backend. */
enum class OverlayBackendKind {
  unavailable,
  x11,
  wayland_layer_shell,
  wayland_fallback,
};

/** Runtime-probed overlay capability summary for the active Linux session. */
struct OverlayCapabilities {
  OverlayBackendKind backend{OverlayBackendKind::unavailable};
  bool available{false};
  bool click_through_supported{false};
  bool positioning_supported{false};
  QString backend_name{QStringLiteral("Unavailable")};
  QString diagnostic;
};

/** Private GUI-thread native Linux overlay operations seam (X11 / Wayland layer-shell / fallback).
 * The implementation never owns the Qt window; a false result means native configuration failed. */
class OverlayNative {
public:
  virtual ~OverlayNative() = default;
  /** Probe the active display server / compositor capabilities for `window`. */
  virtual OverlayCapabilities probe(QQuickWindow* window) = 0;
  /** Apply native flags, layer-shell placement, and click-through input region. */
  virtual bool apply(QQuickWindow* window, bool clickThrough,
                     QScreen* screen, const QRect& geometry) = 0;
  /** Reset adapter-side state after the Qt window is hidden or destroyed. */
  virtual void reset() noexcept {}
};

/** Create the runtime-probing Linux native overlay adapter (X11 + Wayland layer-shell + fallback). */
std::unique_ptr<OverlayNative> makeOverlayNative();

/** GUI-thread Linux overlay controller exposing the shared QML `overlayBridge` contract.
 * Automatically probes X11 vs Wayland (`zwlr_layer_shell_v1` + `LayerShellQt`) at runtime,
 * falls back cleanly when a compositor (e.g. GNOME Wayland) denies overlay capabilities,
 * and enforces escape-window unlock invariants whenever the control window hides or minimizes. */
class OverlayController final : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool clickThrough READ clickThrough NOTIFY clickThroughChanged)
  Q_PROPERTY(bool available READ available NOTIFY availableChanged)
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
  /** Construct on the GUI thread, owning `native` and optional `settings`. */
  explicit OverlayController(std::unique_ptr<OverlayNative> native = {},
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
  /** Enable click-through only when the backend supports it and the distinct control window is visible. */
  Q_INVOKABLE bool setClickThrough(bool enabled);
  bool clickThrough() const;
  bool available() const;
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
  /** Begin a GUI-thread interactive drag (uses system move on X11/Wayland). */
  Q_INVOKABLE bool beginDrag();
  /** Compatibility hook for pointer drag updates. */
  Q_INVOKABLE void dragToCursor();
  /** End an active drag and persist updated geometry. */
  Q_INVOKABLE void endDrag();

signals:
  void clickThroughChanged();
  void availableChanged();
  void screensChanged();
  void screenNamesChanged();
  void opacityChanged();
  void geometryChanged();

protected:
  /** Unlock click-through when the control window is hidden, minimized, or closed. */
  bool eventFilter(QObject* watched, QEvent* event) override;

private:
  void setCapabilities(OverlayCapabilities next);
  void detach();
  bool applyNative();
  void saveSettings();
  void scheduleSave();
  void observeScreen(QScreen* screen);
  void scheduleScreenUpdate();

  std::unique_ptr<OverlayNative> native_;
  std::unique_ptr<QSettings> settings_;
  OverlayCapabilities capabilities_;
  QTimer save_timer_;
  QTimer screen_timer_;
  QPointer<QQuickWindow> overlay_;
  QPointer<QWindow> control_;
  QRect saved_geometry_;
  qreal saved_opacity_{0.9};
  bool click_through_{false};
  bool dragging_{false};
  bool restoring_{false};
  bool have_snapshot_{false};
  bool updating_screens_{false};
};
} // namespace beatglass::linux_platform
