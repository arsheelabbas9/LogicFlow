


(() => {
  'use strict';

  const $ = (selector) => document.querySelector(selector);
  const themeColor = (name) => getComputedStyle(document.documentElement).getPropertyValue(`--${name}`).trim();
  const isLightTheme = () => document.documentElement.dataset.theme === 'light';
  const canvas = $('#circuit-canvas');
  const ctx = canvas.getContext('2d');
  const waveformCanvas = $('#waveform-canvas');
  const waveformCtx = waveformCanvas.getContext('2d');
  const PROBE_COLORS = ['#ffc400', '#40c4ff', '#ff69b4', '#8cff6e', '#c896ff', '#ff8c46'];
  const TYPES = {
    SWITCH: { label: 'Switch', glyph: 'I/O', group: 'INPUTS', inputs: 0, output: true, description: 'Manual 0 / 1 input' },
    CLOCK: { label: 'Clock', glyph: 'CLK', group: 'INPUTS', inputs: 0, output: true, description: '5 V square-wave clock' },
    DC: { label: 'DC source', glyph: 'V=', group: 'INPUTS', inputs: 0, output: true, description: 'Constant voltage source' },
    SINE: { label: 'Sine source', glyph: '∿', group: 'INPUTS', inputs: 0, output: true, description: 'Sinusoidal voltage source' },
    AND: { label: 'AND gate', glyph: '&', group: 'GATES', inputs: 2, output: true, description: 'HIGH when both inputs are HIGH' },
    OR: { label: 'OR gate', glyph: '≥1', group: 'GATES', inputs: 2, output: true, description: 'HIGH when either input is HIGH' },
    NOT: { label: 'NOT gate', glyph: '1', group: 'GATES', inputs: 1, output: true, description: 'Inverts its input' },
    XOR: { label: 'XOR gate', glyph: '=1', group: 'GATES', inputs: 2, output: true, description: 'HIGH when inputs are different' },
    NAND: { label: 'NAND gate', glyph: '&̅', group: 'GATES', inputs: 2, output: true, description: 'Inverted AND output' },
    NOR: { label: 'NOR gate', glyph: '≥1̅', group: 'GATES', inputs: 2, output: true, description: 'Inverted OR output' },
    XNOR: { label: 'XNOR gate', glyph: '=1̅', group: 'GATES', inputs: 2, output: true, description: 'HIGH when inputs are equal' },
    DIVIDER: { label: 'Voltage divider', glyph: 'R₁/R₂', group: 'ANALOG', inputs: 1, output: true, description: 'Resistive voltage divider' },
    RC: { label: 'RC low-pass', glyph: 'RC', group: 'ANALOG', inputs: 1, output: true, description: 'First-order RC low-pass filter' },
    LED: { label: 'LED', glyph: '●', group: 'OUTPUTS', inputs: 1, output: false, description: 'Lights above 2.5 V' }
  };
  const SPRITE_LAYOUT = {
    SWITCH: { size: [51, 36], output: [51, 18], tinted: false },
    CLOCK: { size: [61, 102], output: [61, 3.5], tinted: true },
    DC: { size: [61, 102], output: [61, 3.5], tinted: true },
    SINE: { size: [61, 102], output: [61, 3.5], tinted: true },
    AND: { size: [141, 83], inputs: [[0, 21.65], [0, 61.85]], output: [141, 41.65], tinted: true },
    NAND: { size: [161, 83], inputs: [[0, 21.65], [0, 61.85]], output: [161, 41.75], tinted: true },
    NOT: { size: [141.5, 83], inputs: [[0, 41.65]], output: [141.5, 41.65], tinted: true },
    OR: { size: [141, 83.5], inputs: [[0, 21.55], [0, 61.95]], output: [141, 41.85], tinted: true },
    NOR: { size: [161, 83.5], inputs: [[0, 21.65], [0, 61.95]], output: [161, 41.75], tinted: true },
    XOR: { size: [141, 83.5], inputs: [[0, 21.7], [0, 61.95]], output: [141, 41.75], tinted: true },
    XNOR: { size: [161, 83.5], inputs: [[0, 21.6], [0, 61.9]], output: [161, 41.75], tinted: true },
    DIVIDER: { size: [145.5, 166], inputs: [[0, 16.75]], output: [145.5, 16.75], tinted: true },
    RC: { size: [145.5, 116.5], inputs: [[0, 16.75]], output: [145.5, 16.75], tinted: true },
    LED: { size: [43, 28], inputs: [[0, 14]], tinted: false }
  };
  const SPRITE_KEYS = ['gate_and', 'gate_nand', 'gate_not', 'gate_or', 'gate_nor', 'gate_xor', 'gate_xnor',
    'divider', 'rc_filter', 'src_dc', 'src_sine', 'src_square', 'switch_off', 'switch_on', 'led_off', 'led_on', 'probe'];
  const sprites = new Map();
  const tintedSprites = new WeakMap();
  for (const key of SPRITE_KEYS) {
    const image = new Image();
    image.src = `./assets/sprites/${key}.png`;
    image.addEventListener('load', draw);
    sprites.set(key, image);
  }
  const spriteKey = (part) => {
    if (part.type === 'SWITCH') return part.value ? 'switch_on' : 'switch_off';
    if (part.type === 'LED') return part.signal ? 'led_on' : 'led_off';
    if (part.type === 'CLOCK') return 'src_square';
    if (part.type === 'DC') return 'src_dc';
    if (part.type === 'SINE') return 'src_sine';
    if (part.type === 'DIVIDER') return 'divider';
    if (part.type === 'RC') return 'rc_filter';
    return `gate_${part.type.toLowerCase()}`;
  };
  const partWidth = (part) => SPRITE_LAYOUT[part.type].size[0];
  const partHeight = (part) => SPRITE_LAYOUT[part.type].size[1];
  const GROUPS = ['INPUTS', 'GATES', 'ANALOG', 'OUTPUTS'];
  const state = {
    name: 'Half Adder',
    parts: [],
    wires: [],
    selected: null,
    pendingType: null,
    tool: 'select',
    wireDraft: null,
    pan: { x: 70, y: 50 },
    zoom: 1,
    running: false,
    simTime: 0,
    lastTick: 0,
    simAccumulator: 0,
    speed: 1,
    timeStep: 0.0005,
    nextId: 1,
    undo: [],
    redo: [],
    pointer: null,
    pointerStart: null,
    dragPart: null,
    dragOrigin: null,
    panning: false,
    panMoved: false,
    paletteDrag: null,
    suppressPaletteClick: false,
    probeTool: false,
    waveformsOpen: true,
    sampleAccumulator: 0,
    dirty: false,
    soundOn: true,
    audioContext: null,
    toastTimer: 0
  };

  const escapeHtml = (text) => String(text).replace(/[&<>"']/g, (char) => ({
    '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
  })[char]);
  const partById = (id) => state.parts.find((part) => part.id === id);
  const inputParts = () => state.parts.filter((part) => part.type === 'SWITCH');
  const outputParts = () => state.parts.filter((part) => part.type === 'LED');
  const pinPosition = (part, pin) => {
    const point = pin === TYPES[part.type].inputs && SPRITE_LAYOUT[part.type].output
      ? SPRITE_LAYOUT[part.type].output : SPRITE_LAYOUT[part.type].inputs[pin];
    return { x: part.x + (point ? point[0] : 0), y: part.y + (point ? point[1] : 0) };
  };
  const makePart = (type, x, y, name) => {
    const prefix = TYPES[type].label.replace(/[^A-Za-z0-9]/g, '') || type;
    const baseName = name || prefix;
    let uniqueName = baseName;
    let suffix = 2;
    while (state.parts.some((part) => part.name.toLowerCase() === uniqueName.toLowerCase())) {
      uniqueName = `${baseName}${suffix++}`;
    }
    return {
      id: `p${state.nextId++}`, type, name: uniqueName,
      x: Math.round(x / 20) * 20, y: Math.round(y / 20) * 20,
      value: false, signal: false, outputVoltage: 0, capVoltage: 0,
      parameters: defaultParameters(type)
    };
  };
  function defaultParameters(type) {
    switch (type) {
      case 'CLOCK': return { frequency: 1, amplitude: 5, offset: 0 };
      case 'DC': return { level: 5 };
      case 'SINE': return { frequency: 1, amplitude: 2.5, offset: 2.5 };
      case 'DIVIDER': return { r1: 1000, r2: 1000 };
      case 'RC': return { resistance: 100000, capacitance: 0.000005 };
      default: return {};
    }
  }
  function parameterSpecs(type) {
    const specs = {
      CLOCK: [['frequency', 'Frequency', 'Hz'], ['amplitude', 'Amplitude', 'V'], ['offset', 'Offset', 'V']],
      DC: [['level', 'Level', 'V']],
      SINE: [['frequency', 'Frequency', 'Hz'], ['amplitude', 'Amplitude', 'V'], ['offset', 'Offset', 'V']],
      DIVIDER: [['r1', 'R1', 'Ω'], ['r2', 'R2', 'Ω']],
      RC: [['resistance', 'Resistance', 'Ω'], ['capacitance', 'Capacitance', 'F']]
    };
    return specs[type] || [];
  }
  function parameterFields(part) {
    const fields = parameterSpecs(part.type);
    if (!fields.length) return '';
    const controls = fields.map(([key, label, unit]) =>
      `<label class="field-label" for="parameter-${key}">${label} (${unit})</label>
      <input class="property-input" id="parameter-${key}" data-parameter="${key}" type="text" inputmode="decimal" value="${part.parameters[key]}">`
    ).join('');
    const tau = part.type === 'RC' ? `<div class="field-label">Time constant</div><div class="property-value">${formatEngineering(part.parameters.resistance * part.parameters.capacitance)} s</div><div class="field-label">Capacitor voltage</div><div class="property-value">${Number(part.capVoltage || 0).toFixed(3)} V</div>` : '';
    return `${controls}<div class="field-hint">Use p, n, u, m, k, M, or G suffixes (for example 4.7k or 10u).</div>${tau}`;
  }
  function validParameter(type, key, value) {
    if ((type === 'DIVIDER' || type === 'RC') && (key === 'r1' || key === 'r2' || key === 'resistance' || key === 'capacitance')) return value > 0;
    if ((type === 'CLOCK' || type === 'SINE') && key === 'frequency') return value > 0 && value <= 1000;
    return (type === 'DC' || type === 'CLOCK' || type === 'SINE') && value >= -1000 && value <= 1000;
  }
  function normalizedParameters(type, given = {}) {
    const parameters = defaultParameters(type);
    for (const key of Object.keys(parameters)) {
      if (given[key] !== undefined) parameters[key] = Number(given[key]);
    }
    return parameters;
  }
  function formatEngineering(value) {
    if (value >= 1) return `${value.toPrecision(4)}`;
    if (value >= .001) return `${(value * 1000).toPrecision(4)} m`;
    if (value >= .000001) return `${(value * 1000000).toPrecision(4)} μ`;
    return `${value.toExponential(3)}`;
  }
  function parseEngineering(text) {
    const match = String(text).trim().match(/^([+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?)([pnumkKMG]?)$/);
    if (!match) return NaN;
    const scale = { p: 1e-12, n: 1e-9, u: 1e-6, m: 1e-3, k: 1e3, K: 1e3, M: 1e6, G: 1e9 }[match[2]] || 1;
    return Number(match[1]) * scale;
  }
  const snapshot = () => JSON.stringify({
    name: state.name, parts: state.parts, wires: state.wires, nextId: state.nextId,
    simTime: state.simTime, speed: state.speed
  });

  function remember() {
    state.undo.push(snapshot());
    state.dirty = true;
    if (state.undo.length > 60) state.undo.shift();
    state.redo.length = 0;
    refreshUndoButtons();
  }

  function restoreSnapshot(serialized) {
    const saved = JSON.parse(serialized);
    state.name = saved.name || 'Untitled circuit';
    state.parts = saved.parts || [];
    state.wires = saved.wires || [];
    state.nextId = saved.nextId || state.parts.length + 1;
    state.simTime = saved.simTime || 0;
    state.speed = saved.speed || 1;
    $('#speed-slider').value = String(Math.max(0, Math.min(100, 100 * Math.log(state.speed / .001) / Math.log(100000))));
    $('#speed-value').textContent = `×${state.speed < .01 ? state.speed.toPrecision(2) : state.speed.toFixed(2)}`;
    state.selected = null;
    state.wireDraft = null;
    simulate();
    renderAll();
  }

  function undo() {
    if (!state.undo.length) return;
    state.redo.push(snapshot());
    restoreSnapshot(state.undo.pop());
    refreshUndoButtons();
    toast('Undo complete');
  }

  function redo() {
    if (!state.redo.length) return;
    state.undo.push(snapshot());
    restoreSnapshot(state.redo.pop());
    refreshUndoButtons();
    toast('Redo complete');
  }

  function refreshUndoButtons() {
    $('#undo-button').disabled = state.undo.length === 0;
    $('#redo-button').disabled = state.redo.length === 0;
  }

  function toast(message, error = false) {
    const element = $('#toast');
    element.textContent = message;
    element.classList.toggle('error', error);
    element.classList.add('show');
    window.clearTimeout(state.toastTimer);
    state.toastTimer = window.setTimeout(() => element.classList.remove('show'), 2600);
  }

  function playSound(kind) {
    if (!state.soundOn) return;
    const AudioContextType = window.AudioContext || window.webkitAudioContext;
    if (!AudioContextType) return;
    state.audioContext ||= new AudioContextType();
    if (state.audioContext.state === 'suspended') state.audioContext.resume();
    const context = state.audioContext;
    const oscillator = context.createOscillator();
    const gain = context.createGain();
    const frequency = kind === 'error' ? 180 : kind === 'connect' ? 660 : kind === 'toggle' ? 480 : 380;
    oscillator.type = 'sine';
    oscillator.frequency.setValueAtTime(frequency, context.currentTime);
    gain.gain.setValueAtTime(.0001, context.currentTime);
    gain.gain.exponentialRampToValueAtTime(.025, context.currentTime + .008);
    gain.gain.exponentialRampToValueAtTime(.0001, context.currentTime + .065);
    oscillator.connect(gain);
    gain.connect(context.destination);
    oscillator.start();
    oscillator.stop(context.currentTime + .07);
  }

  function renderPalette() {
    const palette = $('#palette');
    palette.innerHTML = GROUPS.map((group) => {
      const entries = Object.entries(TYPES).filter(([, info]) => info.group === group);
      return `<div class="group-title">${group}</div>${entries.map(([type, info]) =>
        `<button class="component-button${state.pendingType === type ? ' active' : ''}" data-type="${type}" title="${info.description}">
          <img class="part-sprite" src="./assets/sprites/${spriteKey({ type, value: false, signal: false })}.png" alt="" aria-hidden="true">
          <span class="component-copy"><strong>${info.label}</strong><small>${info.description}</small></span>
        </button>`
      ).join('')}`;
    }).join('');
    palette.querySelectorAll('.component-button').forEach((button) => {
      button.addEventListener('pointerdown', (event) => {
        if (event.button !== 0) return;
        state.paletteDrag = { type: button.dataset.type, x: event.clientX, y: event.clientY, moved: false };
      });
      button.addEventListener('click', () => {
        if (state.suppressPaletteClick) {
          state.suppressPaletteClick = false;
          return;
        }
        const type = button.dataset.type;
        if (state.pendingType === type) {
          state.pendingType = null;
        } else {
          setTool('select');
          state.pendingType = type;
        }
        if (state.pendingType) {
          $('#canvas-status').textContent = `Click the canvas to place ${TYPES[state.pendingType].label.toLowerCase()}`;
        } else {
          $('#canvas-status').textContent = 'Select a part to inspect it';
        }
        renderPalette();
      });
    });
  }

  function renderProperties() {
    const host = $('#properties');
    const selected = state.selected;
    const part = selected && selected.kind === 'part' ? partById(selected.id) : null;
    if (selected && (selected.kind === 'wire' || selected.kind === 'probe')) {
      const wire = selected.wire;
      const source = wire && partById(wire.from);
      const target = wire && partById(wire.to);
      if (!wire || !source || !target) {
        state.selected = null;
        host.innerHTML = `<div class="empty-selection"><strong>Nothing selected</strong><span>Select a part or wire to inspect it.</span></div>`;
        return;
      }
      const voltage = Number(wire.voltage || 0);
      const isProbe = !!wire.probe;
      const samples = wire.samples || [];
      const probeValues = samples.map((sample) => sample.voltage);
      const average = probeValues.length ? probeValues.reduce((sum, value) => sum + value, 0) / probeValues.length : 0;
      host.innerHTML = `<div class="property-type"><span class="part-glyph">${isProbe ? '◉' : '⌁'}</span><span><strong>${isProbe ? 'Probe' : 'Wire'}</strong><small>${escapeHtml(source.name)} → ${escapeHtml(target.name)} · input ${wire.pin + 1}</small></span></div>
        <div class="field-label">Live voltage</div><div class="property-value">${voltage.toFixed(3)} V · ${voltage > 2.5 ? 'HIGH' : 'LOW'}</div>
        ${isProbe ? `<div class="field-label">Probe statistics</div>
          <div class="probe-stats"><span>Samples <strong>${samples.length}</strong></span><span>Min <strong>${probeValues.length ? Math.min(...probeValues).toFixed(3) : '0.000'} V</strong></span><span>Max <strong>${probeValues.length ? Math.max(...probeValues).toFixed(3) : '0.000'} V</strong></span><span>Average <strong>${average.toFixed(3)} V</strong></span></div>
          <label class="field-label" for="probe-name">Probe label</label><input class="property-input" id="probe-name" maxlength="24" value="${escapeHtml(wire.probeName || `${source.name} → ${target.name}`)}">
          <div class="property-actions"><button class="button button-quiet" id="remove-probe">Remove probe</button><button class="button" id="delete-selected">Delete wire</button></div>`
          : `<div class="property-actions"><button class="button button-quiet" id="add-probe">＋ Add probe (P)</button><button class="button" id="delete-selected">Delete wire</button></div>`}`;
      const probeName = $('#probe-name');
      if (probeName) probeName.addEventListener('change', () => {
        const label = probeName.value.trim();
        if (label) { remember(); wire.probeName = label; renderWaveforms(); }
        else probeName.value = wire.probeName || `${source.name} → ${target.name}`;
      });
      const addProbe = $('#add-probe');
      if (addProbe) addProbe.addEventListener('click', () => addProbeToWire(wire));
      const removeProbe = $('#remove-probe');
      if (removeProbe) removeProbe.addEventListener('click', () => removeProbeFromWire(wire));
      $('#delete-selected').addEventListener('click', deleteSelection);
      return;
    }
    if (!part) {
      host.innerHTML = `<div class="empty-selection"><strong>Nothing selected</strong><span>Select a component on the canvas to see its settings and signal state.</span></div>`;
      return;
    }
    const info = TYPES[part.type];
    const signalText = part.signal ? 'HIGH · 1' : 'LOW · 0';
    host.innerHTML = `<div class="property-type"><img class="part-sprite" src="./assets/sprites/${spriteKey(part)}.png" alt="" aria-hidden="true"><span><strong>${info.label}</strong><small>${part.id.toUpperCase()}</small></span></div>
      <label class="field-label" for="part-name">Name</label>
      <input class="property-input" id="part-name" maxlength="16" value="${escapeHtml(part.name)}">
      ${part.type === 'SWITCH' ? `<div class="property-actions"><span class="field-label">Input state</span><button class="button button-quiet" id="toggle-switch">${part.value ? '●  HIGH' : '○  LOW'}</button></div>` : ''}
      ${parameterFields(part)}
      ${info.output ? `<div class="field-label">Output signal</div><div class="output-state${part.signal ? ' high' : ''}"><i></i>${signalText}</div>` : ''}
      ${part.type === 'LED' ? `<div class="field-label">LED state</div><div class="output-state${part.signal ? ' high' : ''}"><i></i>${part.signal ? 'ON · input is HIGH' : 'OFF · input is LOW'}</div>` : ''}
      ${info.inputs ? `<div class="field-label">Input voltages</div>${Array.from({ length: info.inputs }, (_, pin) => `<div class="output-state"><i></i>IN ${pin + 1} · ${inputVoltage(part, pin).toFixed(3)} V</div>`).join('')}` : ''}
      ${info.output ? `<div class="field-label">Output voltage</div><div class="property-value">${Number(part.outputVoltage || 0).toFixed(3)} V</div>` : part.type === 'LED' ? `<div class="field-label">Input voltage</div><div class="property-value">${inputVoltage(part, 0).toFixed(3)} V</div>` : ''}
      <div class="property-actions"><span class="field-label">Position ${Math.round(part.x)}, ${Math.round(part.y)}</span><button class="button" id="delete-selected">Delete</button></div>`;
    const nameInput = $('#part-name');
    nameInput.addEventListener('change', () => {
      const name = nameInput.value.trim();
      if (!name || !/^[A-Za-z0-9_]{1,16}$/.test(name)) {
        nameInput.value = part.name;
        toast('Use 1–16 letters, numbers, or underscores in part names', true);
        return;
      }
      if (state.parts.some((other) => other.id !== part.id && other.name.toLowerCase() === name.toLowerCase())) {
        nameInput.value = part.name;
        toast('That name is already in use', true);
        return;
      }
      if (name !== part.name) {
        remember();
        part.name = name;
        renderAll();
      }
    });
    host.querySelectorAll('[data-parameter]').forEach((input) => {
      const commit = () => {
        const key = input.dataset.parameter;
        const value = parseEngineering(input.value);
        if (!Number.isFinite(value) || !validParameter(part.type, key, value)) {
          input.value = String(part.parameters[key]);
          toast('Enter a valid parameter within the supported range', true);
          return;
        }
        if (value !== part.parameters[key]) {
          remember();
          part.parameters[key] = value;
          simulate(0);
          renderAll();
        }
      };
      input.addEventListener('change', commit);
      input.addEventListener('keydown', (event) => {
        if (event.key === 'Enter') { event.preventDefault(); input.blur(); }
      });
    });
    const toggle = $('#toggle-switch');
    if (toggle) toggle.addEventListener('click', () => toggleSwitch(part));
    $('#delete-selected').addEventListener('click', deleteSelection);
  }

  function renderOverview() {
    $('#part-count').textContent = String(state.parts.length);
    $('#overview-parts').textContent = String(state.parts.length);
    $('#overview-wires').textContent = String(state.wires.length);
    $('#overview-inputs').textContent = String(inputParts().length + state.parts.filter((part) => ['CLOCK', 'DC', 'SINE'].includes(part.type)).length);
    $('#overview-outputs').textContent = String(outputParts().length);
    $('#canvas-empty').hidden = state.parts.length > 0;
    $('#circuit-name').value = state.name;
  }

  function renderAll() {
    renderPalette();
    renderProperties();
    renderOverview();
    draw();
    renderWaveforms();
    if ($('#truth-dialog').open) renderTruthTable();
  }

  function setRunning(running) {
    state.running = running;
    state.lastTick = performance.now();
    $('#run-button').classList.toggle('running', running);
    $('#run-button').innerHTML = running ? 'Ⅱ <span>Pause</span>' : '▶ <span>Run</span>';
    $('#sim-state').textContent = running ? 'RUNNING' : 'READY';
    $('.sim-indicator').classList.toggle('running', running);
  }

  function setTool(tool) {
    state.tool = tool;
    state.probeTool = tool === 'probe';
    state.pendingType = null;
    state.wireDraft = null;
    $('#select-tool').classList.toggle('active', tool === 'select');
    $('#wire-tool').classList.toggle('active', tool === 'wire');
    $('#probe-tool').classList.toggle('active', tool === 'probe');
    $('#delete-tool').classList.toggle('active', tool === 'delete');
    renderPalette();
    $('#canvas-status').textContent = tool === 'wire' ? 'Click an output pin, then an input pin to connect' :
      tool === 'delete' ? 'Click a part or connection to delete it' : 'Select a part to inspect it';
    draw();
  }

  function screenPoint(event) {
    const rect = canvas.getBoundingClientRect();
    return { x: event.clientX - rect.left, y: event.clientY - rect.top };
  }
  function worldPoint(point) {
    return { x: (point.x - state.pan.x) / state.zoom, y: (point.y - state.pan.y) / state.zoom };
  }
  function resizeCanvas() {
    const rect = canvas.getBoundingClientRect();
    const ratio = window.devicePixelRatio || 1;
    canvas.width = Math.max(1, Math.round(rect.width * ratio));
    canvas.height = Math.max(1, Math.round(rect.height * ratio));
    draw();
  }

  function draw() {
    const ratio = window.devicePixelRatio || 1;
    const width = canvas.width / ratio;
    const height = canvas.height / ratio;
    ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
    ctx.clearRect(0, 0, width, height);
    ctx.fillStyle = themeColor('canvas-bg');
    ctx.fillRect(0, 0, width, height);
    const gridSize = 20 * state.zoom;
    const offsetX = ((state.pan.x % gridSize) + gridSize) % gridSize;
    const offsetY = ((state.pan.y % gridSize) + gridSize) % gridSize;
    ctx.fillStyle = themeColor('canvas-grid');
    for (let x = offsetX; x < width; x += gridSize) {
      for (let y = offsetY; y < height; y += gridSize) {
        ctx.beginPath();
        ctx.arc(x, y, state.zoom > 0.65 ? 1 : .7, 0, Math.PI * 2);
        ctx.fill();
      }
    }

    ctx.setTransform(ratio * state.zoom, 0, 0, ratio * state.zoom, ratio * state.pan.x, ratio * state.pan.y);
    for (const wire of state.wires) drawWire(wire);
    if (state.wireDraft) drawDraftWire();
    for (const part of state.parts) drawPart(part);
    $('#zoom-level').textContent = `${Math.round(state.zoom * 100)}%`;
  }

  function wirePoints(wire) {
    const from = partById(wire.from);
    const to = partById(wire.to);
    if (!from || !to) return null;
    const start = pinPosition(from, TYPES[from.type].inputs);
    const end = wire.previewEnd || pinPosition(to, wire.pin);
    return routePoints(start, end);
  }

  function routePoints(start, end) {
    if (end.x - start.x >= 30) {
      const midX = Math.round((start.x + end.x) / 2 / 10) * 10;
      return [start, { x: midX, y: start.y }, { x: midX, y: end.y }, end];
    }
    const outX = start.x + 20;
    const inX = end.x - 20;
    let midY = (start.y + end.y) / 2;
    if (Math.abs(start.y - end.y) < 30) midY = Math.max(start.y, end.y) + 50;
    return [start, { x: outX, y: start.y }, { x: outX, y: midY }, { x: inX, y: midY }, { x: inX, y: end.y }, end];
  }

  function drawPolyline(points, color, width, glow = 0) {
    if (!points) return;
    ctx.beginPath();
    ctx.moveTo(points[0].x, points[0].y);
    for (let i = 1; i < points.length; i++) ctx.lineTo(points[i].x, points[i].y);
    ctx.lineJoin = 'round';
    ctx.lineCap = 'round';
    ctx.strokeStyle = color;
    ctx.lineWidth = width;
    ctx.shadowColor = color;
    ctx.shadowBlur = glow;
    ctx.stroke();
    ctx.shadowBlur = 0;
  }

  function drawWire(wire) {
    const selected = state.selected && state.selected.kind === 'wire' && state.selected.wire === wire;
    const voltage = Number(wire.voltage || 0);
    const high = voltage > 2.5;
    const level = Math.max(0, Math.min(1, voltage / 5));
    const color = selected ? themeColor('canvas-selection') : isLightTheme()
      ? `rgb(${Math.round(88 - 56 * level)} ${Math.round(112 + 40 * level)} ${Math.round(98 - 20 * level)})`
      : `rgb(${Math.round(70 + 10 * level)} ${Math.round(92 + 138 * level)} ${Math.round(84 + 36 * level)})`;
    drawPolyline(wirePoints(wire), color, selected ? 4.5 : 3, !selected && high ? 4 : 0);
    const points = wirePoints(wire);
    if (points) {
      ctx.beginPath();
      ctx.arc(points[0].x, points[0].y, 4.5, 0, Math.PI * 2);
      ctx.fillStyle = high ? '#50e678' : themeColor('canvas-pin');
      ctx.fill();
      if (wire.probe) {
        const middle = pathMiddle(points);
        const marker = { x: middle.x, y: middle.y - 16 };
        const probeIndex = probeWires().indexOf(wire);
        const color = PROBE_COLORS[probeIndex % PROBE_COLORS.length];
        drawPolyline([middle, marker], color, 1.5);
        ctx.beginPath();
        ctx.arc(marker.x, marker.y, 12, 0, Math.PI * 2);
        ctx.fillStyle = themeColor('canvas-bg');
        ctx.fill();
        ctx.strokeStyle = selected ? themeColor('canvas-selection') : color;
        ctx.lineWidth = 2;
        ctx.stroke();
        const probeSprite = sprites.get('probe');
        if (probeSprite && probeSprite.complete && probeSprite.naturalWidth) {
          ctx.save();
          ctx.translate(marker.x, marker.y);
          ctx.scale(.42, .42);
          ctx.drawImage(getTintedSprite(probeSprite, color), -probeSprite.naturalWidth / 2, -probeSprite.naturalHeight / 2);
          ctx.restore();
        }
        const source = partById(wire.from);
        const target = partById(wire.to);
        drawCanvasText(wire.probeName || `${source.name} > ${target.name}`, marker.x + 15, marker.y - 8, 12, color, 'left');
      }
    }
  }

  function drawDraftWire() {
    const source = partById(state.wireDraft.from);
    if (!source || !state.pointer) return;
    const start = pinPosition(source, TYPES[source.type].inputs);
    const cursor = worldPoint(state.pointer);
    drawPolyline(routePoints(start, cursor), '#ffcc40', 3);
  }

  function drawPart(part) {
    const info = TYPES[part.type];
    const layout = SPRITE_LAYOUT[part.type];
    const key = spriteKey(part);
    const image = sprites.get(key);
    const width = partWidth(part);
    const h = partHeight(part);
    const isSelected = state.selected && state.selected.kind === 'part' && state.selected.id === part.id;
    const hovered = !isSelected && state.pointer && hitPart(worldPoint(state.pointer)) === part;
    if (isSelected) {
      ctx.fillStyle = 'rgba(255,204,64,.09)';
      ctx.strokeStyle = '#ffcc40';
      ctx.lineWidth = 1.5;
      ctx.fillRect(part.x - 6, part.y - 6, width + 12, h + 12);
      ctx.strokeRect(part.x - 6, part.y - 6, width + 12, h + 12);
    }
    if (image && image.complete && image.naturalWidth) {
      const tint = layout.tinted ? (isSelected ? themeColor('canvas-selection') :
        hovered ? themeColor('canvas-hover') : themeColor('canvas-sprite')) : null;
      ctx.drawImage(tint ? getTintedSprite(image, tint) : image, part.x, part.y, width, h);
    }
    drawCanvasText(part.name, part.x + width / 2, part.y - 10, 13,
      isSelected ? themeColor('canvas-selection') : themeColor('canvas-label'));

    if (part.type === 'SWITCH') {
      drawCanvasText(part.value ? '1' : '0', part.x + 18, part.y + h / 2 - 1, 20, part.value ? '#ffffff' : themeColor('canvas-label'));
    } else if (part.type === 'CLOCK' || part.type === 'DC' || part.type === 'SINE') {
      const value = part.type === 'DC'
        ? desktopValue(part.parameters.level, 'V')
        : desktopValue(part.parameters.frequency, 'Hz');
      drawCanvasText(value, part.x + width * .62, part.y + h * .42, 12, themeColor('canvas-label'), 'left');
      drawCanvasText(desktopValue(part.outputVoltage, 'V'), part.x + width * .62, part.y + h * .42 + 16, 11, themeColor('canvas-value'), 'left');
    } else if (part.type === 'DIVIDER' || part.type === 'RC') {
      const values = part.type === 'RC'
        ? `${desktopValue(part.parameters.resistance, 'Ω')}  ${desktopValue(part.parameters.capacitance, 'F')}   RC ${desktopValue(part.parameters.resistance * part.parameters.capacitance, 's')}`
        : `R1 ${desktopValue(part.parameters.r1, 'Ω')}   R2 ${desktopValue(part.parameters.r2, 'Ω')}`;
      drawCanvasText(values, part.x + width / 2, part.y + h + 12, 11, themeColor('canvas-label'));
      drawCanvasText(desktopValue(part.outputVoltage, 'V'), part.x + width - 34, part.y - 2, 11, themeColor('canvas-value'), 'left');
    } else if (part.type === 'LED') {
      const center = { x: part.x + width - h / 2, y: part.y + h / 2 };
      if (part.signal) {
        ctx.beginPath();
        ctx.arc(center.x, center.y, h * .9, 0, Math.PI * 2);
        ctx.fillStyle = 'rgba(80,230,120,.18)';
        ctx.fill();
      }
      drawCanvasText(desktopValue(inputVoltage(part, 0), 'V'), center.x, part.y + h + 10, 11, themeColor('canvas-value'));
    }

    for (let pin = 0; pin < info.inputs; pin++) drawPin(part, pin, false);
    if (info.output) drawPin(part, info.inputs, true);
  }

  function drawPin(part, pin, output) {
    const position = pinPosition(part, pin);
    const high = output ? part.signal : inputVoltage(part, pin) > 2.5;
    ctx.beginPath();
    ctx.arc(position.x, position.y, 4.5, 0, Math.PI * 2);
    ctx.fillStyle = high ? '#50e678' : '#788291';
    ctx.fill();
  }

  function drawCanvasText(text, x, y, size, color, align = 'center') {
    ctx.fillStyle = color;
    ctx.font = `${size}px "DM Sans", sans-serif`;
    ctx.textAlign = align;
    ctx.textBaseline = 'middle';
    ctx.fillText(text, x, y);
  }

  function desktopValue(value, unit = '') {
    const scales = [[1e-12, 'p'], [1e-9, 'n'], [1e-6, 'u'], [1e-3, 'm'], [1, ''], [1e3, 'k'], [1e6, 'M'], [1e9, 'G']];
    const magnitude = Math.abs(value);
    let scale = scales[4];
    if (magnitude > 0) for (const candidate of scales) if (magnitude >= candidate[0] * .9995) scale = candidate;
    const amount = (value / scale[0]).toPrecision(3).replace(/(?:\.0+|(\.\d+?)0+)$/, '$1');
    return `${amount}${scale[1]}${unit}`;
  }

  function getTintedSprite(image, tint) {
    let cache = tintedSprites.get(image);
    if (!cache) {
      cache = new Map();
      tintedSprites.set(image, cache);
    }
    if (!cache.has(tint)) {
      const canvas = document.createElement('canvas');
      canvas.width = image.naturalWidth;
      canvas.height = image.naturalHeight;
      const tintContext = canvas.getContext('2d');
      tintContext.drawImage(image, 0, 0);
      tintContext.globalCompositeOperation = 'source-in';
      tintContext.fillStyle = tint;
      tintContext.fillRect(0, 0, canvas.width, canvas.height);
      cache.set(tint, canvas);
    }
    return cache.get(tint);
  }

  function pathMiddle(points) {
    const lengths = [];
    let total = 0;
    for (let i = 1; i < points.length; i++) {
      const length = Math.hypot(points[i].x - points[i - 1].x, points[i].y - points[i - 1].y);
      lengths.push(length);
      total += length;
    }
    let walked = 0;
    for (let i = 0; i < lengths.length; i++) {
      const length = lengths[i];
      if (walked + length >= total / 2 && length > 0) {
        const amount = (total / 2 - walked) / length;
        return {
          x: points[i].x + (points[i + 1].x - points[i].x) * amount,
          y: points[i].y + (points[i + 1].y - points[i].y) * amount
        };
      }
      walked += length;
    }
    return points[0];
  }

  function hitPart(point) {
    for (let index = state.parts.length - 1; index >= 0; index--) {
      const part = state.parts[index];
      if (point.x >= part.x && point.x <= part.x + partWidth(part) && point.y >= part.y && point.y <= part.y + partHeight(part)) return part;
    }
    return null;
  }

  function hitPin(point) {
    for (let index = state.parts.length - 1; index >= 0; index--) {
      const part = state.parts[index];
      const info = TYPES[part.type];
      if (info.output) {
        const output = pinPosition(part, info.inputs);
        if (Math.hypot(point.x - output.x, point.y - output.y) < 11) return { part, output: true, pin: info.inputs };
      }
      for (let pin = 0; pin < info.inputs; pin++) {
        const input = pinPosition(part, pin);
        if (Math.hypot(point.x - input.x, point.y - input.y) < 11) return { part, output: false, pin };
      }
    }
    return null;
  }

  function segmentDistance(point, start, end) {
    const dx = end.x - start.x;
    const dy = end.y - start.y;
    const lengthSq = dx * dx + dy * dy;
    if (!lengthSq) return Math.hypot(point.x - start.x, point.y - start.y);
    const t = Math.max(0, Math.min(1, ((point.x - start.x) * dx + (point.y - start.y) * dy) / lengthSq));
    return Math.hypot(point.x - start.x - t * dx, point.y - start.y - t * dy);
  }

  function hitWire(point) {
    for (let index = state.wires.length - 1; index >= 0; index--) {
      const wire = state.wires[index];
      const points = wirePoints(wire);
      if (!points) continue;
      for (let i = 1; i < points.length; i++) {
        if (segmentDistance(point, points[i - 1], points[i]) < 7) return wire;
      }
    }
    return null;
  }

  function toggleSwitch(part) {
    remember();
    part.value = !part.value;
    playSound('toggle');
    simulate();
    renderAll();
    $('#canvas-status').textContent = `${part.name} is ${part.value ? 'HIGH (1)' : 'LOW (0)'}`;
  }

  function addWire(from, to, pin, replacing = null) {
    if (!from || !to || !TYPES[from.type].output || pin < 0 || pin >= TYPES[to.type].inputs) {
      toast('Connect an output pin to an input pin', true);
      return false;
    }
    if (from.id === to.id) {
      toast('A part cannot connect to itself', true);
      return false;
    }
    if (state.wires.some((wire) => wire !== replacing && wire.to === to.id && wire.pin === pin)) {
      toast(`${to.name} input ${pin + 1} is already connected`, true);
      return false;
    }
    if (state.wires.some((wire) => wire !== replacing && wire.from === from.id && wire.to === to.id && wire.pin === pin)) return false;
    if (!replacing && state.wires.length >= 400) {
      toast('A maximum of 400 wires can be added', true);
      return false;
    }
    if (wouldCreateLoop(from.id, to.id)) {
      toast('Feedback loops are not supported', true);
      return false;
    }
    remember();
    const probe = replacing && replacing.probe;
    const probeName = replacing && replacing.probeName;
    if (replacing) state.wires = state.wires.filter((wire) => wire !== replacing);
    state.wires.push({ from: from.id, to: to.id, pin, ...(probe ? { probe, probeName, samples: [] } : {}) });
    playSound('connect');
    state.selected = null;
    state.wireDraft = null;
    simulate();
    renderAll();
    toast(`Connected ${from.name} → ${to.name}`);
    return true;
  }

  function connectDraft(pin) {
    if (!pin || pin.output || !state.wireDraft) return false;
    const wire = state.wireDraft.rewire;
    const connected = addWire(partById(state.wireDraft.from), pin.part, pin.pin, wire || null);
    if (!connected && wire) {
      state.wireDraft = null;
      draw();
    }
    return connected;
  }

  function wouldCreateLoop(fromId, toId) {
    const pending = [toId];
    const seen = new Set();
    while (pending.length) {
      const current = pending.pop();
      if (current === fromId) return true;
      if (seen.has(current)) continue;
      seen.add(current);
      for (const wire of state.wires) if (wire.from === current) pending.push(wire.to);
    }
    return false;
  }

  function containsCycle(wires) {
    const graph = new Map();
    for (const wire of wires) {
      if (!graph.has(wire.from)) graph.set(wire.from, []);
      graph.get(wire.from).push(wire.to);
    }
    const visiting = new Set();
    const visited = new Set();
    const visit = (id) => {
      if (visiting.has(id)) return true;
      if (visited.has(id)) return false;
      visiting.add(id);
      for (const next of graph.get(id) || []) if (visit(next)) return true;
      visiting.delete(id);
      visited.add(id);
      return false;
    };
    return Array.from(graph.keys()).some(visit);
  }

  function deleteSelection() {
    if (!state.selected) return;
    remember();
    if (state.selected.kind === 'part') {
      const id = state.selected.id;
      state.parts = state.parts.filter((part) => part.id !== id);
      state.wires = state.wires.filter((wire) => wire.from !== id && wire.to !== id);
    } else if (state.selected.kind === 'probe') {
      state.selected.wire.probe = false;
      state.selected.wire.samples = [];
    } else {
      state.wires = state.wires.filter((wire) => wire !== state.selected.wire);
    }
    state.selected = null;
    playSound('delete');
    simulate();
    renderAll();
    $('#canvas-status').textContent = 'Deleted selection';
  }

  function voltageFor(partId, assignments = null, time = state.simTime, dt = 0, settleRC = false, active = new Set(), cache = new Map()) {
    if (cache.has(partId)) return cache.get(partId);
    const part = partById(partId);
    if (!part || active.has(partId)) return 0;
    if (part.type === 'SWITCH') {
      const stateValue = assignments && Object.prototype.hasOwnProperty.call(assignments, partId)
        ? assignments[partId] : part.value;
      const voltage = stateValue ? 5 : 0;
      cache.set(partId, voltage);
      return voltage;
    }
    const parameters = part.parameters || defaultParameters(part.type);
    if (part.type === 'DC') {
      cache.set(partId, parameters.level);
      return parameters.level;
    }
    if (part.type === 'CLOCK' || part.type === 'SINE') {
      const phase = ((time * parameters.frequency) % 1 + 1) % 1;
      const wave = part.type === 'CLOCK'
        ? (phase < .5 ? 1 : 0)
        : Math.sin(2 * Math.PI * phase);
      const voltage = parameters.offset + parameters.amplitude * wave;
      cache.set(partId, voltage);
      return voltage;
    }
    active.add(partId);
    const inputs = Array.from({ length: TYPES[part.type].inputs }, (_, pin) => {
      const wire = state.wires.find((candidate) => candidate.to === partId && candidate.pin === pin);
      return wire ? voltageFor(wire.from, assignments, time, dt, settleRC, active, cache) : 0;
    });
    active.delete(partId);
    let voltage = 0;
    switch (part.type) {
      case 'AND': voltage = inputs.every((value) => value > 2.5) ? 5 : 0; break;
      case 'OR': voltage = inputs.some((value) => value > 2.5) ? 5 : 0; break;
      case 'NOT': voltage = inputs[0] > 2.5 ? 0 : 5; break;
      case 'XOR': voltage = inputs.filter((value) => value > 2.5).length % 2 ? 5 : 0; break;
      case 'NAND': voltage = inputs.every((value) => value > 2.5) ? 0 : 5; break;
      case 'NOR': voltage = inputs.some((value) => value > 2.5) ? 0 : 5; break;
      case 'XNOR': voltage = inputs.filter((value) => value > 2.5).length % 2 ? 0 : 5; break;
      case 'DIVIDER': {
        const { r1, r2 } = parameters;
        voltage = inputs[0] * r2 / (r1 + r2);
        break;
      }
      case 'RC': {
        if (settleRC) voltage = inputs[0];
        else if (dt > 0) {
          const tau = parameters.resistance * parameters.capacitance;
          part.capVoltage += (inputs[0] - part.capVoltage) * (1 - Math.exp(-dt / tau));
          voltage = part.capVoltage;
        } else voltage = part.capVoltage;
        break;
      }
      case 'LED': voltage = inputs[0]; break;
      default: voltage = 0;
    }
    cache.set(partId, voltage);
    return voltage;
  }

  function signalFor(partId, assignments = {}, active = new Set(), cache = new Map()) {
    return voltageFor(partId, assignments, state.simTime, 0, true, active, cache) > 2.5;
  }

  function inputVoltage(part, pin) {
    const wire = state.wires.find((candidate) => candidate.to === part.id && candidate.pin === pin);
    return wire ? Number(wire.voltage || 0) : 0;
  }

  function simulate(dt = 0, redraw = true) {
    const passes = dt > 0 ? 1 : state.parts.length + 1;
    for (let pass = 0; pass < passes; pass++) {
      for (const part of state.parts) {
        const parameters = part.parameters || {};
        const readInput = (pin) => {
          const wire = state.wires.find((candidate) => candidate.to === part.id && candidate.pin === pin);
          return wire ? Number(wire.voltage || 0) : 0;
        };
        const firstHigh = readInput(0) > 2.5;
        const secondHigh = readInput(1) > 2.5;
        switch (part.type) {
          case 'SWITCH':
            part.outputVoltage = part.value ? 5 : 0;
            break;
          case 'DC':
            part.outputVoltage = parameters.level;
            break;
          case 'CLOCK': {
            const phase = ((state.simTime * parameters.frequency) % 1 + 1) % 1;
            part.outputVoltage = parameters.offset + parameters.amplitude * (phase < .5 ? 1 : 0);
            break;
          }
          case 'SINE': {
            const phase = ((state.simTime * parameters.frequency) % 1 + 1) % 1;
            part.outputVoltage = parameters.offset + parameters.amplitude * Math.sin(2 * Math.PI * phase);
            break;
          }
          case 'AND': part.outputVoltage = firstHigh && secondHigh ? 5 : 0; break;
          case 'OR': part.outputVoltage = firstHigh || secondHigh ? 5 : 0; break;
          case 'NOT': part.outputVoltage = firstHigh ? 0 : 5; break;
          case 'XOR': part.outputVoltage = firstHigh !== secondHigh ? 5 : 0; break;
          case 'NAND': part.outputVoltage = firstHigh && secondHigh ? 0 : 5; break;
          case 'NOR': part.outputVoltage = firstHigh || secondHigh ? 0 : 5; break;
          case 'XNOR': part.outputVoltage = firstHigh === secondHigh ? 5 : 0; break;
          case 'DIVIDER':
            part.outputVoltage = readInput(0) * parameters.r2 / (parameters.r1 + parameters.r2);
            break;
          case 'RC':
            if (dt > 0) {
              const tau = parameters.resistance * parameters.capacitance;
              part.capVoltage += (readInput(0) - part.capVoltage) * (1 - Math.exp(-dt / tau));
            }
            part.outputVoltage = part.capVoltage;
            break;
          case 'LED':
            part.outputVoltage = 0;
            break;
        }
        part.signal = part.type === 'LED' ? false : part.outputVoltage > 2.5;
      }
      for (const wire of state.wires) {
        wire.voltage = Number(partById(wire.from)?.outputVoltage || 0);
      }
      for (const part of outputParts()) part.signal = inputVoltage(part, 0) > 2.5;
    }
    sampleProbes(dt);
    if (redraw) renderWaveforms();
  }

  function probeWires() {
    return state.wires.filter((wire) => wire.probe);
  }

  function addProbeToWire(wire) {
    if (!wire) return false;
    if (wire.probe) {
      state.selected = { kind: 'probe', wire };
      renderAll();
      return true;
    }
    if (probeWires().length >= 6) {
      toast('A maximum of 6 probes can be active', true);
      return false;
    }
    remember();
    const source = partById(wire.from);
    const target = partById(wire.to);
    wire.probe = true;
    wire.probeName = `${source ? source.name : 'Source'} → ${target ? target.name : 'Input'}`;
    wire.samples = [{ time: state.simTime, voltage: Number(wire.voltage || 0) }];
    state.waveformsOpen = true;
    state.selected = { kind: 'probe', wire };
    $('#waveform-panel').hidden = false;
    renderAll();
    toast('Probe added to wire');
    return true;
  }

  function removeProbeFromWire(wire) {
    if (!wire || !wire.probe) return;
    remember();
    wire.probe = false;
    wire.samples = [];
    if (state.selected && state.selected.wire === wire) state.selected = { kind: 'wire', wire };
    renderAll();
    toast('Probe removed');
  }

  function sampleProbes(dt) {
    if (dt <= 0) return;
    const wires = probeWires();
    if (!wires.length) return;
    state.sampleAccumulator += dt;
    const interval = Math.max(state.timeStep, Number($('#wave-window').value) / 1500);
    while (state.sampleAccumulator >= interval) {
      state.sampleAccumulator -= interval;
      for (const wire of wires) {
        wire.samples ||= [];
        wire.samples.push({ time: state.simTime - state.sampleAccumulator, voltage: Number(wire.voltage || 0) });
      }
    }
    const oldestTime = state.simTime - Math.max(10, Number($('#wave-window').value));
    for (const wire of wires) {
      wire.samples = (wire.samples || []).filter((sample) => sample.time >= oldestTime).slice(-20000);
    }
  }

  function renderWaveforms() {
    const probes = probeWires();
    const panel = $('#waveform-panel');
    panel.hidden = probes.length === 0 || !state.waveformsOpen;
    $('#show-waveforms').hidden = probes.length === 0 || state.waveformsOpen;
    $('#probe-count').textContent = `${probes.length} / 6`;
    $('#waveform-legend').innerHTML = probes.map((wire, index) => {
      const source = partById(wire.from);
      const target = partById(wire.to);
      const label = wire.probeName || `${source ? source.name : '?'} → ${target ? target.name : '?'}`;
      return `<span class="waveform-key"><i style="background:${PROBE_COLORS[index]}"></i>${escapeHtml(label)}</span>`;
    }).join('');
    const rect = waveformCanvas.getBoundingClientRect();
    if (!rect.width || !rect.height) return;
    const ratio = window.devicePixelRatio || 1;
    waveformCanvas.width = Math.max(1, Math.round(rect.width * ratio));
    waveformCanvas.height = Math.max(1, Math.round(rect.height * ratio));
    waveformCtx.setTransform(ratio, 0, 0, ratio, 0, 0);
    const width = rect.width;
    const height = rect.height;
    waveformCtx.clearRect(0, 0, width, height);
    waveformCtx.fillStyle = themeColor('wave-bg');
    waveformCtx.fillRect(0, 0, width, height);
    const left = 37;
    const right = width - 8;
    const top = 7;
    const bottom = height - 19;
    const windowSeconds = Number($('#wave-window').value);
    const minTime = Math.max(0, state.simTime - windowSeconds);
    const samples = probes.flatMap((wire) => wire.samples || []).filter((sample) => sample.time >= minTime);
    const minVoltage = Math.min(0, ...samples.map((sample) => sample.voltage));
    const maxVoltage = Math.max(5, ...samples.map((sample) => sample.voltage));
    const range = Math.max(5, maxVoltage - minVoltage);
    waveformCtx.font = '11px "DM Sans", sans-serif';
    waveformCtx.textAlign = 'right';
    waveformCtx.textBaseline = 'middle';
    for (let tick = 0; tick <= 4; tick++) {
      const y = top + (bottom - top) * tick / 4;
      waveformCtx.strokeStyle = themeColor('wave-grid');
      waveformCtx.lineWidth = 1;
      waveformCtx.beginPath(); waveformCtx.moveTo(left, y); waveformCtx.lineTo(right, y); waveformCtx.stroke();
      const value = maxVoltage - range * tick / 4;
      waveformCtx.fillStyle = themeColor('wave-label');
      waveformCtx.fillText(`${value.toPrecision(2)} V`, left - 6, y);
    }
    waveformCtx.textAlign = 'center';
    waveformCtx.textBaseline = 'top';
    for (let tick = 0; tick <= 4; tick++) {
      const x = left + (right - left) * tick / 4;
      waveformCtx.strokeStyle = themeColor('wave-grid');
      waveformCtx.beginPath(); waveformCtx.moveTo(x, top); waveformCtx.lineTo(x, bottom); waveformCtx.stroke();
      waveformCtx.fillStyle = themeColor('wave-label');
      waveformCtx.fillText(`${(minTime + windowSeconds * tick / 4).toFixed(windowSeconds < 1 ? 3 : 1)}s`, x, bottom + 5);
    }
    probes.forEach((wire, index) => {
      const points = (wire.samples || []).filter((sample) => sample.time >= minTime);
      if (!points.length) return;
      waveformCtx.beginPath();
      points.forEach((sample, pointIndex) => {
        const x = left + Math.max(0, Math.min(1, (sample.time - minTime) / windowSeconds)) * (right - left);
        const y = top + (maxVoltage - sample.voltage) / range * (bottom - top);
        if (!pointIndex) waveformCtx.moveTo(x, y); else waveformCtx.lineTo(x, y);
      });
      waveformCtx.strokeStyle = PROBE_COLORS[index];
      waveformCtx.lineWidth = 1.6;
      waveformCtx.stroke();
    });
  }

  function addPart(type, x, y, name) {
    if (state.parts.length >= 200) return null;
    const part = makePart(type, x, y, name);
    state.parts.push(part);
    return part;
  }

  function loadExample(kind) {
    remember();
    state.parts = [];
    state.wires = [];
    state.nextId = 1;
    state.simTime = 0;
    setRunning(false);
    const part = (type, name, x, y) => addPart(type, x, y, name);
    const wire = (from, to, pin) => state.wires.push({ from: from.id, to: to.id, pin });

    if (kind === 'voltage-divider') {
      state.name = 'VoltageDivider';
      const source = part('DC', 'V1', 60, 110);
      source.parameters.level = 10;
      const divider = part('DIVIDER', 'Div', 300, 120);
      const led = part('LED', 'Lamp', 570, 125);
      wire(source, divider, 0); wire(divider, led, 0);
      state.wires[1].probe = true;
      state.wires[1].probeName = 'Divider output';
      state.wires[1].samples = [];
    } else if (kind === 'clock-rc') {
      state.name = 'ClockRCFilter';
      const clock = part('CLOCK', 'CLK', 55, 120);
      clock.parameters.frequency = .5;
      const inverter = part('NOT', 'Invert', 300, 120);
      const filter = part('RC', 'Filter', 540, 120);
      const led = part('LED', 'Lamp', 800, 130);
      wire(clock, inverter, 0); wire(inverter, filter, 0); wire(filter, led, 0);
      state.wires.forEach((item, index) => {
        item.probe = true;
        item.probeName = ['Clock', 'Inverted clock', 'Filter output'][index];
        item.samples = [];
      });
    } else if (kind === 'sine-lowpass') {
      state.name = 'SineLowPass';
      const source = part('SINE', 'Sine', 60, 130);
      const filter = part('RC', 'LowPass', 330, 130);
      filter.parameters.resistance = 100000;
      filter.parameters.capacitance = 0.000005;
      const led = part('LED', 'Output', 600, 135);
      wire(source, filter, 0); wire(filter, led, 0);
      state.wires[0].probe = true;
      state.wires[0].probeName = 'Sine input';
      state.wires[1].probe = true;
      state.wires[1].probeName = 'Filtered output';
      state.wires.forEach((item) => { item.samples = []; });
    } else if (kind === 'full-adder') {
      state.name = 'Full Adder';
      const a = part('SWITCH', 'A', 40, 100);
      const b = part('SWITCH', 'B', 40, 210);
      const cin = part('SWITCH', 'Cin', 40, 340);
      const axb = part('XOR', 'A xor B', 250, 130);
      const sum = part('XOR', 'Sum', 500, 140);
      const ab = part('AND', 'A and B', 500, 270);
      const xc = part('AND', 'X and Cin', 500, 390);
      const cout = part('OR', 'Carry', 750, 330);
      const sumLed = part('LED', 'Sum LED', 750, 145);
      const carryLed = part('LED', 'Carry LED', 970, 350);
      wire(a, axb, 0); wire(b, axb, 1);
      wire(axb, sum, 0); wire(cin, sum, 1);
      wire(a, ab, 0); wire(b, ab, 1);
      wire(axb, xc, 0); wire(cin, xc, 1);
      wire(ab, cout, 0); wire(xc, cout, 1);
      wire(sum, sumLed, 0); wire(cout, carryLed, 0);
    } else if (kind === 'multiplexer') {
      state.name = '2-to-1 Multiplexer';
      const a = part('SWITCH', 'A', 50, 100);
      const b = part('SWITCH', 'B', 50, 250);
      const select = part('SWITCH', 'Select', 50, 420);
      const notS = part('NOT', 'Not Select', 270, 390);
      const andA = part('AND', 'A selected', 500, 145);
      const andB = part('AND', 'B selected', 500, 340);
      const or = part('OR', 'Output', 740, 240);
      const led = part('LED', 'Y', 960, 255);
      wire(select, notS, 0);
      wire(a, andA, 0); wire(notS, andA, 1);
      wire(b, andB, 0); wire(select, andB, 1);
      wire(andA, or, 0); wire(andB, or, 1);
      wire(or, led, 0);
    } else {
      state.name = 'Half Adder';
      const a = part('SWITCH', 'A', 50, 100);
      const b = part('SWITCH', 'B', 50, 260);
      const xor = part('XOR', 'Sum', 310, 120);
      const and = part('AND', 'Carry', 310, 280);
      const sumLed = part('LED', 'Sum LED', 580, 120);
      const carryLed = part('LED', 'Carry LED', 580, 280);
      wire(a, xor, 0); wire(b, xor, 1);
      wire(a, and, 0); wire(b, and, 1);
      wire(xor, sumLed, 0); wire(and, carryLed, 0);
    }
    state.selected = null;
    state.pan = { x: 35, y: 35 };
    simulate();
    renderAll();
    setTimeout(fitView, 0);
    toast(`${state.name} loaded`);
    $('#example-select').value = '';
  }

  function fitView() {
    if (!state.parts.length) {
      state.zoom = 1;
      state.pan = { x: 70, y: 50 };
      draw();
      return;
    }
    const width = canvas.clientWidth;
    const height = canvas.clientHeight;
    const minX = Math.min(...state.parts.map((part) => part.x)) - 35;
    const minY = Math.min(...state.parts.map((part) => part.y)) - 35;
    const maxX = Math.max(...state.parts.map((part) => part.x + partWidth(part))) + 35;
    const maxY = Math.max(...state.parts.map((part) => part.y + partHeight(part))) + 35;
    state.zoom = Math.max(.45, Math.min(1.25, Math.min(width / (maxX - minX), height / (maxY - minY))));
    state.pan = {
      x: (width - (maxX - minX) * state.zoom) / 2 - minX * state.zoom,
      y: (height - (maxY - minY) * state.zoom) / 2 - minY * state.zoom
    };
    draw();
  }

  function placePending(point) {
    if (!state.pendingType) return false;
    if (state.parts.length >= 200) {
      toast('A maximum of 200 components can be added', true);
      return false;
    }
    remember();
    const part = addPart(state.pendingType, point.x - SPRITE_LAYOUT[state.pendingType].size[0] / 2,
      point.y - SPRITE_LAYOUT[state.pendingType].size[1] / 2);
    playSound('place');
    state.selected = { kind: 'part', id: part.id };
    state.pendingType = null;
    simulate();
    renderAll();
    $('#canvas-status').textContent = `Placed ${TYPES[part.type].label}`;
    return true;
  }

  function handlePointerDown(event) {
    const screen = screenPoint(event);
    const point = worldPoint(screen);
    state.pointer = screen;
    state.pointerStart = { x: event.clientX, y: event.clientY };
    if (event.button === 1 || event.button === 2 || event.getModifierState('Space')) {
      state.panning = true;
      state.panMoved = false;
      canvas.setPointerCapture(event.pointerId);
      return;
    }
    const pin = hitPin(point);
    if (pin && pin.output && state.tool !== 'delete' && state.tool !== 'probe') {
      state.wireDraft = { from: pin.part.id };
      state.selected = { kind: 'part', id: pin.part.id };
      renderProperties();
      draw();
      canvas.setPointerCapture(event.pointerId);
      return;
    }
    if (pin && !pin.output && state.tool !== 'delete' && state.tool !== 'probe') {
      const wire = state.wires.find((candidate) => candidate.to === pin.part.id && candidate.pin === pin.pin);
      if (wire) {
        state.wireDraft = { from: wire.from, rewire: wire };
        state.selected = { kind: wire.probe ? 'probe' : 'wire', wire };
        renderProperties();
        draw();
        canvas.setPointerCapture(event.pointerId);
        return;
      }
    }
    if (state.tool === 'select' && !state.pendingType) {
      const part = hitPart(point);
      if (part) {
        state.selected = { kind: 'part', id: part.id };
        state.dragPart = part;
        state.dragOrigin = { x: part.x, y: part.y, point };
        renderProperties();
        draw();
      } else {
        state.panning = true;
        state.panMoved = false;
      }
    }
    canvas.setPointerCapture(event.pointerId);
  }

  function handlePointerMove(event) {
    const screen = screenPoint(event);
    state.pointer = screen;
    if (state.panning && state.pointerStart) {
      const dx = event.clientX - state.pointerStart.x;
      const dy = event.clientY - state.pointerStart.y;
      if (Math.abs(dx) + Math.abs(dy) > 1) state.panMoved = true;
      state.pan.x += dx;
      state.pan.y += dy;
      state.pointerStart = { x: event.clientX, y: event.clientY };
      draw();
      return;
    }
    if (state.dragPart && state.dragOrigin && state.pointerStart &&
        (Math.abs(event.clientX - state.pointerStart.x) + Math.abs(event.clientY - state.pointerStart.y) > 3)) {
      if (!state.dragPart.dragging) {
        remember();
        state.dragPart.dragging = true;
      }
      const point = worldPoint(screen);
      state.dragPart.x = Math.round((state.dragOrigin.x + point.x - state.dragOrigin.point.x) / 20) * 20;
      state.dragPart.y = Math.round((state.dragOrigin.y + point.y - state.dragOrigin.point.y) / 20) * 20;
      draw();
      return;
    }
    if (state.wireDraft) draw();
  }

  function handlePointerUp(event) {
    if (state.paletteDrag && state.paletteDrag.moved) return;
    const screen = screenPoint(event);
    const point = worldPoint(screen);
    const pin = hitPin(point);
    const part = hitPart(point);
    if (state.panning) {
      state.panning = false;
      if (!state.panMoved) {
        const wire = hitWire(point);
        state.selected = wire ? { kind: wire.probe ? 'probe' : 'wire', wire } : null;
        renderProperties();
        draw();
      }
      state.panMoved = false;
      state.pointerStart = null;
      return;
    }
    if (state.dragPart && state.dragPart.dragging) {
      delete state.dragPart.dragging;
      $('#canvas-status').textContent = `Moved ${state.dragPart.name}`;
      state.dragPart = null;
      state.dragOrigin = null;
      state.pointerStart = null;
      simulate();
      renderAll();
      return;
    }
    if (state.pendingType) {
      placePending(point);
    } else if (state.tool === 'delete') {
      if (part) {
        state.selected = { kind: 'part', id: part.id };
        deleteSelection();
      } else {
        const wire = hitWire(point);
        if (wire) {
          state.selected = { kind: 'wire', wire };
          deleteSelection();
        }
      }
    } else if (state.tool === 'probe') {
      const wire = hitWire(point);
      if (wire) addProbeToWire(wire);
      else if (part) {
        state.selected = { kind: 'part', id: part.id };
        renderAll();
      }
    } else if (state.tool === 'wire' || state.wireDraft) {
      if (pin && !pin.output && state.wireDraft) {
        connectDraft(pin);
      } else if (pin && pin.output) {
        state.wireDraft = { from: pin.part.id };
        $('#canvas-status').textContent = `Choose an input pin for ${pin.part.name}`;
        draw();
      } else if (!part) {
        if (state.wireDraft && state.wireDraft.rewire) {
          remember();
          state.wires = state.wires.filter((wire) => wire !== state.wireDraft.rewire);
          simulate();
          renderAll();
          toast('Wire removed');
        }
        state.wireDraft = null;
        draw();
      }
    } else if (part) {
      state.selected = { kind: 'part', id: part.id };
      if (part.type === 'SWITCH') toggleSwitch(part);
      else renderAll();
    } else {
      state.selected = null;
      state.wireDraft = null;
      const wire = hitWire(point);
      if (wire) state.selected = { kind: wire.probe ? 'probe' : 'wire', wire };
      renderProperties();
      draw();
    }
    state.dragPart = null;
    state.dragOrigin = null;
    state.pointerStart = null;
  }

  function renderTruthTable() {
    const inputs = inputParts();
    const outputs = outputParts();
    const table = $('#truth-table');
    if (inputs.length > 6) {
      table.innerHTML = '<div class="empty-message">Truth tables are limited to 6 switches (64 rows).</div>';
      $('#truth-count').textContent = 'Too many input combinations';
    } else if (outputs.length > 10) {
      table.innerHTML = '<div class="empty-message">Truth tables are limited to 10 LED outputs.</div>';
      $('#truth-count').textContent = 'Too many outputs';
    } else if (!inputs.length) {
      table.innerHTML = '<div class="empty-message">Add at least one switch to generate a truth table.</div>';
      $('#truth-count').textContent = 'No inputs';
    } else {
      const rows = 2 ** inputs.length;
      const headings = [...inputs, ...outputs].map((part, index) =>
        `<th class="${index >= inputs.length ? 'output-heading' : ''}">${escapeHtml(part.name)}</th>`
      ).join('');
      const rowMarkup = [];
      for (let row = 0; row < rows; row++) {
        const assignments = {};
        const values = inputs.map((part, index) => {
          const value = (row >> (inputs.length - index - 1)) & 1;
          assignments[part.id] = value === 1;
          return `<td class="${value ? 'bit-high' : ''}">${value}</td>`;
        }).join('');
        const outputValues = outputs.map((part) => {
          const value = signalFor(part.id, assignments, new Set(), new Map()) ? 1 : 0;
          return `<td class="${value ? 'bit-high' : ''}">${value}</td>`;
        }).join('');
        const current = inputs.every((part) => assignments[part.id] === part.value);
        rowMarkup.push(`<tr${current ? ' class="current-row"' : ''}>${values}${outputValues}</tr>`);
      }
      table.innerHTML = `<table class="truth-table"><thead><tr>${headings || '<th>Inputs</th>'}</tr></thead><tbody>${rowMarkup.join('')}</tbody></table>`;
      $('#truth-count').textContent = `${rows} combination${rows === 1 ? '' : 's'}${outputs.length ? '' : ' · no LED outputs'}`;
    }
    $('#truth-description').textContent = outputs.length
      ? `${inputs.length} input${inputs.length === 1 ? '' : 's'} · ${outputs.length} output${outputs.length === 1 ? '' : 's'}`
      : 'Add LED outputs to see the circuit results.';
  }

  function openTruthTable() {
    renderTruthTable();
    if (!$('#truth-dialog').open) $('#truth-dialog').showModal();
  }

  function exportTruthCsv() {
    const inputs = inputParts();
    const outputs = outputParts();
    if (!inputs.length || inputs.length > 6 || outputs.length > 10) {
      toast('Truth table export needs 1–6 switches and at most 10 LEDs', true);
      return;
    }
    const rows = [[...inputs.map((part) => part.name), ...outputs.map((part) => part.name)]];
    for (let row = 0; row < 2 ** inputs.length; row++) {
      const assignments = {};
      const values = inputs.map((part, index) => {
        const value = ((row >> (inputs.length - index - 1)) & 1) === 1;
        assignments[part.id] = value;
        return value ? 1 : 0;
      });
      rows.push([...values, ...outputs.map((part) => signalFor(part.id, assignments, new Set(), new Map()) ? 1 : 0)]);
    }
    const csv = rows.map((row) => row.map((cell) => `"${String(cell).replace(/"/g, '""')}"`).join(',')).join('\r\n');
    download(`${state.name.replace(/[^a-z0-9_-]+/gi, '_')}_truth_table.csv`, csv, 'text/csv');
  }

  function download(name, contents, type) {
    const blob = new Blob([contents], { type });
    const url = URL.createObjectURL(blob);
    const anchor = document.createElement('a');
    anchor.href = url;
    anchor.download = name;
    anchor.click();
    URL.revokeObjectURL(url);
  }

  function exportCircuit() {
    const safeName = (value) => (value.replace(/[^A-Za-z0-9_]/g, '_').slice(0, 16) || 'Part');
    const names = new Map();
    const used = new Set();
    for (const part of state.parts) {
      const base = safeName(part.name);
      let candidate = base;
      let suffix = 2;
      while (used.has(candidate.toLowerCase())) {
        candidate = `${base.slice(0, Math.max(1, 16 - String(suffix).length))}${suffix++}`;
      }
      used.add(candidate.toLowerCase());
      names.set(part.id, candidate);
    }
    const circuitName = safeName(state.name);
    const lines = ['LOGICFLOW 2', `NAME ${circuitName}`];
    for (const part of state.parts) {
      const parameters = part.parameters || {};
      let values = [];
      switch (part.type) {
        case 'SWITCH': values = [part.value ? 1 : 0]; break;
        case 'CLOCK':
        case 'SINE': values = [parameters.frequency, parameters.amplitude, parameters.offset]; break;
        case 'DC': values = [parameters.level]; break;
        case 'DIVIDER': values = [parameters.r1, parameters.r2]; break;
        case 'RC': values = [parameters.resistance, parameters.capacitance]; break;
      }
      lines.push(`PART ${part.type} ${names.get(part.id)} ${Math.round(part.x)} ${Math.round(part.y)}${values.length ? ` ${values.map((value) => Number(value).toPrecision(10).replace(/(?:\.0+|(?:(\.\d+?)0+))(?=e|$)/, '$1')).join(' ')}` : ''}`);
    }
    for (const wire of state.wires) {
      const row = `WIRE ${names.get(wire.from)} ${names.get(wire.to)} ${wire.pin}`;
      lines.push(row);
      if (wire.probe) lines.push(row.replace(/^WIRE/, 'PROBE'));
    }
    lines.push('END');
    download(`${circuitName}.lfc`, lines.join('\n'), 'text/plain');
    state.dirty = false;
    toast('Circuit saved as .lfc');
  }

  function exportWaveforms() {
    const probes = probeWires();
    if (!probes.length) {
      toast('Add a probe before exporting waveform data', true);
      return;
    }
    const rows = [['probe', 'time_s', 'voltage_V']];
    for (const [index, wire] of probes.entries()) {
      const source = partById(wire.from);
      const target = partById(wire.to);
      const label = wire.probeName || `${source ? source.name : '?'} -> ${target ? target.name : '?'}`;
      for (const sample of wire.samples || []) rows.push([label, sample.time.toFixed(6), sample.voltage.toFixed(6)]);
    }
    const csv = rows.map((row) => row.map((cell) => `"${String(cell).replace(/"/g, '""')}"`).join(',')).join('\r\n');
    download(`${state.name.replace(/[^a-z0-9_-]+/gi, '_')}_waveforms.csv`, csv, 'text/csv');
    toast('Waveforms exported as CSV');
  }

  function importCircuit(text, filename) {
    let imported;
    try {
      if (/\.lfc$/i.test(filename) || text.trimStart().startsWith('LOGICFLOW')) {
        imported = parseLfc(text);
      } else {
        imported = JSON.parse(text);
      }
    } catch (error) {
      toast(`Could not open circuit: ${error.message}`, true);
      return;
    }
    if (!imported || !Array.isArray(imported.parts) || !Array.isArray(imported.wires)) {
      toast('This file is not a supported LogicFlow circuit', true);
      return;
    }
    const ids = new Set();
    const partsById = new Map();
    const validParts = imported.parts.length <= 200 && imported.parts.every((part) => {
      if (!part || !TYPES[part.type] || typeof part.id !== 'string' || !part.id ||
          typeof part.name !== 'string' || !Number.isFinite(Number(part.x)) || !Number.isFinite(Number(part.y)) ||
          ids.has(part.id)) return false;
      ids.add(part.id);
      partsById.set(part.id, part);
      return true;
    }) && imported.wires.every((wire) => wire && typeof wire === 'object') &&
      imported.wires.filter((wire) => wire.probe).length <= 6 &&
      (imported.name === undefined || typeof imported.name === 'string');
    const validParameters = validParts && imported.parts.every((part) => {
      const parameters = { ...defaultParameters(part.type), ...(part.parameters || {}) };
      return Object.entries(parameters).every(([key, value]) => Number.isFinite(Number(value)) && validParameter(part.type, key, Number(value)));
    });
    const occupiedInputs = new Set();
    const validWires = validParameters && imported.wires.length <= 400 && imported.parts.length <= 200 && imported.wires.every((wire) => {
      const source = wire && partsById.get(wire.from);
      const target = wire && partsById.get(wire.to);
      const inputKey = wire && `${wire.to}:${wire.pin}`;
      if (!source || !target || !TYPES[source.type].output || !Number.isInteger(wire.pin) ||
          wire.pin < 0 || wire.pin >= TYPES[target.type].inputs || occupiedInputs.has(inputKey)) return false;
      occupiedInputs.add(inputKey);
      return true;
    });
    if (!validParts || !validWires) {
      toast('Circuit contains unsupported parts or connections', true);
      return;
    }
    if (containsCycle(imported.wires)) {
      toast('This circuit contains a feedback loop, which is not supported', true);
      return;
    }
    remember();
    state.name = imported.name || 'Imported circuit';
    state.parts = imported.parts.map((part, index) => ({
      id: String(part.id || `p${index + 1}`),
      type: part.type,
      name: part.name,
      x: Number(part.x) || 0,
      y: Number(part.y) || 0,
      value: !!part.value,
      signal: false,
      outputVoltage: 0,
      capVoltage: Math.max(0, Number(part.capVoltage) || 0),
      parameters: normalizedParameters(part.type, part.parameters)
    }));
    state.wires = imported.wires.map((wire) => ({
      from: String(wire.from), to: String(wire.to), pin: wire.pin,
      probe: !!wire.probe, probeName: wire.probeName || '', samples: []
    }));
    state.nextId = state.parts.reduce((max, part) => {
      const match = part.id.match(/^p(\d+)$/);
      return match ? Math.max(max, Number(match[1]) + 1) : max;
    }, state.parts.length + 1);
    state.selected = null;
    state.simTime = 0;
    state.simAccumulator = 0;
    state.dirty = false;
    setRunning(false);
    simulate();
    renderAll();
    fitView();
    toast(`${state.name} opened`);
  }

  function parseLfc(text) {
    const names = new Map();
    const parts = [];
    const wireRows = [];
    const probeRows = [];
    let name = 'Imported circuit';
    let sawHeader = false;
    let legacyOutputs = [];
    let inWires = false;
    for (const line of text.split(/\r?\n/)) {
      const trimmed = line.trim();
      if (!trimmed || trimmed.startsWith('#')) continue;
      const words = line.trim().split(/\s+/);
      if (words[0] === 'LOGICFLOW') { sawHeader = true; continue; }
      if (!sawHeader) throw new Error('missing LOGICFLOW file header');
      if (words[0] === 'END') break;
      if (words[0] === 'NAME') name = words.slice(1).join(' ') || name;
      if (words[0] === 'PART') {
        inWires = false;
        if (words[1] === 'INPUT') words[1] = 'SWITCH';
        if (!TYPES[words[1]] || (words[1] !== 'SWITCH' && words[1] !== 'AND' && words[1] !== 'OR' &&
          words[1] !== 'NOT' && words[1] !== 'XOR' && words[1] !== 'NAND' && words[1] !== 'NOR' &&
          words[1] !== 'XNOR' && words[1] !== 'LED' && words[1] !== 'CLOCK' && words[1] !== 'DC' &&
          words[1] !== 'SINE' && words[1] !== 'DIVIDER' && words[1] !== 'RC')) {
          throw new Error(`unsupported component type ${words[1]}`);
        }
        const type = words[1];
        const partName = words[2];
        const hasPosition = Number.isFinite(Number(words[3])) && Number.isFinite(Number(words[4]));
        const x = hasPosition ? Number(words[3]) : 0;
        const y = hasPosition ? Number(words[4]) : parts.length * 100;
        const parameterStart = hasPosition ? 5 : 3;
        if (!/^[A-Za-z0-9_]{1,16}$/.test(partName) || names.has(partName)) {
          throw new Error(`invalid or duplicate part name ${partName}`);
        }
        const part = {
          id: `p${parts.length + 1}`, type, name: partName,
          x: Number.isFinite(x) ? x : 0, y: Number.isFinite(y) ? y : parts.length * 100,
          value: false, signal: false, capVoltage: 0, outputVoltage: 0, parameters: defaultParameters(type)
        };
        let parameterValues = words.slice(parameterStart).map(Number);
        const parameterCounts = { SWITCH: [0, 1], CLOCK: [0, 3], DC: [0, 1], SINE: [0, 3], DIVIDER: [0, 2], RC: [0, 2] };
        const acceptedCounts = parameterCounts[type] || [0];
        if (!acceptedCounts.includes(parameterValues.length)) throw new Error(`${type} has an invalid number of parameters`);
        if (parameterValues.some((value) => !Number.isFinite(value))) throw new Error(`${partName} has a non-numeric parameter`);
        if (type === 'SWITCH' && parameterValues.length) part.value = parameterValues[0] === 1;
        if ((type === 'CLOCK' || type === 'SINE') && parameterValues.length) {
          if (parameterValues.length !== 3) throw new Error(`${type} needs frequency, amplitude, and offset`);
          [part.parameters.frequency, part.parameters.amplitude, part.parameters.offset] = parameterValues;
        } else if (type === 'DC' && parameterValues.length) {
          part.parameters.level = parameterValues[0];
        } else if (type === 'DIVIDER' && parameterValues.length) {
          if (parameterValues.length !== 2) throw new Error('DIVIDER needs R1 and R2 values');
          [part.parameters.r1, part.parameters.r2] = parameterValues;
        } else if (type === 'RC' && parameterValues.length) {
          if (parameterValues.length !== 2) throw new Error('RC needs resistance and capacitance values');
          [part.parameters.resistance, part.parameters.capacitance] = parameterValues;
        }
        for (const [key, value] of Object.entries(part.parameters)) {
          if (!Number.isFinite(value) || !validParameter(type, key, value)) {
            throw new Error(`${partName} has an invalid ${key} value`);
          }
        }
        if (type === 'SWITCH' && parameterValues.length && ![0, 1].includes(parameterValues[0])) {
          throw new Error(`${partName} switch state must be 0 or 1`);
        }
        names.set(part.name, part.id);
        parts.push(part);
      } else if (words[0] === 'OUTPUT') {
        legacyOutputs.push(words[1]);
      } else if (words[0] === 'WIRE') {
        inWires = true;
        wireRows.push(words.slice(1));
      } else if (words[0] === 'PROBE') {
        inWires = true;
        probeRows.push(words.slice(1));
      } else if (inWires && /^[A-Za-z0-9_]+$/.test(words[0])) {
        wireRows.push(words);
      } else if (words[0] !== 'NAME') {
        throw new Error(`unrecognized row "${words[0]}"`);
      }
    }
    for (const outputName of legacyOutputs) {
      if (!outputName) throw new Error('OUTPUT needs a name');
      const led = {
        id: `p${parts.length + 1}`, type: 'LED', name: `LED${parts.length + 1}`,
        x: 0, y: parts.length * 90, value: false, signal: false, capVoltage: 0, outputVoltage: 0, parameters: {}
      };
      names.set(led.name, led.id);
      parts.push(led);
      wireRows.push([outputName, led.name, '0']);
    }
    const wires = wireRows.map(([from, to, pin]) => ({ from: names.get(from), to: names.get(to), pin: Number(pin) }));
    const probes = probeRows.map(([from, to, pin]) => ({ from: names.get(from), to: names.get(to), pin: Number(pin) }));
    if (wires.some((wire) => !wire.from || !wire.to || !Number.isInteger(wire.pin)) ||
        probes.some((wire) => !wire.from || !wire.to || !Number.isInteger(wire.pin))) {
      throw new Error('one or more wire references are invalid');
    }
    for (const wire of [...wires, ...probes]) {
      const source = parts.find((part) => part.id === wire.from);
      const target = parts.find((part) => part.id === wire.to);
      if (!source || !target || !TYPES[source.type].output || wire.pin < 0 || wire.pin >= TYPES[target.type].inputs) {
        throw new Error('wire endpoints or pin numbers are invalid');
      }
    }
    for (const probe of probes) {
      const match = wires.find((wire) => wire.from === probe.from && wire.to === probe.to && wire.pin === probe.pin);
      if (!match) throw new Error('probe must refer to an existing wire');
      match.probe = true;
    }
    return { name, parts, wires };
  }

  function resetSimulation() {
    setRunning(false);
    state.simTime = 0;
    state.simAccumulator = 0;
    for (const part of state.parts) if (part.type === 'RC') part.capVoltage = 0;
    state.sampleAccumulator = 0;
    simulate();
    for (const wire of probeWires()) wire.samples = [{ time: 0, voltage: Number(wire.voltage || 0) }];
    renderAll();
    $('#sim-time').textContent = '0.000 s';
    toast('Simulation reset');
  }

  function frame(now) {
    if (state.running) {
      const realSeconds = Math.min(Math.max(0, (now - state.lastTick) / 1000), .25);
      state.lastTick = now;
      state.simAccumulator += realSeconds * state.speed;
      let steps = 0;
      while (state.simAccumulator >= state.timeStep && steps < 20000) {
        state.simTime += state.timeStep;
        state.simAccumulator -= state.timeStep;
        simulate(state.timeStep, false);
        steps++;
      }
      if (steps) {
        $('#sim-time').textContent = `${state.simTime.toFixed(3)} s`;
        renderProperties();
        draw();
        renderWaveforms();
        if ($('#truth-dialog').open) renderTruthTable();
      }
    }
    requestAnimationFrame(frame);
  }

  function confirmReplace() {
    if (!state.dirty) return true;
    return window.confirm('This circuit has unsaved changes. Discard them?');
  }

  function newCircuit() {
    if (!confirmReplace()) return;
    remember();
    state.parts = [];
    state.wires = [];
    state.name = 'Untitled circuit';
    state.nextId = 1;
    state.selected = null;
    state.simTime = 0;
    state.simAccumulator = 0;
    state.dirty = false;
    setRunning(false);
    simulate();
    renderAll();
    fitView();
    $('#canvas-status').textContent = 'Empty circuit — choose a component to get started';
  }

  $('#circuit-name').addEventListener('change', (event) => {
    const name = event.target.value.trim();
    if (name) {
      remember();
      state.name = name.slice(0, 48);
      event.target.value = state.name;
    } else {
      event.target.value = state.name;
      toast('Circuit name cannot be empty', true);
    }
  });
  $('#select-tool').addEventListener('click', () => setTool('select'));
  $('#wire-tool').addEventListener('click', () => setTool(state.tool === 'wire' ? 'select' : 'wire'));
  $('#probe-tool').addEventListener('click', () => setTool(state.tool === 'probe' ? 'select' : 'probe'));
  $('#delete-tool').addEventListener('click', () => setTool(state.tool === 'delete' ? 'select' : 'delete'));
  $('#fit-button').addEventListener('click', fitView);
  $('#zoom-in').addEventListener('click', () => { state.zoom = Math.min(2.2, state.zoom * 1.15); draw(); });
  $('#zoom-out').addEventListener('click', () => { state.zoom = Math.max(.35, state.zoom / 1.15); draw(); });
  $('#run-button').addEventListener('click', () => {
    setRunning(!state.running);
  });
  $('#step-button').addEventListener('click', () => {
    state.simTime += state.timeStep;
    simulate(state.timeStep);
    $('#sim-time').textContent = `${state.simTime.toFixed(3)} s`;
    draw();
  });
  $('#reset-button').addEventListener('click', resetSimulation);
  $('#example-select').addEventListener('change', (event) => {
    if (event.target.value && confirmReplace()) loadExample(event.target.value);
    else event.target.value = '';
  });
  $('#clear-button').addEventListener('click', newCircuit);
  $('#new-button').addEventListener('click', newCircuit);
  $('#truth-button').addEventListener('click', openTruthTable);
  $('#close-truth').addEventListener('click', () => $('#truth-dialog').close());
  $('#truth-dialog').addEventListener('click', (event) => {
    if (event.target === $('#truth-dialog')) $('#truth-dialog').close();
  });
  $('#export-csv').addEventListener('click', exportTruthCsv);
  $('#save-button').addEventListener('click', exportCircuit);
  $('#export-waveforms').addEventListener('click', exportWaveforms);
  $('#show-waveforms').addEventListener('click', () => { state.waveformsOpen = true; renderWaveforms(); });
  $('#close-waveforms').addEventListener('click', () => { state.waveformsOpen = false; renderWaveforms(); });
  $('#clear-waveforms').addEventListener('click', () => {
    for (const wire of probeWires()) {
      wire.samples = [{ time: state.simTime, voltage: Number(wire.voltage || 0) }];
    }
    renderWaveforms();
    renderProperties();
  });
  $('#wave-window').addEventListener('change', () => {
    const oldestTime = state.simTime - Number($('#wave-window').value);
    for (const wire of probeWires()) wire.samples = (wire.samples || []).filter((sample) => sample.time >= oldestTime);
    renderWaveforms();
  });
  $('#help-button').addEventListener('click', () => $('#help-dialog').showModal());
  $('#close-help').addEventListener('click', () => $('#help-dialog').close());
  $('#help-dialog').addEventListener('click', (event) => {
    if (event.target === $('#help-dialog')) $('#help-dialog').close();
  });
  $('#speed-slider').addEventListener('input', (event) => {
    state.speed = .001 * Math.pow(100000, Number(event.target.value) / 100);
    $('#speed-value').textContent = `×${state.speed < .01 ? state.speed.toPrecision(2) : state.speed.toFixed(2)}`;
  });
  $('#sound-button').addEventListener('click', () => {
    state.soundOn = !state.soundOn;
    $('#sound-button').textContent = state.soundOn ? '♪ Sound' : '♪ Muted';
    $('#sound-button').setAttribute('aria-pressed', String(state.soundOn));
    if (state.soundOn) playSound('click');
  });
  const themeButton = $('#theme-button');
  const updateThemeButton = () => {
    const light = isLightTheme();
    themeButton.innerHTML = light ? '☾ <span>Dark</span>' : '☼ <span>Light</span>';
    themeButton.setAttribute('aria-label', `Switch to ${light ? 'dark' : 'light'} theme`);
    themeButton.title = `Switch to ${light ? 'dark' : 'light'} theme`;
    document.querySelector('meta[name="theme-color"]').content = light ? '#ffffff' : '#11141b';
  };
  updateThemeButton();
  themeButton.addEventListener('click', () => {
    document.documentElement.dataset.theme = isLightTheme() ? 'dark' : 'light';
    updateThemeButton();
    draw();
    renderWaveforms();
    try {
      localStorage.setItem('logicflow-theme', document.documentElement.dataset.theme);
    } catch {
      toast('Theme changed, but this browser blocked saving the preference', true);
    }
  });
  $('#open-button').addEventListener('click', () => {
    if (confirmReplace()) $('#file-input').click();
  });
  $('#file-input').addEventListener('change', async (event) => {
    const file = event.target.files[0];
    if (!file) return;
    importCircuit(await file.text(), file.name);
    event.target.value = '';
  });
  $('#close-inspector').addEventListener('click', () => {
    state.selected = null;
    $('.right-panel').classList.remove('open');
    renderProperties();
    draw();
  });
  $('#inspector-button').addEventListener('click', () => {
    $('.right-panel').classList.toggle('open');
  });
  $('#undo-button').addEventListener('click', undo);
  $('#redo-button').addEventListener('click', redo);
  canvas.addEventListener('contextmenu', (event) => event.preventDefault());
  canvas.addEventListener('pointerdown', handlePointerDown);
  canvas.addEventListener('pointermove', handlePointerMove);
  canvas.addEventListener('pointerup', handlePointerUp);
  canvas.addEventListener('pointercancel', () => {
    state.panning = false; state.dragPart = null; state.dragOrigin = null; state.pointerStart = null;
  });
  document.addEventListener('pointermove', (event) => {
    const drag = state.paletteDrag;
    if (drag && Math.hypot(event.clientX - drag.x, event.clientY - drag.y) > 5) drag.moved = true;
  });
  document.addEventListener('pointerup', (event) => {
    const drag = state.paletteDrag;
    state.paletteDrag = null;
    if (!drag || !drag.moved) return;
    state.suppressPaletteClick = true;
    setTimeout(() => { state.suppressPaletteClick = false; }, 0);
    const rect = canvas.getBoundingClientRect();
    if (event.clientX >= rect.left && event.clientX <= rect.right &&
        event.clientY >= rect.top && event.clientY <= rect.bottom) {
      setTool('select');
      state.pendingType = drag.type;
      placePending(worldPoint({ x: event.clientX - rect.left, y: event.clientY - rect.top }));
    }
  });
  canvas.addEventListener('wheel', (event) => {
    event.preventDefault();
    const point = screenPoint(event);
    const before = worldPoint(point);
    state.zoom = Math.max(.35, Math.min(2.2, state.zoom * (event.deltaY < 0 ? 1.1 : .9)));
    state.pan.x = point.x - before.x * state.zoom;
    state.pan.y = point.y - before.y * state.zoom;
    draw();
  }, { passive: false });
  window.addEventListener('keydown', (event) => {
    const typing = ['INPUT', 'TEXTAREA', 'SELECT'].includes(document.activeElement.tagName);
    if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'z') {
      event.preventDefault();
      if (event.shiftKey) redo(); else undo();
    } else if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'y') {
      event.preventDefault(); redo();
    } else if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 't') {
      event.preventDefault(); openTruthTable();
    } else if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'n') {
      event.preventDefault(); newCircuit();
    } else if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'o') {
      event.preventDefault(); if (confirmReplace()) $('#file-input').click();
    } else if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 's') {
      event.preventDefault(); exportCircuit();
    } else if (!typing && (event.key === 'Delete' || event.key === 'Backspace')) {
      deleteSelection();
    } else if (!typing && event.key === '.') {
      state.simTime += state.timeStep; simulate(state.timeStep);
      $('#sim-time').textContent = `${state.simTime.toFixed(3)} s`; draw();
    } else if (!typing && event.key.toLowerCase() === 'r') resetSimulation();
    else if (!typing && event.key.toLowerCase() === 'f') fitView();
    else if (!typing && event.key.toLowerCase() === 'p') {
      if (state.selected && state.selected.kind === 'wire' && !state.selected.wire.probe) addProbeToWire(state.selected.wire);
      else setTool('probe');
    }
    else if (!typing && (event.key === '+' || event.key === '=')) {
      state.zoom = Math.min(2.2, state.zoom * 1.15); draw();
    } else if (!typing && event.key === '-') {
      state.zoom = Math.max(.35, state.zoom / 1.15); draw();
    } else if (!typing && event.key.toLowerCase() === 'w') setTool('wire');
    else if (!typing && event.key.toLowerCase() === 'v') setTool('select');
    else if (!typing && event.key === 'Escape') {
      state.wireDraft = null; state.pendingType = null; setTool('select'); draw();
    } else if (!typing && event.code === 'Space') {
      event.preventDefault(); $('#run-button').click();
    }
  });
  window.addEventListener('resize', resizeCanvas);
  window.addEventListener('beforeunload', (event) => {
    if (state.dirty) { event.preventDefault(); event.returnValue = ''; }
  });
  new ResizeObserver(resizeCanvas).observe(canvas);

  state.parts = [];
  renderPalette();
  loadExample('half-adder');
  state.dirty = false;
  state.speed = .001 * Math.pow(100000, Number($('#speed-slider').value) / 100);
  $('#speed-value').textContent = `×${state.speed.toFixed(2)}`;
  resizeCanvas();
  document.fonts.ready.then(draw);
  refreshUndoButtons();
  requestAnimationFrame(frame);
})();
