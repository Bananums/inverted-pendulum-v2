"""Catppuccin colours for the Furo Sphinx theme."""

from catppuccin import PALETTE

ACCENT = "peach"  # sidebar links; try "mauve", "blue", "teal", "peach"...


def catppuccin_css(name):
    """Map a Catppuccin flavour, e.g. "latte", onto Furo's CSS variables."""
    flavor = getattr(PALETTE, name)
    c = {color.identifier: color.hex for color in flavor.colors}
    css = {
        "color-foreground-primary": c["text"],
        "color-foreground-secondary": c["subtext1"],
        "color-foreground-muted": c["subtext0"],
        "color-foreground-border": c["overlay0"],
        "color-background-primary": c["base"],
        "color-background-secondary": c["mantle"],
        "color-background-hover": c["surface0"],
        "color-background-hover--transparent": c["surface0"] + "00",
        "color-background-border": c["surface0"],
        "color-background-item": c["surface1"],
        "color-brand-primary": c[ACCENT],
        "color-brand-content": c["blue"],
        "color-brand-visited": c["lavender"],
        "color-problematic": c["red"],
        "color-highlighted-background": c["surface1"],
        "color-highlight-on-target": c["surface0"],
        "color-admonition-background": c["mantle"],
        "color-card-background": c["mantle"],
        "color-card-border": c["surface0"],
    }
    admonitions = {
        "note": "blue", "seealso": "sapphire", "tip": "green", "hint": "teal",
        "important": "mauve", "warning": "yellow", "caution": "peach",
        "attention": "peach", "danger": "red", "error": "red",
    }
    for kind, color in admonitions.items():
        css[f"color-admonition-title--{kind}"] = c[color]
        css[f"color-admonition-title-background--{kind}"] = c[color] + "33"
    return css
