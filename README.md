# Информационная система химчистки

## Описание задания

Разработать настольную программу для учёта заказов и планирования работы небольшой химчистки.

- Ведение карточек клиентов, поиск по имени и телефону, просмотр истории заказов и учёт персональных скидок.
- Приём заказов с маркировкой изделий, описанием их состояния и выбором услуг. Расчёт стоимости и срока выполнения с учётом срочности.
- Планирование партий с учётом совместимости изделий, режимов, вместимости и доступности машин, а также запасов расходных материалов. Проверка плана и списание материалов при его подтверждении.
- Запуск партий и подтверждение завершения обработки. Отслеживание статусов и просрочки заказов, выдача готовых заказов.
- Пополнение и списание запасов, учёт оборудования и его обслуживания, управление учётными записями сотрудников. Просмотр истории обработки партий, обслуживания оборудования и движения материалов.
- Вход по логину и паролю, разграничение прав приёмщика, оператора и администратора. Сохранение данных в локальных файлах между запусками.

## Запуск

### Windows x64

1. Скачайте [архив Dryclean для Windows x64](https://github.com/shiryajlmttmh/dryclean/releases/download/v1.0.0/dryclean-v1.0.0-windows-x64.zip).
2. Распакуйте архив целиком и запустите `dryclean.exe` из распакованной папки.

Если при запуске Windows сообщает об отсутствии `VCRUNTIME140.dll` или `MSVCP140.dll`, установите [Microsoft Visual C++ Redistributable (x64)](https://aka.ms/vc14/vc_redist.x64.exe).

### Linux и macOS

Для этих платформ предусмотрена сборка из исходников. Сборка, тесты и запуск без отображения окна проверены на [Ubuntu 24.04 x64 с Qt 6.4.2](https://github.com/shiryajlmttmh/dryclean/actions/runs/48404148522/job/148661665193) и [macOS 26 на Apple Silicon с Qt 6.12.0 и Xcode 26.6](https://github.com/shiryajlmttmh/dryclean/actions/runs/48404736088/job/148663767585).

Установите компилятор с поддержкой C++20, CMake 3.21 или новее, Ninja, Qt 6 с модулем Widgets и комплект разработки OpenSSL с библиотекой libcrypto. Выполните в корне репозитория:

```sh
cmake -S . -B out/build/native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build out/build/native --target dryclean
./out/build/native/dryclean
```

Для Qt, установленного вне системных путей, добавьте к первой команде `-DCMAKE_PREFIX_PATH="/путь/к/Qt"`. Для OpenSSL в отдельном каталоге укажите `-DOPENSSL_ROOT_DIR="/путь/к/OpenSSL"`.

### Первый запуск

Задайте логин и пароль администратора, повторите пароль и нажмите «Создать и войти». Пароль должен содержать минимум 8 символов.

## SonarCloud

[Результаты анализа проекта Dryclean в SonarCloud](https://sonarcloud.io/dashboard?id=shiryajlmttmh_dryclean).

## Структура проекта

- [`src/main.cpp`](src/main.cpp) — точка входа приложения.
- [`include/domain/`](include/domain/) и [`src/domain/`](src/domain/) — клиенты, сотрудники, изделия, заказы, партии, оборудование и материалы.
- [`include/services/`](include/services/) и [`src/services/`](src/services/) — операции химчистки, правила обработки и проверка данных.
- [`include/algorithms/`](include/algorithms/) и [`src/algorithms/`](src/algorithms/) — расчёт стоимости заказа, прогнозирование и планирование партий.
- [`include/storage/`](include/storage/) и [`src/storage/`](src/storage/) — репозитории, чтение и запись данных.
- [`include/security/`](include/security/) и [`src/security/`](src/security/) — хеширование и проверка паролей.
- [`include/exceptions/`](include/exceptions/) и [`src/exceptions/`](src/exceptions/) — исключения приложения.
- [`include/utils/`](include/utils/) и [`src/utils/`](src/utils/) — нормализация данных и форматирование значений.
- [`include/gui/`](include/gui/) и [`src/gui/`](src/gui/) — окна, вкладки и диалоги на Qt Widgets.
- [`tests/`](tests/) - тесты ядра и интерфейса.
- [`CMakeLists.txt`](CMakeLists.txt) и [`CMakePresets.json`](CMakePresets.json) - конфигурация сборки.
