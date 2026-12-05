// ==========================================================================
// NRGdonk — WebUI
// Pixel LCD (own 5x7 font), bouncing speaker mascot, live pitch/amp curve,
// knobs + toggles bound to JUCE parameters, preset browser.
// Runs in a browser too (mock backend) for previewing the look.
// ==========================================================================

document.addEventListener("contextmenu", (e) => e.preventDefault());
document.addEventListener("dragstart", (e) => e.preventDefault());

const PARAMS = {
    // short = readout under the knob
    pitch:  { short: (v) => `+${v.toFixed(1)}`, start: 0,   end: 24,   skew: 1,     fmt: (v) => `+${v.toFixed(1)} ST` },
    decay:  { short: (v) => `${Math.round(v)}`, start: 80,  end: 1500, skew: 0.5,   fmt: (v) => `${Math.round(v)} MS` },
    tone:   { short: (v) => toneWord(v).split(" ")[0], start: 0,   end: 1,    skew: 1,     fmt: (v) => toneWord(v) },
    fm:     { short: (v) => `${Math.round(v * 100)}`, start: 0,   end: 1,    skew: 1,     fmt: (v) => `${Math.round(v * 100)}%` },
    fdecay: { short: (v) => v < 10 ? v.toFixed(1) : `${Math.round(v)}`, start: 4, end: 250, skew: 0.335, fmt: (v) => `${v.toFixed(v < 10 ? 1 : 0)} MS` },
    sub:    { short: (v) => `${Math.round(v * 100)}`, start: 0,   end: 1,    skew: 1,     fmt: (v) => `${Math.round(v * 100)}% LOCKED` },
    layer:  { short: (v) => v < 0.005 ? "OFF" : `${Math.round(v * 100)}`, start: 0,   end: 1,    skew: 1,     fmt: (v) => v < 0.005 ? "OFF" : `${Math.round(v * 100)}%` },
    sat:    { short: (v) => v < 0.005 ? "OFF" : `${Math.round(v * 100)}`, start: 0,   end: 1,    skew: 1,     fmt: (v) => v < 0.005 ? "OFF" : `${Math.round(v * 100)}%` },
    sides:  { short: (v) => v < 0.005 ? "OFF" : `${Math.round(v * 100)}`, start: 0,   end: 1,    skew: 1,     fmt: (v) => v < 0.005 ? "OFF" : `${Math.round(v * 100)}%` },
    noise:  { short: (v) => v < 0.005 ? "OFF" : `${Math.round(v * 100)}`, start: 0,   end: 1,    skew: 1,     fmt: (v) => v < 0.005 ? "OFF" : `${Math.round(v * 100)}%` },
    smash:  { short: (v) => v < 0.005 ? "OFF" : `${Math.round(v * 100)}`, start: 0,   end: 1,    skew: 1,     fmt: (v) => v < 0.005 ? "OFF" : `${Math.round(v * 100)}%` },
    volume: { short: (v) => `${v >= 0 ? "+" : ""}${v.toFixed(1)}`, start: -24, end: 6,    skew: 1,     fmt: (v) => `${v >= 0 ? "+" : ""}${v.toFixed(1)} DB` },
};
const TOGGLES = ["swoop", "drive", "glide"];

function toneWord(v) {
    const pct = Math.round(v * 100);
    const w = v < 0.15 ? "SUB" : v < 0.45 ? "WOODY" : v < 0.75 ? "HOLLOW" : "BRIGHT";
    return `${w} ${pct}%`;
}

// ==========================================================================
// Backend: real JUCE, or a mock for browser preview
// ==========================================================================
let backend;

if (window.__JUCE__) {
    const Juce = await import("./js/juce/index.js");
    backend = {
        slider: (id) => Juce.getSliderState(id),
        toggle: (id) => Juce.getToggleState(id),
        combo: (id) => Juce.getComboBoxState(id),
        fn: (name) => Juce.getNativeFunction(name),
        on: (ev, cb) => window.__JUCE__.backend.addEventListener(ev, cb),
    };
} else {
    backend = makeMockBackend();
}

