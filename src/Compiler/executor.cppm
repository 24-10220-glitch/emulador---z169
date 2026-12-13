module;

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

export module zl69.executor;

import zl69.config;
import zl69.opcodes;
import zl69.machine;

export namespace zl69::executor {
    using zl69::config::Addr;
    using zl69::config::Byte;
    using zl69::config::MEMORY_SIZE;
    using zl69::config::Word;
    using zl69::machine::Machine;
    using zl69::opcodes::OpCode;

    inline void load_program(Machine& m, const std::vector<Byte>& program, Addr start_addr = 0) {
        if (static_cast<std::size_t>(start_addr) + program.size() > MEMORY_SIZE) {
            throw std::runtime_error("Error: el programa no cabe en la memoria de 4K desde la direccion indicada");
        }
        for (std::size_t i = 0; i < program.size(); ++i) {
            m.write_byte(static_cast<Addr>(start_addr + i), program[i]);
        }
        m.pc = start_addr;
        m.halted = false;
        m.last_error.clear();
    }

    inline bool step(Machine& m) {
        if (m.halted) {
            return false;
        }

        try {
            Byte raw_op = m.read_byte(m.pc);
            m.pc = static_cast<Addr>(m.pc + 1);
            OpCode op = static_cast<OpCode>(raw_op);

            switch (op) {
                case OpCode::NOP:
                    break;

                case OpCode::HALT:
                    m.halted = true;
                    return false;

                case OpCode::PUSH: {
                    Word val = m.read_word(m.pc);
                    m.pc = static_cast<Addr>(m.pc + sizeof(Word));
                    m.push(val);
                    break;
                }

                case OpCode::POP:
                    (void)m.pop();
                    break;

                case OpCode::SWAP: {
                    Word b = m.pop();
                    Word a = m.pop();
                    m.push(b);
                    m.push(a);
                    break;
                }

                case OpCode::DUP: {
                    Word top = m.pop();
                    m.push(top);
                    m.push(top);
                    break;
                }

                case OpCode::CLR: {
                    m.sp = -1;
                    break;
                }

                case OpCode::ADD: {
                    Word b = m.pop();
                    Word a = m.pop();
                    m.push(a + b);
                    break;
                }

                case OpCode::SUB: {
                    Word b = m.pop();
                    Word a = m.pop();
                    m.push(a - b);
                    break;
                }

                case OpCode::MUL: {
                    Word b = m.pop();
                    Word a = m.pop();
                    m.push(a * b);
                    break;
                }

                case OpCode::DIV: {
                    Word b = m.pop();
                    Word a = m.pop();
                    if (b == 0.0) {
                        throw std::runtime_error("Error de ejecucion: division entre cero");
                    }
                    m.push(a / b);
                    break;
                }

                case OpCode::JMP: {
                    Addr target = m.read_addr(m.pc);
                    m.pc = target;
                    break;
                }

                case OpCode::JNZ: {
                    Addr target = m.read_addr(m.pc);
                    m.pc = static_cast<Addr>(m.pc + sizeof(Addr));
                    Word cond = m.pop();
                    if (cond != 0.0) {
                        m.pc = target;
                    }
                    break;
                }

                case OpCode::JZ: {
                    Addr target = m.read_addr(m.pc);
                    m.pc = static_cast<Addr>(m.pc + sizeof(Addr));
                    Word cond = m.pop();
                    if (cond == 0.0) {
                        m.pc = target;
                    }
                    break;
                }

                case OpCode::GSB: {
                    Addr target = m.read_addr(m.pc);
                    Addr ret_addr = static_cast<Addr>(m.pc + sizeof(Addr));
                    m.push_call(ret_addr);
                    m.pc = target;
                    break;
                }

                case OpCode::RTN: {
                    m.pc = m.pop_call();
                    break;
                }

                case OpCode::PUSHR: {
                    Byte reg_idx = m.read_byte(m.pc);
                    m.pc = static_cast<Addr>(m.pc + 1);
                    m.push(m.get_reg(reg_idx));
                    break;
                }

                case OpCode::POPR: {
                    Byte reg_idx = m.read_byte(m.pc);
                    m.pc = static_cast<Addr>(m.pc + 1);
                    m.set_reg(reg_idx, m.pop());
                    break;
                }

                default:
                    throw std::runtime_error("Error de ejecucion: opcode desconocido 0x" + std::to_string(raw_op));
            }

            return !m.halted;
        } catch (const std::exception& ex) {
            m.last_error = ex.what();
            m.halted = true;
            throw;
        }
    }

    inline void run(Machine& m, std::size_t max_steps = 1000000) {
        std::size_t steps = 0;
        while (!m.halted) {
            if (++steps > max_steps) {
                m.last_error = "Error de ejecucion: limite de pasos excedido (posible bucle infinito)";
                m.halted = true;
                throw std::runtime_error(m.last_error);
            }
            step(m);
        }
    }
}