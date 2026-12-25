// Makes the theme button switch between light and dark only.
// Furo's own button has a third step, "auto", which follows the device.
const deviceTheme = matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light";

// First visit: start with the device's theme
if (document.body.dataset.theme === "auto") {
  document.body.dataset.theme = deviceTheme;
}

// "true" = run before Furo's own click handler, so we can replace it
document.addEventListener("click", (event) => {
  if (!event.target.closest(".theme-toggle")) return;
  event.stopPropagation();

  const theme = document.body.dataset.theme === "dark" ? "light" : "dark";
  document.body.dataset.theme = theme;
  localStorage.setItem("theme", theme); // same place Furo saves it
}, true);
