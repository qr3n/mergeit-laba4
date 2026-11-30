# Лабораторная работа №4. Логирование магазина

Для сборки нужны C++17, CMake 3.16 или новее, pkg-config и JsonCpp с заголовками.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
run-clang-tidy -p build
./build/shop admin
```

Имя пользователя передается первым аргументом. По умолчанию используется `guest`. Команда `help` показывает все команды магазина. Логирование начинается в текстовом формате с выводом в консоль. Файл открывается на дописывание.

## Демонстрация

Введите команды по порядку в одном сеансе.

```text
set_logger console
set_format text
add product main smartphone Smartphone 100 2 1
add product main laptop Laptop 999.99 3 2
create order main Anna local courier none 1:1
set_logger file logs.json
set_format json
set price main 2 850
set_logger console
set_format text
ship order 1
set_logger null
cancel order 1
set_logger console
show orders 1
set_format csv
show warehouse main
set_format text
show warehouse main
exit
```

В консоли появятся текстовые события добавления товара и создания заказа. В `logs.json` появятся два JSON-события об изменении цены. Попытка отгрузить неоплаченный заказ даст ошибку. Отмена пройдет при выключенном журнале. Два запроса остатков покажут смену CSV на текст.

[Архитектура и проверка](REPORT.md)
