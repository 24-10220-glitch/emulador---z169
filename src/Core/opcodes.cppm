module;

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

export module zl69.opcodes;

export namespace zl69::opcodes {
    enum class OpCode : std::uint8_t {
        NOP   = 0x00,
        HALT  = 0x01,
        PUSH  = 0x02,
        POP   = 0x03,
        SWAP  = 0x04,
        DUP   = 0x05,
        CLR   = 0x06,
        ADD   = 0x10,
        SUB   = 0x11,
        MUL   = 0x12,
        DIV   = 0x13,
        JMP   = 0x20,
        JNZ   = 0x21,
        JZ    = 0x22,
        GSB   = 0x23,
        RTN   = 0x24,
        PUSHR = 0x30,
        POPR  = 0x31
    };

    inline std::string to_string(OpCode op) {
        switch (op) {
            case OpCode::NOP:   return "NOP";
            case OpCode::HALT:  return "HALT";
            case OpCode::PUSH:  return "PUSH";
            case OpCode::POP:   return "POP";
            case OpCode::SWAP:  return "SWAP";
            case OpCode::DUP:   return "DUP";
            case OpCode::CLR:   return "CLR";
            case OpCode::ADD:   return "ADD";
            case OpCode::SUB:   return "SUB";
            case OpCode::MUL:   return "MUL";
            case OpCode::DIV:   return "DIV";
            case OpCode::JMP:   return "JMP";
            case OpCode::JNZ:   return "JNZ";
            case OpCode::JZ:    return "JZ";
            case OpCode::GSB:   return "GSB";
            case OpCode::RTN:   return "RTN";
            case OpCode::PUSHR: return "PUSHR";
            case OpCode::POPR:  return "POPR";
            default:            return "UNKNOWN";
        }
    }

    inline std::optional<OpCode> from_mnemonic(std::string_view m) {
        if (m == "NOP")   return OpCode::NOP;
        if (m == "HALT")  return OpCode::HALT;
        if (m == "PUSH")  return OpCode::PUSH;
        if (m == "POP")   return OpCode::POP;
        if (m == "SWAP")  return OpCode::SWAP;
        if (m == "DUP")   return OpCode::DUP;
        if (m == "CLR")   return OpCode::CLR;
        if (m == "ADD")   return OpCode::ADD;
        if (m == "SUB")   return OpCode::SUB;
        if (m == "MUL")   return OpCode::MUL;
        if (m == "DIV")   return OpCode::DIV;
        if (m == "JMP")   return OpCode::JMP;
        if (m == "JNZ")   return OpCode::JNZ;
        if (m == "JZ")    return OpCode::JZ;
        if (m == "GSB")   return OpCode::GSB;
        if (m == "RTN")   return OpCode::RTN;
        if (m == "PUSHR") return OpCode::PUSHR;
        if (m == "POPR")  return OpCode::POPR;
        return std::nullopt;
    }
}