/*
 * Flipverse - emulator/web/runtime.js
 *
 * Runs a Flipper Zero app compiled by emulator/flipemu.py (WebAssembly + the Flipverse
 * runtime) in the browser or in Node. The app's threads are cooperative: when one waits,
 * the C runtime calls host.yield and this file unwinds its stack with Binaryen Asyncify,
 * then rewinds it when the scheduler picks the thread again. Each thread has its own C
 * stack (allocated by the runtime) and its own Asyncify buffer.
 *
 *   const sd = new FlipEmu.SDCard("my-key");
 *   const app = await FlipEmu.FlipperApp.load(wasmBytes, {sd, onFrame, onLog, ...});
 *   app.key(FlipEmu.Key.Ok, true); ... app.step(milliseconds);   // every animation frame
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

(function (global) {
  "use strict";

  const Key = { Up: 0, Down: 1, Right: 2, Left: 3, Ok: 4, Back: 5 };
  const LogLevel = { 2: "error", 3: "warn", 4: "info", 5: "debug", 6: "trace" };
  const ASYNC_DATA_SIZE = 64 * 1024;
  const SWITCHES_PER_STEP = 4000;

  const b64decode = (s) => {
    if (typeof atob === "function") return Uint8Array.from(atob(s), (c) => c.charCodeAt(0));
    return new Uint8Array(Buffer.from(s, "base64"));
  };
  const b64encode = (bytes) => {
    if (typeof btoa === "function") {
      let s = "";
      for (let i = 0; i < bytes.length; i += 0x8000) s += String.fromCharCode.apply(null, bytes.subarray(i, i + 0x8000));
      return btoa(s);
    }
    return Buffer.from(bytes).toString("base64");
  };

  /* ---------- SD card: files kept in localStorage (when there is one) ---------- */

  class SDCard {
    constructor(storageKey, defaults) {
      this.key = storageKey;
      this.files = new Map();
      this.dirs = new Set(["/ext", "/int"]);
      this.listeners = [];
      this.load();
      for (const [path, b64] of Object.entries(defaults || {})) {
        if (!this.files.has(path)) this.write(path, b64decode(b64), true);
      }
    }
    norm(path) {
      return ("/" + String(path)).replace(/\/+/g, "/").replace(/\/$/, "") || "/";
    }
    parent(path) {
      const i = path.lastIndexOf("/");
      return i > 0 ? path.slice(0, i) : "/";
    }
    load() {
      if (!this.key) return;
      try {
        const raw = global.localStorage && global.localStorage.getItem(this.key);
        if (!raw) return;
        const data = JSON.parse(raw);
        for (const [p, b] of Object.entries(data.files || {})) this.files.set(p, b64decode(b));
        for (const d of data.dirs || []) this.dirs.add(d);
      } catch (e) {
        /* stockage indisponible : carte vide */
      }
    }
    save() {
      if (!this.key) return;
      clearTimeout(this.saveTimer);
      this.saveTimer = setTimeout(() => {
        try {
          const files = {};
          for (const [p, b] of this.files) files[p] = b64encode(b);
          global.localStorage && global.localStorage.setItem(this.key, JSON.stringify({ files, dirs: [...this.dirs] }));
        } catch (e) {
          /* plein ou bloque : les fichiers restent en memoire */
        }
      }, 200);
    }
    changed() {
      this.save();
      for (const fn of this.listeners) fn();
    }
    onChange(fn) {
      this.listeners.push(fn);
    }
    isDir(path) {
      path = this.norm(path);
      if (this.dirs.has(path)) return true;
      const prefix = path + "/";
      for (const p of this.files.keys()) if (p.startsWith(prefix)) return true;
      for (const d of this.dirs) if (d.startsWith(prefix)) return true;
      return false;
    }
    mkdir(path) {
      path = this.norm(path);
      for (let p = path; p.length > 1 && !this.dirs.has(p); p = this.parent(p)) this.dirs.add(p);
      this.changed();
    }
    size(path) {
      const f = this.files.get(this.norm(path));
      return f ? f.length : -1;
    }
    read(path) {
      return this.files.get(this.norm(path)) || null;
    }
    write(path, bytes, quiet) {
      path = this.norm(path);
      this.files.set(path, new Uint8Array(bytes));
      for (let p = this.parent(path); p.length > 1 && !this.dirs.has(p); p = this.parent(p)) this.dirs.add(p);
      if (!quiet) this.changed();
    }
    remove(path) {
      path = this.norm(path);
      if (this.files.delete(path)) {
        this.changed();
        return true;
      }
      if (this.dirs.has(path) && this.list(path).length === 0) {
        this.dirs.delete(path);
        this.changed();
        return true;
      }
      return false;
    }
    list(dir) {
      dir = this.norm(dir);
      const prefix = dir + "/";
      const entries = new Map();
      for (const [p, b] of this.files) {
        if (!p.startsWith(prefix)) continue;
        const rest = p.slice(prefix.length);
        const name = rest.split("/")[0];
        if (rest.includes("/")) entries.set(name, { name, size: 0, dir: true });
        else entries.set(name, { name, size: b.length, dir: false });
      }
      for (const d of this.dirs) {
        if (!d.startsWith(prefix)) continue;
        const name = d.slice(prefix.length).split("/")[0];
        if (name && !entries.has(name)) entries.set(name, { name, size: 0, dir: true });
      }
      return [...entries.values()].sort((a, b) => a.name.localeCompare(b.name));
    }
    clear() {
      this.files.clear();
      this.dirs = new Set(["/ext", "/int"]);
      this.changed();
    }
  }

  /* ---------- One app ---------- */

  class FlipperApp {
    static async load(bytes, options) {
      const app = new FlipperApp(options || {});
      await app.init(bytes);
      return app;
    }

    constructor(options) {
      this.o = options;
      this.sd = options.sd || new SDCard(null);
      this.threads = new Map();
      this.current = 0;
      this.tick = 0;
      this.unix = options.unixTime ? options.unixTime() : Math.floor(Date.now() / 1000);
      this.running = false;
      this.exited = false;
      this.crashed = null;
      this.stubbed = new Set();
      this.decoder = new TextDecoder();
    }

    str(ptr) {
      const mem = new Uint8Array(this.ex.memory.buffer);
      let end = ptr;
      while (mem[end]) end++;
      return this.decoder.decode(mem.subarray(ptr, end));
    }

    emit(name, ...args) {
      const fn = this.o[name];
      if (fn) fn(...args);
    }

    log(level, text) {
      this.emit("onLog", LogLevel[level] || "info", text);
    }

    hostImports() {
      const self = this;
      return {
        yield() {
          const ex = self.ex;
          if (ex.asyncify_get_state() === 2) {
            ex.asyncify_stop_rewind(); // reprise : le thread continue apres son attente
            return;
          }
          const t = self.threads.get(self.current);
          t.sp = ex.__stack_pointer.value;
          const view = new Int32Array(ex.memory.buffer, t.data, 2);
          view[0] = t.data + 8;
          view[1] = t.data + ASYNC_DATA_SIZE;
          ex.asyncify_start_unwind(t.data);
        },
        frame(ptr) {
          self.emit("onFrame", new Uint8Array(self.ex.memory.buffer, ptr, 1024).slice());
        },
        tone(frequency, volume) {
          self.emit("onTone", frequency, volume);
        },
        led(r, g, b) {
          self.emit("onLed", r, g, b);
        },
        vibro(on) {
          self.emit("onVibro", !!on);
        },
        backlight(on) {
          self.emit("onBacklight", !!on);
        },
        log(level, ptr) {
          self.log(level, self.str(ptr));
        },
        random() {
          return self.o.random ? self.o.random() >>> 0 : (Math.random() * 0x100000000) >>> 0;
        },
        exit(code) {
          self.exited = true;
          self.running = false;
          self.emit("onExit", code);
        },
        crash(ptr) {
          self.crashed = self.str(ptr);
        },
        file_size(p) {
          return self.sd.size(self.str(p));
        },
        file_read(p, buf, size) {
          const data = self.sd.read(self.str(p));
          if (!data) return 0;
          const n = Math.min(size, data.length);
          new Uint8Array(self.ex.memory.buffer, buf, n).set(data.subarray(0, n));
          return n;
        },
        file_write(p, buf, size) {
          self.sd.write(self.str(p), new Uint8Array(self.ex.memory.buffer, buf, size).slice());
          return size;
        },
        file_remove(p) {
          return self.sd.remove(self.str(p)) ? 0 : -1;
        },
        is_dir(p) {
          return self.sd.isDir(self.str(p)) ? 1 : 0;
        },
        mkdir(p) {
          self.sd.mkdir(self.str(p));
          return 0;
        },
        file_list(p, buf, size) {
          const text = self.sd
            .list(self.str(p))
            .map((e) => `${e.name}\t${e.size}\t${e.dir ? "d" : "f"}\n`)
            .join("");
          const bytes = new TextEncoder().encode(text);
          if (buf && size > 0) {
            const n = Math.min(bytes.length, size - 1);
            const mem = new Uint8Array(self.ex.memory.buffer, buf, size);
            mem.set(bytes.subarray(0, n));
            mem[n] = 0;
          }
          return bytes.length;
        },
      };
    }

    wasiImports() {
      const self = this;
      const ENOSYS = 52;
      return new Proxy(
        {
          fd_write(fd, iovs, count, written) {
            const view = new DataView(self.ex.memory.buffer);
            let total = 0;
            let text = "";
            for (let i = 0; i < count; i++) {
              const ptr = view.getUint32(iovs + i * 8, true);
              const len = view.getUint32(iovs + i * 8 + 4, true);
              text += self.decoder.decode(new Uint8Array(self.ex.memory.buffer, ptr, len));
              total += len;
            }
            view.setUint32(written, total, true);
            for (const line of text.split("\n")) if (line) self.log(fd === 2 ? 2 : 4, line);
            return 0;
          },
          proc_exit(code) {
            throw new Error(`exit(${code}) called`);
          },
          random_get(buf, len) {
            const mem = new Uint8Array(self.ex.memory.buffer, buf, len);
            for (let i = 0; i < len; i++) mem[i] = (Math.random() * 256) | 0;
            return 0;
          },
          clock_time_get(id, precision, out) {
            new DataView(self.ex.memory.buffer).setBigUint64(out, BigInt(self.unix) * 1000000000n, true);
            return 0;
          },
          environ_sizes_get(count, size) {
            const view = new DataView(self.ex.memory.buffer);
            view.setUint32(count, 0, true);
            view.setUint32(size, 0, true);
            return 0;
          },
          args_sizes_get(count, size) {
            const view = new DataView(self.ex.memory.buffer);
            view.setUint32(count, 0, true);
            view.setUint32(size, 0, true);
            return 0;
          },
        },
        { get: (target, name) => target[name] || (() => ENOSYS) }
      );
    }

    stubImports(module) {
      const self = this;
      const env = {};
      const results = (this.meta && this.meta.stubs) || {};
      for (const imp of WebAssembly.Module.imports(module)) {
        if (imp.module !== "env" || imp.kind !== "function") continue;
        const name = imp.name;
        const zero = results[name] === "i64" ? 0n : 0;
        env[name] = () => {
          if (!self.stubbed.has(name)) {
            self.stubbed.add(name);
            self.log(3, `[emulator] ${name}() is not emulated: it does nothing and returns 0`);
            self.emit("onStub", name);
          }
          return zero;
        };
      }
      return env;
    }

    async init(bytes) {
      const module = bytes instanceof WebAssembly.Module ? bytes : await WebAssembly.compile(bytes);
      const section = WebAssembly.Module.customSections(module, "flipverse")[0];
      this.meta = section ? JSON.parse(this.decoder.decode(new Uint8Array(section))) : { appid: "app", name: "App" };
      if (!WebAssembly.Module.exports(module).some((e) => e.name === "asyncify_start_unwind")) {
        throw new Error("This file was not built by flipemu.py (no Asyncify): build it with emulator/flipemu.py build");
      }
      for (const [path, b64] of Object.entries(this.meta.assets || {})) this.sd.write(path, b64decode(b64), true);
      const imports = { host: this.hostImports(), wasi_snapshot_preview1: this.wasiImports(), env: this.stubImports(module) };
      this.instance = await WebAssembly.instantiate(module, imports);
      this.ex = this.instance.exports;
      if (this.ex._initialize) this.ex._initialize();
      this.baseSp = this.ex.__stack_pointer.value;
      this.ex.emu_clock(this.tick, this.unix >>> 0);
      this.guard(() => this.ex.emu_boot());
      this.running = true;
    }

    guard(fn) {
      try {
        return fn();
      } catch (e) {
        this.fail(e);
        return undefined;
      }
    }

    fail(error) {
      this.running = false;
      this.dead = true;
      const message = this.crashed ? `furi_crash: ${this.crashed}` : String(error && error.message ? error.message : error);
      this.emit("onCrash", message, error);
    }

    /* Advances the emulated clock by ms and runs every thread that is due */
    step(ms, unixTime) {
      if (!this.ex || this.dead) return; // les services tournent encore apres la sortie de l'app
      this.tick = (this.tick + Math.max(0, Math.round(ms))) >>> 0;
      if (unixTime !== undefined) this.unix = unixTime;
      const ex = this.ex;
      try {
        ex.emu_clock(this.tick, this.unix >>> 0);
        ex.emu_sched_slice();
        for (let n = 0; n < SWITCHES_PER_STEP; n++) {
          const t = ex.emu_sched_next();
          if (!t) break;
          this.runThread(t);
          if (this.crashed) throw new Error(this.crashed);
        }
      } catch (e) {
        this.fail(e);
      }
    }

    runThread(t) {
      const ex = this.ex;
      let th = this.threads.get(t);
      if (!th) {
        th = { data: ex.emu_alloc(ASYNC_DATA_SIZE), sp: 0, started: false };
        this.threads.set(t, th);
      }
      this.current = t;
      if (th.started) {
        ex.__stack_pointer.value = th.sp;
        ex.asyncify_start_rewind(th.data);
      } else {
        th.started = true;
        // La pile C du thread, allouee par le runtime ; elle descend depuis le haut
        ex.__stack_pointer.value = (ex.emu_thread_stack(t) + ex.emu_thread_stack_size(t)) & ~15;
      }
      ex.emu_thread_run(t);
      if (ex.asyncify_get_state() === 1) {
        ex.asyncify_stop_unwind(); // le thread attend
      } else {
        ex.emu_free(th.data); // le thread est fini
        this.threads.delete(t);
      }
      ex.__stack_pointer.value = this.baseSp;
      this.current = 0;
    }

    key(key, pressed) {
      if (this.ex && !this.dead) this.guard(() => this.ex.emu_key(key, pressed ? 1 : 0));
    }

    /* Simulated hardware (emulator/runtime/sim.c): parameters with their values, and what the app has used */
    simParams() {
      if (!this.ex || !this.ex.emu_sim_describe) return [];
      if (!this.simDefs) this.simDefs = JSON.parse(this.str(this.ex.emu_sim_describe()));
      return this.simDefs.map((d, i) => Object.assign({}, d, { step: d.step / 1e6, value: this.ex.emu_sim_get(i) }));
    }

    sim(key, value) {
      const i = this.simParams().findIndex((d) => d.key === key);
      if (i < 0 || this.dead) return false;
      this.guard(() => this.ex.emu_sim_set(i, Number(value)));
      return true;
    }

    /* Bits: 1 I2C, 2 GPIO interrupts, 4 5 V output, 8 Sub-GHz */
    simUsed() {
      return this.ex && this.ex.emu_sim_used ? this.ex.emu_sim_used() >>> 0 : 0;
    }

    /* Starts the app again after it returned (the services keep running) */
    restart() {
      if (!this.ex || this.dead || this.running) return;
      this.exited = false;
      this.running = true;
      this.guard(() => this.ex.emu_boot());
    }
  }

  const api = { Key, SDCard, FlipperApp, b64decode, b64encode };
  if (typeof module !== "undefined" && module.exports) module.exports = api;
  global.FlipEmu = api;
})(typeof globalThis !== "undefined" ? globalThis : this);
