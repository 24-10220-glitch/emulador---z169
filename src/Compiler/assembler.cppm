module;

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

export module zl69.assembler;

import zl69.config;
import zl69.opcodes;

export namespace zl69::assembler {
    using zl69::config::Addr;
    using zl69::config::Byte;
    using zl69::config::MEMORY_SIZE;
    using zl69::config::NUM_REGISTERS;
    using zl69::config::Word;
    using zl69::opcodes::OpCode;
    using zl69::opcodes::from_mnemonic;

    struct AssembledProgram {
        std::vector<Byte> bytes;
        std::unordered_map<std::string, Addr> labels;
    };

    namespace detail {
        inline std::string trim(std::string_view sv) {
            std::size_t start = 0;
            while (start < sv.size() && std::isspace(static_cast<unsigned char>(sv[start]))) {
                ++start;
            }
            std::size_t end = sv.size();
            while (end > start && std::isspace(static_cast<unsigned char>(sv[end - 1]))) {
                --end;
            }
            return std::string(sv.substr(start, end - start));
        }

        inline std::string to_upper(std::string s) {
            for (char& c : s) {
                c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            }
            return s;
        }

        inline std::string strip_comment(const std::string& line) {
            auto pos = line.find(';');
            if (pos == std::string::npos) {
                return line;
            }
            return line.substr(0, pos);
        }

        inline std::vector<std::string> tokenize(const std::string& line) {
            std::istringstream iss(line);
            std::vector<std::string> tokens;
            std::string tok;
            while (iss >> tok) {
                tokens.push_back(tok);
            }
            return tokens;
        }

        inline std::size_t parse_register(const std::string& raw) {
            std::string reg = to_upper(raw);
            if (reg.size() < 2 || reg[0] != 'R') {
                throw std::runtime_error("Error de ensamblado: registro invalido '" + raw + "'");
            }
            std::string num_part = reg.substr(1);
            std::size_t idx = 0;
            try {
                idx = static_cast<std::size_t>(std::stoul(num_part, nullptr, 16));
            } catch (...) {
                throw std::runtime_error("Error de ensamblado: indice de registro invalido '" + raw + "'");
            }
            if (idx >= NUM_REGISTERS) {
                throw std::runtime_error("Error de ensamblado: registro fuera de rango '" + raw + "'");
            }
            return idx;
        }

        inline void append_byte(std::vector<Byte>& out, Byte b) {
            if (out.size() + 1 > MEMORY_SIZE) {
                throw std::runtime_error("Error de ensamblado: programa excede memoria de 4096 bytes");
            }
            out.push_back(b);
        }

        inline void append_word(std::vector<Byte>& out, Word w) {
            if (out.size() + sizeof(Word) > MEMORY_SIZE) {
                throw std::runtime_error("Error de ensamblado: programa excede memoria de 4096 bytes");
            }
            Byte buf[sizeof(Word)];
            std::memcpy(buf, &w, sizeof(Word));
            out.insert(out.end(), buf, buf + sizeof(Word));
        }

        inline void append_addr(std::vector<Byte>& out, Addr a) {
            if (out.size() + sizeof(Addr) > MEMORY_SIZE) {
                throw std::runtime_error("Error de ensamblado: programa excede memoria de 4096 bytes");
            }
            Byte buf[sizeof(Addr)];
            std::memcpy(buf, &a, sizeof(Addr));
            out.insert(out.end(), buf, buf + sizeof(Addr));
        }
    } // namespace detail

