#ifndef SHOP_SHOPFACADE_H
#define SHOP_SHOPFACADE_H

#include "CommandHandler.h"
#include "ErrorHandler.h"
#include "LoggingProxy.h"
#include "OrderManager.h"
#include "PriceManager.h"
#include "Warehouse.h"

class ShopFacade {
public:
    ShopFacade();
    explicit ShopFacade(std::shared_ptr<LoggingProxy> logger, OrderManager::Limits limits = {});

    bool processInput(const std::string& command, const std::string& actor = "guest");

private:
    void registerCommands();
    void addHandler(std::string_view verb, CommandHandler::Action action);
    void addProduct(CommandInput& input);
    void createOrder(CommandInput& input, const std::string& actor);
    void changePrice(CommandInput& input, const std::string& actor);
    void changeOrderStatus(CommandInput& input, OrderStatus status);
    void receiveStock(CommandInput& input);
    void removeStock(CommandInput& input, StockRemoval reason);
    void moveStock(CommandInput& input);
    void setDelivery(CommandInput& input);
    void show(CommandInput& input);

    [[nodiscard]] const Product& findProduct(int id) const;
    [[nodiscard]] Warehouse& findWarehouse(const std::string& name);

    std::shared_ptr<LoggingProxy> logger_;
    Warehouse main_;
    Warehouse secondary_;
    OrderManager orders_;
    PriceManager prices_;
    ErrorHandler errors_;
    std::map<int, Product> catalog_;
    std::unique_ptr<CommandHandler> commands_;
};

#endif
