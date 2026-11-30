# Лабораторная работа №4. Полиморфизм

Реализация использует C++17. Команды сборки и четыре демонстрационных сценария приведены в [README](README.md).

## Архитектура

```mermaid
classDiagram
    Console --> CommandParser
    CommandParser --> CommandHandler
    Console --> ShopFacade
    ShopFacade --> OrderMediator
    ShopFacade --> Inventory
    ShopFacade --> ErrorHandler
    ShopFacade --> PriceManager
    ShopFacade --> LoggingProxy
    OrderMediator --> OrderManager
    OrderManager --> ILogger
    OrderManager --> Order
    Order --> OrderLine
    Order --> DeliveryProxy
    Inventory --> Warehouse
    Warehouse --> Product
    LoggingProxy ..|> ILogger
    LoggingProxy *-- ILogger
    LoggingProxy *-- ILogFormatter
    ILogFormatter ..> LogEvent
    TextFormatter ..|> ILogFormatter
    JsonFormatter ..|> ILogFormatter
    CsvFormatter ..|> ILogFormatter
```

Консоль передает исходную команду фасаду для записи события `USER`. Исходная цепочка обработчиков разбирает команду, включая новые `set_logger` и `set_format`. Сервис `PriceManager` записывает изменения цены с прежним и новым значениями и именем пользователя. Фасад записывает события склада после выполнения операций. Менеджер заказов пишет создание и смену статуса один раз. Исключения на границе консоли обрабатывает `ErrorHandler`.

`LoggingProxy` владеет получателем и форматтером через `std::unique_ptr`. Выбранный форматтер превращает `LogEvent` в строку, а консольный или файловый логгер ее записывает. В режиме `null` форматирование и запись пропускаются. Время в журнале хранится в UTC. JSON сериализуется через JsonCpp. В CSV точки с запятой и переводы строк внутри полей заменяются пробелами, кавычки экранируются удвоением.

Файловый логгер открывает `std::ofstream` в конструкторе и проверяет открытие, запись и сброс буфера. Замена получателя закрывает прежний файл через RAII. Если новый файл открыть не удалось, прежняя конфигурация сохраняется. Копирование логгеров запрещено. Перегрузки `operator<<` для товара, заказа и склада используются в журнале.

Основа проекта взята из третьей работы. Сохранены типы `Price`, `Quantity`, `Weight` и `OrderLine`, резервирование через `OrderMediator`, оплата и возврат, акции, фабрики товаров и сценарии консоли. `DeliveryProxy` сохраняет проверки региона, веса и доступности и делегирует расчет тарифа перевозчику. `Warehouse` глубоко копирует товары при присваивании.

## Проверка

Исходные `WarehouseTests`, `OrderTests` и `ShopTests` проверяют склад, заказы и команды третьей работы. `LogTests` проверяет форматы, экранирование, смену получателя, отключение журнала и ошибки файловых операций. На Linux проверка использует `/dev/full` и `/proc/self/fd`.
