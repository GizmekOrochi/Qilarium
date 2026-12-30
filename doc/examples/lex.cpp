#include <Qilarium.hpp>
#include <iostream>

int main() {
    qilarium::controllers::EngineController engine{};
    engine.keyword("if");
    engine.symbol("+");
    const auto tokens = engine.tokenize("if x + 1");
    std::cout << tokens.size() << " tokens including End\n";
    for (const auto& t : tokens) {
        if (!t.text.empty()) std::cout << t.text << '\n';
    }
}
