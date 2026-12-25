// Adds a menu button (bottom left) that hides or shows the sidebar.
// The choice is saved in the browser, so it follows you from page to page.
const SIDEBAR_KEY = "sidebar-hidden";
const root = document.documentElement;

// Runs straight away, so a hidden sidebar doesn't flash into view
root.classList.toggle("sidebar-hidden", localStorage.getItem(SIDEBAR_KEY) === "true");

document.addEventListener("DOMContentLoaded", () => {
  const button = document.createElement("button");
  button.type = "button";
  button.className = "menu-button";
  button.title = "Toggle sidebar";
  button.setAttribute("aria-label", "Toggle sidebar");
  button.innerHTML = '<svg aria-hidden="true"><use href="#svg-menu"></use></svg>'; // Furo's own icon

  button.addEventListener("click", () => {
    const hidden = root.classList.toggle("sidebar-hidden");
    localStorage.setItem(SIDEBAR_KEY, hidden);
  });

  // The area around the button; covers the left edge when the sidebar is hidden
  const area = document.createElement("div");
  area.className = "menu-area";
  area.append(button);
  document.body.append(area);
});
