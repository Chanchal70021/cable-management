#pragma once

#include "cdfp_handler.hpp"
#include "config_manager.hpp"
#include "constants.hpp"
#include "types.hpp"

#include <memory>
#include <sdbusplus/asio/object_server.hpp>

namespace cable
{

/**
 * @class Manager
 * @brief Implements the D-Bus APIs exposed by the cable-manager daemon.
 *
 * The Manager class owns the D-Bus interface for the cable-manager service.
 * All methods exposed on that interface are registered and dispatched here.
 *
 */
class Manager
{
  public:
    Manager() = delete;
    Manager(const Manager&) = delete;
    Manager& operator=(const Manager&) = delete;
    Manager(Manager&&) = delete;
    Manager& operator=(Manager&&) = delete;

    /**
     * @brief Construct a Manager and register the D-Bus interface.
     *
     * @param[in] objectServer  sdbusplus object server
     */
    explicit Manager(sdbusplus::asio::object_server& objectServer);

    ~Manager();

  private:
    std::shared_ptr<sdbusplus::asio::dbus_interface> interface;

    /**
     * @brief Config manager instance.
     *
     * Null if initConfigMgr() failed to create it.
     */
    std::shared_ptr<ConfigMgr> configMgr;

    /**
     * @brief Create the ConfigMgr, which parses the cable configuration JSON.
     *
     * Catches any exception thrown by the ConfigMgr constructor so that a bad
     * or missing config does not abort the daemon. On failure configMgr is
     * left null.
     *
     * @note ToDo: Log a PEL on failure.
     */
    void initConfigMgr();

    /** @brief CDFP cable handler instance. */
    std::unique_ptr<CdfpHandler> cdfpHandler;
};

} // namespace cable
