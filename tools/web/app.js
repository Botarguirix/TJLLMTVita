// La pagina: comprueba tu data.win, convierte, traduce, compila, une y empaqueta. Todo en este PC; no se sube nada.
const SHA256 = 'afb0d48ef43051fd3c50343a7b3d2d40ae0111bd35eff3e55ea6cd7f7ca68dc4';
const $ = id => document.getElementById(id);
const bytes = async u => { const r = await fetch(u); if (!r.ok) throw new Error('falta ' + u + ' (ejecuta tools/web/preparar.py)'); return new Uint8Array(await r.arrayBuffer()); };
const hex = b => [...new Uint8Array(b)].map(x => x.toString(16).padStart(2, '0')).join('');

let t0, reloj;
function paso(texto, fraccion) { $('paso').textContent = texto; $('barra').value = fraccion; (window.registro ||= []).push([Math.round((performance.now() - t0) / 1000), texto]); }
function trabajador() {
    const w = new Worker('worker.js', { type: 'module' });
    return {
        pide: (mensaje, pasar = []) => new Promise((ok, mal) => {
            w.onmessage = e => e.data.error ? mal(new Error(e.data.error)) : ok(e.data.ok);
            w.onerror = e => mal(new Error(e.message || 'el trabajador se ha cerrado (¿sin memoria?)'));
            w.postMessage(mensaje, pasar);
        }),
        cierra: () => w.terminate(),
    };
}
async function uno(mensaje, pasar) { const w = trabajador(); try { return await w.pide(mensaje, pasar); } finally { w.cierra(); } }

function crc32(d) {
    const t = crc32.t ||= Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xEDB88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
    let c = 0xFFFFFFFF; for (let i = 0; i < d.length; i++) c = t[(c ^ d[i]) & 255] ^ (c >>> 8);
    return (c ^ 0xFFFFFFFF) >>> 0;
}
async function zip(entradas) {
    const partes = [], central = [], enc = new TextEncoder(); let pos = 0;
    for (const { nombre, datos } of entradas) {
        const n = enc.encode(nombre), crc = crc32(datos);
        const comp = new Uint8Array(await new Response(new Blob([datos]).stream().pipeThrough(new CompressionStream('deflate-raw'))).arrayBuffer());
        const cab = (firma, largo, extra) => { const v = new DataView(new ArrayBuffer(largo)); v.setUint32(0, firma, true); extra(v); return new Uint8Array(v.buffer); };
        const comun = (v, o) => { v.setUint16(o, 20, true); v.setUint16(o + 4, 8, true); v.setUint32(o + 8, 0x21 << 16, true); v.setUint32(o + 10, crc, true); v.setUint32(o + 14, comp.length, true); v.setUint32(o + 18, datos.length, true); v.setUint16(o + 22, n.length, true); };
        const local = cab(0x04034b50, 30, v => comun(v, 4));
        central.push(cab(0x02014b50, 46, v => { v.setUint16(4, 20, true); comun(v, 6); v.setUint32(42, pos, true); }), n);
        partes.push(local, n, comp); pos += local.length + n.length + comp.length;
    }
    const tam = central.reduce((t, p) => t + p.length, 0), fin = new DataView(new ArrayBuffer(22));
    fin.setUint32(0, 0x06054b50, true); fin.setUint16(8, entradas.length, true); fin.setUint16(10, entradas.length, true); fin.setUint32(12, tam, true); fin.setUint32(16, pos, true);
    return new Blob([...partes, ...central, fin.buffer], { type: 'application/octet-stream' });
}

export async function construir(datos) {
    t0 = performance.now(); window.registro = [];
    reloj = setInterval(() => { const s = Math.round((performance.now() - t0) / 1000); $('tiempo').textContent = Math.floor(s / 60) + ' min ' + (s % 60) + ' s'; }, 1000);
    try {
        paso('Comprobando tu copia del juego…', 0.01);
        const h = hex(await crypto.subtle.digest('SHA-256', datos));
        if (h !== SHA256) throw new Error('Esta version del juego no es la admitida (Steam build 937390).\nSHA-256 de tu data.win: ' + h);
        const motor = JSON.parse(new TextDecoder().decode(await bytes('motor/lista.json')));

        paso('Leyendo el juego…', 0.03);
        const { vsd } = await uno({ trabajo: 'convertir', datos }, [datos.buffer]);
        paso('Traduciendo sus rutinas…', 0.06);
        const { generados } = await uno({ trabajo: 'traducir', vsd }, [vsd.buffer]);

        const cola = generados.sort((a, b) => b.datos.length - a.datos.length), total = cola.length, objetos = [];
        // cada compilador puede pasar de 700 MB
        const n = Math.max(1, Math.min(3, Math.floor((navigator.hardwareConcurrency || 4) / 2), Math.floor((navigator.deviceMemory || 4) / 2)));
        paso(`Compilando: 0 de ${total} (${n} a la vez)…`, 0.1);
        await Promise.all(Array.from({ length: n }, async () => {
            const w = trabajador();
            try {
                for (let t; (t = cola.shift());) {
                    const { objeto } = await w.pide({ trabajo: 'compilar', nombre: t.nombre, datos: t.datos, fuentes: motor.src });
                    objetos.push({ nombre: t.nombre, datos: objeto });
                    paso(`Compilando: ${objetos.length} de ${total} (${n} a la vez)…`, 0.1 + 0.82 * objetos.length / total);
                }
            } finally { w.cierra(); }
        }));

        paso('Uniendo con el motor…', 0.93);
        const { eboot } = await uno({ trabajo: 'unir', objetos, motor });
        paso('Empaquetando el VPK…', 0.97);
        const entradas = [{ nombre: 'eboot.bin', datos: eboot }];
        for (const f of motor.base) entradas.push({ nombre: f, datos: await bytes('motor/base/' + f) });
        const vpk = await zip(entradas);
        paso('Listo. Guarda tu VPK y no lo compartas: lleva codigo sacado de tu copia del juego.', 1);
        $('guardar').href = URL.createObjectURL(vpk); $('guardar').hidden = false;
        $('guardar').textContent = `Guardar joylancer.vpk (${(vpk.size / 1048576).toFixed(1)} MB)`;
        window.vpk = vpk;
    } catch (e) {
        paso('No se ha podido: ' + e.message, 0);
        $('archivo').disabled = false;
    } finally { clearInterval(reloj); }
}

$('archivo').addEventListener('change', async e => {
    const f = e.target.files[0]; if (!f) return;
    e.target.disabled = true; $('guardar').hidden = true;
    construir(new Uint8Array(await f.arrayBuffer()));
});
addEventListener('beforeunload', e => { if ($('archivo').disabled && !window.vpk) e.preventDefault(); });
