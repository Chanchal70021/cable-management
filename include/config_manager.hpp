#pragma once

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
 * type followed by scope, and is queried through getCables().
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

    /**
     * @brief Get the cables of a cable type that belong to a scope.
     *
     * The scope of a cable is its mandatory 'scope' field.
     *
     * @param[in] cableType Cable type, i.e. the top-level JSON key (e.g.
     *                      "CDFP").
     * @param[in] scope     Scope string (e.g. "com.ibm.Cables.Scope.Node0").
     *
     * @return The JSON objects of the matching cables, or an empty vector if
     *         there are none. Valid for the lifetime of this object.
     */
    const std::vector<nlohmann::json>& getCables(
        const std::string& cableType, const std::string& scope) const noexcept;

  private:
    /**
     * @brief Build the cable map, by cable type followed by scope, from the
     *        validated JSON.
     */
    void buildCableMap();

    /**
     * @brief Add the cables of one list to the cable map, by their 'scope'.
     *
     * @param[in] cableType   Cable type the cables belong to.
     * @param[in] cableArray  Array of validated cable JSON objects.
     */
    void addCables(const std::string& cableType,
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

    /// Cable map: cable JSON objects by cable type, followed by scope.
    std::unordered_map<std::string,
                       std::unordered_map<std::string,
                                          std::vector<nlohmann::json>>>
        cableTopologyMap;
};

} // namespace cable