function makeMockBackend() {
    const listeners = {};
    const emit = (ev, data) => (listeners[ev] || []).forEach((cb) => cb(data));
    const names = ["RIPLEY","DECKARD","NEO","TRINITY","MORPHEUS","SARAH CONNOR","LEELOO","KORBEN DALLAS",
        "ROY BATTY","PAUL ATREIDES","MARTY MCFLY","DOC BROWN","ELLIE ARROWAY","SNAKE PLISSKEN","QUORRA",
        "DAVE BOWMAN","FURIOSA","RIDDICK","MURPH","VASQUEZ","KYLE REESE","COOPER","BISHOP","CHANI","NEWT"];
    let preset = 0;
    const defaults = { pitch: 11, decay: 300, tone: 0.35, fm: 0.7, volume: -3, sub: 0.7, smash: 0, layer: 0, sat: 0, noise: 0, fdecay: 25, sides: 0 };
    const mkList = () => { const l = []; return { addListener: (f) => l.push(f), call: () => l.forEach((f) => f()) }; };
    const sliders = {}, toggles = {};
    const slider = (id) => sliders[id] ??= (() => {
        const p = PARAMS[id];
        let norm = Math.pow((defaults[id] - p.start) / (p.end - p.start), p.skew);
        const ev = mkList();
        return {
            properties: p,
            valueChangedEvent: ev,
            getNormalisedValue: () => norm,
            setNormalisedValue: (n) => { norm = Math.min(1, Math.max(0, n)); ev.call(); },
            getScaledValue: () => Math.pow(norm, 1 / p.skew) * (p.end - p.start) + p.start,
            sliderDragStarted() {}, sliderDragEnded() {},
        };
    })();
    const toggle = (id) => toggles[id] ??= (() => {
        let v = false; const ev = mkList();
        return { valueChangedEvent: ev, getValue: () => v, setValue: (x) => { v = x; ev.call(); } };
    })();
    const combos = {};
    const mkCombo = () => { let idx = 0; const ev = mkList();
        return { properties: { choices: ["A","B","C","D"] }, valueChangedEvent: ev,
                 getChoiceIndex: () => idx, setChoiceIndex: (i) => { idx = i; ev.call(); } }; };
    const fns = {
        getPresets: async () => names,
        setPreset: async (i) => { preset = ((i % names.length) + names.length) % names.length;
            emit("preset", { index: preset, count: names.length, name: names[preset] }); },
        audition: async (n) => emit("noteOn", n ?? 36),
        uiReady: async () => emit("preset", { index: preset, count: names.length, name: names[preset] }),
    };
    return {
        slider, toggle, combo: (id) => combos[id] ??= mkCombo(),
        fn: (name) => fns[name],
        on: (ev, cb) => (listeners[ev] ??= []).push(cb),
    };
}

// ==========================================================================
// 5x7 pixel font
// ==========================================================================
const FONT = {
    A:[14,17,17,31,17,17,17], B:[30,17,17,30,17,17,30], C:[14,17,16,16,16,17,14], D:[30,17,17,17,17,17,30],
    E:[31,16,16,30,16,16,31], F:[31,16,16,30,16,16,16], G:[14,17,16,23,17,17,15], H:[17,17,17,31,17,17,17],
    I:[14,4,4,4,4,4,14], J:[7,2,2,2,2,18,12], K:[17,18,20,24,20,18,17], L:[16,16,16,16,16,16,31],
    M:[17,27,21,21,17,17,17], N:[17,17,25,21,19,17,17], O:[14,17,17,17,17,17,14], P:[30,17,17,30,16,16,16],
    Q:[14,17,17,17,21,18,13], R:[30,17,17,30,20,18,17], S:[15,16,16,14,1,1,30], T:[31,4,4,4,4,4,4],
    U:[17,17,17,17,17,17,14], V:[17,17,17,17,17,10,4], W:[17,17,17,21,21,21,10], X:[17,17,10,4,10,17,17],
    Y:[17,17,10,4,4,4,4], Z:[31,1,2,4,8,16,31],
    0:[14,17,19,21,25,17,14], 1:[4,12,4,4,4,4,14], 2:[14,17,1,2,4,8,31], 3:[31,2,4,2,1,17,14],
    4:[2,6,10,18,31,2,2], 5:[31,16,30,1,1,17,14], 6:[6,8,16,30,17,17,14], 7:[31,1,2,4,8,8,8],
    8:[14,17,17,14,17,17,14], 9:[14,17,17,15,1,2,12],
    " ":[0,0,0,0,0,0,0], "<":[2,4,8,16,8,4,2], ">":[8,4,2,1,2,4,8], "-":[0,0,0,31,0,0,0],
    "+":[0,4,4,31,4,4,0], ".":[0,0,0,0,0,12,12], "!":[4,4,4,4,4,0,4], ":":[0,12,12,0,12,12,0],
    "%":[24,25,2,4,8,19,3], "/":[0,1,2,4,8,16,0], "#":[10,10,31,10,31,10,10],
};

