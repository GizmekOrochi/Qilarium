#include <Qilarium.hpp>
#include <iostream>

int main() {
    namespace q = qilarium::language;
    q::Language lang{q::standardLanguage()};
    auto first = lang.interpreter();
    auto second = lang.interpreter();
    first->run({"a", "a.qlm", "int x = 4; language.types.int.size = 8;"});
    second->run({"b", "b.qlm", "int x = 9;"});
    std::cout << first->program().get("x").asInt() << ' '
              << second->program().get("x").asInt() << '\n';
    std::cout << first->version() << ' ' << second->version() << '\n';
}
