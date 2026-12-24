#include "cdfp_handler.hpp"

#include "constants.hpp"
#include "utils.hpp"

#include <phosphor-logging/lg2.hpp>
#include <string>
#include <utility>
#include <xyz/openbmc_project/Common/error.hpp>

namespace cable
{

CdfpHandler::CdfpHandler(std::shared_ptr<ConfigMgr> configMgr) :
    configMgr(std::move(configMgr))
{
}

std::expected<bool, ErrorCode> CdfpHandler::cdfp0CableDetected() noexcept
{
    const auto nearEndRes =
        utils::readGpioVal(constants::cdfp0GpioNearEndPresN);
    if (!nearEndRes)
    {
        lg2::error("Failed to read GPIO '{GPIO}': {ERR}", "GPIO",
                   constants::cdfp0GpioNearEndPresN, "ERR",
                   utils::getErrorCodeMsg(nearEndRes.error()));
        return std::unexpected(ErrorCode::NEAR_END_FAILED);
    }

    const auto farEndRes = utils::readGpioVal(constants::cdfp0GpioFarEndPresN);
    if (!farEndRes)
    {
        lg2::error("Failed to read GPIO '{GPIO}': {ERR}", "GPIO",
                   constants::cdfp0GpioFarEndPresN, "ERR",
                   utils::getErrorCodeMsg(farEndRes.error()));
        return std::unexpected(ErrorCode::FAR_END_FAILED);
    }

    // Active-low: raw 0 → pin asserted → cable end present.
    const bool nearEndPresent = (nearEndRes.value() == 0);
    const bool farEndPresent = (farEndRes.value() == 0);

    if (!nearEndPresent && !farEndPresent)
    {
        lg2::info("Near-end and far-end both absent – cable not present "
                  "{NE_PIN}={NE}, {FE_PIN}={FE}",
                  "NE_PIN", constants::cdfp0GpioNearEndPresN, "NE",
                  nearEndRes.value(), "FE_PIN", constants::cdfp0GpioFarEndPresN,
                  "FE", farEndRes.value());
        return false;
    }

    if (nearEndPresent && !farEndPresent)
    {
        return std::unexpected(ErrorCode::FAR_END_FAILED);
    }

    if (!nearEndPresent && farEndPresent)
    {
        return std::unexpected(ErrorCode::NEAR_END_FAILED);
    }

    const auto leftPresentRes =
        utils::readGpioVal(constants::cdfp0GpioPresLeftN);
    if (!leftPresentRes)
    {
        lg2::error("Failed to read GPIO '{GPIO}': {ERR}", "GPIO",
                   constants::cdfp0GpioPresLeftN, "ERR",
                   utils::getErrorCodeMsg(leftPresentRes.error()));
        return std::unexpected(ErrorCode::CABLE_STATUS_UNKNOWN);
    }

    // Active-low: raw 0 → cable correctly seated.
    // raw 1 (de-asserted) → cable wrongly connected / mis-seated.
    if (leftPresentRes.value() != 0)
    {
        return std::unexpected(ErrorCode::CABLE_WRONGLY_CONNECTED);
    }

    return true;
}

std::expected<bool, ErrorCode> CdfpHandler::cdfp1CableDetected() noexcept
{
    const auto nearEndRes =
        utils::readGpioVal(constants::cdfp1GpioNearEndPresN);
    if (!nearEndRes)
    {
        lg2::error("Failed to read GPIO '{GPIO}': {ERR}", "GPIO",
                   constants::cdfp1GpioNearEndPresN, "ERR",
                   utils::getErrorCodeMsg(nearEndRes.error()));
        return std::unexpected(ErrorCode::NEAR_END_FAILED);
    }

    const auto farEndRes = utils::readGpioVal(constants::cdfp1GpioFarEndPresN);
    if (!farEndRes)
    {
        lg2::error("Failed to read GPIO '{GPIO}': {ERR}", "GPIO",
                   constants::cdfp1GpioFarEndPresN, "ERR",
                   utils::getErrorCodeMsg(farEndRes.error()));
        return std::unexpected(ErrorCode::FAR_END_FAILED);
    }

    // Active-low: raw 0 → pin asserted → cable end present.
    const bool nearEndPresent = (nearEndRes.value() == 0);
    const bool farEndPresent = (farEndRes.value() == 0);

    if (!nearEndPresent && !farEndPresent)
    {
        lg2::info("Near-end and far-end both absent – cable not present "
                  "{NE_PIN}={NE}, {FE_PIN}={FE}",
                  "NE_PIN", constants::cdfp1GpioNearEndPresN, "NE",
                  nearEndRes.value(), "FE_PIN", constants::cdfp1GpioFarEndPresN,
                  "FE", farEndRes.value());
        return false;
    }

    if (nearEndPresent && !farEndPresent)
    {
        return std::unexpected(ErrorCode::FAR_END_FAILED);
    }

    if (!nearEndPresent && farEndPresent)
    {
        return std::unexpected(ErrorCode::NEAR_END_FAILED);
    }

    const auto rightPresentRes =
        utils::readGpioVal(constants::cdfp1GpioPresRightP);
    if (!rightPresentRes)
    {
        lg2::error("Failed to read GPIO '{GPIO}': {ERR}", "GPIO",
                   constants::cdfp1GpioPresRightP, "ERR",
                   utils::getErrorCodeMsg(rightPresentRes.error()));
        return std::unexpected(ErrorCode::CABLE_STATUS_UNKNOWN);
    }

    // Active-high (_P): raw 1 → cable correctly seated.
    // raw 0 (de-asserted) → cable wrongly connected / mis-seated.
    if (rightPresentRes.value() == 0)
    {
        return std::unexpected(ErrorCode::CABLE_WRONGLY_CONNECTED);
    }

    return true;
}

types::CableValidationResults
    CdfpHandler::validateCdfpCables(const std::string& scope) const
{
    // Read this BMC's own role. If the role can't be read, refuse rather than
    // assume anything.
    const auto roleRes = utils::getBmcRole();
    if (!roleRes)
    {
        lg2::error(
            "Failed to determine BMC role; refusing CDFP validation: {ERR}",
            "ERR", utils::getErrorCodeMsg(roleRes.error()));
        throw sdbusplus::xyz::openbmc_project::Common::Error::
            UnsupportedRequest();
    }

    // TODO: Passive BMC check disabled so that cables can be validated from
    // both BMCs. Revisit whether it is needed.
    //
    // if (roleRes.value() == constants::rolePassive)
    // {
    //     lg2::error("CDFP cable validation is not allowed on a passive BMC");
    //     throw sdbusplus::xyz::openbmc_project::Common::Error::
    //         UnsupportedRequest();
    // }

    // Get the BMC position before any scope processing.
    const auto position = utils::getBmcPosition();
    if (position == types::BmcPosition::INVALID_VALUE)
    {
        lg2::error(
            "Failed to determine BMC position; refusing CDFP validation");
        throw sdbusplus::xyz::openbmc_project::Common::Error::
            UnsupportedRequest();
    }

    if (scope == constants::scopeSystem)
    {
        // TODO: Support the system scope once GPIO access to the other node
        // is available. Only this section needs to change then.
        lg2::error("CDFP validation for the system scope is not supported");
        throw sdbusplus::xyz::openbmc_project::Common::Error::
            UnsupportedRequest();
    }

    if (scope != constants::scopeNode0 && scope != constants::scopeNode1)
    {
        lg2::error("Unsupported CDFP validation scope '{SCOPE}'", "SCOPE",
                   scope);
        throw sdbusplus::xyz::openbmc_project::Common::Error::
            UnsupportedRequest();
    }

    if (scope == constants::scopeNode0)
    {
        if (position != types::BmcPosition::POSITION_0)
        {
            // TODO: Add support for validating the cables of the remote BMC
            // node once GPIO access to it is available.
            lg2::error("Unsupported CDFP validation scope '{SCOPE}'", "SCOPE",
                       scope);
            throw sdbusplus::xyz::openbmc_project::Common::Error::
                UnsupportedRequest();
        }
    }

    if (scope == constants::scopeNode1)
    {
        if (position != types::BmcPosition::POSITION_1)
        {

            // TODO: Add support for validating the cables of the remote BMC
            // node once GPIO access to it is available.
            lg2::error("Unsupported CDFP validation scope '{SCOPE}'", "SCOPE",
                       scope);
            throw sdbusplus::xyz::openbmc_project::Common::Error::
                UnsupportedRequest();
        }
    }

    const auto cablesRes = configMgr->getCablesByTypeAndScope("CDFP", scope);
    if (!cablesRes)
    {
        lg2::error("Failed to retrieve CDFP cables for scope [{SCOPE}], "
                   "reason: {ERR}.",
                   "SCOPE", scope, "ERR",
                   utils::getErrorCodeMsg(cablesRes.error()));
        return {};
    }

    lg2::info("CDFP cable validation for scope '{SCOPE}': implementation in "
              "progress",
              "SCOPE", scope);

    const auto& cables = cablesRes.value();
    for ([[maybe_unused]] const auto& cable : cables)
    {
        // TODO: For each cable, call one centralized API that validates CDFP
        // cable (reads the presence GPIOs from the cable's JSON and builds its
        // result: result string, uplink end and downlink end). Store each
        // returned result in a types::CableValidationResults vector and
        // return that vector at the end.
    }

    return {};
}

} // namespace cable
