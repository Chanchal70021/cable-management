#pragma once

#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <sdbusplus/message/native_types.hpp>
#include <string>
#include <tuple>
#include <unordered_map>
#include <variant>
#include <vector>

namespace cable::types
{

// Define a common Dbus variant type
using DbusVariantType = std::variant<bool, uint32_t, uint64_t, std::string>;

// Property name to value.
using PropertyMap = std::map<std::string, DbusVariantType>;

// Interface name to its properties.
using InterfaceMap = std::map<std::string, PropertyMap>;

// Object path to its interfaces.
using ObjectMap = std::map<sdbusplus::message::object_path, InterfaceMap>;

/**
 * @brief Represents the physical position of a BMC
 *
 * POSITION_0 and POSITION_1 are the two valid slots.
 * INVALID_VALUE is returned when the position cannot be determined.
 */
enum class BmcPosition : size_t
{
    POSITION_0 = 0,
    POSITION_1 = 1,
    INVALID_VALUE = std::numeric_limits<size_t>::max()
};

/**
 * @brief VPD collection mode enumeration
 */
enum class VpdCollectionMode
{
    HARDWARE_MODE,
    MIXED_MODE,
    FILE_MODE,
    DEFAULT_MODE = HARDWARE_MODE
};

/**
 * @brief One end of a cable: the com.ibm.Cables ChassisIndex string (e.g.
 *        "com.ibm.Cables.ChassisIndex.Chassis1") and the expanded location
 *        code of the port the cable connects to.
 */
using CableEnd = std::tuple<std::string, std::string>;

/**
 * @brief Validation result for one cable: the com.ibm.Cables Result string
 *        (e.g. "com.ibm.Cables.Result.Success"), uplink end and downlink end.
 */
using CableValidationResult = std::tuple<std::string, CableEnd, CableEnd>;

/**
 * @brief List of cable validation results.
 */
using CableValidationResults = std::vector<CableValidationResult>;

/**
 * @brief Type alias for the cable type (e.g., "CDFP").
 */
using CableType = std::string;

/**
 * @brief Type alias for the scope identifier (e.g.,
 * "com.ibm.Cables.Scope.System", "com.ibm.Cables.Scope.Node0").
 */
using Scope = std::string;

/**
 * @brief List of parsed cable JSON definitions.
 */
using CableJsonList = std::vector<nlohmann::json>;

/**
 * @brief Map of Scope to list of cables belonging to that scope.
 */
using ScopeCableMap = std::unordered_map<Scope, CableJsonList>;

/**
 * @brief Nested map organizing cable configurations:
 *        CableType -> (Scope -> List of cable JSON objects)
 */
using CableTopologyMap = std::unordered_map<CableType, ScopeCableMap>;

} // namespace cable::types
