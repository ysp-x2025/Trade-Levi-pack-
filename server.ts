import express from 'express';
import fs from 'node:fs';
import path from 'node:path';
import { execFile } from 'node:child_process';
import { promisify } from 'node:util';

const execFileAsync = promisify(execFile);

const PORT = 3000;
const ROOT_DIR = process.cwd();
const MOD_DIR = path.join(ROOT_DIR, 'TradeCycling');

interface ProjectFileEntry {
  path: string;
  size: number;
  isBinary: boolean;
  content: string | null;
}

const BINARY_EXTENSIONS = new Set(['.png', '.jpg', '.jpeg', '.so', '.levipack', '.zip', '.a']);

function walkDirectory(dir: string, baseDir: string, out: ProjectFileEntry[]): void {
  if (!fs.existsSync(dir)) {
    return;
  }
  const entries = fs.readdirSync(dir, { withFileTypes: true }).sort((a, b) => a.name.localeCompare(b.name));
  for (const entry of entries) {
    const fullPath = path.join(dir, entry.name);
    const relPath = path.relative(baseDir, fullPath).replace(/\\/g, '/');
    if (entry.isDirectory()) {
      walkDirectory(fullPath, baseDir, out);
    } else if (entry.isFile()) {
      const stat = fs.statSync(fullPath);
      const ext = path.extname(entry.name).toLowerCase();
      const isBinary = BINARY_EXTENSIONS.has(ext);
      out.push({
        path: relPath,
        size: stat.size,
        isBinary,
        content: isBinary ? null : fs.readFileSync(fullPath, 'utf8'),
      });
    }
  }
}

async function startServer(): Promise<void> {
  const app = express();
  app.use(express.json());

  app.get('/api/project-files', (_req, res) => {
    const files: ProjectFileEntry[] = [];
    walkDirectory(MOD_DIR, MOD_DIR, files);
    const rootWorkflowPath = path.join(ROOT_DIR, '.github', 'workflows', 'build.yml');
    const rootWorkflow = fs.existsSync(rootWorkflowPath)
      ? fs.readFileSync(rootWorkflowPath, 'utf8')
      : null;
    res.json({
      modId: 'trade_cycling',
      targetVersion: '1.26.66',
      abi: 'arm64-v8a',
      fileCount: files.length,
      rootWorkflow,
      files,
    });
  });

  app.get('/api/download-source', async (_req, res) => {
    if (!fs.existsSync(MOD_DIR)) {
      res.status(404).json({ error: 'TradeCycling source directory not found.' });
      return;
    }

    const zipPath = '/tmp/TradeCycling-0.1.0-src.zip';
    const pyScript = `
import os, zipfile
root = ${JSON.stringify(MOD_DIR)}
out = ${JSON.stringify(zipPath)}
with zipfile.ZipFile(out, "w", compression=zipfile.ZIP_DEFLATED) as zf:
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames.sort()
        for fn in sorted(filenames):
            full = os.path.join(dirpath, fn)
            arc = os.path.join("TradeCycling", os.path.relpath(full, root))
            zf.write(full, arc)
`;

    try {
      await execFileAsync('python3', ['-c', pyScript]);
      res.download(zipPath, 'TradeCycling-0.1.0-src.zip');
    } catch (err) {
      res.status(500).json({ error: err instanceof Error ? err.message : 'Failed to bundle source archive.' });
    }
  });

  if (process.env.NODE_ENV === 'production') {
    const distDir = path.join(ROOT_DIR, 'dist');
    app.use(express.static(distDir));
    app.get('/{*splat}', (_req, res) => {
      res.sendFile(path.join(distDir, 'index.html'));
    });
  } else {
    const { createServer: createViteServer } = await import('vite');
    const vite = await createViteServer({
      server: { middlewareMode: true },
      appType: 'spa',
    });
    app.use(vite.middlewares);
  }

  app.listen(PORT, '0.0.0.0', () => {
    console.log(`Server listening on http://0.0.0.0:${PORT}`);
  });
}

startServer().catch((err) => {
  console.error(err);
  process.exit(1);
});
