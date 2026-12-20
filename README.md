# Курсовой проект по C++. Вариант 8

Паттерн «Команда» с Undo/Redo и бинарной сериализацией. В консольном примере
персонаж перемещается, меняет силу и атакует цель. Программа отменяет и повторяет
атаку, записывает её в файл и выполняет загруженную команду на начальном состоянии.

## Быстрый запуск

Нужны CMake 3.23 или новее и компилятор с поддержкой `std::expected` (например,
GCC 14 или актуальный MSVC из Visual Studio 2022 с компонентом «Разработка
классических приложений на C++»). Выполняй команды из папки проекта.

```sh
cmake --preset release
cmake --build --preset release --parallel
```

Linux с Unix Makefiles:
```sh
./build/release/command_demo
```

Windows PowerShell с генератором Visual Studio:
```powershell
.\build\release\Release\command_demo.exe
```

Программа создаёт или перезаписывает `attack.bin` в текущей папке.
Чтобы воспроизвести готовый файл, добавь `replay attack.bin` к команде запуска.

## Тесты через Conan

```sh
python -m pip install conan==2.35.0
conan profile detect --force
conan install . -of build/deps-debug -s build_type=Debug -s compiler.cppstd=23 --build=missing
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
```

Conan загружает Catch2 2.13.10. Для AddressSanitizer и UndefinedBehaviorSanitizer
на Linux с GCC выполни те же три команды CMake и CTest с пресетом `sanitizers`.
Он использует уже скачанную отладочную зависимость.

## Где что лежит

| Файл | Что внутри |
| --- | --- |
| `include/commands.hpp`, `src/commands.cpp` | Состояние, три команды, история и mutex |
| `include/serializer.hpp`, `src/serializer.cpp` | Сохранение, загрузка и CRC32 |
| `include/containers.hpp` | Arena, учебные Vector, List и HashMap |
| `include/resources.hpp` | Учебные Unique и Shared |
| `src/main.cpp` | Сценарий для защиты и режим replay |
| `tests/tests.cpp` | Тесты Catch2 |
| `docs/USER_GUIDE.md` | Руководство пользователя |
| `docs/DEFENSE.md` | План показа и вопросы к защите |

История хранит до 1000 команд. Если после Undo выполнить новую команду, прежние
команды для Redo удаляются. Формат файла хранит одну команду. Для движения,
атаки и изменения параметров файл содержит тип и аргументы, необходимые для
повтора. Undo после загрузки использует состояние непосредственно перед её
выполнением.

Учебные контейнеры рассчитаны на простые типы с тривиальным копированием.
Arena выделяет память из одного буфера объёмом 4096 байт. Вся память Arena
освобождается вместе с самим буфером.

## Пакет и GitHub Actions

```sh
cpack --config build/release/CPackConfig.cmake -C Release -B build/package
```

Workflow `build.yml` запускается при push и pull request. Workflow
`release.yml` запускается при отправке тега, например `v1.0.0`, и
сохраняет ZIP-пакеты Linux и Windows в артефактах запуска Actions.

Лицензия MIT.

## Покрытие и статический анализ

После установки зависимости Conan на Linux с GCC:

```sh
cmake --preset coverage
cmake --build --preset coverage --parallel
ctest --preset coverage
python3 scripts/coverage.py --build build/coverage --minimum 70
```

Скрипт суммирует покрытие строк собственных файлов в `src` и `include`.
Локальные результаты, команды воспроизведения и состояние CI приведены в
[docs/VERIFICATION.md](docs/VERIFICATION.md). В CI отдельное задание запускает
clang-tidy. Чеки указаны в `.clang-tidy`, стиль описан в `.clang-format`.

## Документы

- [Пояснительная записка](docs/command_course_report_final.docx)
- [Руководство пользователя](docs/command_course_user_guide.docx)
- [Короткий план защиты](docs/DEFENSE.md)

История подготовлена при разборе исходного архива и последующей доработке.
Коммиты сделаны с фактическими датами, по одному самостоятельному изменению.
