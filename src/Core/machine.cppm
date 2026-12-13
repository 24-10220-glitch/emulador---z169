module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>

export module zl69.machine;

import zl69.config;
import zl69.opcodes;

export namespace zl69::machine {
    using zl69::config::Addr;
    using zl69::config::Byte;
    using zl69::config::CTRL_STACK_SIZE;
    using zl69::config::DATA_STACK_SIZE;
    using zl69::config::MEMORY_SIZE;
    using zl69::config::NUM_REGISTERS;
    using zl69::config::Word;

    class Machine {
    public:
        std::array<Byte, MEMORY_SIZE> memory{};
        std::array<Word, DATA_STACK_SIZE> stack{};
        std::array<Addr, CTRL_STACK_SIZE> call_stack{};
        std::array<Word, NUM_REGISTERS> registers{};

        int sp{-1};
        int csp{-1};
        Addr pc{0};
        bool halted{false};
        std::string last_error{};

        void reset() {
            memory.fill(0);
            stack.fill(0.0);
            call_stack.fill(0);
            registers.fill(0.0);
            sp = -1;
            csp = -1;
            pc = 0;
            halted = false;
            last_error.clear();
        }

        void clear_stack_and_regs() {
            stack.fill(0.0);
            call_stack.fill(0);
            registers.fill(0.0);
            sp = -1;
            csp = -1;
            pc = 0;
            halted = false;
            last_error.clear();
        }

        void push(Word val) {
            if (sp + 1 >= static_cast<int>(DATA_STACK_SIZE)) {
                throw std::runtime_error("Error: desbordamiento de pila de datos (stack overflow)");
            }
            stack[++sp] = val;
        }

        Word pop() {
            if (sp < 0) {
                throw std::runtime_error("Error: subdesbordamiento de pila de datos (stack underflow)");
            }
            return stack[sp--];
        }

        Word peek() const {
            if (sp < 0) {
                return 0.0;
            }
            return stack[sp];
        }

        void push_call(Addr return_addr) {
            if (csp + 1 >= static_cast<int>(CTRL_STACK_SIZE)) {
                throw std::runtime_error("Error: desbordamiento de pila de control (call stack overflow)");
            }
            call_stack[++csp] = return_addr;
        }

        Addr pop_call() {
            if (csp < 0) {
                throw std::runtime_error("Error: subdesbordamiento de pila de control (RTN sin GSB)");
            }
            return call_stack[csp--];
        }

        Word get_reg(std::size_t idx) const {
            if (idx >= NUM_REGISTERS) {
                throw std::runtime_error("Error: registro fuera de rango (R00..R1F)");
            }
            return registers[idx];
        }

        void set_reg(std::size_t idx, Word val) {
            if (idx >= NUM_REGISTERS) {
                throw std::runtime_error("Error: registro fuera de rango (R00..R1F)");
            }
            registers[idx] = val;
        }

        Byte read_byte(Addr address) const {
            if (address >= MEMORY_SIZE) {
                throw std::runtime_error("Error: acceso de lectura fuera de memoria 4K");
            }
            return memory[address];
        }

        void write_byte(Addr address, Byte value) {
            if (address >= MEMORY_SIZE) {
                throw std::runtime_error("Error: acceso de escritura fuera de memoria 4K");
            }
            memory[address] = value;
        }

        Word read_word(Addr address) const {
            if (static_cast<std::size_t>(address) + sizeof(Word) > MEMORY_SIZE) {
                throw std::runtime_error("Error: lectura de Word fuera de memoria 4K");
            }
            Word value{};
            std::memcpy(&value, &memory[address], sizeof(Word));
            return value;
        }

        void write_word(Addr address, Word value) {
            if (static_cast<std::size_t>(address) + sizeof(Word) > MEMORY_SIZE) {
                throw std::runtime_error("Error: escritura de Word fuera de memoria 4K");
            }
            std::memcpy(&memory[address], &value, sizeof(Word));
        }

        Addr read_addr(Addr address) const {
            if (static_cast<std::size_t>(address) + sizeof(Addr) > MEMORY_SIZE) {
                throw std::runtime_error("Error: lectura de direccion fuera de memoria 4K");
            }
            Addr value{};
            std::memcpy(&value, &memory[address], sizeof(Addr));
            return value;
        }

        void write_addr(Addr address, Addr value) {
            if (static_cast<std::size_t>(address) + sizeof(Addr) > MEMORY_SIZE) {
                throw std::runtime_error("Error: escritura de direccion fuera de memoria 4K");
            }
            std::memcpy(&memory[address], &value, sizeof(Addr));
        }
    };
}