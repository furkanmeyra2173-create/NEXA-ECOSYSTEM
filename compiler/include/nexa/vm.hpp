#pragma once
#include "nexa/bytecode.hpp"
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <variant>
#include <vector>
namespace nexa {
using RuntimeValue = std::variant<std::monostate, std::int64_t, double, bool, std::string>;
struct RuntimeError { std::string function; std::size_t line{1}; std::size_t column{1}; std::string message; };
struct VMResult {
    bool success{false};
    RuntimeValue value;
    std::vector<RuntimeError> errors;
};
class VirtualMachine {
public:
    explicit VirtualMachine(std::size_t instruction_limit = 1000000,
                            std::size_t recursion_limit = 256,
                            std::size_t values_per_frame_limit = 65536);
    [[nodiscard]] VMResult execute(const BytecodeProgram& program, std::ostream& output) const;
private:
    std::size_t instruction_limit_;
    std::size_t recursion_limit_;
    std::size_t values_per_frame_limit_;
};
[[nodiscard]] std::string format_runtime_value(const RuntimeValue& value);
}
