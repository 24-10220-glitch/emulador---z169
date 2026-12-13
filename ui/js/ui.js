// js/ui.js
import { CODE_SIZE, NUM_REGS } from './config.js';
import { Machine } from './machine.js';
import { assemble } from './assembler.js';
import { step, run } from './executor.js';

const machine = new Machine();
let currentInput = '';
let enteringNumber = false;
let assembledLabels = new Map();

const PRESETS = {
  quadratic: `; Hipotenusa de catetos 3 y 4 -> sqrt(3^2 + 4^2) = 5
PUSH 3
POPR R00
PUSH 4
POPR R01
PUSH R00
PUSH R00
MUL
PUSH R01
PUSH R01
MUL
ADD
; Aproximación rápida o cálculo directo con EXP/LOG
PUSH 0.5
SWAP
; Si usas LOG/EXP: exp(0.5 * ln(x))
PUSH 25
LOG
PUSH 0.5
MUL
EXP
HALT`,

  factorial: `; Factorial de 5 usando bucle con JNZ
PUSH 5
POPR R00
PUSH 1
POPR R01
LBL BUCLE
PUSH R01
PUSH R00
MUL
POPR R01
PUSH R00
PUSH 1
SUB
POPR R00
PUSH R00
JNZ BUCLE
PUSH R01
HALT`,

  subroutine: `; Llamada a subrutina GSB / RTN (duplica el resultado)
PUSH 6
PUSH 7
ADD
GSB DUPLICAR
HALT

LBL DUPLICAR
PUSH 2
MUL
RTN`,

  error_test: `; Prueba de error #NUM! (división por cero)
PUSH 10
PUSH 0
DIV
HALT`
};

// Ejecuta una instrucción interactiva ensamblándola en una zona alta libre de machine.code
function execInteractive(asmInstruction) {
  if (machine.error) return;

  const savedPc = machine.pc;
  const savedHalted = machine.halted;
  const scratchOffset = CODE_SIZE - 32;

  machine.code.fill(0, scratchOffset, CODE_SIZE);
  const res = assemble(asmInstruction, machine, scratchOffset);
  if (!res.ok) {
    machine.error = '#SYNTAX!';
    updateUI();
    return;
  }

  machine.pc = scratchOffset;
  machine.halted = false;
  step(machine);

  machine.pc = savedPc;
  machine.halted = savedHalted;
  updateUI();
}

function commitInput() {
  if (!enteringNumber) return true;
  const numStr = currentInput;
  enteringNumber = false;
  currentInput = '';
  execInteractive(`PUSH ${numStr}`);
  return !machine.error;
}

function pressDigit(ch) {
  if (machine.error) return;
  if (!enteringNumber) {
    currentInput = '';
    enteringNumber = true;
  }
  if (ch === '.' && currentInput.includes('.')) return;
  if (ch === '.' && currentInput === '') {
    currentInput = '0.';
  } else if (currentInput === '0' && ch !== '.') {
    currentInput = ch;
  } else {
    currentInput += ch;
  }
  updateUI();
}

function pressEnter() {
  if (machine.error) return;
  if (enteringNumber) {
    commitInput();
  } else if (machine.sp >= 0) {
    execInteractive(`PUSH ${machine.stack[machine.sp]}`);
  } else {
    execInteractive('PUSH 0');
  }
}

function pressInstruction(mnemonic) {
  if (machine.error) return;

  if (mnemonic === 'CHS' && enteringNumber) {
    if (currentInput.startsWith('-')) currentInput = currentInput.slice(1);
    else if (currentInput !== '' && currentInput !== '0') currentInput = '-' + currentInput;
    updateUI();
    return;
  }

  if (mnemonic === 'POP' && enteringNumber) {
    enteringNumber = false;
    currentInput = '';
    updateUI();
    return;
  }

  if (!commitInput()) return;
  execInteractive(mnemonic);
}

function swapTopTwo() {
  if (machine.error) return;
  if (!commitInput()) return;
  if (machine.sp < 1) {
    machine.error = '#UNDERFLOW!';
    updateUI();
    return;
  }
  const tmp = machine.stack[machine.sp];
  machine.stack[machine.sp] = machine.stack[machine.sp - 1];
  machine.stack[machine.sp - 1] = tmp;
  updateUI();
}

function clearAll() {
  machine.clear();
  assembledLabels.clear();
  currentInput = '';
  enteringNumber = false;
  const logEl = document.getElementById('asmLog');
  if (logEl) logEl.textContent = 'Máquina reiniciada (pila, registros y memoria limpios).';
  updateUI();
}

function handleAssemble() {
  const editor = document.getElementById('codeArea');
  const logEl = document.getElementById('asmLog');
  if (!editor) return false;

  machine.code.fill(0);
  machine.pc = 0;
  machine.csp = -1;
  machine.error = null;
  machine.halted = false;
  enteringNumber = false;
  currentInput = '';

  const res = assemble(editor.value, machine, 0);
  if (!res.ok) {
    assembledLabels.clear();
    if (logEl) logEl.textContent = `Error: ${res.error}`;
    updateUI();
    return false;
  }

  assembledLabels = res.labels;
  if (logEl) logEl.textContent = `Ensamblado OK: ${res.endOffset} bytes en memoria.`;
  updateUI();
  return true;
}

