#include <Qilarium.hpp>
#include <iostream>

int main() {
    const auto definition = qilarium::language::standardLanguage();
    std::cout << definition.features().size() << " features\n";
    const auto& feature = definition.get("increment");
    for (const auto& id : feature.dependencies)
        std::cout << id << '\n';
}
