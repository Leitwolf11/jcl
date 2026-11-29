// SPDX-FileCopyrightText: 2026 JCL's Contributors
// SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

#include <catch_amalgamated.hpp>
#include <jcl/java.lang/Boolean.hpp>
#include <jcl/java.lang/Byte.hpp>
#include <jcl/java.lang/Character.hpp>
#include <jcl/java.lang/Comparable.hpp>
#include <jcl/java.lang/Integer.hpp>
#include <jcl/java.lang/Long.hpp>
#include <jcl/java.lang/Short.hpp>
#include <type_traits>

namespace {

using namespace jcl::java::lang;

class OrderingChecks {
public:
    template<class T>
    static void compare(const Object& left, const T& right, int expected)
    {
        const auto* comparable = dynamic_cast<const Comparable<T>*>(&left);
        REQUIRE(comparable != nullptr);
        CHECK(comparable->compareTo(right) == expected);
    }
};

TEST_CASE("Object uses identity and dispatches wrapper overrides", "[object]")
{
    static_assert(std::is_abstract<Number>::value, "Java Number must stay abstract");
    static_assert(!std::is_base_of<Object, Number>::value, "Number is an independent interface");
    static_assert(!std::is_final<Object>::value && !std::is_final<Number>::value &&
                  !std::is_final<NumberFormatException>::value, "Java extensible types");
    static_assert(std::is_final<Boolean>::value && std::is_final<Character>::value &&
                  std::is_final<Integer>::value && std::is_final<Long>::value &&
                  std::is_final<Byte>::value && std::is_final<Short>::value, "Java final wrappers");

    const Object first;
    const Object second;
    CHECK(first.equals(first));
    CHECK_FALSE(first.equals(second));
    CHECK_FALSE(first.equals(nullptr));
    CHECK(first.toString().find(u"java.lang.Object@") == 0);

    const Object& object = Integer{42};
    CHECK(object.equals(Integer{42}));
    CHECK_FALSE(object.equals(Long{42}));
    CHECK(object.hashCode() == 42);
    CHECK(object.toString() == u"42");

    const NumberFormatException error{"invalid"};
    CHECK(dynamic_cast<const NumberFormatException*>(&static_cast<const Object&>(error)) == &error);
}

TEST_CASE("Boolean parses only case-insensitive true", "[boolean]")
{
    CHECK(Boolean{true}.equals(Boolean{true}));
    CHECK_FALSE(Boolean{true}.equals(nullptr));
    CHECK(Boolean::parseBoolean(u"tRuE"));
    CHECK_FALSE(Boolean::parseBoolean(nullptr));
    CHECK_FALSE(Boolean::parseBoolean(std::u16string{u't', u'r', u'u', u'e', u'\0'}));
    CHECK_FALSE(Boolean::parseBoolean(u" true"));
    CHECK_FALSE(Boolean::parseBoolean(u"false"));
    CHECK(Boolean::hashCode(false) == 1237);
    CHECK(Boolean::hashCode(true) == 1231);
    CHECK(Boolean::toString(false) == u"false");
    CHECK(Boolean::compare(true, false) == 1);
}

TEST_CASE("Character validates code points and radix", "[character]")
{
    static_assert(Character::MIN_RADIX == 2 && Character::MAX_RADIX == 36, "Constant-expression radix limits");
    const int* volatile maximum = &Character::MAX_RADIX;
    CHECK(*maximum == 36);
    CHECK(Character{u'a'}.equals(Character{u'a'}));
    CHECK(Character{u'a'}.toString() == u"a");
    CHECK(Character::digit(U'\U0001D7E1', 10) == 9);
    CHECK(Character::digit(U'\uFF3A', 36) == 35);
    CHECK(Character::digit(U'\uFF21', 10) == -1);
    CHECK(Character::digit(0x110000, 10) == -1);
    CHECK(Character::digit(-1, 10) == -1);
    CHECK(Character::digit(U'\u00B2', 10) == -1);
    CHECK(Character::forDigit(36, 36) == u'\0');
    CHECK(Character::digit(U'9', 37) == -1);
    CHECK(Character::forDigit(15, 16) == u'f');
}

TEST_CASE("Byte preserves signed 8-bit values and rejects overflow", "[byte][number]")
{
    const Byte byte{Byte::MIN_VALUE};
    const Number& number = byte;
    const std::int8_t* volatile maximum = &Byte::MAX_VALUE;
    CHECK(*maximum == 127);
    CHECK(Byte::SIZE == 8);
    CHECK(Byte::BYTES == 1);
    CHECK(number.byteValue() == -128);
    CHECK(number.shortValue() == -128);
    CHECK(number.intValue() == -128);
    CHECK(number.longValue() == -128);
    CHECK(number.floatValue() == -128.0f);
    CHECK(number.doubleValue() == -128.0);
    CHECK(byte.equals(Byte{-128}));
    CHECK_FALSE(byte.equals(Short{-128}));
    CHECK_FALSE(byte.equals(nullptr));
    CHECK(byte.hashCode() == -128);
    CHECK(byte.toString() == u"-128");
    CHECK(Byte::toString(127) == u"127");
    CHECK(Byte::compare(127, -128) == 255);

    CHECK(Byte::parseByte(u"-128") == Byte::MIN_VALUE);
    CHECK(Byte::parseByte(u"+\uFF17f", 16) == Byte::MAX_VALUE);
    CHECK(Byte::parseByte(std::u16string{u'\u0661', u'\u0662', u'\u0667'}) == 127);
    CHECK_THROWS_AS(Byte::parseByte(u"128"), NumberFormatException);
    CHECK_THROWS_AS(Byte::parseByte(std::u16string{u"-129"}), NumberFormatException);
    CHECK_THROWS_AS(Byte::parseByte(u"80", 16), NumberFormatException);
    CHECK_THROWS_AS(Byte::parseByte(u"1", 1), NumberFormatException);
    CHECK_THROWS_AS(Byte::parseByte(nullptr), NumberFormatException);
}

TEST_CASE("Short preserves signed 16-bit values and narrows through Number", "[short][number]")
{
    const Short value{-32640};
    const Number& number = value;
    const std::int16_t* volatile maximum = &Short::MAX_VALUE;
    CHECK(*maximum == 32767);
    CHECK(Short::SIZE == 16);
    CHECK(Short::BYTES == 2);
    CHECK(number.byteValue() == -128);
    CHECK(Short{-129}.byteValue() == 127);
    CHECK(number.shortValue() == -32640);
    CHECK(number.intValue() == -32640);
    CHECK(number.longValue() == -32640);
    CHECK(number.floatValue() == -32640.0f);
    CHECK(number.doubleValue() == -32640.0);
    CHECK(value.equals(Short{-32640}));
    CHECK_FALSE(value.equals(Integer{-32640}));
    CHECK(value.hashCode() == -32640);
    CHECK(value.toString() == u"-32640");
    CHECK(Short::toString(32767) == u"32767");
    CHECK(Short::compare(32767, -32768) == 65535);

    CHECK(Short::parseShort(u"-32768") == Short::MIN_VALUE);
    CHECK(Short::parseShort(u"+7FfF", 16) == Short::MAX_VALUE);
    CHECK(Short::parseShort(std::u16string{u"+\uFF12\u0661"}) == 21);
    CHECK_THROWS_AS(Short::parseShort(u"32768"), NumberFormatException);
    CHECK_THROWS_AS(Short::parseShort(std::u16string{u"-32769"}), NumberFormatException);
    CHECK_THROWS_AS(Short::parseShort(u"2147483648"), NumberFormatException);
    CHECK_THROWS_AS(Short::parseShort(u"1", 37), NumberFormatException);
    CHECK_THROWS_AS(Short::parseShort(std::u16string{u'1', u'\0', u'2'}), NumberFormatException);
    CHECK_THROWS_AS(Short::parseShort(u"\U0001D7E1"), NumberFormatException);
    CHECK_THROWS_AS(Short::parseShort(nullptr), NumberFormatException);
}

TEST_CASE("Integer parses signed text, rejecting invalid UTF-16 inputs", "[integer][number]")
{
    const std::int32_t* volatile maximum = &Integer::MAX_VALUE;
    CHECK(*maximum == 2147483647);
    CHECK(Integer::parseInt(u"-2147483648") == Integer::MIN_VALUE);
    CHECK(Integer::parseInt(u"+\uFF12\u0661") == 21);
    CHECK(Integer::parseInt(u"-0") == 0);
    CHECK(Integer::parseInt(u"-80000000", 16) == Integer::MIN_VALUE);
    CHECK(Integer::toString(Integer::MIN_VALUE, 16) == u"-80000000");
    CHECK(Integer::toString(42, 1) == u"42");
    CHECK(Integer::toString(0, 2) == u"0");
    CHECK(Integer::hashCode(-42) == -42);
    CHECK(Integer::compare(Integer::MIN_VALUE, Integer::MAX_VALUE) == -1);

    CHECK_THROWS_AS(Integer::parseInt(u"2147483648"), NumberFormatException);
    CHECK_THROWS_AS(Integer::parseInt(u"-2147483649"), NumberFormatException);
    CHECK_THROWS_AS(Integer::parseInt(u""), NumberFormatException);
    CHECK_THROWS_AS(Integer::parseInt(u"+"), NumberFormatException);
    CHECK_THROWS_AS(Integer::parseInt(u"1", 37), NumberFormatException);
    CHECK_THROWS_AS(Integer::parseInt(u" 1"), NumberFormatException);
    CHECK_THROWS_AS(Integer::parseInt(u"0x1", 16), NumberFormatException);
    CHECK_THROWS_AS(Integer::parseInt(u"\U0001D7E1"), NumberFormatException);
    CHECK_THROWS_AS(Integer::parseInt(std::u16string{u'1', u'\0', u'2'}), NumberFormatException);
    CHECK_THROWS_AS(Integer::parseInt(nullptr), NumberFormatException);
}

TEST_CASE("Long parses signed 64-bit values and hashes both halves", "[long][number]")
{
    static_assert(Long::MIN_VALUE < 0 && Long::SIZE == 64 && Long::BYTES == 8, "Constant-expression Long limits");
    const std::int64_t* volatile maximum = &Long::MAX_VALUE;
    CHECK(*maximum == INT64_C(9223372036854775807));
    CHECK(Long::parseLong(u"9223372036854775807") == Long::MAX_VALUE);
    CHECK(Long::compare(Long::MAX_VALUE, Long::MIN_VALUE) == 1);
    CHECK(Long::hashCode(-1) == 0);
    CHECK(Long::hashCode(Long::MIN_VALUE) == Integer::MIN_VALUE);
    CHECK_THROWS_AS(Long::parseLong(u"9223372036854775808"), NumberFormatException);
    CHECK_THROWS_AS(Long::parseLong(u"-9223372036854775809"), NumberFormatException);
    CHECK_THROWS_AS(Long::parseLong(std::u16string{u'1', u'2', u'\0'}), NumberFormatException);
    CHECK_THROWS_AS(Long::parseLong(nullptr), NumberFormatException);
}

TEST_CASE("Signed wrappers round-trip in every supported radix", "[integer][long]")
{
    for (int radix = Character::MIN_RADIX; radix <= Character::MAX_RADIX; ++radix) {
        CAPTURE(radix);
        for (const auto value : {Long::MIN_VALUE, std::int64_t{0}, Long::MAX_VALUE}) {
            CHECK(Long::parseLong(Long::toString(value, radix), radix) == value);
        }
        for (const auto value : {Integer::MIN_VALUE, std::int32_t{0}, Integer::MAX_VALUE}) {
            CHECK(Integer::parseInt(Integer::toString(value, radix), radix) == value);
        }
    }
}

TEST_CASE("Number conversions narrow and round as in Java", "[number]")
{
    const Long longBox{INT64_C(0x180008080)};
    const Number& wide = longBox;
    CHECK(wide.longValue() == INT64_C(0x180008080));
    CHECK(wide.intValue() == INT32_C(-2147450752));
    CHECK(wide.shortValue() == -32640);
    CHECK(wide.byteValue() == -128);
    CHECK(longBox.toString() == Long::toString(wide.longValue()));
    CHECK(longBox.hashCode() == Long::hashCode(wide.longValue()));

    const Integer intBox{16777219};
    const Number& narrow = intBox;
    CHECK(narrow.intValue() == 16777219);
    CHECK(narrow.longValue() == 16777219);
    CHECK(narrow.doubleValue() == 16777219.0);
    CHECK(narrow.floatValue() == 16777220.0f);
    CHECK(intBox.compareTo(Integer{2}) == 1);
    CHECK(intBox.hashCode() == 16777219);
    CHECK(Long{INT64_C(9007199254740993)}.doubleValue() == 9007199254740992.0);
    CHECK(Long{INT64_C(-9007199254740995)}.doubleValue() == -9007199254740996.0);
    CHECK(Long{Long::MAX_VALUE}.floatValue() == 9223372036854775808.0f);
}

TEST_CASE("Wrapper ordering is callable through Comparable", "[comparable]")
{
    static_assert(std::is_abstract<Comparable<Integer>>::value, "Comparable must stay abstract");
    static_assert(!std::is_base_of<Object, Comparable<Integer>>::value, "Comparable is independent of Object");
    OrderingChecks::compare(Boolean{true}, Boolean{false}, 1);
    OrderingChecks::compare(Character{u'a'}, Character{u'c'}, -2);
    OrderingChecks::compare(Byte{Byte::MIN_VALUE}, Byte{Byte::MAX_VALUE}, -255);
    OrderingChecks::compare(Short{Short::MIN_VALUE}, Short{Short::MAX_VALUE}, -65535);
    OrderingChecks::compare(Integer{42}, Integer{42}, 0);
    OrderingChecks::compare(Long{Long::MIN_VALUE}, Long{Long::MAX_VALUE}, -1);
}

} // namespace