// ==========================================================================
// LCD
// ==========================================================================
const lcd = document.getElementById("lcd");
const ctx = lcd.getContext("2d");
const P = 3;                       // screen pixel size
const GW = lcd.width / P;          // 192
const GH = lcd.height / P;         // 58

// Lime-green LCD: background is lit, pixels are dark (darker = "brighter")
const COL = {
    bg:   "#a6e34f",
    off:  "#97d445",               // unlit "ghost" pixels
    dim:  "#74ad36",
    mid:  "#3f6d1d",
    hi:   "#1f3d0c",
    glow: "#0c1d04",
};

function px(x, y, c) {
    if (x < 0 || y < 0 || x >= GW || y >= GH) return;
    ctx.fillStyle = c;
    ctx.fillRect(x * P, y * P, P - 0.6, P - 0.6);
}

function text(str, x, y, c, scale = 1) {
    for (const ch of str.toUpperCase()) {
        const g = FONT[ch] || FONT[" "];
        for (let r = 0; r < 7; r++)
            for (let b = 0; b < 5; b++)
                if (g[r] & (16 >> b))
                    for (let sy = 0; sy < scale; sy++)
                        for (let sx = 0; sx < scale; sx++)
                            px(x + b * scale + sx, y + r * scale + sy, c);
        x += 6 * scale;
    }
    return x;
}
const textWidth = (s, scale = 1) => s.length * 6 * scale - scale;

// ---------- mascot: a little speaker guy (16x18) ----------
// . empty  o outline  b box  c cone ring  d dust cap  e eye white  p pupil  m mouth  f feet
const MASCOT = [
    "..oooooooooooo..",
    ".obbbbbbbbbbbbo.",
    ".obeeebbbbeeebo.",
    ".obepebbbbepebo.",
    ".obeeebbbbeeebo.",
    ".obbbboooobbbbo.",
    ".obbboccccobbbo.",
    ".obbocddddcobbo.",
    ".obocddddddcobo.",
    ".obocddddddcobo.",
    ".obbocddddcobbo.",
    ".obbboccccobbbo.",
    ".obbbboooobbbbo.",
    ".obbbbbmmbbbbbo.",
    ".obbbbbbbbbbbbo.",
    "..oooooooooooo..",
    "...ff......ff...",
    "..fff......fff..",
];
const MASCOT_COL = { o: COL.glow, b: COL.dim, c: COL.mid, d: COL.hi, e: COL.bg, p: COL.glow, m: COL.bg, f: COL.hi };

const sprite = document.createElement("canvas");
sprite.width = 16; sprite.height = 18;
const sctx = sprite.getContext("2d");

function paintSprite(blink, open) {
    sctx.clearRect(0, 0, 16, 18);
    MASCOT.forEach((row, y) => [...row].forEach((ch, x) => {
        if (ch === ".") return;
        let c = MASCOT_COL[ch];
        if (blink && (ch === "e" || ch === "p") && y !== 3) c = MASCOT_COL.b;
        if (blink && ch === "p") c = COL.hi;
        if (ch === "m" && open) { sctx.fillStyle = COL.hi; sctx.fillRect(x - 1, y, 4, 2); return; }
        sctx.fillStyle = c;
        sctx.fillRect(x, y, 1, 1);
    }));
}

