#include "handler.hpp"

#include "cdfp_handler.hpp"
#include "utils.hpp"

#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <phosphor-logging/lg2.hpp>
#include <system_error>
#include <utility>

namespace cable
{

namespace
{

/**
 * @brief Write BMC position to file
 *
 * Writes the BMC position value to /run/openbmc/bmc_position file.
 * Creates the directory if it doesn't exist.
 *
 * @param[in] position - BMC position value to write
 */
void writeBmcPositionToFile(const size_t position)
{
    const std::filesystem::path filePath{constants::bmcPositionFile};

    try
    {
        // Create directory if it doesn't exist
        std::error_code ec;
        if (!std::filesystem::exists(filePath.parent_path(), ec))
        {
            std::filesystem::create_directories(filePath.parent_path(), ec);
            if (ec)
            {
                lg2::error("Failed to create directory {DIR}: {ERR}", "DIR",
                           filePath.parent_path().string(), "ERR",
                           ec.message());
                return;
            }
        }

        // Write position to file
        std::ofstream outFile;
        outFile.exceptions(std::ofstream::failbit | std::ofstream::badbit);
        outFile.open(filePath);

        outFile << position;
        lg2::info("Successfully wrote BMC position to file: {FILE}", "FILE",
                  filePath.string());
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception writing BMC position " << position
                  << " to file: " << e.what() << '\n';
    }
}

} // namespace

Handler::Handler()
{
    // TODO to determine if the system qualifies for BMC position.
    readAndPublishBmcPosition();
}

void Handler::readAndPublishBmcPosition()
{
    types::BmcPosition position = types::BmcPosition::INVALID_VALUE;
    try
    {
        std::string errMsg = "";
        auto cdfp0PresentRes = CdfpHandler::cdfp0CableDetected();
        if (!cdfp0PresentRes.has_value())
        {
            errMsg =
                std::format("Failed to detect CDFP cable 0 with error : {}.",
                            utils::getErrorCodeMsg(cdfp0PresentRes.error()));
            // System might be in splitmode hence proceeding further .
        }

        auto splitModeRes = utils::isSplitModeDetected();
        if (!splitModeRes.has_value())
        {
            errMsg +=
                std::format(" Failed to detect split mode with error : {}.",
                            utils::getErrorCodeMsg(splitModeRes.error()));
        }

        position = [&]() -> types::BmcPosition {
            if (splitModeRes.value_or(false))
            {
                // In split mode no CDFP cable should be connected.
                if (cdfp0PresentRes.value_or(false))
                {
                    lg2::error("System is in split mode but CDFP cable 0 is "
                               "connected");
                    return types::BmcPosition::INVALID_VALUE;
                }

                errMsg += " System is in split mode.";
                lg2::info("{MSG}", "MSG", errMsg);
                return types::BmcPosition::POSITION_0;
            }

            // Not in splitmode (or split mode unknown) and no CDFP cable 0
            // connected
            if (!cdfp0PresentRes.value_or(false))
            {
                errMsg += " Unable to determine BMC position.";
                lg2::error("{ERR}", "ERR", errMsg);
                return types::BmcPosition::INVALID_VALUE;
            }

            // CDFP cable 0 present : position comes from GPIO.
            auto gpioValRes =
                utils::readGpioVal(constants::huygensSysBmcPosGpio);
            if (!gpioValRes.has_value())
            {
                lg2::error("Failed to read GPIO '{GPIO}': {ERR}", "GPIO",
                           constants::huygensSysBmcPosGpio, "ERR",
                           utils::getErrorCodeMsg(gpioValRes.error()));
                return types::BmcPosition::INVALID_VALUE;
            }
            return static_cast<types::BmcPosition>(gpioValRes.value());
        }();

        const size_t bmcPosition = static_cast<size_t>(position);
        lg2::info("Evaluated Bmc position: {POS}", "POS", bmcPosition);

        types::ObjectMap objectMap;
        objectMap[sdbusplus::message::object_path(constants::systemVpdInvPath)]
                 [constants::positionInterface]["Position"] = bmcPosition;

        if (!utils::callPIM(std::move(objectMap)))
        {
            lg2::error("Updating BMC position failed for path [{PATH}], bmc "
                       "position: {POS}",
                       "PATH", constants::systemVpdInvPath, "POS", bmcPosition);
        }

        writeBmcPositionToFile(bmcPosition);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception happened while publishing Bmc position: "
                  << static_cast<size_t>(position) << ", error: " << e.what()
                  << '\n';
    }
}
} // namespace cable
