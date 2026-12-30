#include <Qilarium.hpp>
#include <iostream>

int main() {
    namespace q = qilarium::language;
    q::Language lang{q::standardLanguage()};
    auto rules = lang.history().prepare(lang.head());
    auto report = q::inspect({"demo", "demo.qlm",
        "language.grammar.add(\"repeat\"); repeat 2 times { print(7); }"},
        *rules);
    std::cout << report.root.kind << ' ' << report.deferred << '\n';
}