// ---------- animation state ----------
const anim = { hit: -10, now: 0, blinkAt: 2, presetName: "RIPLEY", presetIdx: 0, presetCount: 19,
               readout: null, readoutUntil: 0, note: 36 };

const NOTE_NAMES = ["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"];
const noteName = (n) => NOTE_NAMES[n % 12] + (Math.floor(n / 12) - 1);

function drawMascot(t) {
    const since = t - anim.hit;
    // squash on hit, then springy bounce
    let sy = 1, sx = 1, lift = 0;
    if (since >= 0 && since < 0.6) {
        const k = Math.exp(-since * 7);
        const wob = Math.cos(since * 28);
        sy = 1 - 0.32 * k * wob;
        sx = 1 + 0.22 * k * wob;
        lift = Math.max(0, Math.sin(since * 9)) * 6 * Math.exp(-since * 5);
    } else {
        lift = Math.sin(t * 2.2) * 0.8 + 0.8;   // idle bob
    }
    const blink = (t % 4.2) > 4.05 && since > 0.6;
    paintSprite(blink, since >= 0 && since < 0.25);

    const scale = 2;                    // grid pixels per sprite pixel
    const w = 16 * scale * sx, h = 18 * scale * sy;
    const cx = 26, baseY = GH - 8;
    const x = Math.round(cx - w / 2), y = Math.round(baseY - h - lift);

    // draw sprite through the pixel grid (sample sprite per grid cell)
    const data = sctx.getImageData(0, 0, 16, 18).data;
    for (let gy = 0; gy < Math.ceil(h); gy++)
        for (let gx = 0; gx < Math.ceil(w); gx++) {
            const sxp = Math.floor(gx / w * 16), syp = Math.floor(gy / h * 18);
            const i = (syp * 16 + sxp) * 4;
            if (data[i + 3] > 0) px(x + gx, y + gy, `rgb(${data[i]},${data[i+1]},${data[i+2]})`);
        }

    // floor + shadow
    for (let gx = 6; gx < 47; gx++) px(gx, GH - 7, COL.mid);
    const sw = Math.round(12 + 6 * (1 - lift / 6));
    for (let gx = cx - sw; gx < cx + sw; gx++) px(gx, GH - 6, COL.dim);

    // "DONK!" bubble
    if (since >= 0 && since < 0.55) {
        const pop = since < 0.08 ? 1 : 1;
        const ty = 3 - Math.round(Math.min(since, 0.15) * 20);
        text("DONK!", 2, Math.max(0, ty) + 0, since < 0.3 ? COL.glow : COL.hi, pop);
    }
}

function drawCurve() {
    const x0 = 56, x1 = GW - 4, y0 = 3, y1 = GH - 14;
    const pitch = params.pitch?.value ?? 11;
    const decay = params.decay?.value ?? 300;
    const fm = params.fm?.value ?? 0.7;
    const swoop = toggles.swoop?.value ?? false;
    const span = Math.max(250, Math.min(1500, decay * 1.1));     // ms shown
    const tauP = swoop ? 30 : 6;

    // frame
    for (let x = x0; x <= x1; x++) { px(x, y1 + 1, COL.dim); }
    for (let y = y0; y <= y1; y++) { px(x0 - 1, y, COL.dim); }
    for (let x = x0; x <= x1; x += 8) px(x, y1 + 2, COL.dim);

    let prevY = null;
    for (let x = x0; x <= x1; x++) {
        // stretched time axis: the first ~50 ms (pitch drop + clonk) gets lots of room
        const tms = Math.pow((x - x0) / (x1 - x0), 2.2) * span;
        // amp envelope (filled, dim checker)
        const amp = Math.exp(-tms * 6.9 / decay);
        const ay = Math.round(y1 - amp * (y1 - y0) * 0.95);
        for (let y = ay; y <= y1; y++) if ((x + y) % 2 === 0 || y === ay) px(x, y, y === ay ? COL.mid : COL.dim);
        // FM clonk burst
        const clonk = fm * Math.exp(-tms / (params.fdecay?.value ?? 25));
        if (clonk > 0.08 && x % 2 === 0) for (let y = y1 - Math.round(clonk * 12); y <= y1; y++) px(x, y, COL.mid);
        // pitch curve (bright line)
        const st = pitch * Math.exp(-tms / tauP);
        const py = Math.round(y1 - 2 - (st / 24) * (y1 - y0 - 4));
        if (prevY !== null) {
            const a = Math.min(prevY, py), b = Math.max(prevY, py);
            for (let y = a; y <= b; y++) px(x, y, COL.hi);
        }
        px(x, py, COL.glow);
        prevY = py;
    }
    const lab = `PITCH+AMP ${Math.round(span)}MS`;
    text(lab, x1 - textWidth(lab), y0, COL.dim);
}

