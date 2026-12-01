#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Кодек Base64 (RFC 4648, строгий режим).
//
// Інваріанти класу:
//   1) maxSize_ > 0;
//   2) decoded_.size() <= maxSize_;
//   3) encoded_ == encode(decoded_)  (рядок і байти завжди узгоджені).
class Base64Codec
{
public:
    static constexpr std::size_t kDefaultMaxSize = 1024 * 1024;

private:
    std::vector<std::uint8_t> decoded_;
    std::string encoded_;
    std::size_t maxSize_;

public:
    // Кидає std::invalid_argument, якщо maxSize == 0
    explicit Base64Codec(std::size_t maxSize = kDefaultMaxSize);

    // No-throw: прості геттери
    std::size_t maxSize() const noexcept;
    const std::vector<std::uint8_t>& decoded() const noexcept;
    const std::string& encoded() const noexcept;

    // Кидає std::out_of_range при недопустимому індексі
    std::uint8_t byteAt(std::size_t index) const;

    // Кидає std::domain_error, якщо даних немає
    double expansionRatio() const;

    // Strong guarantee: кодує та зберігає і байти, і рядок
    void setData(const std::vector<std::uint8_t>& data);

    // Strong guarantee: декодує в тимчасовий буфер,
    // після успіху замінює і байти, і рядок
    void setEncoded(const std::string& text);

    // No-throw guarantee
    void clear() noexcept;

    // Навмисно некоректна реалізація (демонстрація порушення гарантії)
    void setEncodedUnsafe(const std::string& text);

    // Чисті функції (стану не мають)
    static std::string encode(const std::vector<std::uint8_t>& data,
                              std::size_t maxSize = kDefaultMaxSize);
    static std::vector<std::uint8_t> decode(const std::string& text,
                                            std::size_t maxSize = kDefaultMaxSize);
};
