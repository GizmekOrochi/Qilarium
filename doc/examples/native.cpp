#include <Qilarium.hpp>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>

int main() {
    namespace q = qilarium;
    namespace l = qilarium::language;
    auto all = l::standardLanguage().features();
    auto descriptor =
        std::make_shared<q::controllers::EngineFeature>("host.isEven");
    l::Feature feature{descriptor, {"call", "bool", "int"}, {}};
    feature.install = [](l::BuildContext& c,
                         const q::controllers::EngineFeature&) {
        c.essentials().functionRegistry().native(
            "isEven", [](const q::ast::NodeList& args,
                         q::runtime::RuntimeContext& ctx) {
                if (args.size() != 1)
                    throw std::invalid_argument("isEven expects one integer");
                const auto n = ctx.eval(*args.at(0)).asInt64();
                return q::runtime::Value::boolean(n % 2 == 0);
            });
    };
    all.emplace("host.isEven", std::move(feature));
    l::Language lang{l::LanguageDefinition{std::move(all)}};
    auto vm = lang.interpreter();
    auto result = vm->run({"test", "test.qlm", "isEven(20 + 22);"});
    std::cout << result.toString() << '\n';
}
