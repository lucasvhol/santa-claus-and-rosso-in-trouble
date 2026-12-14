#pragma once

#include <cstddef>
#include <cstdint>

namespace scit::hooks {

// Returns the length in bytes of a single x86-32 instruction at `code`,
// or 0 if the instruction is unsupported/invalid for safe prologue relocation.
size_t DecodeX86InstructionLength(const uint8_t* code, size_t max_bytes = 15);

// Returns total byte length >= min_bytes of whole instructions at `code`,
// or 0 if relocation cannot be performed safely.
size_t MeasurePrologueBytes(const uint8_t* code, size_t min_bytes = 5);

} // namespace scit::hooks
