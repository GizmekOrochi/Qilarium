#include <Qilarium.hpp>
#include <iostream>
#include <sstream>

int main() {
    qilarium::language::Language language{
        qilarium::language::standardLanguage()};
    std::ostringstream stream{};
    auto vm = language.interpreter();
    vm->setOutput(stream);
    vm->run({"a", "first.qlm", "int n = 6; print(n);"});
    auto result = vm->run({"b", "second.qlm", "n * 7;"});
    std::cout << stream.str() << result.asInt() << '\n';
}
