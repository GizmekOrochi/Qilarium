/**
 * @file reflection_tests.cpp
 * @brief Property lookup, validation and object lifetime tests.
 */
#include "tester.hpp"
#include "qilarium/engine/foundation/Reflectable.hpp"

namespace {

using qilarium::reflection::Reflectable;

/// @brief Checks that the requested failure occurred.
template <class Error, class Fn>
bool fails(Fn fn) {
    try {
        fn();
    } catch (const Error &) {
        return true;
    }
    return false;
}

/// @brief A draft with independent owned properties.
struct Draft : Reflectable {
    /// @brief Registers properties using value semantics.
    Draft() {
        property("size", std::size_t{4});
        property("signed", true);
    }

    using Reflectable::property;
};

/// @brief Exposes actual members and a computed value.
struct Live : Reflectable {
    int width{4};
    std::string label{"int"};

    /// @brief Maps the member pointers onto the instance being visited.
    void reflect(Properties &p) const override {
        p("width", &Live::width);
        p("label", &Live::label);
        p.readOnly("double", width * 2);
    }
};

} // namespace

/// @brief Enumeration has stable order and returns independent strings.
TEST(Reflection, ListsOwnedProperties) {
    const Draft d{};
    auto keys{d.get()};
    CHECK((keys == std::vector<std::string>{"size", "signed"}));
    keys.clear();
    CHECK(d.get().size() == 2);
    CHECK(std::any_cast<bool>(d.get("signed")));
}

/// @brief An object with no properties has an empty name list.
TEST(Reflection, EmptyObject) {
    struct Empty : Reflectable {};

    Empty empty{};
    CHECK(empty.get().empty());
    CHECK(fails<std::out_of_range>([&] { (void)empty.get(""); }));
}

/// @brief Unrecognised names cannot insert new properties.
TEST(Reflection, RejectsUnknownName) {
    Draft d{};
    CHECK(fails<std::out_of_range>([&] { (void)d.get("missing"); }));
    CHECK(fails<std::out_of_range>([&] { d.set("missing", 42); }));
    CHECK(d.get().size() == 2);
}

/// @brief The type must match and registration must be valid.
TEST(Reflection, RejectsIncorrectTypesAndDeclarations) {
    Draft d{};
    CHECK(fails<std::invalid_argument>([&] { d.set("size", 8); }));
    CHECK(fails<std::invalid_argument>([&] { d.set("signed", {}); }));
    CHECK(fails<std::invalid_argument>([&] { d.property("", 3); }));
    CHECK(fails<std::invalid_argument>([&] { d.property("empty", {}); }));
    CHECK(fails<std::invalid_argument>([&] { d.property("size", true); }));
    CHECK(std::any_cast<std::size_t>(d.get("size")) == 4);
}

/// @brief The original and the copy have distinct storage.
TEST(Reflection, OwnedValuesSurviveCopyAndMove) {
    Draft original{};
    Draft copy{original};
    copy.set("size", std::size_t{8});
    Draft moved{std::move(copy)};
    CHECK(std::any_cast<std::size_t>(original.get("size")) == 4);
    CHECK(std::any_cast<std::size_t>(moved.get("size")) == 8);
}

/// @brief A live binding sees C++ writes and writes through to C++.
TEST(Reflection, FieldsAndComputedProperties) {
    Live live{};
    live.width = 3;
    Reflectable &view{live};
    CHECK(std::any_cast<int>(view.get("width")) == 3);
    view.set("width", 7);
    CHECK(live.width == 7);
    CHECK(std::any_cast<int>(view.get("double")) == 14);
    CHECK(fails<std::logic_error>([&] { view.set("double", 4); }));
    CHECK(fails<std::invalid_argument>([&] { view.set("width", false); }));
    CHECK(live.width == 7);
}

/// @brief A read of a string cannot mutate the underlying field.
TEST(Reflection, ReturnsCopies) {
    Live live{};
    auto value{live.get("label")};
    std::any_cast<std::string &>(value).clear();
    CHECK(live.label == "int");
}

/// @brief No pointer can refer back to a destroyed original after relocation.
TEST(Reflection, RebindsMembersAfterCopyAndRelocation) {
    std::vector<Live> copies{};
    {
        Live source{};
        copies.push_back(source);
        copies[0].set("label", std::string{"long"});
        CHECK(source.label == "int");
    }
    copies.reserve(64);
    CHECK(std::any_cast<std::string>(copies[0].get("label")) == "long");
    copies[0].set("width", 12);
    CHECK(copies[0].width == 12);
}

/// @brief Ambiguous declarations cannot commit a partial write.
TEST(Reflection, DuplicateLiveMemberIsRejectedBeforeWrite) {
    struct Duplicate : Live {
        /// @brief Introduces an intentional collision.
        void reflect(Properties &p) const override {
            Live::reflect(p);
            p("width", &Live::width);
        }
    } d{};

    CHECK(fails<std::logic_error>([&] { (void)d.get(); }));
    CHECK(fails<std::logic_error>([&] { d.set("width", 9); }));
    CHECK(d.width == 4);
}

