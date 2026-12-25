// Adds a fullscreen button next to the light/dark button.
document.addEventListener("DOMContentLoaded", () => {
  const icons = document.querySelector(".content-icon-container");
  if (!icons || !document.fullscreenEnabled) return; // e.g. not supported on iPhone

  const button = document.createElement("button");
  button.type = "button";
  button.className = "fullscreen-toggle";
  button.title = "Toggle fullscreen";
  button.setAttribute("aria-label", "Toggle fullscreen");
  button.innerHTML = `
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5"
         stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
      <path d="M4 9V4h5M15 4h5v5M20 15v5h-5M9 20H4v-5"/>
    </svg>`;

  button.addEventListener("click", () => {
    if (document.fullscreenElement) {
      document.exitFullscreen();
    } else {
      document.documentElement.requestFullscreen();
    }
  });

  icons.prepend(button);
});