function drawFooter(t) {
    const y = GH - 8;
    // preset bar
    const label = `${String(anim.presetIdx + 1).padStart(2, "0")} ${anim.presetName}`;
    const showReadout = anim.readout && t < anim.readoutUntil;
    const str = showReadout ? anim.readout : label;
    text("<", 58, y, COL.hi);
    text(str, 68, y, showReadout ? COL.glow : COL.hi);
    text(">", GW - 9, y, COL.hi);
}

function draw() {
    const t = performance.now() / 1000;
    anim.now = t;
    ctx.fillStyle = COL.bg;
    ctx.fillRect(0, 0, lcd.width, lcd.height);
    // ghost pixel grid
    ctx.fillStyle = COL.off;
    ctx.globalAlpha = 0.35;
    for (let y = 0; y < GH; y++) for (let x = 0; x < GW; x++) ctx.fillRect(x * P, y * P, P - 0.6, P - 0.6);
    ctx.globalAlpha = 1;

    drawCurve();
    drawMascot(t);
    drawFooter(t);
    // note readout top-left of curve area when hit
    if (t - anim.hit < 0.8) text(noteName(anim.note), GW - 4 - textWidth(noteName(anim.note)), 13, COL.glow);
    requestAnimationFrame(draw);
}

// ==========================================================================
// Parameters: knobs + toggles
// ==========================================================================
const params = {};
const toggles = {};

document.querySelectorAll(".knob").forEach((el) => {
    const id = el.dataset.param;
    const state = backend.slider(id);
    const meta = PARAMS[id];
    const cap = el.querySelector(".cap");
    const out = el.querySelector(".val");
    const p = { state, value: 0 };
    params[id] = p;

    const render = () => {
        const n = state.getNormalisedValue();
        p.value = state.getScaledValue();
        cap.style.transform = `rotate(${-135 + n * 270}deg)`;
        if (out) out.textContent = meta.short(p.value);
    };
    state.valueChangedEvent.addListener(render);
    render();

    let dragging = false, lastY = 0;
    el.addEventListener("pointerdown", (e) => {
        dragging = true; lastY = e.clientY;
        el.setPointerCapture(e.pointerId);
        state.sliderDragStarted();
        showReadout(id);
    });
    el.addEventListener("pointermove", (e) => {
        if (!dragging) return;
        const dy = lastY - e.clientY; lastY = e.clientY;
        const sens = e.shiftKey ? 0.001 : 0.005;
        state.setNormalisedValue(Math.min(1, Math.max(0, state.getNormalisedValue() + dy * sens)));
        showReadout(id);
    });
    const end = () => { if (dragging) { dragging = false; state.sliderDragEnded(); } };
    el.addEventListener("pointerup", end);
    el.addEventListener("pointercancel", end);
    el.addEventListener("dblclick", () => {
        const d = parseFloat(el.dataset.default);
        const r = state.properties;   // the real JUCE range + skew
        const n = Math.pow((d - r.start) / (r.end - r.start), r.skew);
        state.sliderDragStarted(); state.setNormalisedValue(n); state.sliderDragEnded();
        showReadout(id);
    });
    el.addEventListener("wheel", (e) => {
        e.preventDefault();
        state.sliderDragStarted();
        state.setNormalisedValue(Math.min(1, Math.max(0, state.getNormalisedValue() - e.deltaY * 0.0015)));
        state.sliderDragEnded();
        showReadout(id);
    }, { passive: false });
});

