import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))  # find catppuccin_furo.py
from catppuccin_furo import catppuccin_css

project = "Inverted Pendulum"
author = "Bananums"
copyright = f"2026, {author}"

extensions = [
    "myst_parser",
    "sphinx.ext.mathjax",
    "sphinxcontrib.mermaid",
    "sphinx_design",                    # grids, e.g. image next to a table
]

myst_enable_extensions = ["dollarmath", "amsmath", "colon_fence"]
myst_fence_as_directive = ["mermaid"]   # keeps your ```mermaid blocks working
myst_heading_anchors = 3

numfig = True                           # numbered figures and tables
exclude_patterns = ["_build", "notes", "Thumbs.db", ".DS_Store"]

html_theme = "furo"
html_title = project
html_logo = "_static/logo-cart-animated-calm.svg"          # above the title in the sidebar
html_favicon = "_static/favicon.svg"    # icon in the browser tab
html_static_path = ["_static"]
html_css_files = ["custom.css"]         # layout tweaks
html_js_files = ["fullscreen.js", "sidebar.js", "theme-toggle.js"]  # page buttons

# --- Catppuccin theme: Latte (light) and Macchiato (dark) ---
html_theme_options = {
    "top_of_page_buttons": [],          # hide the "view this page" icon
    "light_css_variables": catppuccin_css("latte"),
    "dark_css_variables": catppuccin_css("macchiato"),
}

# Matching colours inside code blocks
pygments_style = "catppuccin-latte"
pygments_dark_style = "catppuccin-macchiato"
