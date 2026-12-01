#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

// Антипатерн 1: виняток примітивного типу
void throwInteger()
{
    throw 42;
}

// Антипатерн 2: виняток типу std::string
void throwString()
{
    throw std::string("Invalid Base64 input");
}

// Рекомендований підхід
void throwStandardException()
{
    throw std::invalid_argument("Invalid Base64 input");
}

// Антипатерн 3: throw ex; (object slicing)
void demonstrateSlicing()
{
    try
    {
        throw std::invalid_argument("Invalid argument");
    }
    catch (const std::exception& ex)
    {
        throw ex; // правильно: throw;
    }
}

int main()
{
    std::cout << "=== Example 1: int, catch(const std::exception&) ===\n";
    try
    {
        throwInteger();
    }
    catch (const std::exception& ex)
    {
        std::cout << "std::exception: " << ex.what() << '\n';
    }
    catch (...)
    {
        std::cout << "Caught by catch(...): type and data unavailable\n";
    }

    std::cout << "\n=== Example 2: std::string, catch(const std::exception&) ===\n";
    try
    {
        throwString();
    }
    catch (const std::exception& ex)
    {
        std::cout << "std::exception: " << ex.what() << '\n';
    }
    catch (...)
    {
        std::cout << "Caught by catch(...): type and data unavailable\n";
    }

    std::cout << "\n=== Example 3: standard exception ===\n";
    try
    {
        throwStandardException();
    }
    catch (const std::exception& ex)
    {
        std::cout << "Caught std::exception: " << ex.what() << '\n';
    }

    std::cout << "\n=== Example 4: object slicing (throw ex;) ===\n";
    try
    {
        demonstrateSlicing();
    }
    catch (const std::invalid_argument&)
    {
        std::cout << "Caught invalid_argument\n";
    }
    catch (const std::exception&)
    {
        std::cout << "Caught base std::exception (type lost)\n";
    }

    return 0;
}
