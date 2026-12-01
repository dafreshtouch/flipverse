#!/usr/bin/env node
/*
 * Flipverse - emulator/tests/wasm_run.js
 *
 * Headless run of a WebAssembly app built by emulator/flipemu.py, with the same key
 * script language, clock and random numbers as the native runner (emulator/native/run.c),
 * so both can be compared frame for frame:
 *
 *   node emulator/tests/wasm_run.js APP.wasm [--seed N] [--time "YYYY-MM-DD HH:MM:SS"] [--sd DIR] STEP...
 *
 * Steps: up down left right ok back, long:KEY, hold:KEY:MS, wait:TICKS, dump:FILE, fuzz:N, restart,
 * sim:KEY=VALUE (simulated hardware, see emulator/runtime/sim.c), expect:KEY=VALUE or KEY>=VALUE.
 * Exits with 1 if the app crashes.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

"use strict";
const fs = require("fs");
const path = require("path");
const FE = require(path.join(__dirname, "..", "web", "runtime.js"));

const args = process.argv.slice(2);
const wasmPath = args.shift();
let seed = 12345;
let time = "2026-11-30 21:00:00";
let sdDir = null;
while (args.length && args[0].startsWith("--")) {
  const opt = args.shift();
  const value = args.shift();
  if (opt === "--seed") seed = Number(value) >>> 0;
  else if (opt === "--time") time = value;
  else if (opt === "--sd") sdDir = value;
}

let rng = seed;
const random = () => (rng = (Math.imul(rng, 1103515245) + 12345) >>> 0);
const [d, t] = time.split(" ");
const base = Math.floor(Date.parse(`${d}T${t}Z`) / 1000);

const sd = new FE.SDCard(null);
if (sdDir) {
  const walk = (dir, prefix) => {
    for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
      const full = path.join(dir, entry.name);
      if (entry.isDirectory()) walk(full, `${prefix}/${entry.name}`);
      else sd.write(`${prefix}/${entry.name}`, fs.readFileSync(full), true);
    }
  };
  walk(sdDir, "/ext");
}

const keys = { up: 0, down: 1, right: 2, left: 3, ok: 4, back: 5 };
let frame = new Uint8Array(1024);
let crashed = false;

(async () => {
  const bytes = fs.readFileSync(wasmPath);
  const options = {
    sd,
    random,
    unixTime: () => base,
    onFrame: (f) => (frame = f),
    onLog: (level, text) => {
      if (level === "error" || level === "warn") process.stderr.write(`${level[0].toUpperCase()} ${text}\n`);
    },
    onCrash: (message, error) => {
      crashed = true;
      process.stderr.write(`CRASH: ${message}\n${(error && error.stack) || ""}\n`);
    },
  };
  const app = await FE.FlipperApp.load(bytes, options);
  let now = 0;
  const unix = () => base + Math.floor(now / 1000);
  const advance = (ms) => {
    app.step(0, unix());
    for (let i = 0; i < ms; i++) {
      now++;
      app.step(1, unix());
    }
  };
  const press = (key, hold) => {
    app.key(key, true);
    advance(hold);
    app.key(key, false);
    advance(hold < 50 ? 50 - hold : 50);
  };
  const reboot = () => {
    // Comme le runner natif : l'app repart, les services continuent
    app.restart();
    advance(100);
  };
  advance(100);
  for (const step of args) {
    if (crashed) break;
    if (step in keys) press(keys[step], 20);
    else if (step.startsWith("long:")) press(keys[step.slice(5)], 350);
    else if (step.startsWith("hold:")) {
      const [, name, ms] = step.split(":");
      press(keys[name], Number(ms));
    } else if (step.startsWith("wait:")) advance(Number(step.slice(5)) * 50);
    else if (step.startsWith("dump:")) fs.writeFileSync(step.slice(5), frame);
    else if (step.startsWith("shot:")) continue;
    else if (step.startsWith("fuzz:")) {
      for (let n = Number(step.slice(5)); n > 0 && !crashed; n--) {
        if (!app.running) reboot();
        let k = (random() >>> 8) % 6;
        if (k === 5 && (random() >>> 8) % 4) k = 4;
        const held = (random() >>> 8) % 8 === 0;
        press(k, held ? 300 + ((random() >>> 8) % 600) : 20);
        advance(((random() >>> 8) % 12) * 50);
      }
    } else if (step.startsWith("sim:")) {
      const [key, value] = step.slice(4).split("=");
      if (!app.sim(key, value)) {
        process.stderr.write(`unknown sim parameter: ${key}\n`);
        process.exit(2);
      }
    } else if (step.startsWith("expect:")) {
      const m = /^([a-z0-9_]+)(>=|=)(-?[0-9.]+)$/.exec(step.slice(7));
      const p = m && app.simParams().find(q => q.key === m[1]);
      if (!p) {
        process.stderr.write(`bad expect step: ${step.slice(7)}\n`);
        process.exit(2);
      }
      const want = Number(m[3]);
      if (m[2] === ">=" ? !(p.value >= want) : Math.abs(p.value - want) >= 1e-4) {
        process.stderr.write(`expect failed: ${m[1]} is ${p.value}, want ${m[2]}${want}\n`);
        process.exit(3);
      }
    } else if (step === "restart") {
      if (!app.running) reboot();
    } else {
      process.stderr.write(`unknown step: ${step}\n`);
      process.exit(2);
    }
  }
  process.exit(crashed ? 1 : 0);
})();
