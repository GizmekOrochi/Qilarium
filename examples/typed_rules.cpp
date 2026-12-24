#include <NovaC.hpp>
#include <iostream>
#include <stdexcept>
#include <string>

int main() {
    using novac::parser::ParserContext;
    using novac::token::Token;

    novac::controllers::EngineController engine;
    engine.symbol("*");
    engine.symbol("!");

    // The first registration chooses int as the result type of "expr".
    engine.prefix<int>("expr", "$int", [](ParserContext &c) {
        return std::stoi(c.advance().text);
    });

    engine.infix<int>("expr", "*", 10, [](ParserContext &, int left, const Token &, int right) {
        return left * right;
    });

    // A higher precedence makes 7 * 3! bind as 7 * (3!).
    engine.postfix<int>("expr", "!", 20, [](ParserContext &, int n, const Token &) {
        if (n < 0 || n > 12)
            throw std::out_of_range("This example accepts factorials from 0 to 12");
        int result = 1;
        for (int i = 2; i <= n; ++i)
            result *= i;
        return result;
    });

    const int result = engine.parseAs<int>("7 * 3!", "expr");
    std::cout << "7 * 3! = " << result << '\n';
    return result == 42 ? 0 : 1;
}
