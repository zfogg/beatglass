"""Shared loader for desktop QML/JS contract tests.

Reads every ``.qml`` and ``.js`` source file under ``src/desktop/qml/`` in a
deterministic, logical order so static contract tests work identically whether
the desktop UI lives in a single ``Main.qml`` or across modular sibling files.
"""

from __future__ import annotations

from pathlib import Path

DEFAULT_ROOT = Path(__file__).resolve().parents[2]

PREFERRED_ORDER: tuple[str, ...] = (
    "LibraryHelpers.qml",
    "OverlayHelpers.qml",
    "Main.qml",
    "V2Tokens.qml",
    "AppHeader.qml",
    "DjOverlayWindow.qml",
    "LibraryPage.qml",
    "PlaybackControlsCard.qml",
    "DjPage.qml",
    "VisualizationPanel.qml",
    "SettingsPage.qml",
    "AppDialogs.qml",
    "AppShortcuts.qml",
)

_SOURCE_SUFFIXES = frozenset({".qml", ".js"})


def desktop_qml_files(root: Path | None = None) -> list[Path]:
    """Return all desktop ``.qml`` and ``.js`` files in deterministic order."""
    repo_root = Path(root) if root is not None else DEFAULT_ROOT
    qml_dir = repo_root / "src" / "desktop" / "qml"
    if not qml_dir.is_dir():
        raise FileNotFoundError(f"Desktop QML directory not found: {qml_dir}")

    discovered: dict[str, Path] = {}
    for candidate in qml_dir.rglob("*"):
        if candidate.is_file() and candidate.suffix in _SOURCE_SUFFIXES:
            rel = candidate.relative_to(qml_dir).as_posix()
            discovered[rel] = candidate

    if not discovered:
        raise FileNotFoundError(f"No .qml or .js sources found under {qml_dir}")

    ordered: list[Path] = []
    seen: set[str] = set()
    for rel in PREFERRED_ORDER:
        if rel in discovered:
            ordered.append(discovered[rel])
            seen.add(rel)

    for rel in sorted(discovered):
        if rel not in seen:
            ordered.append(discovered[rel])

    return ordered


def read_desktop_qml(root: Path | None = None) -> str:
    """Read and concatenate all desktop ``.qml`` and ``.js`` sources."""
    return "\n".join(
        path.read_text(encoding="utf-8") for path in desktop_qml_files(root)
    )
