// WASI minimo en memoria: lo justo para clang, ld.lld, vita-elf-create y los dos traductores del port.
const enc = new TextEncoder(), dec = new TextDecoder();

export class Disco {
    constructor() { this.files = new Map(); this.dirs = new Map([['/', 1]]); this.inos = 10; }
    // cada ruta necesita su propio numero (ino): clang salta cabeceras "repetidas" si coinciden
    dir(p) { while (p !== '' && !this.dirs.has(p)) { this.dirs.set(p, this.inos++); p = p.slice(0, p.lastIndexOf('/')); } }
    add(p, d) { this.files.set(p, { d, len: d.length, ino: this.inos++ }); this.dir(p.slice(0, p.lastIndexOf('/'))); }
    read(p) { const f = this.files.get(p); return f ? f.d.slice(0, f.len) : null; }
    delete(p) { this.files.delete(p); }
}

function norm(base, p) {
    const out = [];
    for (const s of (p.startsWith('/') ? p : base + '/' + p).split('/')) { if (s === '' || s === '.') continue; if (s === '..') out.pop(); else out.push(s); }
    return '/' + out.join('/');
}

class Exit { constructor(c) { this.code = c; } }

export function run(module, args, disco) {
    let mem, salida = '';
    const { files, dirs } = disco;
    const fds = new Map([[0, {}], [1, {}], [2, {}], [3, { dir: '/' }]]); let next = 4;
    const dv = () => new DataView(mem.buffer), u8 = () => new Uint8Array(mem.buffer);
    const s = (p, l) => dec.decode(u8().slice(p, p + l));
    const stat = (ptr, type, size, ino) => { const v = dv(); u8().fill(0, ptr, ptr + 64); v.setBigUint64(ptr + 8, BigInt(ino), true); v.setUint8(ptr + 16, type); v.setBigUint64(ptr + 24, 1n, true); v.setBigUint64(ptr + 32, BigInt(size), true); };
    const iov = (iovs, n, fn) => { const v = dv(); let total = 0; for (let i = 0; i < n; i++) { const p = v.getUint32(iovs + i * 8, true), l = v.getUint32(iovs + i * 8 + 4, true); const k = fn(p, l); total += k; if (k < l) break; } return total; };
    const readAt = (f, pos, iovs, n) => { let at = pos; return iov(iovs, n, (p, l) => { const k = Math.max(0, Math.min(l, f.len - at)); u8().set(f.d.subarray(at, at + k), p); at += k; return k; }); };
    const writeAt = (f, pos, iovs, n) => { let at = pos; return iov(iovs, n, (p, l) => {
        if (at + l > f.d.length) { const g = new Uint8Array(Math.max(at + l, f.d.length * 2, 65536)); g.set(f.d.subarray(0, f.len)); f.d = g; }
        f.d.set(u8().subarray(p, p + l), at); at += l; f.len = Math.max(f.len, at); return l; }); };
    const at = (fd, p, l) => norm(fds.get(fd).dir, s(p, l));
    const w = {
        args_sizes_get: (c, l) => { dv().setUint32(c, args.length, true); dv().setUint32(l, args.reduce((t, a) => t + enc.encode(a).length + 1, 0), true); return 0; },
        args_get: (ptrs, buf) => { for (const a of args) { dv().setUint32(ptrs, buf, true); ptrs += 4; const b = enc.encode(a + '\0'); u8().set(b, buf); buf += b.length; } return 0; },
        environ_sizes_get: (c, l) => { dv().setUint32(c, 0, true); dv().setUint32(l, 0, true); return 0; },
        environ_get: () => 0,
        clock_res_get: (id, out) => { dv().setBigUint64(out, 1000n, true); return 0; },
        clock_time_get: (id, prec, out) => { dv().setBigUint64(out, BigInt(Math.round(performance.now() * 1e6)), true); return 0; },
        random_get: (p, l) => { crypto.getRandomValues(u8().subarray(p, p + Math.min(l, 65536))); return 0; },
        proc_exit: c => { throw new Exit(c); },
        sched_yield: () => 0,
        fd_prestat_get: (fd, out) => { if (fd !== 3) return 8; dv().setUint8(out, 0); dv().setUint32(out + 4, 1, true); return 0; },
        fd_prestat_dir_name: (fd, p) => { u8()[p] = 47; return 0; },
        fd_fdstat_get: (fd, out) => { const f = fds.get(fd); if (!f) return 8; u8().fill(0, out, out + 24); dv().setUint8(out, fd < 3 ? 2 : f.dir ? 3 : 4); dv().setBigUint64(out + 8, 0xffffffffn, true); dv().setBigUint64(out + 16, 0xffffffffn, true); return 0; },
        fd_fdstat_set_flags: () => 0,
        fd_filestat_get: (fd, out) => { const f = fds.get(fd); if (!f) return 8; if (fd < 3) stat(out, 2, 0, fd); else if (f.dir) stat(out, 3, 0, dirs.get(f.dir)); else stat(out, 4, f.file.len, f.file.ino); return 0; },
        fd_filestat_set_size: (fd, size) => { const f = fds.get(fd).file; const n = Number(size); if (n > f.d.length) { const g = new Uint8Array(n); g.set(f.d.subarray(0, f.len)); f.d = g; } f.len = n; return 0; },
        fd_close: fd => fds.delete(fd) ? 0 : 8,
        fd_read: (fd, iovs, n, out) => { const f = fds.get(fd); if (!f) return 8; const k = f.file ? readAt(f.file, f.pos, iovs, n) : 0; if (f.file) f.pos += k; dv().setUint32(out, k, true); return 0; },
        fd_pread: (fd, iovs, n, off, out) => { const f = fds.get(fd); if (!f || !f.file) return 8; dv().setUint32(out, readAt(f.file, Number(off), iovs, n), true); return 0; },
        fd_write: (fd, iovs, n, out) => { const f = fds.get(fd); if (!f) return 8; let k; if (fd < 3) k = iov(iovs, n, (p, l) => { if (salida.length < 20000) salida += s(p, l); return l; }); else { k = writeAt(f.file, f.pos, iovs, n); f.pos += k; } dv().setUint32(out, k, true); return 0; },
        fd_pwrite: (fd, iovs, n, off, out) => { const f = fds.get(fd); if (!f || !f.file) return 8; dv().setUint32(out, writeAt(f.file, Number(off), iovs, n), true); return 0; },
        fd_seek: (fd, off, whence, out) => { const f = fds.get(fd); if (!f || !f.file) return 70; const base = whence === 0 ? 0 : whence === 1 ? f.pos : f.file.len; f.pos = base + Number(off); dv().setBigUint64(out, BigInt(f.pos), true); return 0; },
        fd_tell: (fd, out) => { dv().setBigUint64(out, BigInt(fds.get(fd).pos), true); return 0; },
        fd_sync: () => 0, fd_datasync: () => 0, fd_advise: () => 0,
        fd_readdir: (fd, buf, len, cookie, used) => { dv().setUint32(used, 0, true); return 0; },
        path_open: (fd, df, p, l, oflags, rb, ri, ff, out) => {
            const path = at(fd, p, l); let e;
            if (dirs.has(path)) e = { dir: path };
            else {
                let f = files.get(path);
                if (!f) { if (!(oflags & 1)) return 44; disco.add(path, new Uint8Array(0)); f = files.get(path); }
                else { if (oflags & 4) return 20; if (oflags & 8) f.len = 0; }
                if (oflags & 2) return 54;
                e = { file: f, pos: 0 };
            }
            fds.set(next, e); dv().setUint32(out, next++, true); return 0;
        },
        path_filestat_get: (fd, fl, p, l, out) => { const path = at(fd, p, l); if (dirs.has(path)) stat(out, 3, 0, dirs.get(path)); else if (files.has(path)) { const f = files.get(path); stat(out, 4, f.len, f.ino); } else return 44; return 0; },
        path_readlink: () => 28,
        path_create_directory: (fd, p, l) => { const path = at(fd, p, l); if (dirs.has(path)) return 20; disco.dir(path); return 0; },
        path_unlink_file: (fd, p, l) => files.delete(at(fd, p, l)) ? 0 : 44,
        path_remove_directory: () => 0,
        path_rename: (fd, p, l, fd2, p2, l2) => { const a = at(fd, p, l), b = at(fd2, p2, l2); if (!files.has(a)) return 44; files.set(b, files.get(a)); files.delete(a); return 0; },
    };
    const imports = {};
    for (const i of WebAssembly.Module.imports(module)) (imports[i.module] ||= {})[i.name] = w[i.name] || (() => 52);
    const inst = new WebAssembly.Instance(module, imports); mem = inst.exports.memory;
    let code = 0;
    try { inst.exports._start(); } catch (e) { if (e instanceof Exit) code = e.code; else { code = -1; salida += '\n' + e; } }
    return { code, salida };
}