function showReadout(id) {
    const p = params[id];
    p.value = p.state.getScaledValue();
    const name = id === "fm" ? document.getElementById("fmLabel").textContent : id === "fdecay" ? "F.DECAY" : id.toUpperCase();
    anim.readout = `${name} ${PARAMS[id].fmt(p.value)}`;
    anim.readoutUntil = performance.now() / 1000 + 1.2;
}

document.querySelectorAll(".tog[data-param]").forEach((el) => {
    const id = el.dataset.param;
    const state = backend.toggle(id);
    const t = { state, value: false };
    toggles[id] = t;
    const render = () => { t.value = !!state.getValue(); el.classList.toggle("on", t.value); };
    state.valueChangedEvent.addListener(render);
    render();
    el.addEventListener("click", () => {
        state.setValue(!state.getValue());
        anim.readout = `${id.toUpperCase()} ${state.getValue() ? "ON" : "OFF"}`;
        anim.readoutUntil = performance.now() / 1000 + 1.0;
    });
});

// ---------- layer / noise type: one button cycles through the types ----------
function typeButton(elId, comboId, knobId, types, onType) {
    const el = document.getElementById(elId);
    const state = backend.combo(comboId);
    const label = el.querySelector("b");
    const render = () => {
        onType?.(types[state.getChoiceIndex()] ?? types[0]);
        label.textContent = types[state.getChoiceIndex()] ?? types[0];
        if (params[knobId]) el.classList.toggle("on", (params[knobId].state.getScaledValue() ?? 0) > 0.005);
    };
    state.valueChangedEvent.addListener(render);
    state.propertiesChangedEvent?.addListener?.(render);
    params[knobId]?.state.valueChangedEvent.addListener(render);
    render();
    el.addEventListener("click", () => {
        const n = (state.getChoiceIndex() + 1) % types.length;
        state.setChoiceIndex(n);
        anim.readout = `${knobId.toUpperCase()} ${types[n]}`;
        anim.readoutUntil = performance.now() / 1000 + 1.0;
    });
}
// FM knob means "how far the filter opens / how hard the hit" on the non-FM donks
typeButton("engineType", "engine", "donk", ["FM", "SQUARE", "SAW", "PULSE", "ACID", "WOOD"],
    (t) => { document.getElementById("fmLabel").textContent = t === "FM" ? "FM" : "BITE"; });
typeButton("layerType", "layertype", "layer", ["REESE", "SAW", "SQUARE", "OCTAVE"]);
typeButton("noiseType", "noisetype", "noise", ["WHITE", "AIR", "CLICK", "GRIT"]);

// ==========================================================================
// Events + LCD clicks
// ==========================================================================
const setPreset = backend.fn("setPreset");
const audition = backend.fn("audition");

backend.on("noteOn", (note) => {
    anim.hit = performance.now() / 1000;
    if (typeof note === "number") anim.note = note;
});
backend.on("preset", (info) => {
    anim.presetIdx = info.index;
    anim.presetCount = info.count;
    anim.presetName = info.name;
    anim.readout = null;
});

lcd.addEventListener("click", (e) => {
    const r = lcd.getBoundingClientRect();
    const gx = (e.clientX - r.left) / r.width * GW;
    const gy = (e.clientY - r.top) / r.height * GH;
    if (gx < 52) { audition(anim.note); return; }                 // mascot
    if (gy > GH - 11) {
        if (gx < 66) setPreset(anim.presetIdx - 1);
        else if (gx > GW - 14) setPreset(anim.presetIdx + 1);
        else setPreset(anim.presetIdx + 1);
    }
});
lcd.addEventListener("mousemove", (e) => {
    const r = lcd.getBoundingClientRect();
    const gx = (e.clientX - r.left) / r.width * GW;
    const gy = (e.clientY - r.top) / r.height * GH;
    lcd.style.cursor = (gx < 52 || gy > GH - 11) ? "pointer" : "default";
});

backend.fn("uiReady")();
requestAnimationFrame(draw);
