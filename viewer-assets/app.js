const app = document.getElementById("app");

const imageTypes = new Set(["png", "jpg", "jpeg", "gif", "webp", "svg", "bmp", "ico", "avif"]);
const videoTypes = new Set(["mp4", "webm", "m3u8"]);
const audioTypes = new Set(["mp3", "mpeg", "wav", "ogg", "oga", "opus", "m4a", "aac", "flac", "weba"]);
const textTypes = new Set([
  "txt", "md", "markdown", "json", "xml", "html", "htm", "css", "js", "ts", "tsx",
  "jsx", "py", "java", "go", "rs", "cpp", "c", "h", "hpp", "cs", "yaml", "yml",
  "toml", "ini", "log", "csv", "sql", "sh", "ps1"
]);
const officeTypes = new Set(["docx", "docm", "xlsx", "xls", "xlsm", "csv", "pptx", "pptm", "pdf", "ofd"]);

let viewerController = null;

const formatBytes = (value) => {
  if (!Number.isFinite(value) || value < 0) return "";
  if (value < 1024) return `${value} B`;
  if (value < 1024 * 1024) return `${(value / 1024).toFixed(1)} KB`;
  return `${(value / 1024 / 1024).toFixed(value < 10 * 1024 * 1024 ? 1 : 0)} MB`;
};

const renderShell = (file) => {
  app.innerHTML = `
    <section class="preview">
      <header class="titlebar">
        <strong></strong>
        <span></span>
      </header>
      <div class="surface"></div>
    </section>
  `;
  app.querySelector("strong").textContent = file.name || "Preview";
  app.querySelector("span").textContent = [file.extension?.toUpperCase(), formatBytes(file.size)].filter(Boolean).join(" · ");
  return app.querySelector(".surface");
};

const renderState = (title, message) => {
  app.innerHTML = `<section class="state"><strong></strong><span></span></section>`;
  app.querySelector("strong").textContent = title;
  app.querySelector("span").textContent = message;
};

const useFlyfishViewer = async (surface, file) => {
  const api = window.FlyfishQuickLookViewer;
  if (!api?.mount || !officeTypes.has(file.extension)) {
    return false;
  }
  surface.innerHTML = `<div class="viewer-host"></div>`;
  const host = surface.querySelector(".viewer-host");
  viewerController?.destroy?.();
  viewerController = api.mount(host, file);
  return true;
};

const renderText = async (surface, file) => {
  const response = await fetch(file.url, { cache: "no-store" });
  const text = await response.text();
  const pre = document.createElement("pre");
  pre.textContent = text;
  surface.replaceChildren(pre);
};

const renderFallback = (surface, file) => {
  surface.innerHTML = `<section class="fallback"><strong>Preview unavailable</strong><span></span></section>`;
  surface.querySelector("span").textContent = `${file.name || "This file"} is not yet handled by the packaged preview bundle.`;
};

const previewFile = async (file) => {
  viewerController?.destroy?.();
  viewerController = null;
  const surface = renderShell(file);
  try {
    if (await useFlyfishViewer(surface, file)) return;
    if (file.extension === "pdf") {
      surface.innerHTML = `<iframe title="PDF preview"></iframe>`;
      surface.querySelector("iframe").src = file.url;
      return;
    }
    if (imageTypes.has(file.extension)) {
      const image = new Image();
      image.src = file.url;
      image.alt = file.name || "Image preview";
      surface.replaceChildren(image);
      return;
    }
    if (videoTypes.has(file.extension)) {
      const video = document.createElement("video");
      video.controls = true;
      video.autoplay = true;
      video.src = file.url;
      surface.replaceChildren(video);
      return;
    }
    if (audioTypes.has(file.extension)) {
      const audio = document.createElement("audio");
      audio.controls = true;
      audio.autoplay = true;
      audio.src = file.url;
      surface.replaceChildren(audio);
      return;
    }
    if (textTypes.has(file.extension)) {
      await renderText(surface, file);
      return;
    }
    renderFallback(surface, file);
  } catch (error) {
    renderState("Preview failed", error instanceof Error ? error.message : String(error));
  }
};

if (window.chrome?.webview) {
  window.chrome.webview.addEventListener("message", (event) => {
    if (event.data?.type === "preview-file") {
      previewFile(event.data);
    }
  });
} else {
  renderState("Waiting for native bridge", "This page is intended to run inside Flyfish QuickLook Win.");
}
