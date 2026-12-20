# Проверка сборки и выполнения

На Linux проверено с GCC 14.2, CMake 3.31.6, Conan 2.35.0 и Catch2 2.13.10.
Conan загрузил Catch2 из Conan Center. В инструментированной сборке прошли
7 сценариев Catch2 и пробный запуск command_demo через CTest.
Сборка с ASan и UBSan также прошла. В локальной среде отключалось
обнаружение утечек через ASAN_OPTIONS=detect_leaks=0.

## Покрытие строк

В таблице учтены инструментированные строки файлов src и include.
Результат объединяет запуск модульных тестов и демонстрации.
| Project file | Executed lines | Instrumented lines | Line coverage |
| --- | ---: | ---: | ---: |
| `include/commands.hpp` | 16 | 16 | 100.00% |
| `include/containers.hpp` | 49 | 53 | 92.45% |
| `include/resources.hpp` | 15 | 15 | 100.00% |
| `src/commands.cpp` | 79 | 79 | 100.00% |
| `src/main.cpp` | 54 | 67 | 80.60% |
| `src/serializer.cpp` | 91 | 96 | 94.79% |
| **Total** | **304** | **326** | **93.25%** |

## Замеры консольных сценариев

Время работы процесса целиком замерено для Release на Linux.
Проводилось по три прогревочных и 30 замеряемых запусков каждого сценария.

| Scenario | Runs | Minimum, ms | Median, ms | Maximum, ms |
| --- | ---: | ---: | ---: | ---: |
| Full demonstration | 30 | 1.553 | 2.193 | 9.624 |
| Replay from attack.bin | 30 | 1.260 | 1.435 | 2.564 |

Воспроизведение на Linux после релизной сборки:

```sh
python3 scripts/benchmark.py build/release/command_demo
```

## Статический анализ и CI

Build and test содержит матрицу Ubuntu и Windows, задание clang-tidy
и задание покрытия. Локальный clang-tidy 18 с заголовками libc++ 18 прошёл на трёх производственных .cpp. Package release упаковывает релиз по тегу.
Результаты удалённых запусков появятся после публикации репозитория.
