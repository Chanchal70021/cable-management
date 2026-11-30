#include "config.h"

#include "manager.hpp"

#include "cdfp_handler.hpp"
#include "constants.hpp"
#include "utils.hpp"

#include <phosphor-logging/lg2.hpp>
#include <string>
#include <vector>
#include <xyz/openbmc_project/Common/error.hpp>

namespace cable
{

Manager::Manager(sdbusplus::asio::object_server& objectServer) :
    interface(
        objectServer.add_interface(constants::rootPath, constants::serviceName))
{
    initConfigMgr();
    cdfpHandler = std::make_unique<CdfpHandler>(configMgr);

    interface->register_method("GetBmcPosition", []() {
        const auto position = utils::getBmcPosition();
        if (position == types::BmcPosition::INVALID_VALUE)
        {
            throw sdbusplus::xyz::openbmc_project::Common::Error::
                ResourceNotFound();
        }
        return static_cast<size_t>(position);
    });

    interface->register_method(
        "ValidateCdfpCables", [this](const std::string& scope) {
            return cdfpHandler->validateCdfpCables(scope);
        });

    interface->initialize();

    lg2::info("Manager initialised on path '{PATH}' interface '{IFACE}'",
              "PATH", constants::rootPath, "IFACE", constants::serviceName);
}

Manager::~Manager()
{
}

void Manager::initConfigMgr()
{
    try
    {
        // TODO: For now the config is hardcoded to the Huygens 4N JSON only.
        // Revisit once multiple JSON files are involved, so the file to parse
        // is selected based on the system configuration.
        configMgr = std::make_shared<ConfigMgr>(HUYGENS_4N_CABLE_JSON_PATH);
    }
    catch (const std::exception& e)
    {
        // TODO: Log a PEL for the config failure.
        lg2::error("Failed to initialise config manager: {ERROR}", "ERROR", e);
    }
}

} // namespace cable
