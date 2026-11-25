#pragma once

#include "config_manager.hpp"
#include "error_code.hpp"
#include "types.hpp"

#include <expected>
#include <memory>
#include <string>

namespace cable
{

/**
 * @brief Groups CDFP cable specific handling tasks.
 */
class CdfpHandler
{
  public:
    /**
     * @brief Construct a CdfpHandler.
     *
     * @param[in] configMgr  Shared pointer to Config manager
     */
    explicit CdfpHandler(std::shared_ptr<ConfigMgr> configMgr);

    // Deleted methods
    CdfpHandler(const CdfpHandler&) = delete;
    CdfpHandler& operator=(const CdfpHandler&) = delete;
    CdfpHandler(CdfpHandler&&) = delete;
    CdfpHandler& operator=(CdfpHandler&&) = delete;

    /**
     * @brief Detect whether CDFP cable 0 is present.
     *
     * @return true if present, false if absent, or errorCode on failure.
     */
    static std::expected<bool, ErrorCode> cdfp0CableDetected() noexcept;

    /**
     * @brief Detect whether CDFP cable 1 is present.
     *
     * @return true if present, false if absent, or errorCode on failure.
     */
    static std::expected<bool, ErrorCode> cdfp1CableDetected() noexcept;

    /**
     * @brief Validate configured cdfp cables for a given scope.
     *
     * Based on the scope, reads the required parameters to validate the CDFP
     * cables in the system.
     *
     * @param[in] scope Which cables the request covers.
     * @return Vector of cable validation results based on the scope.
     * @throws UnsupportedRequest if the request is not supported.
     */
    types::CableValidationResults
        validateCdfpCables(const std::string& scope) const;

  private:
    std::shared_ptr<ConfigMgr> configMgr;
};

} // namespace cable
