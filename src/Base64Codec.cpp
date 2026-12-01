#include "Base64Codec.h"
#include "Base64Exceptions.h"

#include <stdexcept>

namespace
{
    const char kAlphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    // Повертає 0..63 або -1 для символу поза алфавітом
    int decodeChar(char c) noexcept
    {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    }
}

Base64Codec::Base64Codec(std::size_t maxSize)
    : maxSize_(maxSize)
{
    if (maxSize == 0)
        throw std::invalid_argument("Max size must be positive");
}

std::size_t Base64Codec::maxSize() const noexcept { return maxSize_; }
const std::vector<std::uint8_t>& Base64Codec::decoded() const noexcept { return decoded_; }
const std::string& Base64Codec::encoded() const noexcept { return encoded_; }

std::uint8_t Base64Codec::byteAt(std::size_t index) const
{
    return decoded_.at(index);
}

double Base64Codec::expansionRatio() const
{
    if (decoded_.empty())
        throw std::domain_error("No data: expansion ratio is undefined");
    return static_cast<double>(encoded_.size()) /
           static_cast<double>(decoded_.size());
}

void Base64Codec::setData(const std::vector<std::uint8_t>& data)
{
    // Підготовка нового стану (може кинути виняток)
    std::string newEncoded = encode(data, maxSize_);
    std::vector<std::uint8_t> newDecoded = data;

    // Фіксація (swap не кидає винятків)
    decoded_.swap(newDecoded);
    encoded_.swap(newEncoded);
}

void Base64Codec::setEncoded(const std::string& text)
{
    // Підготовка нового стану
    std::vector<std::uint8_t> newDecoded = decode(text, maxSize_);
    std::string newEncoded = encode(newDecoded, maxSize_);

    // Фіксація
    decoded_.swap(newDecoded);
    encoded_.swap(newEncoded);
}

void Base64Codec::clear() noexcept
{
    decoded_.clear();
    encoded_.clear();
}

void Base64Codec::setEncodedUnsafe(const std::string& text)
{
    // Помилка: стан змінюється ще до перевірок
    decoded_.clear();
    decoded_ = decode(text, maxSize_);
    encoded_ = text;
}

std::string Base64Codec::encode(const std::vector<std::uint8_t>& data,
                                std::size_t maxSize)
{
    if (data.size() > maxSize)
        throw DataTooLargeException(maxSize, data.size());

    std::string out;
    out.reserve((data.size() + 2) / 3 * 4);

    std::size_t i = 0;
    for (; i + 2 < data.size(); i += 3)
    {
        const std::uint32_t n = (static_cast<std::uint32_t>(data[i]) << 16) |
                                (static_cast<std::uint32_t>(data[i + 1]) << 8) |
                                 static_cast<std::uint32_t>(data[i + 2]);
        out.push_back(kAlphabet[(n >> 18) & 63]);
        out.push_back(kAlphabet[(n >> 12) & 63]);
        out.push_back(kAlphabet[(n >> 6) & 63]);
        out.push_back(kAlphabet[n & 63]);
    }

    const std::size_t rest = data.size() - i;
    if (rest == 1)
    {
        const std::uint32_t n = static_cast<std::uint32_t>(data[i]) << 16;
        out.push_back(kAlphabet[(n >> 18) & 63]);
        out.push_back(kAlphabet[(n >> 12) & 63]);
        out += "==";
    }
    else if (rest == 2)
    {
        const std::uint32_t n = (static_cast<std::uint32_t>(data[i]) << 16) |
                                (static_cast<std::uint32_t>(data[i + 1]) << 8);
        out.push_back(kAlphabet[(n >> 18) & 63]);
        out.push_back(kAlphabet[(n >> 12) & 63]);
        out.push_back(kAlphabet[(n >> 6) & 63]);
        out.push_back('=');
    }
    return out;
}

std::vector<std::uint8_t> Base64Codec::decode(const std::string& text,
                                              std::size_t maxSize)
{
    const std::size_t len = text.size();

    if (len % 4 != 0)
        throw InvalidLengthException(len);
    if (len == 0)
        return {};

    std::size_t pad = 0;
    if (text[len - 1] == '=')
    {
        pad = 1;
        if (text[len - 2] == '=')
            pad = 2;
    }

    const std::size_t decodedSize = len / 4 * 3 - pad;
    if (decodedSize > maxSize)
        throw DataTooLargeException(maxSize, decodedSize);

    const std::size_t dataChars = len - pad;
    std::vector<std::uint8_t> out;
    out.reserve(decodedSize);

    std::uint32_t buffer = 0;
    unsigned bits = 0;

    for (std::size_t i = 0; i < dataChars; ++i)
    {
        const char c = text[i];
        if (c == '=')
            throw InvalidPaddingException(i);

        const int value = decodeChar(c);
        if (value < 0)
            throw InvalidCharacterException(c, i);

        buffer = (buffer << 6) | static_cast<std::uint32_t>(value);
        bits += 6;
        if (bits >= 8)
        {
            bits -= 8;
            out.push_back(static_cast<std::uint8_t>((buffer >> bits) & 0xFF));
        }
    }

    // Завершальні біти мають бути нульовими
    if (bits != 0 && (buffer & ((1u << bits) - 1u)) != 0)
        throw InvalidTrailingBitsException(dataChars - 1);

    return out;
}