function handleRun() {
  if (!handleAssemble()) return;
  run(machine);

  const logEl = document.getElementById('asmLog');
  if (logEl) {
    logEl.textContent = machine.error
      ? `Detenido por error: ${machine.error}`
      : 'Ejecución completada.';
  }
  updateUI();
}

function handleStep() {
  if (machine.error || machine.halted) return;
  enteringNumber = false;
  currentInput = '';
  step(machine);

  const logEl = document.getElementById('asmLog');
  if (logEl && machine.error) {
    logEl.textContent = `Error en STEP: ${machine.error}`;
  }
  updateUI();
}

function handleResetPc() {
  machine.pc = 0;
  machine.csp = -1;
  machine.halted = false;
  machine.error = null;
  enteringNumber = false;
  currentInput = '';
  const logEl = document.getElementById('asmLog');
  if (logEl) logEl.textContent = 'PC reiniciado a 0x000.';
  updateUI();
}

function loadPreset() {
  const select = document.getElementById('presetSelect');
  const editor = document.getElementById('codeArea');
  if (!select || !editor) return;
  const key = select.value;
  if (PRESETS[key]) {
    editor.value = PRESETS[key];
    handleAssemble();
  }
}

function formatNum(v) {
  if (v === undefined || v === null) return '---';
  if (!Number.isFinite(v)) return '#NUM!';
  return Number.isInteger(v) ? String(v) : String(Number(v.toPrecision(12)));
}

function getUsedBytes() {
  for (let i = CODE_SIZE - 1; i >= 0; i--) {
    if (machine.code[i] !== 0) return i + 1;
  }
  return 0;
}

function updateUI() {
  const regX = document.getElementById('regX');
  const regY = document.getElementById('regY');
  const regZ = document.getElementById('regZ');
  const regT = document.getElementById('regT');
  const statusEl = document.getElementById('statusBadge') || document.getElementById('cpuStatus');
  const spEl = document.getElementById('spView') || document.getElementById('spVal');
  const pcEl = document.getElementById('pcVal');
  const memEl = document.getElementById('memUsed');

  if (regX) {
    regX.classList.remove('error-text');
    if (machine.error) {
      regX.textContent = machine.error;
      regX.classList.add('error-text');
    } else if (enteringNumber) {
      regX.textContent = currentInput || '0';
    } else {
      regX.textContent = machine.sp >= 0 ? formatNum(machine.stack[machine.sp]) : '0';
    }
  }

  if (regY) regY.textContent = machine.sp >= 1 ? formatNum(machine.stack[machine.sp - 1]) : '---';
  if (regZ) regZ.textContent = machine.sp >= 2 ? formatNum(machine.stack[machine.sp - 2]) : '---';
  if (regT) regT.textContent = machine.sp >= 3 ? formatNum(machine.stack[machine.sp - 3]) : '---';

  if (spEl) spEl.textContent = String(machine.sp);
  if (pcEl) pcEl.textContent = '0x' + machine.pc.toString(16).toUpperCase().padStart(3, '0');
  if (memEl) memEl.textContent = String(getUsedBytes());

  if (statusEl) {
    statusEl.classList.remove('error-text');
    if (machine.error) {
      statusEl.textContent = machine.error;
      statusEl.classList.add('error-text');
    } else if (enteringNumber) {
      statusEl.textContent = 'INPUT';
    } else if (machine.halted) {
      statusEl.textContent = 'HALTED';
    } else {
      statusEl.textContent = 'READY';
    }
  }

  const regsGrid = document.getElementById('registersGrid');
  if (regsGrid) {
    regsGrid.innerHTML = '';
    for (let i = 0; i < NUM_REGS; i++) {
      const name = 'R' + i.toString(16).toUpperCase().padStart(2, '0');
      const item = document.createElement('div');
      item.className = 'reg-item';
      item.innerHTML = `<span class="reg-name">${name}</span><span class="reg-val">${formatNum(machine.regs[i])}</span>`;
      regsGrid.appendChild(item);
    }
  }
}

document.addEventListener('DOMContentLoaded', () => {
  document.querySelectorAll('[data-digit]').forEach((btn) => {
    btn.addEventListener('click', () => pressDigit(btn.dataset.digit));
  });

  document.querySelectorAll('[data-op]').forEach((btn) => {
    btn.addEventListener('click', () => pressInstruction(btn.dataset.op));
  });

  document.getElementById('btnEnter')?.addEventListener('click', pressEnter);
  document.getElementById('btnClr')?.addEventListener('click', clearAll);
  document.getElementById('btnSwap')?.addEventListener('click', swapTopTwo);
  document.getElementById('btnAssemble')?.addEventListener('click', handleAssemble);
  document.getElementById('btnRun')?.addEventListener('click', handleRun);
  document.getElementById('btnStep')?.addEventListener('click', handleStep);
  document.getElementById('btnResetPc')?.addEventListener('click', handleResetPc);
  document.getElementById('presetSelect')?.addEventListener('change', loadPreset);

  const editor = document.getElementById('codeArea');
  if (editor && !editor.value.trim()) {
    editor.value = PRESETS.factorial;
  }

  updateUI();
});