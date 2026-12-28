import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    required property var window
    property string viewMode: "waveform"
    property var waveformData: []
    property var spectrumData: []
    property var beatFrames: []
    property real totalFrames: 0
    property real playheadPosition: -1
    property bool showBeatMarkers: false
    property bool interactive: true
    property string emptyText: "No audio data yet"
    property bool compact: false

    signal seekRequested(real position)

    color: Qt.darker(window.activeSurfaceRaised, 1.15)
    border.color: window.activeBorder
    border.width: 1
    radius: 8
    clip: true

    onWaveformDataChanged: canvas.requestPaint()
    onSpectrumDataChanged: canvas.requestPaint()
    onViewModeChanged: canvas.requestPaint()
    onPlayheadPositionChanged: canvas.requestPaint()
    onShowBeatMarkersChanged: canvas.requestPaint()
    onBeatFramesChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent
        anchors.margins: 1
        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            var w = width
            var h = height
            if (w <= 2 || h <= 2) return

            // Subtle recessed backdrop with horizontal center rule
            ctx.fillStyle = Qt.darker(window.activeSurfaceRaised, 1.18)
            ctx.fillRect(0, 0, w, h)

            ctx.strokeStyle = window.activeBorder
            ctx.globalAlpha = 0.25
            ctx.lineWidth = 1
            ctx.beginPath()
            ctx.moveTo(0, h * 0.5)
            ctx.lineTo(w, h * 0.5)
            ctx.stroke()
            ctx.globalAlpha = 1.0

            var padX = compact ? 8 : 12
            var padY = compact ? 8 : 12
            var drawW = Math.max(1, w - padX * 2)
            var drawH = Math.max(1, h - padY * 2)

            var cPink = window.activePink
            var cCyan = window.activeCyan
            var cViolet = window.activeViolet

            if (root.viewMode === "waveform") {
                var wave = root.waveformData
                if (!wave || wave.length === 0) return

                // Optional beat markers behind waveform
                if (root.showBeatMarkers && root.beatFrames && root.beatFrames.length > 0 && root.totalFrames > 0) {
                    ctx.strokeStyle = window.activeAccent
                    ctx.globalAlpha = 0.28
                    ctx.lineWidth = 1
                    ctx.beginPath()
                    for (var b = 0; b < root.beatFrames.length; ++b) {
                        var bx = padX + (Number(root.beatFrames[b]) / root.totalFrames) * drawW
                        ctx.moveTo(bx, h - 10)
                        ctx.lineTo(bx, h)
                    }
                    ctx.stroke()
                    ctx.globalAlpha = 1.0
                }

                // Target ~64-84 lush vertical rounded pill bars matching track-analysis.png & overlay-context.png
                var barCount = Math.min(wave.length, compact ? 52 : 84)
                var gap = compact ? 2.5 : 3.2
                var barW = Math.max(2.0, (drawW - gap * (barCount - 1)) / barCount)
                var r = Math.min(barW * 0.5, 3.5)

                var grad = ctx.createLinearGradient(0, padY, 0, h - padY)
                grad.addColorStop(0.0, cPink)
                grad.addColorStop(0.5, cCyan)
                grad.addColorStop(1.0, cViolet)

                var glowGrad = ctx.createLinearGradient(0, padY, 0, h - padY)
                glowGrad.addColorStop(0.0, cPink)
                glowGrad.addColorStop(0.5, cCyan)
                glowGrad.addColorStop(1.0, cViolet)

                var drawBar = function(x, y, bw, bh, rad) {
                    var rr = Math.min(rad, bw * 0.5, bh * 0.5)
                    ctx.beginPath()
                    ctx.moveTo(x + rr, y)
                    ctx.lineTo(x + bw - rr, y)
                    ctx.quadraticCurveTo(x + bw, y, x + bw, y + rr)
                    ctx.lineTo(x + bw, y + bh - rr)
                    ctx.quadraticCurveTo(x + bw, y + bh, x + bw - rr, y + bh)
                    ctx.lineTo(x + rr, y + bh)
                    ctx.quadraticCurveTo(x, y + bh, x, y + bh - rr)
                    ctx.lineTo(x, y + rr)
                    ctx.quadraticCurveTo(x, y, x + rr, y)
                    ctx.closePath()
                    ctx.fill()
                }

                // Soft outer glow pass
                ctx.fillStyle = glowGrad
                ctx.globalAlpha = 0.22
                for (var gi = 0; gi < barCount; ++gi) {
                    var gIdx = Math.min(wave.length - 1, Math.floor(gi * wave.length / barCount))
                    var gPair = wave[gIdx]
                    if (!gPair || gPair.length < 2) continue
                    var gAmp = Math.max(Math.abs(Number(gPair[0])), Math.abs(Number(gPair[1])))
                    if (!isFinite(gAmp)) continue
                    var gScaled = Math.max(0.10, Math.min(1.0, Math.pow(gAmp, 0.72)))
                    var gBarH = Math.max(6, gScaled * drawH)
                    var gx = padX + gi * (barW + gap)
                    drawBar(gx - 1.5, h * 0.5 - gBarH * 0.5 - 1.5, barW + 3, gBarH + 3, r + 1.5)
                }

                // Crisp foreground pill bars
                ctx.fillStyle = grad
                ctx.globalAlpha = 0.96
                for (var i = 0; i < barCount; ++i) {
                    var idx = Math.min(wave.length - 1, Math.floor(i * wave.length / barCount))
                    var pair = wave[idx]
                    if (!pair || pair.length < 2) continue
                    var amp = Math.max(Math.abs(Number(pair[0])), Math.abs(Number(pair[1])))
                    if (!isFinite(amp)) continue
                    var scaled = Math.max(0.10, Math.min(1.0, Math.pow(amp, 0.72)))
                    var barH = Math.max(6, scaled * drawH)
                    var bx2 = padX + i * (barW + gap)
                    drawBar(bx2, h * 0.5 - barH * 0.5, barW, barH, r)
                }
                ctx.globalAlpha = 1.0
            } else {
                var spec = root.spectrumData
                if (!spec || spec.length === 0) return
                var bins = compact ? 44 : 72
                var sGap = compact ? 2.0 : 2.8
                var sBarW = Math.max(2.0, (drawW - sGap * (bins - 1)) / bins)
                var sGrad = ctx.createLinearGradient(0, padY, 0, h - padY)
                sGrad.addColorStop(0.0, cPink)
                sGrad.addColorStop(0.55, cCyan)
                sGrad.addColorStop(1.0, cViolet)
                ctx.fillStyle = sGrad
                // Log-ish bin grouping for musically balanced low/mid/high spectrum
                var usable = Math.min(spec.length, 256)
                for (var k = 0; k < bins; ++k) {
                    var t0 = Math.pow(k / bins, 1.45)
                    var t1 = Math.pow((k + 1) / bins, 1.45)
                    var b0 = Math.max(1, Math.floor(t0 * usable))
                    var b1 = Math.max(b0 + 1, Math.min(usable, Math.ceil(t1 * usable)))
                    var peak = 0
                    for (var j = b0; j < b1; ++j) {
                        var v = Number(spec[j])
                        if (isFinite(v) && v > peak) peak = v
                    }
                    var norm = Math.max(0.04, Math.min(1.0, Math.pow(peak * 4.5, 0.55)))
                    var bh = norm * drawH
                    var sx = padX + k * (sBarW + sGap)
                    ctx.globalAlpha = 0.22
                    ctx.fillRect(sx - 1, h - padY - bh - 2, sBarW + 2, bh + 2)
                    ctx.globalAlpha = 0.95
                    ctx.fillRect(sx, h - padY - bh, sBarW, bh)
                }
                ctx.globalAlpha = 1.0
            }

            // Crisp playhead indicator
            if (root.playheadPosition >= 0 && root.playheadPosition <= 1) {
                var px = padX + root.playheadPosition * drawW
                ctx.strokeStyle = window.activeAccent
                ctx.globalAlpha = 0.35
                ctx.lineWidth = 6
                ctx.beginPath()
                ctx.moveTo(px, 0)
                ctx.lineTo(px, h)
                ctx.stroke()

                ctx.strokeStyle = window.activeFg
                ctx.globalAlpha = 0.96
                ctx.lineWidth = 2
                ctx.beginPath()
                ctx.moveTo(px, 0)
                ctx.lineTo(px, h)
                ctx.stroke()
                ctx.globalAlpha = 1.0
            }
        }
    }

    Label {
        anchors.centerIn: parent
        visible: root.viewMode === "waveform"
            ? (!root.waveformData || root.waveformData.length === 0)
            : (!root.spectrumData || root.spectrumData.length === 0)
        text: root.emptyText
        color: window.activeMuted
        font.pixelSize: compact ? 11 : 12
    }

    MouseArea {
        anchors.fill: parent
        enabled: root.interactive
        cursorShape: root.interactive ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: function(mouse) {
            if (width <= 0) return
            var padX = root.compact ? 8 : 12
            var pos = Math.max(0, Math.min(1, (mouse.x - padX) / Math.max(1, width - padX * 2)))
            root.seekRequested(pos)
        }
        onPositionChanged: function(mouse) {
            if (!pressed || width <= 0) return
            var padX = root.compact ? 8 : 12
            var pos = Math.max(0, Math.min(1, (mouse.x - padX) / Math.max(1, width - padX * 2)))
            root.seekRequested(pos)
        }
    }
}
