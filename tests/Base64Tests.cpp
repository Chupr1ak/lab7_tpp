#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Base64Codec.h"
#include "Base64Exceptions.h"

namespace
{
    std::vector<std::uint8_t> bytes(const std::string& s)
    {
        return std::vector<std::uint8_t>(s.begin(), s.end());
    }
}

// ===== Коректні операції (вектори RFC 4648) =====

TEST(Base64CodecTest, EncodesRfc4648Vectors)
{
    EXPECT_EQ(Base64Codec::encode(bytes("")), "");
    EXPECT_EQ(Base64Codec::encode(bytes("f")), "Zg==");
    EXPECT_EQ(Base64Codec::encode(bytes("fo")), "Zm8=");
    EXPECT_EQ(Base64Codec::encode(bytes("foo")), "Zm9v");
    EXPECT_EQ(Base64Codec::encode(bytes("foob")), "Zm9vYg==");
    EXPECT_EQ(Base64Codec::encode(bytes("fooba")), "Zm9vYmE=");
    EXPECT_EQ(Base64Codec::encode(bytes("foobar")), "Zm9vYmFy");
}

TEST(Base64CodecTest, DecodesRfc4648Vectors)
{
    EXPECT_EQ(Base64Codec::decode(""), bytes(""));
    EXPECT_EQ(Base64Codec::decode("Zg=="), bytes("f"));
    EXPECT_EQ(Base64Codec::decode("Zm8="), bytes("fo"));
    EXPECT_EQ(Base64Codec::decode("Zm9v"), bytes("foo"));
    EXPECT_EQ(Base64Codec::decode("Zm9vYg=="), bytes("foob"));
    EXPECT_EQ(Base64Codec::decode("Zm9vYmE="), bytes("fooba"));
    EXPECT_EQ(Base64Codec::decode("Zm9vYmFy"), bytes("foobar"));
}

TEST(Base64CodecTest, RoundTripAllByteValues)
{
    std::vector<std::uint8_t> data;
    for (int i = 0; i < 256; ++i)
        data.push_back(static_cast<std::uint8_t>(i));

    EXPECT_EQ(Base64Codec::decode(Base64Codec::encode(data)), data);
}

TEST(Base64CodecTest, HandlesPlusAndSlash)
{
    const std::vector<std::uint8_t> data = {0xFB, 0xFF, 0xBF};
    EXPECT_EQ(Base64Codec::encode(data), "+/+/");
    EXPECT_EQ(Base64Codec::decode("+/+/"), data);
}

// ===== Сценарії помилок =====

TEST(Base64ErrorsTest, RejectsInvalidCharacter)
{
    EXPECT_THROW(Base64Codec::decode("SGVs*G8="), InvalidCharacterException);
    EXPECT_THROW(Base64Codec::decode("SGVs G8="), InvalidCharacterException);
}

TEST(Base64ErrorsTest, InvalidCharacterCarriesDiagnostics)
{
    try
    {
        Base64Codec::decode("SGVs*G8=");
        FAIL() << "Exception expected";
    }
    catch (const InvalidCharacterException& ex)
    {
        EXPECT_EQ(ex.position(), 4u);
        EXPECT_EQ(ex.character(), '*');
    }
}

TEST(Base64ErrorsTest, RejectsInvalidLength)
{
    EXPECT_THROW(Base64Codec::decode("SGVsbG8"), InvalidLengthException);
    EXPECT_THROW(Base64Codec::decode("A"), InvalidLengthException);
}

TEST(Base64ErrorsTest, RejectsInvalidPadding)
{
    EXPECT_THROW(Base64Codec::decode("SG=sbG8="), InvalidPaddingException);
    EXPECT_THROW(Base64Codec::decode("A==="), InvalidPaddingException);
    EXPECT_THROW(Base64Codec::decode("===="), InvalidPaddingException);
    EXPECT_THROW(Base64Codec::decode("=AAA"), InvalidPaddingException);
}

TEST(Base64ErrorsTest, RejectsNonZeroTrailingBits)
{
    EXPECT_THROW(Base64Codec::decode("QR=="), InvalidTrailingBitsException);
    EXPECT_THROW(Base64Codec::decode("QUF="), InvalidTrailingBitsException);
    EXPECT_NO_THROW(Base64Codec::decode("QQ=="));
}

TEST(Base64ErrorsTest, RejectsDataTooLargeOnEncode)
{
    EXPECT_THROW(Base64Codec::encode(bytes("abcde"), 4), DataTooLargeException);
}

TEST(Base64ErrorsTest, RejectsDataTooLargeOnDecode)
{
    EXPECT_THROW(Base64Codec::decode("Zm9vYmFy", 5), DataTooLargeException);
}

TEST(Base64ErrorsTest, ExceptionsDeriveFromBase64Exception)
{
    EXPECT_THROW(Base64Codec::decode("A"), Base64Exception);
    EXPECT_THROW(Base64Codec::decode("A"), std::runtime_error);
}

TEST(Base64ErrorsTest, StandardExceptionsAreUsed)
{
    EXPECT_THROW(Base64Codec codec(0), std::invalid_argument);

    Base64Codec codec;
    EXPECT_THROW(codec.byteAt(0), std::out_of_range);
    EXPECT_THROW(codec.expansionRatio(), std::domain_error);
}

// ===== Граничні значення =====

