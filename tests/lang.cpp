// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#include <cstdlib>
#include <iostream>
#include <jcl/java.lang/Boolean.hpp>
#include <jcl/java.lang/Character.hpp>
#include <jcl/java.lang/Integer.hpp>
#include <jcl/java.lang/Long.hpp>
#include <type_traits>

namespace {

class LangTests {
public:
    static void run();

private:
    static void check(bool result, const char* description)
    {
        if (!result) {
            std::cerr << description << '\n';
            std::exit(EXIT_FAILURE);
        }
    }

    template<class Action>
    static void rejects(Action action, const char* description)
    {
        try {
            action();
        } catch (const jcl::java::lang::NumberFormatException&) {
            return;
        }
        check(false, description);
    }
};

void LangTests::run()
{
    using namespace jcl::java::lang;

    static_assert(std::is_abstract<Number>::value, "Java Number must stay abstract");
    static_assert(!std::is_base_of<Object, Number>::value, "Number is an independent interface");
    static_assert(!std::is_final<Object>::value && !std::is_final<Number>::value &&
                  !std::is_final<NumberFormatException>::value, "Java extensible types");
    static_assert(std::is_final<Boolean>::value && std::is_final<Character>::value &&
                  std::is_final<Integer>::value && std::is_final<Long>::value, "Java final wrappers");
    const Object first;
    const Object second;
    check(first.equals(first) && !first.equals(second) && !first.equals(nullptr), "Object identity");
    check(first.toString().find(u"java.lang.Object@") == 0, "Object default text");
    const Object& object = Integer{42};
    check(object.equals(Integer{42}) && !object.equals(Long{42}) && object.hashCode() == 42 &&
          object.toString() == u"42", "Integer Object dispatch and equality");
    check(Boolean{true}.equals(Boolean{true}) && !Boolean{true}.equals(nullptr), "Boolean equality");
    check(Character{u'a'}.equals(Character{u'a'}) && Character{u'a'}.toString() == u"a", "Character value");
    const NumberFormatException error{"invalid"};
    check(dynamic_cast<const NumberFormatException*>(&static_cast<const Object&>(error)) == &error,
          "Exceptions derive from Object");
    const Long longBox{INT64_C(0x180008080)};
    const Number& wide = longBox;
    check(wide.longValue() == INT64_C(0x180008080) && wide.intValue() == INT32_C(-2147450752),
          "Long dispatched narrowing");
    check(wide.shortValue() == -32640 && wide.byteValue() == -128, "Number defaults");
    const Integer intBox{16777219};
    const Number& narrow = intBox;
    check(narrow.intValue() == 16777219 && narrow.longValue() == 16777219, "Integer widening");
    check(narrow.doubleValue() == 16777219.0 && narrow.floatValue() == 16777220.0f, "Integer float rounding");
    check(Long{INT64_C(9007199254740993)}.doubleValue() == 9007199254740992.0, "Long double tie to even");
    check(Long{INT64_C(-9007199254740995)}.doubleValue() == -9007199254740996.0, "negative Long double rounding");
    check(Long{Long::MAX_VALUE}.floatValue() == 9223372036854775808.0f, "Long maximum float rounding");
    check(intBox.compareTo(Integer{2}) == 1 && intBox.hashCode() == 16777219, "Integer instance utilities");
    check(longBox.toString() == Long::toString(wide.longValue()) && longBox.hashCode() == Long::hashCode(wide.longValue()),
          "Long instance utilities");

    const std::int32_t* volatile exportedConstant = &Integer::MAX_VALUE;
    check(*exportedConstant == 2147483647, "Integer.MAX_VALUE address");
    check(Boolean::parseBoolean(u"tRuE") && !Boolean::parseBoolean(nullptr), "Boolean parsing");
    check(!Boolean::parseBoolean(std::u16string{u't', u'r', u'u', u'e', u'\0'}), "Boolean embedded NUL");
    check(!Boolean::parseBoolean(u" true") && !Boolean::parseBoolean(u"false"), "Boolean exact match");
    check(Boolean::hashCode(false) == 1237 && Boolean::hashCode(true) == 1231, "Boolean hashes");
    check(Boolean::toString(false) == u"false" && Boolean::compare(true, false) == 1, "Boolean utilities");

    check(Character::digit(U'\U0001D7E1', 10) == 9, "supplementary mathematical digit");
    check(Character::digit(U'\uFF3A', 36) == 35 && Character::digit(U'\uFF21', 10) == -1, "fullwidth letters");
    check(Character::digit(0x110000, 10) == -1 && Character::digit(-1, 10) == -1, "invalid code points");
    check(Character::digit(U'\u00B2', 10) == -1 && Character::forDigit(36, 36) == u'\0', "invalid digits");
    check(Character::digit(U'9', 37) == -1 && Character::forDigit(15, 16) == u'f', "radix conversion");

    check(Integer::parseInt(u"-2147483648") == Integer::MIN_VALUE, "minimum int");
    check(Integer::parseInt(u"+\uFF12\u0661") == 21, "mixed-script UTF-16 digits");
    check(Integer::parseInt(u"-0") == 0 && Integer::parseInt(u"-80000000", 16) == Integer::MIN_VALUE, "signed int");
    check(Integer::toString(Integer::MIN_VALUE, 16) == u"-80000000", "negative hex");
    check(Integer::toString(42, 1) == u"42" && Integer::toString(0, 2) == u"0", "decimal fallback");
    check(Integer::hashCode(-42) == -42 && Integer::compare(Integer::MIN_VALUE, Integer::MAX_VALUE) == -1,
          "Integer utilities");

    rejects([] { Integer::parseInt(u"2147483648"); }, "positive int overflow");
    rejects([] { Integer::parseInt(u"-2147483649"); }, "negative int overflow");
    rejects([] { Integer::parseInt(u""); }, "empty int");
    rejects([] { Integer::parseInt(u"+"); }, "sign only");
    rejects([] { Integer::parseInt(u"1", 37); }, "invalid radix");
    rejects([] { Integer::parseInt(u" 1"); }, "leading whitespace");
    rejects([] { Integer::parseInt(u"0x1", 16); }, "radix prefix");
    rejects([] { Integer::parseInt(u"\U0001D7E1"); }, "Java signed parsing reads UTF-16 code units");
    rejects([] { Integer::parseInt(std::u16string{u'1', u'\0', u'2'}); }, "embedded NUL int");
    rejects([] { Integer::parseInt(nullptr); }, "null int");

    check(Long::parseLong(u"9223372036854775807") == Long::MAX_VALUE, "maximum long");
    check(Long::compare(Long::MAX_VALUE, Long::MIN_VALUE) == 1 && Long::hashCode(-1) == 0, "Long utilities");
    check(Long::hashCode(Long::MIN_VALUE) == Integer::MIN_VALUE, "signed Long hash");
    rejects([] { Long::parseLong(u"9223372036854775808"); }, "positive long overflow");
    rejects([] { Long::parseLong(u"-9223372036854775809"); }, "negative long overflow");
    rejects([] { Long::parseLong(std::u16string{u'1', u'2', u'\0'}); }, "embedded NUL long");
    rejects([] { Long::parseLong(nullptr); }, "null long");

    for (int radix = Character::MIN_RADIX; radix <= Character::MAX_RADIX; ++radix) {
        for (const auto value : {Long::MIN_VALUE, std::int64_t{0}, Long::MAX_VALUE}) {
            check(Long::parseLong(Long::toString(value, radix), radix) == value, "long radix round trip");
        }
        for (const auto value : {Integer::MIN_VALUE, std::int32_t{0}, Integer::MAX_VALUE}) {
            check(Integer::parseInt(Integer::toString(value, radix), radix) == value, "int radix round trip");
        }
    }
}

} // namespace

int main()
{
    LangTests::run();
}
