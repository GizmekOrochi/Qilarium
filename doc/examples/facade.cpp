#include <Qilarium.hpp>
#include <iostream>

int main() {
    namespace q = qilarium::language;
    q::Language base{q::standardLanguage()};
    auto branch = base.fork();
    q::LanguageReflection edits{base.history()};
    auto version = edits.set(0, "int", "size", 8);
    branch.activate(version);
    qilarium::source::Source query{"size", "size.qlm", "sizeof(int);"};
    std::cout << base.interpreter()->run(query).asInt() << ' '
              << branch.interpreter()->run(query).asInt() << '\n';
}
