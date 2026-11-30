#include "Command.h"

#include <utility>

ActionCommand::ActionCommand(Action action, Result result) : action_(std::move(action)), result_(result) {}

Command::Result ActionCommand::execute(ShopFacade& shop, std::ostream& output) const {
    action_(shop, output);
    return result_;
}
