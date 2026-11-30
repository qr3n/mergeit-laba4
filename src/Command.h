#ifndef SHOP_COMMAND_H
#define SHOP_COMMAND_H

#include <cstdint>
#include <functional>
#include <iosfwd>
#include <memory>

class ShopFacade;

class Command {
public:
    enum class Result : std::uint8_t { Continue, Exit };

    virtual ~Command() = default;
    virtual Result execute(ShopFacade& shop, std::ostream& output) const = 0;

protected:
    Command() = default;
    Command(const Command&) = default;
    Command(Command&&) = default;
    Command& operator=(const Command&) = default;
    Command& operator=(Command&&) = default;
};

using CommandPtr = std::unique_ptr<Command>;

class ActionCommand final : public Command {
public:
    using Action = std::function<void(ShopFacade&, std::ostream&)>;

    explicit ActionCommand(Action action, Result result = Result::Continue);
    Result execute(ShopFacade& shop, std::ostream& output) const override;

private:
    Action action_;
    Result result_;
};

#endif