TEST(Base64BoundaryTest, SizeLimitIsInclusive)
{
    EXPECT_NO_THROW(Base64Codec::encode(bytes("abcd"), 4));
    EXPECT_THROW(Base64Codec::encode(bytes("abcde"), 4), DataTooLargeException);

    EXPECT_NO_THROW(Base64Codec::decode("Zm9vYg==", 4));
    EXPECT_THROW(Base64Codec::decode("Zm9vYmE=", 4), DataTooLargeException);
}

TEST(Base64BoundaryTest, EmptyInputIsValid)
{
    Base64Codec codec;
    codec.setEncoded("");
    EXPECT_TRUE(codec.decoded().empty());
    EXPECT_TRUE(codec.encoded().empty());
}

// ===== Обчислення з плаваючою комою =====

TEST(Base64CodecTest, ExpansionRatioWithTolerance)
{
    Base64Codec codec;
    codec.setData(bytes("foobar")); // 6 байтів -> 8 символів
    EXPECT_NEAR(codec.expansionRatio(), 4.0 / 3.0, 1e-12);

    codec.setData(bytes("f")); // 1 байт -> 4 символи
    EXPECT_NEAR(codec.expansionRatio(), 4.0, 1e-12);
}

// ===== Інваріанти =====

TEST(Base64InvariantTest, EncodedAlwaysMatchesDecoded)
{
    Base64Codec codec;
    codec.setEncoded("Zm9vYmE=");
    EXPECT_EQ(codec.encoded(), Base64Codec::encode(codec.decoded()));

    codec.setData(bytes("hello"));
    EXPECT_EQ(codec.encoded(), Base64Codec::encode(codec.decoded()));
}

TEST(Base64InvariantTest, SizeNeverExceedsMax)
{
    Base64Codec codec(5);
    codec.setData(bytes("12345"));
    EXPECT_LE(codec.decoded().size(), codec.maxSize());
    EXPECT_THROW(codec.setData(bytes("123456")), DataTooLargeException);
    EXPECT_LE(codec.decoded().size(), codec.maxSize());
}

// ===== Сильна гарантія безпеки =====

TEST(Base64StrongGuaranteeTest, SetEncodedPreservesStateOnInvalidCharacter)
{
    Base64Codec codec;
    codec.setEncoded("Zm9vYmFy");
    const auto oldDecoded = codec.decoded();
    const auto oldEncoded = codec.encoded();

    EXPECT_THROW(codec.setEncoded("Zm9v*mFy"), InvalidCharacterException);

    EXPECT_EQ(codec.decoded(), oldDecoded);
    EXPECT_EQ(codec.encoded(), oldEncoded);
}

TEST(Base64StrongGuaranteeTest, SetEncodedPreservesStateOnEveryError)
{
    Base64Codec codec(6);
    codec.setEncoded("Zm9vYmFy");
    const auto oldDecoded = codec.decoded();
    const auto oldEncoded = codec.encoded();

    EXPECT_THROW(codec.setEncoded("Zm9vYmF"), InvalidLengthException);
    EXPECT_THROW(codec.setEncoded("Zm=vYmFy"), InvalidPaddingException);
    EXPECT_THROW(codec.setEncoded("QR=="), InvalidTrailingBitsException);
    EXPECT_THROW(codec.setEncoded("Zm9vYmFyZm9v"), DataTooLargeException);

    EXPECT_EQ(codec.decoded(), oldDecoded);
    EXPECT_EQ(codec.encoded(), oldEncoded);
}

TEST(Base64StrongGuaranteeTest, SetDataPreservesStateOnTooLargeData)
{
    Base64Codec codec(3);
    codec.setData(bytes("abc"));
    const auto oldDecoded = codec.decoded();
    const auto oldEncoded = codec.encoded();

    EXPECT_THROW(codec.setData(bytes("abcd")), DataTooLargeException);

    EXPECT_EQ(codec.decoded(), oldDecoded);
    EXPECT_EQ(codec.encoded(), oldEncoded);
}

TEST(Base64StrongGuaranteeTest, SuccessfulSetEncodedReplacesBothParts)
{
    Base64Codec codec;
    codec.setEncoded("Zm9v");
    codec.setEncoded("Zg==");

    EXPECT_EQ(codec.decoded(), bytes("f"));
    EXPECT_EQ(codec.encoded(), "Zg==");
}

TEST(Base64NoThrowTest, ClearEmptiesState)
{
    Base64Codec codec;
    codec.setData(bytes("abc"));
    codec.clear();
    EXPECT_TRUE(codec.decoded().empty());
    EXPECT_TRUE(codec.encoded().empty());
    static_assert(noexcept(std::declval<Base64Codec&>().clear()));
}

// ===== Негативний самоконтроль =====
// Тест написано правильно, але setEncodedUnsafe() порушує гарантію.
// Префікс DISABLED_ тримає тест вимкненим за замовчуванням.
// Запуск: Base64Tests.exe --gtest_also_run_disabled_tests
TEST(Base64StrongGuaranteeTest, DISABLED_UnsafeSetEncodedViolatesStrongGuarantee)
{
    Base64Codec codec;
    codec.setEncoded("Zm9vYmFy");
    const auto oldDecoded = codec.decoded();
    const auto oldEncoded = codec.encoded();

    EXPECT_THROW(codec.setEncodedUnsafe("Zm9v*mFy"), InvalidCharacterException);

    EXPECT_EQ(codec.decoded(), oldDecoded);
    EXPECT_EQ(codec.encoded(), oldEncoded);
}
