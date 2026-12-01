# Base64Lab — лабораторна робота №7 (варіант 29, Base64)

Статична бібліотека Base64 (RFC 4648, строгий режим) з обробкою винятків,
гарантіями безпеки та модульними тестами Google Test. C++20, CMake, vcpkg.

## Структура
| Каталог | Вміст |
|---|---|
| `include/`, `src/` | бібліотека `Base64Lib` (кодек, винятки, `ScopeLogger`) |
| `demo/` | `Base64Demo` – сценарії помилок і розкручування стека |
| `antipattern/` | `AntipatternDemo` – винятки `int` / `std::string`, `throw ex;` |
| `tests/` | `Base64Tests` – Google Test |

## Збирання та запуск (Visual Studio)
1. `File → Open → Folder…` – обрати каталог `Base64Lab`.
2. У терміналі VS у каталозі проєкту: `vcpkg x-update-baseline --add-initial-baseline`
   (додає `builtin-baseline` у `vcpkg.json`).
3. Якщо шлях до VS відрізняється від `...\Visual Studio\18\Community\...`,
   виправити `CMAKE_TOOLCHAIN_FILE` у `CMakePresets.json`.
4. Обрати конфігурацію `x64 Debug (vcpkg)`, `Build → Build All`.
5. Запуск: стартовий елемент `Base64Demo.exe`, `AntipatternDemo.exe` або `Base64Tests.exe`.
   Тести також видно в `Test → Test Explorer` (CTest).

## Інваріанти `Base64Codec`
1. `maxSize_ > 0`;
2. `decoded_.size() <= maxSize_`;
3. `encoded_ == encode(decoded_)` (рядок і байти завжди узгоджені).

## Ієрархія винятків
```
std::runtime_error
└── Base64Exception
    ├── InvalidCharacterException     (символ, позиція)
    ├── InvalidLengthException        (довжина)
    ├── InvalidPaddingException       (позиція)
    ├── InvalidTrailingBitsException  (позиція)
    └── DataTooLargeException         (ліміт, фактичний розмір)
```
Стандартні: `std::invalid_argument` (`maxSize == 0`), `std::out_of_range` (`byteAt`),
`std::domain_error` (`expansionRatio` без даних).

## Гарантії безпеки
| Метод | Гарантія |
|---|---|
| `setData()` | strong (prepare-then-commit, `swap`) |
| `setEncoded()` | strong: декодування у тимчасовий буфер, заміна обох полів після успіху |
| `clear()`, геттери | no-throw (`noexcept`) |
| `byteAt()`, `expansionRatio()` | strong (стан не змінюють) |
| `setEncodedUnsafe()` | навмисно некоректний: `clear()` до перевірок |

## Розкручування стека
Очікувана послідовність (записана до запуску):
```
[ENTER] level1
[ENTER] level2
[ENTER] level3
Decoding invalid text...
[EXIT ] level3
[LOG] level2 caught: Invalid Base64 character at position 4
[EXIT ] level2
[EXIT ] level1
[MAIN] InvalidCharacterException, position 4
Program continues normally.
```
Фактичний результат `Base64Demo` збігається з очікуваним.

## Висновок щодо типів винятків
Винятки `int`/`std::string` не належать до `std::exception`: їх не перехоплює
`catch (const std::exception&)`, немає `what()`, неможливо будувати ієрархію.
`catch (...)` перехоплює все, але не дає доступу до типу й даних. Стандартні та
користувацькі класи винятків дають єдиний інтерфейс, діагностичні дані й
централізовану обробку.

## Негативний самоконтроль
Тест `DISABLED_UnsafeSetEncodedViolatesStrongGuarantee` перевіряє
`setEncodedUnsafe()`. Запуск: `Base64Tests.exe --gtest_also_run_disabled_tests`
→ тест `FAILED` (стан змінився після винятку). Звичайний запуск: усі тести проходять.
