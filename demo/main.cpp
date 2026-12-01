#include <exception>
#include <functional>
#include <iostream>
#include <string>

#include "Base64Codec.h"
#include "Base64Exceptions.h"
#include "ScopeLogger.h"

// ---------- Сценарії помилок ----------

void runScenario(const std::string& title, const std::function<void()>& action)
{
    std::cout << "--- " << title << " ---\n";
    try
    {
        action();
        std::cout << "OK\n";
    }
    // Від найбільш спеціалізованих до загальних, за const&
    catch (const InvalidCharacterException& ex)
    {
        std::cout << "InvalidCharacter: " << ex.what()
                  << " (char '" << ex.character() << "')\n";
    }
    catch (const InvalidLengthException& ex)
    {
        std::cout << "InvalidLength: " << ex.what()
                  << " (length " << ex.length() << ")\n";
    }
    catch (const InvalidPaddingException& ex)
    {
        std::cout << "InvalidPadding: " << ex.what() << '\n';
    }
    catch (const InvalidTrailingBitsException& ex)
    {
        std::cout << "InvalidTrailingBits: " << ex.what() << '\n';
    }
    catch (const DataTooLargeException& ex)
    {
        std::cout << "DataTooLarge: " << ex.what()
                  << " (limit " << ex.limit() << ", actual " << ex.actual() << ")\n";
    }
    catch (const Base64Exception& ex)
    {
        std::cout << "Base64Exception: " << ex.what() << '\n';
    }
    catch (const std::exception& ex)
    {
        std::cout << "std::exception: " << ex.what() << '\n';
    }
}

// ---------- Поширення винятку через три рівні ----------

// Рівень 3 – виникнення винятку
void level3(Base64Codec& codec)
{
    ScopeLogger logger("level3");
    std::cout << "Decoding invalid text...\n";
    codec.setEncoded("SGVs*G8=");
}

// Рівень 2 – перехоплення та повторне генерування
void level2(Base64Codec& codec)
{
    ScopeLogger logger("level2");
    try
    {
        level3(codec);
    }
    catch (const Base64Exception& ex)
    {
        std::cout << "[LOG] level2 caught: " << ex.what() << '\n';
        throw; // той самий об'єкт винятку, без зрізання
    }
}

// Рівень 1
void level1(Base64Codec& codec)
{
    ScopeLogger logger("level1");
    level2(codec);
}

int main()
{
    std::cout << "===== Base64 scenarios =====\n";

    Base64Codec codec;

    runScenario("Valid decode", [&] {
        codec.setEncoded("SGVsbG8=");
        std::cout << "Decoded size: " << codec.decoded().size()
                  << ", encoded: " << codec.encoded() << '\n';
    });
    runScenario("Invalid character", [&] { codec.setEncoded("SGVs*G8="); });
    runScenario("Invalid length", [&] { codec.setEncoded("SGVsbG8"); });
    runScenario("Invalid padding", [&] { codec.setEncoded("SG=sbG8="); });
    runScenario("Invalid trailing bits", [&] { codec.setEncoded("QR=="); });
    runScenario("Data too large", [&] {
        Base64Codec small(4);
        small.setEncoded("SGVsbG8=");
    });
    runScenario("Index out of range", [&] { codec.byteAt(100); });
    runScenario("Zero max size", [&] { Base64Codec bad(0); });

    std::cout << "\nState after failed operations (strong guarantee): "
              << codec.encoded() << '\n';

    std::cout << "\n===== Stack unwinding =====\n";
    try
    {
        level1(codec);
    }
    catch (const InvalidCharacterException& ex)
    {
        std::cout << "[MAIN] InvalidCharacterException, position "
                  << ex.position() << '\n';
    }
    catch (const std::exception& ex)
    {
        std::cout << "[MAIN] Exception: " << ex.what() << '\n';
    }
    std::cout << "Program continues normally.\n";
    return 0;
}
