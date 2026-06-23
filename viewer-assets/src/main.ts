import { mountViewer } from '@file-viewer/web';
import officeRenderers from '@file-viewer/preset-office';
import liteRenderers from '@file-viewer/preset-lite';

declare global {
  interface Window {
    FlyfishQuickLookViewer?: {
      mount(container: HTMLElement, file: { url: string; name: string }): unknown;
    };
  }
}

window.FlyfishQuickLookViewer = {
  mount(container, file) {
    return mountViewer(container, {
      url: file.url,
      filename: file.name,
      options: {
        rendererMode: 'replace',
        builtinRenderers: 'none',
        renderers: [officeRenderers, liteRenderers],
        toolbar: {
          download: false,
          print: false,
          exportHtml: false,
          zoom: true,
          position: 'bottom-right',
        },
        search: true,
        ai: true,
      },
    });
  },
};
