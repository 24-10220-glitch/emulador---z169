// js/assembler.js
import { CODE_SIZE, NUM_REGS } from './config.js';
import { OP } from './opcodes.js';

function tokenizeLine(line) {
  // Elimina comentarios con ';' o '//' y separa por espacios o comas
  const clean = line.split(/;|\/\//)[0].trim();
  if (!clean) return [];
  return clean.split(/[\s,]+/).filter(Boolean);
}

function parseRegister(token) {
  const match = /^R([0-9A-F]{1,2})$/i.exec(token);
  if (!match) return -1;
  const idx = parseInt(match[1], 16);
  return idx >= 0 && idx < NUM_REGS ? idx : -1;
}

function parseNumber(token) {
  if (!/^[+-]?(\d+(\.\d*)?|\.\d+)([eE][+-]?\d+)?$/.test(token)) {
    return null;
  }
  const val = Number(token);
  return Number.isFinite(val) ? val : null;
}

export function assemble(source, machine, startOffset = 0) {
  const lines = source.split(/\r?\n/);
  const labels = new Map();
  const parsed = [];
  let addr = startOffset;

  // PASADA 1: Registrar etiquetas LBL y calcular bytes por instrucción
  for (let i = 0; i < lines.length; i++) {
    const lineNo = i + 1;
    const tokens = tokenizeLine(lines[i]);
    if (tokens.length === 0) continue;

    const head = tokens[0].toUpperCase();

    if (head === 'LBL') {
      if (tokens.length !== 2) {
        return { ok: false, error: `Línea ${lineNo}: LBL requiere un nombre de etiqueta.`, labels };
      }
      const lblName = tokens[1].toUpperCase();
      if (labels.has(lblName)) {
        return { ok: false, error: `Línea ${lineNo}: Etiqueta '${lblName}' duplicada.`, labels };
      }
      labels.set(lblName, addr);
      continue;
    }

    let size = 0;
    const zeroArgOps = new Set([
      'NOP', 'POP', 'CHS', 'LOG', 'EXP', 'SIN', 'COS',
      'ADD', 'SUB', 'MUL', 'DIV', 'RTN', 'HALT'
    ]);

    if (zeroArgOps.has(head)) {
      if (tokens.length !== 1) {
        return { ok: false, error: `Línea ${lineNo}: ${head} no acepta operandos.`, labels };
      }
      size = 1;
    } else if (head === 'PUSH') {
      if (tokens.length !== 2) {
        return { ok: false, error: `Línea ${lineNo}: PUSH requiere 1 operando.`, labels };
      }
      const reg = parseRegister(tokens[1]);
      const num = parseNumber(tokens[1]);
      if (reg !== -1) size = 2;        // 1 byte OP.PUSH_REG + 1 byte registro
      else if (num !== null) size = 9; // 1 byte OP.PUSH_VAL + 8 bytes Float64
      else {
        return { ok: false, error: `Línea ${lineNo}: Operando inválido '${tokens[1]}' en PUSH.`, labels };
      }
    } else if (head === 'POPR' || head === 'POP_REG') {
      if (tokens.length !== 2 || parseRegister(tokens[1]) === -1) {
        return { ok: false, error: `Línea ${lineNo}: ${head} requiere un registro R00..R1F.`, labels };
      }
      size = 2; // 1 byte OP.POP_REG + 1 byte registro
    } else if (head === 'GOTO' || head === 'JNZ' || head === 'JZ' || head === 'GSB') {
      if (tokens.length !== 2) {
        return { ok: false, error: `Línea ${lineNo}: ${head} requiere una etiqueta.`, labels };
      }
      size = 3; // 1 byte opcode + 2 bytes dirección (uint16)
    } else {
      return { ok: false, error: `Línea ${lineNo}: Instrucción desconocida '${head}'.`, labels };
    }

    if (addr + size > CODE_SIZE) {
      return { ok: false, error: `Línea ${lineNo}: Excede CODE_SIZE (${CODE_SIZE} bytes).`, labels };
    }

    parsed.push({ lineNo, tokens });
    addr += size;
  }

  // PASADA 2: Emitir bytes en machine.code usando DataView
  const view = new DataView(machine.code.buffer, machine.code.byteOffset, machine.code.byteLength);
  let pos = startOffset;

  const singleMap = {
    NOP: OP.NOP, POP: OP.POP, CHS: OP.CHS, LOG: OP.LOG,
    EXP: OP.EXP, SIN: OP.SIN, COS: OP.COS, ADD: OP.ADD,
    SUB: OP.SUB, MUL: OP.MUL, DIV: OP.DIV, RTN: OP.RTN,
    HALT: OP.HALT
  };

  for (const item of parsed) {
    const opName = item.tokens[0].toUpperCase();

    if (singleMap[opName] !== undefined) {
      machine.code[pos++] = singleMap[opName];
    } else if (opName === 'PUSH') {
      const reg = parseRegister(item.tokens[1]);
      if (reg !== -1) {
        machine.code[pos++] = OP.PUSH_REG;
        machine.code[pos++] = reg;
      } else {
        const num = parseNumber(item.tokens[1]);
        machine.code[pos++] = OP.PUSH_VAL;
        view.setFloat64(pos, num, true); // little-endian Float64 (8 bytes)
        pos += 8;
      }
    } else if (opName === 'POPR' || opName === 'POP_REG') {
      const reg = parseRegister(item.tokens[1]);
      machine.code[pos++] = OP.POP_REG;
      machine.code[pos++] = reg;
    } else if (opName === 'GOTO' || opName === 'JNZ' || opName === 'JZ' || opName === 'GSB') {
      const lblName = item.tokens[1].toUpperCase();
      if (!labels.has(lblName)) {
        return { ok: false, error: `Línea ${item.lineNo}: Etiqueta '${lblName}' no definida.`, labels };
      }
      const targetAddr = labels.get(lblName);
      const jumpOp = { GOTO: OP.GOTO, JNZ: OP.JNZ, JZ: OP.JZ, GSB: OP.GSB }[opName];
      machine.code[pos++] = jumpOp;
      view.setUint16(pos, targetAddr, true); // dirección de 2 bytes
      pos += 2;
    }
  }

  return { ok: true, error: null, labels, endOffset: pos };
}
