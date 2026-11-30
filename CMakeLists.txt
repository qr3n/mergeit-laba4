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
    src/CommandHandler.cpp
    src/CommandInput.cpp
    src/ConsoleLogger.cpp
    src/CourierDelivery.cpp
    src/CsvFormatter.cpp
    src/Delivery.cpp
    src/DeliveryProxy.cpp
    src/ErrorHandler.cpp
    src/FileLogger.cpp
    src/FormatterFactory.cpp
    src/FreeDeliveryDiscount.cpp
    src/GiftDiscount.cpp
    src/JsonFormatter.cpp
    src/LogEvent.cpp
    src/LoggingProxy.cpp
    src/Order.cpp
    src/OrderManager.cpp
    src/OrderStatus.cpp
    src/PercentDiscount.cpp
    src/PickupDelivery.cpp
    src/PostDelivery.cpp
    src/PriceManager.cpp
    src/Product.cpp
    src/ProductType.cpp
    src/ShopFacade.cpp
    src/StreamLogger.cpp
    src/TextFormatter.cpp
    src/Warehouse.cpp
)

target_include_directories(shop_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(shop_core PRIVATE PkgConfig::JSONCPP)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(shop_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(shop src/main.cpp src/ShopDemo.cpp)
target_link_libraries(shop PRIVATE shop_core)

if(BUILD_TESTING)
    add_executable(orders_tests tests/OrderTests.cpp)
    target_link_libraries(orders_tests PRIVATE shop_core)
    add_test(NAME orders_tests COMMAND orders_tests)

    add_executable(log_tests tests/LogTests.cpp)
    target_link_libraries(log_tests PRIVATE shop_core PkgConfig::JSONCPP)
    add_test(NAME log_tests COMMAND log_tests)
endif()
