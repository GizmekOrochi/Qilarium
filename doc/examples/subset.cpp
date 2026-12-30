#include <Qilarium.hpp>
#include <iostream>

int main() {
    namespace q = qilarium::language;
    q::LanguageBuilder builder{};
    builder.add(q::features::integerLiteralFeature());
    builder.add(q::features::integerFeature());
    builder.add(q::features::arithmeticFeature());
    q::Language language{builder.build()};
    auto vm = language.interpreter();
    auto value = vm->run({"calc", "calc.qlm", "1 + 2 * 3;"});
    std::cout << value.asInt() << '\n';
}
