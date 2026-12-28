pragma Singleton
import QtQml
import "." as BeatglassDesign

QtObject {
    readonly property var themeNames: ["Light", "Dark", "High contrast", "Purple", "Blue", "Yellow"]
    readonly property var themeBackgrounds: ["#f2f4ef", "#10151c", "#000000", "#151226", "#081a2a", "#211b12"]
    readonly property var themeRails: ["#e4ebe6", "#131b25", "#090b10", "#241a42", "#0c2844", "#382b17"]
    readonly property var themeSurfaces: ["#ffffff", "#1a2430", "#10141a", "#251f3e", "#102c43", "#332a1b"]
    readonly property var themeSurfaceRaised: ["#f3f7f4", "#202d3a", "#1c222b", "#30274c", "#163a56", "#403522"]
    readonly property var themeSelected: ["#e0f1e9", "#293e46", "#24463e", "#4b3459", "#224d66", "#574725"]
    readonly property var themeBorders: ["#c7d5d0", "#354651", "#a3b8c4", "#675480", "#456980", "#756542"]
    readonly property var themeForegrounds: ["#142c2c", "#f1f6f7", "#ffffff", "#f9f5ff", "#effaff", "#fff9e8"]
    readonly property var themeMutedForegrounds: ["#526b69", "#a9bbc2", "#e1e8ed", "#d4c5e7", "#b8d4e4", "#dfd0ad"]
    readonly property var themeAccentColors: ["#126f60", "#8ee5cc", "#8cffe2", "#d4a8ff", "#75d9ff", "#ffd45e"]
    readonly property var themeAccentTexts: ["#ffffff", "#102c27", "#001811", "#281438", "#062b3d", "#30220a"]
    readonly property var themeCyans: ["#00687f", "#86def2", "#aee9ff", "#a8dafa", "#75d9ff", "#a5e2f5"]
    readonly property var themePinks: ["#a43570", "#f49acb", "#ff9cd5", "#f49acb", "#f49acb", "#f49acb"]
    readonly property var themeViolets: ["#6545a2", "#c4a8ff", "#d2beff", "#d4a8ff", "#c4a8ff", "#c4a8ff"]
    readonly property var themeGolds: ["#875412", "#ffd080", "#ffe19c", "#ffd080", "#ffcd84", "#ffd45e"]
}
