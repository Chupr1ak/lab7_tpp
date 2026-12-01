#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

// Базовий клас усіх винятків бібліотеки
class Base64Exception : public std::runtime_error
{
public:
    explicit Base64Exception(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

// Символ поза алфавітом Base64
class InvalidCharacterException : public Base64Exception
{
private:
    char character_;
    std::size_t position_;

public:
    InvalidCharacterException(char character, std::size_t position)
        : Base64Exception("Invalid Base64 character at position " + std::to_string(position)),
          character_(character),
          position_(position)
    {
    }

    char character() const noexcept { return character_; }
    std::size_t position() const noexcept { return position_; }
};

// Довжина рядка не кратна 4
class InvalidLengthException : public Base64Exception
{
private:
    std::size_t length_;

public:
    explicit InvalidLengthException(std::size_t length)
        : Base64Exception("Base64 length must be a multiple of 4"),
          length_(length)
    {
    }

    std::size_t length() const noexcept { return length_; }
};

// Символ '=' у неправильному місці
class InvalidPaddingException : public Base64Exception
{
private:
    std::size_t position_;

public:
    explicit InvalidPaddingException(std::size_t position)
        : Base64Exception("Invalid '=' padding at position " + std::to_string(position)),
          position_(position)
    {
    }

    std::size_t position() const noexcept { return position_; }
};

// Ненульові завершальні біти останнього символу
class InvalidTrailingBitsException : public Base64Exception
{
private:
    std::size_t position_;

public:
    explicit InvalidTrailingBitsException(std::size_t position)
        : Base64Exception("Non-zero trailing bits at position " + std::to_string(position)),
          position_(position)
    {
    }

    std::size_t position() const noexcept { return position_; }
};

// Перевищення допустимого розміру даних
class DataTooLargeException : public Base64Exception
{
private:
    std::size_t limit_;
    std::size_t actual_;

public:
    DataTooLargeException(std::size_t limit, std::size_t actual)
        : Base64Exception("Data size exceeds the allowed limit"),
          limit_(limit),
          actual_(actual)
    {
    }

    std::size_t limit() const noexcept { return limit_; }
    std::size_t actual() const noexcept { return actual_; }
};
