pragma Singleton
import QtQml
import "." as BeatglassDesign

QtObject {
    readonly property var themeNames: ["Light", "Dark", "High contrast", "Purple", "Blue", "Yellow"]
    readonly property var themeBackgrounds: ["#f2f4ef", "#10151c", "#000000", "#251f3e", "#102c43", "#332a1b"]
    readonly property var themeSurfaces: ["#ffffff", BeatglassDesign.V2Tokens.surface, "#0d1117", "#2e274d", "#153754", "#3f3422"]
    readonly property var themeSurfaceRaised: ["#e6ece8", BeatglassDesign.V2Tokens.surfaceRaised, "#161b22", "#39315e", "#1c4568", "#4d402a"]
    readonly property var themeBorders: ["#c5d1cc", BeatglassDesign.V2Tokens.border, "#6e7681", "#544985", "#2f5f87", "#6e5c3e"]
    readonly property var themeForegrounds: ["#142c2c", "#f1f6f7", "#ffffff", "#f9f5ff", "#effaff", "#fff9e8"]
    readonly property var themeMutedForegrounds: ["#4c6666", BeatglassDesign.V2Tokens.textMuted, "#d0d7de", "#c4b8e6", "#a7cde3", "#dfd0a8"]
    readonly property var themeAccentColors: ["#126f60", "#8ee5cc", "#8cffe2", "#d4a8ff", "#75d9ff", "#ffd45e"]
    readonly property var themeAccentTexts: ["#ffffff", "#0b1118", "#000000", "#1b1433", "#0a1d2e", "#241c0f"]
}
