import fs from 'node:fs';
import path from 'node:path';

const source = '/Users/wangyu/IdeaProjects/file-viewer3/packages/components/web/dist/flyfish-file-viewer-web.iife.js';
const target = path.resolve('flyfish-file-viewer-web.iife.js');

if (!fs.existsSync(source)) {
  throw new Error(`Missing built Flyfish web IIFE: ${source}`);
}

fs.copyFileSync(source, target);
console.log(`Copied ${source} -> ${target}`);
