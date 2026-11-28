(() => {
  'use strict';

  const $ = (selector) => document.querySelector(selector);
  const canvas = $('#circuit-canvas');
  const ctx = canvas.getContext('2d');
  const TYPES = {
    SWITCH: { label: 'Switch', glyph: 'I/O', group: 'INPUTS', inputs: 0, output: true, description: 'Manual 0 / 1 input' },
    AND: { label: 'AND gate', glyph: '&', group: 'GATES', inputs: 2, output: true, description: 'HIGH when both inputs are HIGH' },
    OR: { label: 'OR gate', glyph: '≥1', group: 'GATES', inputs: 2, output: true, description: 'HIGH when either input is HIGH' },
    NOT: { label: 'NOT gate', glyph: '1', group: 'GATES', inputs: 1, output: true, description: 'Inverts its input' },
    XOR: { label: 'XOR gate', glyph: '=1', group: 'GATES', inputs: 2, output: true, description: 'HIGH when inputs are different' },
    NAND: { label: 'NAND gate', glyph: '&̅', group: 'GATES', inputs: 2, output: true, description: 'Inverted AND output' },
    NOR: { label: 'NOR gate', glyph: '≥1̅', group: 'GATES', inputs: 2, output: true, description: 'Inverted OR output' },
    XNOR: { label: 'XNOR gate', glyph: '=1̅', group: 'GATES', inputs: 2, output: true, description: 'HIGH when inputs are equal' },
    LED: { label: 'LED', glyph: '●', group: 'OUTPUTS', inputs: 1, output: false, description: 'Lights when its input is HIGH' }
  };
  const GROUPS = ['INPUTS', 'GATES', 'OUTPUTS'];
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
    nextId: 1,
    undo: [],
    redo: [],
    pointer: null,
    pointerStart: null,
    dragPart: null,
    dragOrigin: null,
    panning: false,
    toastTimer: 0
  };

  const escapeHtml = (text) => String(text).replace(/[&<>"']/g, (char) => ({
    '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
  })[char]);
  const partById = (id) => state.parts.find((part) => part.id === id);
  const inputParts = () => state.parts.filter((part) => part.type === 'SWITCH');
  const outputParts = () => state.parts.filter((part) => part.type === 'LED');
  const partHeight = (part) => Math.max(64, TYPES[part.type].inputs * 20 + 42);
  const inputY = (part, pin) => part.y + partHeight(part) / 2 + (pin - (TYPES[part.type].inputs - 1) / 2) * 22;
  const pinPosition = (part, pin) => ({
    x: TYPES[part.type].output ? part.x + 126 : part.x,
    y: TYPES[part.type].output ? part.y + partHeight(part) / 2 : inputY(part, pin)
  });
  const makePart = (type, x, y, name) => {
    const prefix = type === 'SWITCH' ? 'Switch' : type === 'LED' ? 'LED' : type;
    const baseName = name || prefix;
    let uniqueName = baseName;
    let suffix = 2;
    while (state.parts.some((part) => part.name.toLowerCase() === uniqueName.toLowerCase())) {
      uniqueName = `${baseName}${suffix++}`;
    }
    return {
      id: `p${state.nextId++}`, type, name: uniqueName,
      x: Math.round(x / 20) * 20, y: Math.round(y / 20) * 20,
      value: false, signal: false
    };
  };
  const snapshot = () => JSON.stringify({
    name: state.name, parts: state.parts, wires: state.wires, nextId: state.nextId
  });

  function remember() {
    state.undo.push(snapshot());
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

  function renderPalette() {
    const palette = $('#palette');
    palette.innerHTML = GROUPS.map((group) => {
      const entries = Object.entries(TYPES).filter(([, info]) => info.group === group);
      return `<div class="group-title">${group}</div>${entries.map(([type, info]) =>
        `<button class="component-button${state.pendingType === type ? ' active' : ''}" data-type="${type}" title="${info.description}">
          <span class="part-glyph">${info.glyph}</span><span class="component-copy"><strong>${info.label}</strong><small>${info.description}</small></span>
        </button>`
      ).join('')}`;
    }).join('');
    palette.querySelectorAll('.component-button').forEach((button) => {
      button.addEventListener('click', () => {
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
    if (!part) {
      host.innerHTML = `<div class="empty-selection"><strong>Nothing selected</strong><span>Select a component on the canvas to see its settings and signal state.</span></div>`;
      return;
    }
    const info = TYPES[part.type];
    const signalText = part.signal ? 'HIGH · 1' : 'LOW · 0';
    host.innerHTML = `<div class="property-type"><span class="part-glyph">${info.glyph}</span><span><strong>${info.label}</strong><small>${part.id.toUpperCase()}</small></span></div>
      <label class="field-label" for="part-name">Name</label>
      <input class="property-input" id="part-name" maxlength="32" value="${escapeHtml(part.name)}">
      ${part.type === 'SWITCH' ? `<div class="property-actions"><span class="field-label">Input state</span><button class="button button-quiet" id="toggle-switch">${part.value ? '●  HIGH' : '○  LOW'}</button></div>` : ''}
      ${info.output ? `<div class="field-label">Output signal</div><div class="output-state${part.signal ? ' high' : ''}"><i></i>${signalText}</div>` : ''}
      ${part.type === 'LED' ? `<div class="field-label">LED state</div><div class="output-state${part.signal ? ' high' : ''}"><i></i>${part.signal ? 'ON · input is HIGH' : 'OFF · input is LOW'}</div>` : ''}
      <div class="property-actions"><span class="field-label">Position ${Math.round(part.x)}, ${Math.round(part.y)}</span><button class="button" id="delete-selected">Delete</button></div>`;
    const nameInput = $('#part-name');
    nameInput.addEventListener('change', () => {
      const name = nameInput.value.trim();
      if (!name) {
        nameInput.value = part.name;
        toast('Name cannot be empty', true);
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
    const toggle = $('#toggle-switch');
    if (toggle) toggle.addEventListener('click', () => toggleSwitch(part));
    $('#delete-selected').addEventListener('click', deleteSelection);
  }

  function renderOverview() {
    $('#part-count').textContent = String(state.parts.length);
    $('#overview-parts').textContent = String(state.parts.length);
    $('#overview-wires').textContent = String(state.wires.length);
    $('#overview-inputs').textContent = String(inputParts().length);
    $('#overview-outputs').textContent = String(outputParts().length);
    $('#canvas-empty').hidden = state.parts.length > 0;
    $('#circuit-name').value = state.name;
  }

  function renderAll() {
    renderPalette();
    renderProperties();
    renderOverview();
    draw();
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
    state.pendingType = null;
    state.wireDraft = null;
    $('#select-tool').classList.toggle('active', tool === 'select');
    $('#wire-tool').classList.toggle('active', tool === 'wire');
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
    ctx.fillStyle = '#11141b';
    ctx.fillRect(0, 0, width, height);
    const gridSize = 20 * state.zoom;
    const offsetX = ((state.pan.x % gridSize) + gridSize) % gridSize;
    const offsetY = ((state.pan.y % gridSize) + gridSize) % gridSize;
    ctx.fillStyle = '#313744';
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
    const end = pinPosition(to, wire.pin);
    const midX = Math.round((start.x + end.x) / 2 / 10) * 10;
    return [start, { x: midX, y: start.y }, { x: midX, y: end.y }, end];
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
    const source = partById(wire.from);
    const selected = state.selected && state.selected.kind === 'wire' && state.selected.wire === wire;
    drawPolyline(wirePoints(wire), selected ? '#ffce70' : source && source.signal ? '#73e5b1' : '#697486',
      selected ? 2.7 : source && source.signal ? 2.4 : 1.8, selected ? 7 : source && source.signal ? 8 : 0);
    const points = wirePoints(wire);
    if (points) {
      ctx.beginPath();
      ctx.arc(points[0].x, points[0].y, 2.7, 0, Math.PI * 2);
      ctx.fillStyle = source && source.signal ? '#9cf5c9' : '#929aaa';
      ctx.fill();
    }
  }

  function drawDraftWire() {
    const source = partById(state.wireDraft.from);
    if (!source || !state.pointer) return;
    const start = pinPosition(source, TYPES[source.type].inputs);
    const cursor = worldPoint(state.pointer);
    const midX = (start.x + cursor.x) / 2;
    drawPolyline([start, { x: midX, y: start.y }, { x: midX, y: cursor.y }, cursor], '#ffce70', 2, 5);
  }

  function drawPart(part) {
    const info = TYPES[part.type];
    const h = partHeight(part);
    const isSelected = state.selected && state.selected.kind === 'part' && state.selected.id === part.id;
    ctx.save();
    ctx.shadowColor = part.signal && info.output ? '#73e5b1' : 'transparent';
    ctx.shadowBlur = part.signal && info.output ? 12 : 0;
    roundedRect(part.x, part.y, 126, h, 8);
    ctx.fillStyle = part.type === 'SWITCH' ? '#1b2929' : part.type === 'LED' && part.signal ? '#1d352b' : '#1b202a';
    ctx.fill();
    ctx.shadowBlur = 0;
    ctx.strokeStyle = isSelected ? '#ffce70' : part.signal && info.output ? '#64bd94' : '#3a4250';
    ctx.lineWidth = isSelected ? 1.7 : 1;
    roundedRect(part.x, part.y, 126, h, 8);
    ctx.stroke();
    ctx.fillStyle = '#202733';
    ctx.beginPath();
    ctx.arc(part.x + 21, part.y + h / 2, 11, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = part.signal && info.output ? '#82edb6' : part.type === 'NOT' ? '#ffce70' : '#bdc7d6';
    ctx.font = '500 10px "DM Mono", monospace';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(info.glyph, part.x + 21, part.y + h / 2);
    ctx.textAlign = 'left';
    ctx.fillStyle = '#e0e5ec';
    ctx.font = '600 11px "DM Sans", sans-serif';
    ctx.fillText(part.name.slice(0, 13), part.x + 39, part.y + h / 2 - 5);
    ctx.fillStyle = '#818c9d';
    ctx.font = '9px "DM Mono", monospace';
    ctx.fillText(part.type === 'SWITCH' ? (part.value ? '1 · HIGH' : '0 · LOW') :
      part.type === 'LED' ? (part.signal ? 'ON' : 'OFF') : part.type, part.x + 39, part.y + h / 2 + 10);
    ctx.restore();

    for (let pin = 0; pin < info.inputs; pin++) drawPin(part, pin, false);
    if (info.output) drawPin(part, info.inputs, true);
  }

  function drawPin(part, pin, output) {
    const position = pinPosition(part, pin);
    const connected = output ? state.wires.some((wire) => wire.from === part.id) :
      state.wires.some((wire) => wire.to === part.id && wire.pin === pin);
    const hot = output ? part.signal : !!state.wireDraft;
    ctx.beginPath();
    ctx.arc(position.x, position.y, state.wireDraft && !output ? 5 : 3.5, 0, Math.PI * 2);
    ctx.fillStyle = hot ? '#73e5b1' : connected ? '#b7c0ce' : '#687385';
    ctx.strokeStyle = '#11141b';
    ctx.lineWidth = 1.4;
    ctx.fill();
    ctx.stroke();
  }

  function roundedRect(x, y, width, height, radius) {
    ctx.beginPath();
    ctx.roundRect(x, y, width, height, radius);
  }

  function hitPart(point) {
    for (let index = state.parts.length - 1; index >= 0; index--) {
      const part = state.parts[index];
      if (point.x >= part.x && point.x <= part.x + 126 && point.y >= part.y && point.y <= part.y + partHeight(part)) return part;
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
    simulate();
    renderAll();
    $('#canvas-status').textContent = `${part.name} is ${part.value ? 'HIGH (1)' : 'LOW (0)'}`;
  }

  function addWire(from, to, pin) {
    if (!from || !to || !TYPES[from.type].output || pin < 0 || pin >= TYPES[to.type].inputs) {
      toast('Connect an output pin to an input pin', true);
      return false;
    }
    if (from.id === to.id) {
      toast('A part cannot connect to itself', true);
      return false;
    }
    if (state.wires.some((wire) => wire.to === to.id && wire.pin === pin)) {
      toast(`${to.name} input ${pin + 1} is already connected`, true);
      return false;
    }
    if (state.wires.some((wire) => wire.from === from.id && wire.to === to.id && wire.pin === pin)) return false;
    if (wouldCreateLoop(from.id, to.id)) {
      toast('Feedback loops are not supported', true);
      return false;
    }
    remember();
    state.wires.push({ from: from.id, to: to.id, pin });
    state.selected = null;
    state.wireDraft = null;
    simulate();
    renderAll();
    toast(`Connected ${from.name} → ${to.name}`);
    return true;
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

  function deleteSelection() {
    if (!state.selected) return;
    remember();
    if (state.selected.kind === 'part') {
      const id = state.selected.id;
      state.parts = state.parts.filter((part) => part.id !== id);
      state.wires = state.wires.filter((wire) => wire.from !== id && wire.to !== id);
    } else {
      state.wires = state.wires.filter((wire) => wire !== state.selected.wire);
    }
    state.selected = null;
    simulate();
    renderAll();
    $('#canvas-status').textContent = 'Deleted selection';
  }

  function signalFor(partId, assignments = {}, active = new Set(), cache = new Map()) {
    if (cache.has(partId)) return cache.get(partId);
    const part = partById(partId);
    if (!part || active.has(partId)) return false;
    if (part.type === 'SWITCH') {
      const value = Object.prototype.hasOwnProperty.call(assignments, partId) ? assignments[partId] : part.value;
      cache.set(partId, !!value);
      return !!value;
    }
    active.add(partId);
    const values = Array.from({ length: TYPES[part.type].inputs }, (_, pin) => {
      const wire = state.wires.find((candidate) => candidate.to === partId && candidate.pin === pin);
      return wire ? signalFor(wire.from, assignments, active, cache) : false;
    });
    active.delete(partId);
    let signal = false;
    switch (part.type) {
      case 'AND': signal = values.every(Boolean); break;
      case 'OR': signal = values.some(Boolean); break;
      case 'NOT': signal = !values[0]; break;
      case 'XOR': signal = values.filter(Boolean).length % 2 === 1; break;
      case 'NAND': signal = !values.every(Boolean); break;
      case 'NOR': signal = !values.some(Boolean); break;
      case 'XNOR': signal = values.filter(Boolean).length % 2 === 0; break;
      case 'LED': signal = values[0]; break;
      default: signal = false;
    }
    cache.set(partId, signal);
    return signal;
  }

  function simulate() {
    const cache = new Map();
    for (const part of state.parts) part.signal = signalFor(part.id, {}, new Set(), cache);
  }

  function addPart(type, x, y, name) {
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

    if (kind === 'full-adder') {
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
    const maxX = Math.max(...state.parts.map((part) => part.x + 126)) + 35;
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
    remember();
    const part = addPart(state.pendingType, point.x - 63, point.y - partHeight({ type: state.pendingType }) / 2);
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
      canvas.setPointerCapture(event.pointerId);
      return;
    }
    const pin = hitPin(point);
    if (pin && pin.output && state.tool !== 'delete') {
      state.wireDraft = { from: pin.part.id };
      state.selected = { kind: 'part', id: pin.part.id };
      renderProperties();
      draw();
      canvas.setPointerCapture(event.pointerId);
      return;
    }
    if (state.tool === 'select' && !state.pendingType) {
      const part = hitPart(point);
      if (part) {
        state.selected = { kind: 'part', id: part.id };
        state.dragPart = part;
        state.dragOrigin = { x: part.x, y: part.y, point };
        renderProperties();
        draw();
      }
    }
    canvas.setPointerCapture(event.pointerId);
  }

  function handlePointerMove(event) {
    const screen = screenPoint(event);
    state.pointer = screen;
    if (state.panning && state.pointerStart) {
      state.pan.x += event.clientX - state.pointerStart.x;
      state.pan.y += event.clientY - state.pointerStart.y;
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
    const screen = screenPoint(event);
    const point = worldPoint(screen);
    const pin = hitPin(point);
    const part = hitPart(point);
    if (state.panning) {
      state.panning = false;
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
    } else if (state.tool === 'wire' || state.wireDraft) {
      if (pin && !pin.output && state.wireDraft) {
        addWire(partById(state.wireDraft.from), pin.part, pin.pin);
      } else if (pin && pin.output) {
        state.wireDraft = { from: pin.part.id };
        $('#canvas-status').textContent = `Choose an input pin for ${pin.part.name}`;
        draw();
      } else if (!part) {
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
      if (wire) state.selected = { kind: 'wire', wire };
      renderProperties();
      draw();
    }
    state.dragPart = null;
    state.dragOrigin = null;
    state.pointerStart = null;
  }

  function openTruthTable() {
    const inputs = inputParts();
    const outputs = outputParts();
    const table = $('#truth-table');
    if (inputs.length > 10) {
      table.innerHTML = '<div class="empty-message">Truth tables are limited to 10 switches (1,024 rows).</div>';
      $('#truth-count').textContent = 'Too many input combinations';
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
    $('#truth-dialog').showModal();
  }

  function exportTruthCsv() {
    const inputs = inputParts();
    const outputs = outputParts();
    if (!inputs.length || inputs.length > 10) {
      toast('Add 1–10 switches before exporting a truth table', true);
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
    const text = JSON.stringify({ format: 'LogicFlow Web 1', name: state.name, parts: state.parts, wires: state.wires }, null, 2);
    download(`${state.name.replace(/[^a-z0-9_-]+/gi, '_')}.json`, text, 'application/json');
    toast('Circuit exported');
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
    const validParts = imported.parts.every((part) => {
      if (!part || !TYPES[part.type] || typeof part.id !== 'string' || !part.id ||
          typeof part.name !== 'string' || !Number.isFinite(Number(part.x)) || !Number.isFinite(Number(part.y)) ||
          ids.has(part.id)) return false;
      ids.add(part.id);
      partsById.set(part.id, part);
      return true;
    });
    const occupiedInputs = new Set();
    const validWires = validParts && imported.wires.every((wire) => {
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
    remember();
    state.name = imported.name || 'Imported circuit';
    state.parts = imported.parts.map((part, index) => ({
      id: String(part.id || `p${index + 1}`),
      type: part.type,
      name: part.name,
      x: Number(part.x) || 0,
      y: Number(part.y) || 0,
      value: !!part.value,
      signal: false
    }));
    state.wires = imported.wires.map((wire) => ({ from: String(wire.from), to: String(wire.to), pin: wire.pin }));
    state.nextId = state.parts.reduce((max, part) => {
      const match = part.id.match(/^p(\d+)$/);
      return match ? Math.max(max, Number(match[1]) + 1) : max;
    }, state.parts.length + 1);
    state.selected = null;
    state.simTime = 0;
    simulate();
    renderAll();
    fitView();
    toast(`${state.name} opened`);
  }

  function parseLfc(text) {
    const names = new Map();
    const parts = [];
    const wireRows = [];
    let name = 'Imported circuit';
    for (const line of text.split(/\r?\n/)) {
      const words = line.trim().split(/\s+/);
      if (words[0] === 'NAME') name = words.slice(1).join(' ') || name;
      if (words[0] === 'PART' && TYPES[words[1]]) {
        const part = {
          id: `p${parts.length + 1}`, type: words[1], name: words[2],
          x: Number(words[3]) || 0, y: Number(words[4]) || 0, value: words[1] === 'SWITCH' && words[5] === '1', signal: false
        };
        names.set(part.name, part.id);
        parts.push(part);
      }
      if (words[0] === 'WIRE') wireRows.push(words.slice(1));
    }
    const wires = wireRows.map(([from, to, pin]) => ({ from: names.get(from), to: names.get(to), pin: Number(pin) }));
    if (wires.some((wire) => !wire.from || !wire.to || !Number.isInteger(wire.pin))) {
      throw new Error('one or more wire references are invalid');
    }
    return { name, parts, wires };
  }

  function resetSimulation() {
    remember();
    state.simTime = 0;
    for (const part of state.parts) if (part.type === 'SWITCH') part.value = false;
    simulate();
    renderAll();
    $('#sim-time').textContent = '0.000 s';
    toast('Simulation reset');
  }

  function frame(now) {
    if (state.running && now - state.lastTick >= 100) {
      const dt = Math.min((now - state.lastTick) / 1000, .5);
      state.simTime += dt;
      state.lastTick = now;
      simulate();
      $('#sim-time').textContent = `${state.simTime.toFixed(3)} s`;
      renderProperties();
      draw();
    }
    requestAnimationFrame(frame);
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
  $('#delete-tool').addEventListener('click', () => setTool(state.tool === 'delete' ? 'select' : 'delete'));
  $('#fit-button').addEventListener('click', fitView);
  $('#zoom-in').addEventListener('click', () => { state.zoom = Math.min(2.2, state.zoom * 1.15); draw(); });
  $('#zoom-out').addEventListener('click', () => { state.zoom = Math.max(.35, state.zoom / 1.15); draw(); });
  $('#run-button').addEventListener('click', () => {
    setRunning(!state.running);
  });
  $('#step-button').addEventListener('click', () => {
    state.simTime += .1;
    simulate();
    $('#sim-time').textContent = `${state.simTime.toFixed(3)} s`;
    draw();
  });
  $('#reset-button').addEventListener('click', resetSimulation);
  $('#example-select').addEventListener('change', (event) => {
    if (event.target.value) loadExample(event.target.value);
  });
  $('#clear-button').addEventListener('click', () => {
    remember();
    state.parts = [];
    state.wires = [];
    state.name = 'Untitled circuit';
    state.nextId = 1;
    state.selected = null;
    setRunning(false);
    state.simTime = 0;
    renderAll();
    $('#canvas-status').textContent = 'Empty circuit — choose a component to get started';
    fitView();
  });
  $('#truth-button').addEventListener('click', openTruthTable);
  $('#close-truth').addEventListener('click', () => $('#truth-dialog').close());
  $('#truth-dialog').addEventListener('click', (event) => {
    if (event.target === $('#truth-dialog')) $('#truth-dialog').close();
  });
  $('#export-csv').addEventListener('click', exportTruthCsv);
  $('#save-button').addEventListener('click', exportCircuit);
  $('#open-button').addEventListener('click', () => $('#file-input').click());
  $('#file-input').addEventListener('change', async (event) => {
    const file = event.target.files[0];
    if (!file) return;
    importCircuit(await file.text(), file.name);
    event.target.value = '';
  });
  $('#close-inspector').addEventListener('click', () => {
    state.selected = null;
    renderProperties();
    draw();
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
    } else if (!typing && (event.key === 'Delete' || event.key === 'Backspace')) {
      deleteSelection();
    } else if (!typing && event.key.toLowerCase() === 'w') setTool('wire');
    else if (!typing && event.key.toLowerCase() === 'v') setTool('select');
    else if (!typing && event.key === 'Escape') {
      state.wireDraft = null; state.pendingType = null; setTool('select'); draw();
    } else if (!typing && event.code === 'Space') {
      event.preventDefault(); $('#run-button').click();
    }
  });
  window.addEventListener('resize', resizeCanvas);
  new ResizeObserver(resizeCanvas).observe(canvas);

  state.parts = [];
  renderPalette();
  loadExample('half-adder');
  resizeCanvas();
  refreshUndoButtons();
  requestAnimationFrame(frame);
})();