    inline AssembledProgram assemble(const std::string& source) {
        using namespace detail;

        struct ParsedLine {
            int line_no;
            Addr address;
            std::vector<std::string> tokens;
        };

        std::istringstream input(source);
        std::string raw_line;
        std::vector<ParsedLine> parsed;
        std::unordered_map<std::string, Addr> labels;

        Addr current_addr = 0;
        int line_no = 0;

        // Primera pasada: registrar etiquetas y calcular direcciones
        while (std::getline(input, raw_line)) {
            ++line_no;
            std::string clean = trim(strip_comment(raw_line));
            if (clean.empty()) {
                continue;
            }

            auto tokens = tokenize(clean);
            if (tokens.empty()) {
                continue;
            }

            std::string first_upper = to_upper(tokens[0]);
            if (first_upper == "LBL") {
                if (tokens.size() < 2) {
                    throw std::runtime_error("Linea " + std::to_string(line_no) + ": LBL requiere un nombre de etiqueta");
                }
                std::string label_name = to_upper(tokens[1]);
                if (labels.contains(label_name)) {
                    throw std::runtime_error("Linea " + std::to_string(line_no) + ": etiqueta duplicada '" + label_name + "'");
                }
                labels[label_name] = current_addr;
                continue;
            }

            auto op_opt = from_mnemonic(first_upper);
            if (!op_opt.has_value()) {
                throw std::runtime_error("Linea " + std::to_string(line_no) + ": instruccion desconocida '" + tokens[0] + "'");
            }

            OpCode op = *op_opt;
            std::size_t instr_size = 1;
            if (op == OpCode::PUSH) {
                instr_size = 1 + sizeof(Word);
            } else if (op == OpCode::JMP || op == OpCode::JNZ || op == OpCode::JZ || op == OpCode::GSB) {
                instr_size = 1 + sizeof(Addr);
            } else if (op == OpCode::PUSHR || op == OpCode::POPR) {
                instr_size = 1 + 1;
            }

            if (static_cast<std::size_t>(current_addr) + instr_size > MEMORY_SIZE) {
                throw std::runtime_error("Linea " + std::to_string(line_no) + ": programa excede memoria de 4096 bytes");
            }

            parsed.push_back(ParsedLine{line_no, current_addr, std::move(tokens)});
            current_addr = static_cast<Addr>(current_addr + instr_size);
        }

        // Segunda pasada: emitir bytes y resolver etiquetas
        AssembledProgram result;
        result.labels = labels;

        for (const auto& item : parsed) {
            std::string mn = to_upper(item.tokens[0]);
            OpCode op = *from_mnemonic(mn);
            append_byte(result.bytes, static_cast<Byte>(op));

            switch (op) {
                case OpCode::PUSH: {
                    if (item.tokens.size() < 2) {
                        throw std::runtime_error("Linea " + std::to_string(item.line_no) + ": PUSH requiere un valor numerico");
                    }
                    try {
                        std::size_t idx = 0;
                        Word val = std::stod(item.tokens[1], &idx);
                        if (idx != item.tokens[1].size()) {
                            throw std::runtime_error("numero invalido");
                        }
                        append_word(result.bytes, val);
                    } catch (...) {
                        throw std::runtime_error("Linea " + std::to_string(item.line_no) + ": operando numerico invalido '" + item.tokens[1] + "'");
                    }
                    break;
                }
                case OpCode::JMP:
                case OpCode::JNZ:
                case OpCode::JZ:
                case OpCode::GSB: {
                    if (item.tokens.size() < 2) {
                        throw std::runtime_error("Linea " + std::to_string(item.line_no) + ": " + mn + " requiere etiqueta o direccion");
                    }
                    std::string target = to_upper(item.tokens[1]);
                    if (labels.contains(target)) {
                        append_addr(result.bytes, labels[target]);
                    } else {
                        try {
                            int base = (target.size() > 2 && target[0] == '0' && target[1] == 'X') ? 16 : 10;
                            unsigned long addr_val = std::stoul(target, nullptr, base);
                            if (addr_val >= MEMORY_SIZE) {
                                throw std::runtime_error("direccion fuera de rango");
                            }
                            append_addr(result.bytes, static_cast<Addr>(addr_val));
                        } catch (...) {
                            throw std::runtime_error("Linea " + std::to_string(item.line_no) + ": etiqueta o direccion no encontrada '" + item.tokens[1] + "'");
                        }
                    }
                    break;
                }
                case OpCode::PUSHR:
                case OpCode::POPR: {
                    if (item.tokens.size() < 2) {
                        throw std::runtime_error("Linea " + std::to_string(item.line_no) + ": " + mn + " requiere un registro (R00..R1F)");
                    }
                    std::size_t reg_idx = parse_register(item.tokens[1]);
                    append_byte(result.bytes, static_cast<Byte>(reg_idx));
                    break;
                }
                default:
                    break;
            }
        }

        return result;
    }
}
