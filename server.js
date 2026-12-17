const http = require('http');
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const PORT = 3000;
const EXE_NAME = process.platform === 'win32' ? 'quicksort_engine.exe' : './quicksort_engine';

const server = http.createServer((req, res) => {
  if (req.method === 'GET' && req.url === '/') {
    const html = fs.readFileSync(path.join(__dirname, 'index.html'), 'utf8');
    res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
    res.end(html);
    return;
  }

  if (req.method === 'POST' && req.url === '/api/benchmark') {
    let body = '';
    req.on('data', chunk => { body += chunk; });
    req.on('end', () => {
      try {
        const { mode, sortBy, order, condition, sizes } = JSON.parse(body);
        const args = [
          String(mode || 'both'),
          String(sortBy || 'price'),
          String(order || 'asc'),
          String(condition || 'random'),
          String(sizes || '10,100,500,1000,2500,5000,10000')
        ];

        const exePath = path.join(__dirname, EXE_NAME);
        const output = execFileSync(exePath, args, {
          cwd: __dirname,
          encoding: 'utf8',
          maxBuffer: 10 * 1024 * 1024
        });

        res.writeHead(200, { 'Content-Type': 'application/json' });
        res.end(output);
      } catch (err) {
        res.writeHead(500, { 'Content-Type': 'application/json' });
        res.end(JSON.stringify({
          error: 'Gagal menjalankan engine C++. Pastikan quicksort_engine.cpp sudah di-compile.',
          detail: err.message
        }));
      }
    });
    return;
  }

  res.writeHead(404);
  res.end('Not Found');
});

server.listen(PORT, () => {
  console.log(`Server berjalan di http://localhost:${PORT}`);
});