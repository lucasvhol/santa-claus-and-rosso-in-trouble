#include "hooks/x86_disasm_min.hpp"

namespace scit::hooks {

namespace {

bool IsLegacyPrefix(uint8_t b) {
    switch (b) {
    case 0xF0: case 0xF2: case 0xF3:
    case 0x2E: case 0x36: case 0x3E: case 0x26: case 0x64: case 0x65:
    case 0x66: case 0x67:
        return true;
    default:
        return false;
    }
}

size_t ModRmLength(const uint8_t* p, size_t remaining, bool addr16) {
    if (remaining < 1) return 0;
    const uint8_t modrm = p[0];
    const uint8_t mod = (modrm >> 6) & 3;
    const uint8_t rm = modrm & 7;
    size_t len = 1;

    if (addr16) {
        if (mod == 0 && rm == 6) len += 2;
        else if (mod == 1) len += 1;
        else if (mod == 2) len += 2;
        return (len <= remaining) ? len : 0;
    }

    if (mod != 3 && rm == 4) {
        if (remaining < 2) return 0;
        const uint8_t sib = p[1];
        len += 1;
        const uint8_t base = sib & 7;
        if (mod == 0 && base == 5) len += 4;
    }

    if (mod == 0 && rm == 5) len += 4;
    else if (mod == 1) len += 1;
    else if (mod == 2) len += 4;

    return (len <= remaining) ? len : 0;
}

} // namespace

size_t DecodeX86InstructionLength(const uint8_t* code, size_t max_bytes) {
    if (!code || max_bytes == 0) return 0;
    size_t pos = 0;
    bool op16 = false;
    bool addr16 = false;

    while (pos < max_bytes && IsLegacyPrefix(code[pos])) {
        if (code[pos] == 0x66) op16 = true;
        if (code[pos] == 0x67) addr16 = true;
        ++pos;
    }
    if (pos >= max_bytes) return 0;

    const uint8_t op = code[pos++];
    const size_t immOpSize = op16 ? 2 : 4;

    // 2-byte opcode (0x0F ...)
    if (op == 0x0F) {
        if (pos >= max_bytes) return 0;
        const uint8_t op2 = code[pos++];
        // Jcc rel32 (0x80..0x8F)
        if (op2 >= 0x80 && op2 <= 0x8F) {
            return (pos + immOpSize <= max_bytes) ? (pos + immOpSize) : 0;
        }
        // SSE/SSE2/CMOV/SETcc/BT* with ModR/M
        if ((op2 >= 0x10 && op2 <= 0x17) ||
            (op2 >= 0x28 && op2 <= 0x2F) ||
            (op2 >= 0x40 && op2 <= 0x4F) ||
            (op2 >= 0x50 && op2 <= 0x6F) ||
            (op2 >= 0x90 && op2 <= 0x9F) ||
            op2 == 0xAF || op2 == 0xB6 || op2 == 0xB7 || op2 == 0xBE || op2 == 0xBF) {
            size_t m = ModRmLength(code + pos, max_bytes - pos, addr16);
            return m ? (pos + m) : 0;
        }
        if (op2 == 0xBA) { // BT/BTS/BTR/BTC imm8
            size_t m = ModRmLength(code + pos, max_bytes - pos, addr16);
            return (m && pos + m + 1 <= max_bytes) ? (pos + m + 1) : 0;
        }
        return 0;
    }

    // Single-byte no-operand instructions
    if (op == 0x90 || op == 0xC3 || op == 0xCC || op == 0xC9 ||
        (op >= 0x40 && op <= 0x5F) || op == 0x60 || op == 0x61 || op == 0x9C || op == 0x9D) {
        return pos;
    }

    // PUSH imm32 / imm8
    if (op == 0x68) return (pos + immOpSize <= max_bytes) ? (pos + immOpSize) : 0;
    if (op == 0x6A) return (pos + 1 <= max_bytes) ? (pos + 1) : 0;

    // RET imm16
    if (op == 0xC2) return (pos + 2 <= max_bytes) ? (pos + 2) : 0;

    // MOV r32, imm32 (0xB8..0xBF) / MOV r8, imm8 (0xB0..0xB7)
    if (op >= 0xB0 && op <= 0xB7) return (pos + 1 <= max_bytes) ? (pos + 1) : 0;
    if (op >= 0xB8 && op <= 0xBF) return (pos + immOpSize <= max_bytes) ? (pos + immOpSize) : 0;

    // Short Jcc / JMP rel8
    if ((op >= 0x70 && op <= 0x7F) || op == 0xEB) {
        return (pos + 1 <= max_bytes) ? (pos + 1) : 0;
    }

    // CALL rel32 / JMP rel32
    if (op == 0xE8 || op == 0xE9) {
        return (pos + immOpSize <= max_bytes) ? (pos + immOpSize) : 0;
    }

    // Standard ALU / MOV / LEA / TEST / XCHG with ModR/M
    if ((op <= 0x3B && (op & 7) <= 3) ||
        (op >= 0x84 && op <= 0x8B) ||
        op == 0x8D || op == 0x8F || op == 0xD1 || op == 0xD3 || op == 0xFE || op == 0xFF) {
        size_t m = ModRmLength(code + pos, max_bytes - pos, addr16);
        return m ? (pos + m) : 0;
    }

    // Group 1 / C0 / C1 / C6 / C7 / F6 / F7 with immediate
    if (op == 0x80 || op == 0x82 || op == 0x83 || op == 0xC0 || op == 0xC1 || op == 0xC6) {
        size_t m = ModRmLength(code + pos, max_bytes - pos, addr16);
        return (m && pos + m + 1 <= max_bytes) ? (pos + m + 1) : 0;
    }
    if (op == 0x81 || op == 0xC7) {
        size_t m = ModRmLength(code + pos, max_bytes - pos, addr16);
        return (m && pos + m + immOpSize <= max_bytes) ? (pos + m + immOpSize) : 0;
    }
    if (op == 0xF6 || op == 0xF7) {
        if (pos >= max_bytes) return 0;
        const uint8_t reg = (code[pos] >> 3) & 7;
        size_t m = ModRmLength(code + pos, max_bytes - pos, addr16);
        if (!m) return 0;
        if (reg == 0 || reg == 1) { // TEST r/m, imm
            size_t imm = (op == 0xF6) ? 1 : immOpSize;
            return (pos + m + imm <= max_bytes) ? (pos + m + imm) : 0;
        }
        return pos + m;
    }

    // AL/EAX + imm
    if ((op & 7) == 4 && op <= 0x3C) return (pos + 1 <= max_bytes) ? (pos + 1) : 0;
    if ((op & 7) == 5 && op <= 0x3D) return (pos + immOpSize <= max_bytes) ? (pos + immOpSize) : 0;
    if (op == 0xA8) return (pos + 1 <= max_bytes) ? (pos + 1) : 0;
    if (op == 0xA9) return (pos + immOpSize <= max_bytes) ? (pos + immOpSize) : 0;

    // A0..A3 MOV moffs
    if (op >= 0xA0 && op <= 0xA3) {
        size_t moff = addr16 ? 2 : 4;
        return (pos + moff <= max_bytes) ? (pos + moff) : 0;
    }

    return 0;
}

size_t MeasurePrologueBytes(const uint8_t* code, size_t min_bytes) {
    size_t total = 0;
    while (total < min_bytes) {
        size_t len = DecodeX86InstructionLength(code + total, 15);
        if (len == 0) return 0;
        total += len;
    }
    return total;
}

} // namespace scit::hooks
