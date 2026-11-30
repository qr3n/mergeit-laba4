# Лабораторная работа №4. Полиморфизм в системе логирования магазина

Для сборки нужны компилятор C++17, CMake 3.16 или новее, `pkg-config` и библиотека JsonCpp с заголовками. В Debian и Ubuntu пакет с заголовками называется `libjsoncpp-dev`, в Arch Linux - `jsoncpp`.

```bash
cmake -S . -B build
cmake --build build
./build/shop --demo build/logs.json
(cd build && ctest --output-on-failure)
run-clang-tidy -p build
```

Демонстрация показывает текстовые и CSV-записи в консоли, записывает изменение цены в JSON-файл, выводит ошибку отгрузки и отменяет заказ при выключенном журнале. Файл открывается на дописывание. При запуске без аргументов демонстрация пишет в `logs.json` в текущем каталоге.

Режим `./build/shop --interactive admin` принимает команды из стандартного ввода по одной на строку. `admin` задает имя пользователя, а передача EOF завершает программу. Названия и пути с пробелами заключаются в двойные кавычки. Интерактивный режим начинается с пустого каталога, идентификаторы товаров выдаются с 1, номера заказов - со 101.

| Команда | Действие |
| --- | --- |
| `add product "Tea bag" 100 5 2` | Добавить товар в каталог и принять 5 единиц на склад Main по 100 руб. Вес единицы - 2 кг, по умолчанию - 1 кг |
| `create order 1` | Создать заказ на одну единицу товара №1 |
| `create order 1:2 2 --region remote` | Создать заказ на две единицы товара №1 и одну единицу товара №2 для региона remote |
| `change price "Tea bag" 850` | Изменить цену товара |
| `set_delivery 101 courier` | Выбрать доставку `courier`, `post` или `pickup` |
| `pay order 101`, `ship order 101`, `deliver order 101`, `cancel order 101` | Выполнить переход статуса заказа |
| `receive stock Secondary 1 4` | Принять 4 единицы уже известного товара №1 |
| `move stock Main Secondary 1 2` | Переместить 2 доступные единицы между складами |
| `ship stock Secondary 1 1`, `write_off stock Secondary 1 1` | Отгрузить или списать одну доступную единицу вне заказа |
| `show warehouse`, `show warehouse Secondary` | Вывести остатки через текущий логгер |
| `show order 101`, `status` | Вывести заказ или сводку по заказам |
| `set_logger console`, `set_logger file "shop log.json"`, `set_logger null` | Сменить получателя журнала |
| `set_format text`, `set_format json`, `set_format csv` | Сменить формат записей |

Архитектура и соответствие требованиям описаны в [отчете](REPORT.md).
# mergeit-laba4
