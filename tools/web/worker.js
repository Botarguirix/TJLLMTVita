// Cada trabajador hace un paso: convertir, traducir, compilar un archivo o unir todo.
import { Disco, run } from './wasi.js';
import { makeFself } from './fself.js';

const gunzip = async b => new Uint8Array(await new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer());
const bytes = async u => { const r = await fetch(u); if (!r.ok) throw new Error('no puedo leer ' + u); return new Uint8Array(await r.arrayBuffer()); };
const modulo = async u => { const b = await bytes(u); return WebAssembly.compile(u.endsWith('.gz') ? await gunzip(b) : b); };
const corre = (m, args, disco) => { const r = run(m, args, disco); if (r.code !== 0) throw new Error(args[0] + ' ha fallado (' + r.code + ')\n' + r.salida.slice(0, 3000)); return r; };

async function untar(disco, url, raiz) {
    const t = await gunzip(await bytes(url)), dec = new TextDecoder();
    const str = (o, l) => { const s = t.subarray(o, o + l), z = s.indexOf(0); return dec.decode(z < 0 ? s : s.subarray(0, z)); };
    let largo = null;
    for (let o = 0; o + 512 <= t.length && t[o];) {
        const size = parseInt(str(o + 124, 12).trim() || '0', 8), tipo = str(o + 156, 1), prefijo = str(o + 345, 155);
        const nombre = largo || (prefijo ? prefijo + '/' : '') + str(o, 100); largo = null;
        const datos = t.subarray(o + 512, o + 512 + size); o += 512 + Math.ceil(size / 512) * 512;
        if (tipo === 'L') largo = dec.decode(datos).replace(/\0+$/, '');
        else if (tipo === 'x') { const m = /\d+ path=([^\n]+)\n/.exec(dec.decode(datos)); if (m) largo = m[1]; }
        else if (tipo === '0' || tipo === '') disco.add(raiz + '/' + nombre.replace(/^\.\//, ''), datos);
    }
}

let clang, cabeceras;   // se preparan una vez por trabajador
async function prepararClang(fuentes) {
    clang = await modulo('herramientas/llvm.wasm.gz');
    cabeceras = new Disco();
    await untar(cabeceras, 'herramientas/headers.tar.gz', '/sdk');
    for (const f of fuentes) cabeceras.add('/src/' + f, await bytes('motor/src/' + f));
    cabeceras.dir('/out');
}

const trabajos = {
    async convertir({ datos }) {
        const d = new Disco(); d.add('/in/data.win', datos); d.dir('/vsdata/snd');
        corre(await modulo('convertir.wasm'), ['convertir', '/in/data.win', '/vsdata'], d);
        const vsd = d.read('/vsdata/game.vsd');
        return { vsd };
    },
    async traducir({ vsd }) {
        const d = new Disco(); d.add('/vsdata/game.vsd', vsd); d.dir('/gen');
        corre(await modulo('vsaot.wasm'), ['vsaot', '/vsdata/game.vsd', '/gen'], d);
        const generados = [...d.files.keys()].filter(f => f.startsWith('/gen/') && f.endsWith('.cpp')).map(f => ({ nombre: f.slice(5), datos: d.read(f) }));
        return { generados };
    },
    async compilar({ nombre, datos, fuentes }) {
        if (!clang) await prepararClang(fuentes);
        cabeceras.add('/src/' + nombre, datos);
        const inc = [...cabeceras.dirs.keys()].find(d => /\/cxx\/[^/]+$/.test(d)), base = inc.slice(0, inc.indexOf('/cxx/'));
        const obj = '/out/' + nombre + '.o';
        corre(clang, ['clang++', '-cc1', '-triple', 'thumbv7-unknown-none-eabihf', '-mrelocation-model', 'static', '-disable-free',
            '-target-cpu', 'cortex-a9', '-target-feature', '+neon', '-target-feature', '+vfp3', '-target-feature', '-hwdiv', '-target-feature', '-hwdiv-arm',
            '-target-abi', 'aapcs', '-mfloat-abi', 'hard', '-fshort-enums', '-femulated-tls', '-O3', '-ffp-contract=off', '-std=gnu++17', '-fgnuc-version=4.2.1',
            '-ffunction-sections', '-fdata-sections', '-D__vita__', '-DNDEBUG', '-DVS_HAVE_AOT', '-w',
            '-I/src', '-isystem', inc, '-isystem', inc + '/arm-vita-eabi', '-isystem', inc + '/backward', '-isystem', base + '/clang', '-isystem', base + '/vitasdk',
            '-emit-obj', '-o', obj, '-x', 'c++', '/src/' + nombre], cabeceras);
        const salida = cabeceras.read(obj);
        cabeceras.delete(obj); cabeceras.delete('/src/' + nombre);
        return { objeto: salida };
    },
    async unir({ objetos, motor }) {
        const d = new Disco(), rutas = [];
        for (const f of motor.obj) { d.add('/obj/' + f, await bytes('motor/obj/' + f)); rutas.push('/obj/' + f); }
        for (const o of objetos) { d.add('/obj/' + o.nombre + '.o', o.datos); rutas.push('/obj/' + o.nombre + '.o'); }
        for (const f of motor.lib) d.add('/lib/' + f, await bytes('motor/lib/' + f));
        d.add('/vita.ld', await bytes('herramientas/vita_lld.ld'));
        d.dir('/out');
        const L = n => '-l' + n;
        corre(await modulo('herramientas/llvm.wasm.gz'), ['ld.lld', '-m', 'armelf', '-T', '/vita.ld', '--emit-relocs', '--pic-veneer', '--target2=rel',
            '-z', 'nocopyreloc', '-z', 'norelro', '-z', 'nostart-stop-gc', '--defsym=__sce_headroom=0x2000', '-L/lib',
            '/lib/crti.o', '/lib/crtbegin.o', '/lib/crt0.o', ...rutas.sort(),
            '--start-group', '/lib/libvitaGL.a', ...motor.enlazar.map(L), '--whole-archive', '-lpthread', '--no-whole-archive',
            '-lstdc++', '-lm', '-lgcc', '-lc', '-lSceSysmem_stub', '-lSceKernelThreadMgr_stub', '-lSceKernelModulemgr_stub', '-lSceProcessmgr_stub', '--end-group',
            '/lib/crtend.o', '/lib/crtn.o', '-o', '/out/juego.elf'], d);
        const e = new Disco(); e.add('/juego.elf', d.read('/out/juego.elf'));
        corre(await modulo('herramientas/vita-elf-create.wasm'), ['vita-elf-create', '/juego.elf', '/juego.velf'], e);
        const fself = await makeFself(e.read('/juego.velf'), { compressed: true, safe: false });
        return { eboot: fself.bytes || fself };
    },
};

onmessage = async ({ data }) => {
    try { postMessage({ ok: await trabajos[data.trabajo](data) }); }
    catch (e) { postMessage({ error: String(e.message || e) }); }
};
