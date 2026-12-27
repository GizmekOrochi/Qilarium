// ========================================
// NovaC - C-like syntax test
// ========================================

struct Point {
    int x;
    int y;
};

enum Color {
    RED,
    GREEN,
    BLUE
};

int add(int a, int b) {
    return a + b;
}

int factorial(int n) {
    if (n <= 1) {
        return 1;
    }

    return n * factorial(n - 1);
}

int main() {

    // Primitive types
    print("=== Types ===");

    int a = 10;
    float b = 3.14;
    bool c = true;
    char d = 'A';
    string message = "Hello NovaC";
    const int MAX = 100;

    print(a);
    print(b);
    print(c);
    print(d);
    print(message);
    print(MAX);

    // Arithmetic operators
    print("=== Arithmetic ===");

    print(a + 5);
    print(a - 5);
    print(a * 5);
    print(a / 5);
    print(a % 3);
    print(-a);

    // Assignment operators
    print("=== Assignment ===");

    a += 5;
    a -= 2;
    a *= 2;
    a /= 2;
    a %= 10;

    print(a);

    // Increment and decrement
    print("=== Increment ===");

    a++;
    a--;
    ++a;
    --a;

    print(a);

    // Comparison operators
    print("=== Comparison ===");

    print(a == 3);
    print(a != 3);
    print(a > 0);
    print(a < 100);
    print(a >= 0);
    print(a <= 100);

    // Logical operators
    print("=== Logic ===");

    print(true && false);
    print(true || false);
    print(!true);

    // Bitwise operators
    print("=== Bitwise ===");

    print(12 & 10);
    print(12 | 10);
    print(12 ^ 10);
    print(~12);
    print(1 << 4);
    print(16 >> 2);

    // Conditional statements
    print("=== Conditions ===");

    if (a > 10) {
        print("Greater");
    } else if (a == 10) {
        print("Equal");
    } else {
        print("Smaller");
    }

    int result = a > 0 ? 1 : 0;

    print(result);

    // For loop
    print("=== For ===");

    for (int i = 0; i < 10; i++) {
        if (i == 3) {
            continue;
        }

        if (i == 7) {
            break;
        }

        print(i);
    }

    // While loop
    print("=== While ===");

    int j = 0;

    while (j < 5) {
        print(j);
        j++;
    }

    // Do-while loop
    print("=== Do while ===");

    do {
        print(j);
        j--;
    } while (j > 0);

    // Switch
    print("=== Switch ===");

    switch (a) {
        case 1:
            print("One");
            break;

        case 3:
            print("Three");
            break;

        default:
            print("Other");
            break;
    }

    // Functions and recursion
    print("=== Functions ===");

    print(add(20, 22));
    print(factorial(5));

    // Local scopes
    print("=== Scopes ===");

    int value = 10;

    {
        int value = 20;
        print(value);
    }

    print(value);

    // Arrays
    print("=== Arrays ===");

    int numbers[5];

    for (int i = 0; i < 5; i++) {
        numbers[i] = i * i;
    }

    for (int i = 0; i < 5; i++) {
        print(numbers[i]);
    }

    // Structures
    print("=== Structures ===");

    Point p;

    p.x = 10;
    p.y = 20;

    print(p.x);
    print(p.y);

    // Pointers
    print("=== Pointers ===");

    int target = 42;
    int* ptr = &target;

    print(*ptr);

    *ptr = 100;

    print(target);

    // Enumerations
    print("=== Enum ===");

    Color color = GREEN;

    print(color);

    // Explicit conversions
    print("=== Casts ===");

    float decimal = 12.75;
    int integer = (int)decimal;

    print(integer);

    print("=== ALL DONE ===");

    return 0;
}