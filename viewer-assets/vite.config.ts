import { defineConfig } from 'vite';

export default defineConfig({
  build: {
    emptyOutDir: false,
    outDir: '.',
    lib: {
      entry: 'src/main.ts',
      name: 'FlyfishQuickLookViewer',
      fileName: () => 'flyfish-viewer-bundle.js',
      formats: ['iife'],
    },
  },
});
