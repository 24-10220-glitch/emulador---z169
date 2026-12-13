// js/executor.js
import { CODE_SIZE, CTRL_SIZE, NUM_REGS } from './config.js';
import { OP } from './opcodes.js';

function readUint16(code, pos) {
  const view = new DataView(code.buffer, code.byteOffset, code.byteLength);
  return view.getUint16(pos, true);
}

function readFloat64(code, pos) {
  const view = new DataView(code.buffer, code.byteOffset, code.byteLength);
  return view.getFloat64(pos, true);
}

function wrapPc(pc) {
  return ((pc % CODE_SIZE) + CODE_SIZE) % CODE_SIZE;
}

export function step(m) {
  if (m.error || m.halted) return;

  const op = m.code[m.pc];
  m.pc = wrapPc(m.pc + 1);

  switch (op) {
    case OP.NOP:
      break;

    case OP.PUSH_VAL: {
      if (m.pc + 8 > CODE_SIZE) {
        m.error = '#SYNTAX!';
        return;
      }
      const val = readFloat64(m.code, m.pc);
      m.pc = wrapPc(m.pc + 8);
      m.push(val);
      break;
    }

    case OP.PUSH_REG: {
      const reg = m.code[m.pc];
      m.pc = wrapPc(m.pc + 1);
      if (reg < 0 || reg >= NUM_REGS) {
        m.error = '#SYNTAX!';
        return;
      }
      m.push(m.regs[reg]);
      break;
    }

    case OP.POP_REG: {
      const reg = m.code[m.pc];
      m.pc = wrapPc(m.pc + 1);
      if (reg < 0 || reg >= NUM_REGS) {
        m.error = '#SYNTAX!';
        return;
      }
      const val = m.pop();
      if (!m.error) {
        m.regs[reg] = val;
      }
      break;
    }

    case OP.POP: {
      m.pop();
      break;
    }

    case OP.CHS: {
      const x = m.pop();
      if (!m.error) {
        m.push(-x);
      }
      break;
    }

    case OP.LOG: {
      const x = m.pop();
      if (!m.error) {
        if (x <= 0 || !Number.isFinite(x)) {
          m.error = '#NUM!';
        } else {
          m.push(Math.log(x));
        }
      }
      break;
    }

    case OP.EXP: {
      const x = m.pop();
      if (!m.error) {
        const res = Math.exp(x);
        if (!Number.isFinite(res)) m.error = '#NUM!';
        else m.push(res);
      }
      break;
    }

    case OP.SIN: {
      const x = m.pop();
      if (!m.error) {
        m.push(Math.sin(x));
      }
      break;
    }

    case OP.COS: {
      const x = m.pop();
      if (!m.error) {
        m.push(Math.cos(x));
      }
      break;
    }

    case OP.ADD: {
      const x = m.pop();
      const y = m.pop();
      if (!m.error) {
        m.push(y + x);
      }
      break;
    }

    case OP.SUB: {
      const x = m.pop();
      const y = m.pop();
      if (!m.error) {
        m.push(y - x);
      }
      break;
    }

    case OP.MUL: {
      const x = m.pop();
      const y = m.pop();
      if (!m.error) {
        m.push(y * x);
      }
      break;
    }

    case OP.DIV: {
      const x = m.pop();
      const y = m.pop();
      if (!m.error) {
        if (x === 0) {
          m.error = '#NUM!';
        } else {
          const res = y / x;
          if (!Number.isFinite(res)) m.error = '#NUM!';
          else m.push(res);
        }
      }
      break;
    }

    case OP.GOTO: {
      if (m.pc + 2 > CODE_SIZE) {
        m.error = '#SYNTAX!';
        return;
      }
      const addr = readUint16(m.code, m.pc);
      m.pc = wrapPc(addr);
      break;
    }

    case OP.JNZ: {
      if (m.pc + 2 > CODE_SIZE) {
        m.error = '#SYNTAX!';
        return;
      }
      const addr = readUint16(m.code, m.pc);
      m.pc = wrapPc(m.pc + 2);
      const cond = m.pop();
      if (!m.error && cond !== 0) {
        m.pc = wrapPc(addr);
      }
      break;
    }

    case OP.JZ: {
      if (m.pc + 2 > CODE_SIZE) {
        m.error = '#SYNTAX!';
        return;
      }
      const addr = readUint16(m.code, m.pc);
      m.pc = wrapPc(m.pc + 2);
      const cond = m.pop();
      if (!m.error && cond === 0) {
        m.pc = wrapPc(addr);
      }
      break;
    }

    case OP.GSB: {
      if (m.pc + 2 > CODE_SIZE) {
        m.error = '#SYNTAX!';
        return;
      }
      const addr = readUint16(m.code, m.pc);
      const returnAddr = wrapPc(m.pc + 2);
      if (m.csp + 1 >= CTRL_SIZE) {
        m.error = '#OVERFLOW!';
        return;
      }
      m.ctrl[++m.csp] = returnAddr;
      m.pc = wrapPc(addr);
      break;
    }

    case OP.RTN: {
      if (m.csp < 0) {
        m.error = '#UNDERFLOW!';
        return;
      }
      m.pc = wrapPc(m.ctrl[m.csp--]);
      break;
    }

    case OP.HALT:
      m.halted = true;
      break;

    default:
      m.error = '#SYNTAX!';
      break;
  }
}

export function run(m, maxSteps = 100000) {
  let steps = 0;
  while (!m.halted && !m.error && steps < maxSteps) {
    step(m);
    steps++;
  }
}