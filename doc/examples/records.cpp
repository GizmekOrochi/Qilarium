#include <Qilarium.hpp>
#include <iostream>

int main() {
    namespace q = qilarium::language;
    q::Language lang{q::standardLanguage()};
    auto vm = lang.interpreter();
    vm->run({"demo", "demo.qlm",
        "language.grammar.add(\"repeat\"); repeat 2 times { 1; }"});
    const auto& tree = vm->tree();
    for (q::InterpretationId i = 0; i < tree.size(); ++i) {
        const auto& record = tree.get(i);
        std::cout << i << " V" << record.entryVersion
                  << " -> V" << record.exitVersion << '\n';
    }
}
