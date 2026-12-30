#include <Qilarium.hpp>
#include <iostream>

int main() {
    namespace q = qilarium::language;
    q::Language language{q::standardLanguage()};
    auto vm = language.interpreter();
    vm->addModule({"math", "math.qlm",
                   "export int twice(int x) { return x * 2; }"});
    auto result = vm->run({"entry", "app.qlm",
                           "import \"math\"; twice(21);"});
    std::cout << result.asInt() << '\n';
}