namespace {

/// @brief Exercises all four registration styles against one change counter.
struct Observed : Reflectable {
    int field{1};
    int checked{2};
    int local{3};
    int changes{};
    mutable int declarations{};
    mutable int evaluations{};

    /// @brief Registering an owned setting is itself a change.
    Observed() {
        property("owned", 0);
    }

    using Reflectable::property;

    /// @brief Counts only successful changes, including computed setters.
    void changingProperty() override {
        ++changes;
    }

    /// @brief Declares a field, a validated binding and a temporary expression.
    void reflect(Properties &p) const override {
        ++declarations;
        p("field", &Observed::field);
        p.bind<Observed>(
            "checked",
            [](const auto &o) {
                ++o.evaluations;
                return o.checked;
            },
            [](auto &o, int value) {
                if (value < 0) {
                    throw std::invalid_argument("negative value");
                }
                o.checked = value;
            });
        p.access<Observed>("local", local * 2, [](auto &o, int value) { o.local = value / 2; });
        p.computed("readonly", [this] { return local + 1; });
    }
};

} // namespace

/// @brief Repeated lookups, including misses, do not replay the declaration pass.
TEST(Reflection, IndexedFieldsDoNotRebuildTheSchema) {
    Observed object{};
    CHECK(object.get().size() == 5);
    CHECK(object.evaluations == 0);
    for (int i{}; i != 128; ++i) {
        object.set("field", i);
        CHECK(std::any_cast<int>(object.get("field")) == i);
        object.set("checked", i);
        CHECK(std::any_cast<int>(object.get("checked")) == i);
        CHECK(std::any_cast<int>(object.get("owned")) == 0);
    }
    CHECK(fails<std::out_of_range>([&] { (void)object.get("absent"); }));
    CHECK(object.declarations == 1);
    CHECK(object.evaluations == 128);
}

/// @brief A successful write notifies exactly once, regardless of binding style.
TEST(Reflection, NotifiesAllSuccessfulWrites) {
    Observed object{};
    CHECK(object.changes == 1);
    object.set("owned", 7);
    CHECK(object.changes == 2);
    object.set("field", 8);
    CHECK(object.changes == 3);
    object.set("checked", 9);
    CHECK(object.changes == 4);
    object.set("local", 12);
    CHECK(object.changes == 5);
    CHECK(std::any_cast<int>(object.get("local")) == 12);
    CHECK(std::any_cast<int>(object.get("readonly")) == 7);
    CHECK(object.changes == 5);
}

/// @brief Invalid declarations, rejected writes and reads preserve the revision.
TEST(Reflection, RejectedWritesDoNotNotify) {
    Observed object{};
    CHECK(fails<std::invalid_argument>([&] { object.set("checked", -1); }));
    CHECK(fails<std::invalid_argument>([&] { object.set("field", false); }));
    CHECK(fails<std::invalid_argument>([&] { object.property("field", 2); }));
    CHECK(fails<std::logic_error>([&] { object.set("readonly", 3); }));
    CHECK(fails<std::out_of_range>([&] { object.set("absent", 2); }));
    CHECK(object.field == 1);
    CHECK(object.checked == 2);
    CHECK(object.changes == 1);
}

/// @brief Rehashing preserves order, slicing a view does not require null termination.
TEST(Reflection, IndexedOwnedPropertiesSurviveRehash) {
    Draft d{};
    for (int i{}; i < 2048; ++i) {
        d.property("setting" + std::to_string(i), i);
    }
    const auto names{d.get()};
    CHECK(names.size() == 2050);
    for (int i{}; i < 2048; ++i) {
        CHECK(names[i + 2] == "setting" + std::to_string(i));
        CHECK(std::any_cast<int>(d.get(names[i + 2])) == i);
    }
    const std::string_view view{"setting127-tail", 10};
    d.set(view, 8);
    CHECK(std::any_cast<int>(d.get("setting127")) == 8);
}

/// @brief Cached entries remain bound to the destination after copy, assignment and move.
TEST(Reflection, RebindsWarmedIndex) {
    Observed copy{};
    (void)copy.get();
    {
        Observed source{};
        (void)source.get();
        source.property("after", std::string{"late"});
        copy = source;
        copy.set("checked", 44);
        copy.set("field", 11);
        CHECK(source.checked == 2);
        CHECK(source.field == 1);
    }
    Observed moved{std::move(copy)};
    moved.set("field", 12);
    CHECK(moved.field == 12);
    CHECK(std::any_cast<int>(moved.get("checked")) == 44);
    CHECK(std::any_cast<std::string>(moved.get("after")) == "late");
}

/// @brief A collision with an inherited property is detected before invoking any callback.
TEST(Reflection, PreventsEarlyCollisionWithOwnedName) {
    struct Collision : Live {
        /// @brief Registers a colliding key before building the index.
        Collision() {
            property("width", 99);
        }
    } object{};

    CHECK(fails<std::logic_error>([&] { object.set("width", 40); }));
    CHECK(fails<std::logic_error>([&] { (void)object.get(); }));
    CHECK(object.width == 4);
}
