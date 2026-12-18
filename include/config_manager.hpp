#pragma once

#include "types.hpp"

#include <nlohmann/json.hpp>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace cable
{

/**
 * @class ConfigMgr
 * @brief Reads, parses, and validates the cable configuration JSON file.
 *
 * The JSON is parsed and validated once, in the constructor, and held for
 * the lifetime of the object. Other components obtain it through
 * getParsedJson(). The cable map is built once, in the constructor, by cable
 * type followed by scope.
 */
class ConfigMgr
{
  public:
    ConfigMgr() = delete;
    ConfigMgr(const ConfigMgr&) = delete;
    ConfigMgr& operator=(const ConfigMgr&) = delete;
    ConfigMgr(ConfigMgr&&) = delete;
    ConfigMgr& operator=(ConfigMgr&&) = delete;

    /**
     * @brief Construct a ConfigMgr and parse/validate the given JSON file.
     *
     * @param[in] jsonPath  Path to the cable configuration JSON file.
     *
     * @throws std::runtime_error if the file cannot be opened or fails
     * validation.
     * @throws nlohmann::json::parse_error if the file is not valid JSON.
     */
    explicit ConfigMgr(const std::string& jsonPath);

    /**
     * @brief ConfigMgr Destructor.
     */
    ~ConfigMgr() = default;

    /**
     * @brief Validate the cable configuration JSON structure and mandatory
     * fields.
     *
     * @param[in] jsonObj Parsed JSON object to validate.
     *
     * @throws std::runtime_error if validation fails on any required field or
     * structure.
     */
    void validateConfigJson(const nlohmann::json& jsonObj) const;

    /**
     * @brief Get the parsed configuration JSON.
     *
     * @return Reference to the parsed JSON, valid for the lifetime of this
     *         object.
     */
    inline const nlohmann::json& getParsedJson() const noexcept
    {
        return parsedCableJson;
    }

  private:
    /**
     * @brief Build the cable map from the validated JSON.
     *
     * @note The map organizes cables by cable type followed by scope based on
     *       the optional 'node' field present in the uplink and downlink
     *       endpoints of each cable in the JSON configuration.
     */
    void buildCableMap();

    /**
     * @brief Populate the cable map with a list of cable definitions.
     *
     * @note Adds cables under the system scope, as well as under the specific
     *       node scope determined by the optional 'node' field of each cable
     *       end (uplink and downlink).
     *
     * @param[in] cableType   Cable type the cables belong to.
     * @param[in] cableArray  Array of validated cable JSON objects.
     */
    void populateCableMap(const std::string& cableType,
                          const nlohmann::json& cableArray);

    /**
     * @brief Validate an array of cable JSON objects.
     *
     * @param[in] cableArray Array of cable JSON objects.
     * @param[in] context    Context identifier (e.g. cable type or position).
     */
    void validateCableArray(const nlohmann::json& cableArray,
                            std::string_view context) const;

    /**
     * @brief Validate mandatory tags of a cable object.
     *
     * @param[in] cableJson JSON object for one cable.
     */
    void validateMandatoryTags(const nlohmann::json& cableJson) const;

    nlohmann::json parsedCableJson;

    // Cable map: cable JSON objects by cable type, followed by scope.
    types::CableTopologyMap cableTopologyMap;
};

} // namespace cable
