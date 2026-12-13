// js/machine.js
import { CODE_SIZE, STACK_SIZE, CTRL_SIZE, NUM_REGS } from './config.js';

export class Machine {
  constructor() {
    this.clear();
  }

  clear() {
    this.code = new Uint8Array(CODE_SIZE);       // 4096 bytes inicializados en 0 (NOP)
    this.stack = new Float64Array(STACK_SIZE); // 256 posiciones de 64 bits
    this.sp = -1;                                // -1 indica pila vacía
    this.ctrl = new Int32Array(CTRL_SIZE);       // Pila de retorno para subrutinas
    this.csp = -1;                               // -1 indica pila de control vacía
    this.regs = new Float64Array(NUM_REGS);    // 32 registros (R00..R1F)
    this.pc = 0;                                 // Contador de programa
    this.error = null;                           // '#OVERFLOW!', '#UNDERFLOW!', '#NUM!', '#SYNTAX!'
    this.halted = false;
  }

  push(v) {
    if (this.error || this.halted) return;
    if (!Number.isFinite(v) || Number.isNaN(v)) {
      this.error = '#NUM!';
      return;
    }
    if (this.sp + 1 >= STACK_SIZE) {
      this.error = '#OVERFLOW!';
      return;
    }
    this.stack[++this.sp] = v;
  }

  pop() {
    if (this.error || this.halted) return 0;
    if (this.sp < 0) {
      this.error = '#UNDERFLOW!';
      return 0;
    }
    return this.stack[this.sp--];
  }
}