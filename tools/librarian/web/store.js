// The librarian's storage in the browser: a small key-value store in IndexedDB (the bank folder's handle, the D-50 data), the bank
// folder walked (File System Access API, or the files of an <input webkitdirectory>), files written into it, and a .zip for a
// download when there is no folder to write into. Nothing here leaves the browser.

/* ------------------------------------------------------------------ IndexedDB: one object store of keys and values */
const DB = 'd50-librarian', OS = 'kv';
let dbp = null;
function db() {
  if (!dbp) dbp = new Promise((res, rej) => {
    const r = indexedDB.open(DB, 1);
    r.onupgradeneeded = () => r.result.createObjectStore(OS);
    r.onsuccess = () => res(r.result);
    r.onerror = () => rej(r.error);
  });
  return dbp;
}
async function tx(mode, f) {
  const d = await db();
  return new Promise((res, rej) => {
    const t = d.transaction(OS, mode), r = f(t.objectStore(OS));
    t.oncomplete = () => res(r && r.result);
    t.onerror = t.onabort = () => rej(t.error);
  });
}
export const kvGet = (k) => tx('readonly', (s) => s.get(k));
export const kvSet = (k, v) => tx('readwrite', (s) => s.put(v, k));
export const kvDel = (k) => tx('readwrite', (s) => s.delete(k));

/* ------------------------------------------------------------------ the bank folder */
// A folder is { name, handle (or null), files: Map(path -> { name, size, lastModified, get(): Promise<File> }) }; paths are relative to
// the folder, with '/' between the parts.
export const canPickFolder = () => typeof window.showDirectoryPicker === 'function';

export async function walkHandle(handle) {
  const files = new Map();
  async function walk(dir, pre) {
    for await (const [name, h] of dir.entries()) {
      if (name.startsWith('.')) continue;
      if (h.kind === 'directory') await walk(h, pre + name + '/');
      else files.set(pre + name, { name, get: () => h.getFile() });
    }
  }
  await walk(handle, '');
  return { name: handle.name, handle, files };
}
export function fromFileList(list) {
  const files = new Map();
  let name = 'the picked folder';
  for (const f of list) {
    const rel = f.webkitRelativePath || f.name, parts = rel.split('/');
    if (parts.length > 1) { name = parts[0]; parts.shift(); }
    if (parts.some((p) => p.startsWith('.'))) continue;
    files.set(parts.join('/'), { name: f.name, get: async () => f });
  }
  return { name, handle: null, files };
}
/* read (or read and write) permission for a kept handle: 'granted', 'prompt' or 'denied'; ask=true asks (needs a click) */
export async function permission(handle, write = false, ask = false) {
  const opt = { mode: write ? 'readwrite' : 'read' };
  if (!handle.queryPermission) return 'granted';
  let p = await handle.queryPermission(opt);
  if (p === 'prompt' && ask) p = await handle.requestPermission(opt);
  return p;
}
/* a file written into the folder's handle at path (folders made as needed) */
export async function writeFile(handle, path, bytes) {
  const parts = path.split('/');
  let dir = handle;
  for (const p of parts.slice(0, -1)) dir = await dir.getDirectoryHandle(p, { create: true });
  const f = await dir.getFileHandle(parts[parts.length - 1], { create: true });
  const w = await f.createWritable();
  await w.write(bytes);
  await w.close();
}

/* ------------------------------------------------------------------ a .zip (stored, no compression) */
const CRC_T = (() => {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; t[n] = c >>> 0; }
  return t;
})();
function crc32(d) { let c = 0xFFFFFFFF; for (let i = 0; i < d.length; i++) c = CRC_T[(c ^ d[i]) & 0xFF] ^ (c >>> 8); return (c ^ 0xFFFFFFFF) >>> 0; }
export function zip(entries) {                       // entries: [{ path, bytes }] -> Uint8Array
  const enc = new TextEncoder(), parts = [], central = [];
  let off = 0;
  const now = new Date();
  const dosTime = (now.getHours() << 11) | (now.getMinutes() << 5) | (now.getSeconds() >> 1);
  const dosDate = ((now.getFullYear() - 1980) << 9) | ((now.getMonth() + 1) << 5) | now.getDate();
  for (const e of entries) {
    const name = enc.encode(e.path), crc = crc32(e.bytes), n = e.bytes.length;
    const h = new DataView(new ArrayBuffer(30));
    h.setUint32(0, 0x04034B50, true); h.setUint16(4, 20, true); h.setUint16(6, 0x0800, true); h.setUint16(8, 0, true);
    h.setUint16(10, dosTime, true); h.setUint16(12, dosDate, true); h.setUint32(14, crc, true); h.setUint32(18, n, true);
    h.setUint32(22, n, true); h.setUint16(26, name.length, true); h.setUint16(28, 0, true);
    const c = new DataView(new ArrayBuffer(46));
    c.setUint32(0, 0x02014B50, true); c.setUint16(4, 20, true); c.setUint16(6, 20, true); c.setUint16(8, 0x0800, true);
    c.setUint16(10, 0, true); c.setUint16(12, dosTime, true); c.setUint16(14, dosDate, true); c.setUint32(16, crc, true);
    c.setUint32(20, n, true); c.setUint32(24, n, true); c.setUint16(28, name.length, true); c.setUint32(42, off, true);
    parts.push(new Uint8Array(h.buffer), name, e.bytes);
    central.push(new Uint8Array(c.buffer), name);
    off += 30 + name.length + n;
  }
  const cdSize = central.reduce((s, b) => s + b.length, 0);
  const end = new DataView(new ArrayBuffer(22));
  end.setUint32(0, 0x06054B50, true); end.setUint16(8, entries.length, true); end.setUint16(10, entries.length, true);
  end.setUint32(12, cdSize, true); end.setUint32(16, off, true);
  const all = [...parts, ...central, new Uint8Array(end.buffer)];
  const out = new Uint8Array(all.reduce((s, b) => s + b.length, 0));
  let o = 0;
  for (const b of all) { out.set(b, o); o += b.length; }
  return out;
}
export function download(bytes, name, type = 'application/zip') {
  const url = URL.createObjectURL(new Blob([bytes], { type }));
  const a = document.createElement('a');
  a.href = url; a.download = name;
  document.body.append(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(url), 60000);
}
