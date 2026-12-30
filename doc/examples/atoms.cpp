#include <Qilarium.hpp>
#include <iostream>

int main() {
    qilarium::controllers::EngineController engine{};
    qilarium::assets::atomic::AtomicController atoms{engine};
    atoms.integer();
    atoms.use(qilarium::assets::atomic::operations::AddOperationAtomic{});
    const auto tree = engine.parse("20 + 22");
    std::cout << engine.eval(*tree).asInt() << '\n';
}
