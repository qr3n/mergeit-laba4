cmake_minimum_required(VERSION 3.16)
project(shop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)
find_package(PkgConfig REQUIRED)
pkg_check_modules(JSONCPP REQUIRED IMPORTED_TARGET jsoncpp)

add_library(shop_core
    src/CashbackDiscount.cpp
    src/Clothing.cpp
    src/Command.cpp
    src/CommandHandler.cpp
    src/CommandParser.cpp
    src/Console.cpp
    src/CourierDelivery.cpp
    src/Delivery.cpp
    src/DeliveryProxy.cpp
    src/Electronics.cpp
    src/Food.cpp
    src/FreeDeliveryDiscount.cpp
    src/GiftDiscount.cpp
    src/Inventory.cpp
    src/LoggingProxy.cpp
    src/ConsoleLogger.cpp
    src/CsvFormatter.cpp
    src/ErrorHandler.cpp
    src/FileLogger.cpp
    src/FormatterFactory.cpp
    src/JsonFormatter.cpp
    src/LogEvent.cpp
    src/StreamLogger.cpp
    src/TextFormatter.cpp
    src/Order.cpp
    src/OrderLine.cpp
    src/OrderManager.cpp
    src/OrderMediator.cpp
    src/OrderStatus.cpp
    src/PercentDiscount.cpp
    src/PickupDelivery.cpp
    src/PostDelivery.cpp
    src/Price.cpp
    src/PriceManager.cpp
    src/Product.cpp
    src/ProductFactory.cpp
    src/ProductType.cpp
    src/Quantity.cpp
    src/ShopFacade.cpp
    src/ShopSettings.cpp
    src/ShopView.cpp
    src/Warehouse.cpp
    src/Weight.cpp
)

target_include_directories(shop_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_link_libraries(shop_core PRIVATE PkgConfig::JSONCPP)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(shop_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(shop src/main.cpp)
target_link_libraries(shop PRIVATE shop_core)

if(BUILD_TESTING)
    foreach(suite Warehouse Order Shop)
        add_executable(${suite}Tests tests/${suite}Tests.cpp)
        target_link_libraries(${suite}Tests PRIVATE shop_core)
        add_test(NAME ${suite}Tests COMMAND ${suite}Tests)
    endforeach()
    add_executable(LogTests tests/LogTests.cpp)
    target_link_libraries(LogTests PRIVATE shop_core PkgConfig::JSONCPP)
    add_test(NAME LogTests COMMAND LogTests)
endif()
