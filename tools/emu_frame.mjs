#!/usr/bin/env node
/* SPDX-License-Identifier: MPL-2.0 */
/* The browser build's screen, without a browser: run app/build/emu/app.wasm for a given number of simulated
 * milliseconds and write the panel's 240 x 240 pixels as they are sent to it (RGB565, high byte first), so they can
 * be compared with the host simulator's `fbdump` of the same moment.
 *
 *   node tools/emu_frame.mjs app/build/emu/app.wasm 4000 out.raw [drill|prog|prog7|scale6]
 *
 * With `drill` as the fourth word the run is driven first through the same exports the page's worklet uses - SELECT one
 * notch (to ARPEGGIOS), SEL in, PLAY - so the frame is the drill's staff rather than the boot menu. `prog` turns two
 * notches instead, into PROGRESSIONS, and leaves the loop stopped at its first bar (PLAN M5). `prog7` does the same
 * and then turns SELECT four more notches, to CADENCE: the progression in sevenths, whose numerals are wider.
 * `scale6` enters SCALES straight from the menu (its first row) and turns the drill's SELECT knob six notches, to
 * DORIAN: the first church mode of the 27-scale catalog.
 *
 * The emulator page drives the same wasm through its worklet (base/web/emu/emu_web.c: web_boot, web_render, web_fb);
 * here they are called directly. A Node from emsdk is enough; nothing is installed. */
import fs from "node:fs";

const [wasmPath, msText, outPath, what] = process.argv.slice(2);
if (!wasmPath || !msText || !outPath) {
    console.error("usage: emu_frame.mjs app.wasm MS OUT.raw [drill|prog|prog7|scale6]");
    process.exit(2);
}
const ms = Number(msText);

let memory = null;
const wasi = {
    clock_time_get(id, precision, out) {          /* only the host's CPU timing asks; a steady fake is enough */
        new DataView(memory.buffer).setBigUint64(out, BigInt(Date.now()) * 1000000n, true);
        return 0;
    },
};

const bytes = fs.readFileSync(wasmPath);
const { instance } = await WebAssembly.instantiate(bytes, { wasi_snapshot_preview1: wasi });
const x = instance.exports;
memory = x.memory;
if (x._initialize)
    x._initialize();
x.web_boot();
/* 1024 frames at a time: each call runs the device a millisecond at a time until that many are in its ring */
const run = (n) => { const t = x.web_now() + n; while (x.web_now() < t) x.web_render(1024); };
const tap = (bit) => { x.web_buttons(1 << bit); run(64); x.web_buttons(0); run(64); };
if (what === "drill" || what === "prog" || what === "prog7" || what === "scale6") {
    run(600);
    if (what !== "scale6")
        x.web_enc(0, what === "drill" ? 1 : 2);        /* EN_SELECT: to PROGRESSIONS, or to ARPEGGIOS */
    if (what !== "scale6")
        run(200);
    tap(1);                                       /* B_SEL: in (the menu stands on SCALES for scale6) */
    run(300);
    if (what === "drill")
        tap(10);                                  /* B_PLAY: go (the queue glides in and settles) */
    if (what === "prog7")
        x.web_enc(0, 4);                          /* EN_SELECT: four more notches, to CADENCE (ii7 V7 Imaj7 Imaj7) */
    if (what === "scale6")
        x.web_enc(0, 6);                          /* EN_SELECT: the drill's scale knob, six notches to DORIAN */
}
while (x.web_now() < ms)
    x.web_render(1024);
const fb = x.web_fb();
const px = new Uint8Array(memory.buffer, fb, 240 * 240 * 2);
fs.writeFileSync(outPath, px);
console.log(`emu: ${x.web_now()} ms simulated, ${x.web_blits()} blits, written ${outPath}`);
