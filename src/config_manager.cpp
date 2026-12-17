#include "config_manager.hpp"

#include <format>
#include <fstream>
#include <stdexcept>

namespace cable
{

ConfigMgr::ConfigMgr(const std::string& jsonPath)
{
    std::ifstream jsonFile(jsonPath);
    if (!jsonFile.is_open())
    {
        throw std::runtime_error(
            std::format("Failed to open config JSON file: {}", jsonPath));
    }

    try
    {
        parsedCableJson = nlohmann::json::parse(jsonFile);
    }
    catch (const nlohmann::json::parse_error& e)
    {
        throw;
    }

    validateConfigJson(parsedCableJson);
    buildCableMap();
}

void ConfigMgr::buildCableMap()
{
    // The JSON is already validated, so every cable type is either a list of
    // cables or an object of position key -> list of cables.
    for (const auto& [cableType, typeData] : parsedCableJson.items())
    {
        if (typeData.is_array())
        {
            addCables(cableType, typeData);
            continue;
        }

        for (const auto& [posKey, posData] : typeData.items())
        {
            addCables(cableType, posData);
        }
    }
}

void ConfigMgr::addCables(const std::string& cableType,
                          const nlohmann::json& cableArray)
{
    for (const auto& cable : cableArray)
    {
        cableTopologyMap[cableType][cable["scope"].get<std::string>()]
            .push_back(cable);
    }
}

const std::vector<nlohmann::json>& ConfigMgr::getCables(
    const std::string& cableType, const std::string& scope) const noexcept
{
    static const std::vector<nlohmann::json> noCables;

    const auto typeIt = cableTopologyMap.find(cableType);
    if (typeIt == cableTopologyMap.end())
    {
        return noCables;
    }

    const auto scopeIt = typeIt->second.find(scope);
    if (scopeIt == typeIt->second.end())
    {
        return noCables;
    }

    return scopeIt->second;
}

void ConfigMgr::validateConfigJson(const nlohmann::json& jsonObj) const
{
    // Check if top-level is an object
    if (!jsonObj.is_object())
    {
        throw std::runtime_error{"JSON validation failed: Top-level "
                                 "configuration must be an object"};
    }

    // Check if configuration is not empty
    if (jsonObj.empty())
    {
        throw std::runtime_error{
            "JSON validation failed: Configuration object cannot be empty"};
    }

    // Validate each cable type in top-level JSON
    for (const auto& [cableType, typeData] : jsonObj.items())
    {
        if (cableType.empty())
        {
            throw std::runtime_error{
                "JSON validation failed: Cable type key cannot be empty"};
        }

        // Case 1: Position-independent cable list
        if (typeData.is_array())
        {
            validateCableArray(typeData, cableType);
        }
        // Case 2: Position-keyed cable object
        else if (typeData.is_object())
        {
            if (typeData.empty())
            {
                throw std::runtime_error{
                    std::format("JSON validation failed: Position object for "
                                "cable type '{}' cannot be empty",
                                cableType)};
            }

            for (const auto& [posKey, posData] : typeData.items())
            {
                if (posKey.empty())
                {
                    throw std::runtime_error{
                        std::format("JSON validation failed: Position key "
                                    "cannot be empty in cable type '{}'",
                                    cableType)};
                }

                if (!posData.is_array())
                {
                    throw std::runtime_error{std::format(
                        "JSON validation failed: Cables under position '{}' in "
                        "cable type '{}' must be an array",
                        posKey, cableType)};
                }

                validateCableArray(posData,
                                   std::format("{}:{}", cableType, posKey));
            }
        }
        else
        {
            throw std::runtime_error{
                std::format("JSON validation failed: Cable type '{}' value "
                            "must be an array or position-keyed object",
                            cableType)};
        }
    }
}

void ConfigMgr::validateCableArray(const nlohmann::json& cableArray,
                                   std::string_view context) const
{
    if (!cableArray.is_array())
    {
        throw std::runtime_error{std::format(
            "JSON validation failed: Cable list for '{}' must be an array",
            context)};
    }

    if (cableArray.empty())
    {
        throw std::runtime_error{std::format(
            "JSON validation failed: Cable list for '{}' cannot be empty",
            context)};
    }

    for (const auto& cableEntry : cableArray)
    {
        if (!cableEntry.is_object())
        {
            throw std::runtime_error{
                std::format("JSON validation failed: Cable entry under '{}' "
                            "must be an object",
                            context)};
        }

        validateMandatoryTags(cableEntry);
    }
}

void ConfigMgr::validateMandatoryTags(const nlohmann::json& cableJson) const
{
    // Check mandatory field: scope (must be string; the number of nodes is
    // not fixed, so the value is not checked against a list)
    if (!cableJson.contains("scope"))
    {
        throw std::runtime_error{
            "JSON validation failed: Cable missing required 'scope' field"};
    }
    if (!cableJson["scope"].is_string())
    {
        throw std::runtime_error{
            "JSON validation failed: Cable 'scope' field must be a string"};
    }

    // Check mandatory field: id (must be string)
    if (!cableJson.contains("id"))
    {
        throw std::runtime_error{
            "JSON validation failed: Cable missing required 'id' field"};
    }
    if (!cableJson["id"].is_string())
    {
        throw std::runtime_error{
            "JSON validation failed: Cable 'id' field must be a string"};
    }

    // Check mandatory field: inventory_Path (must be string)
    if (!cableJson.contains("inventory_Path"))
    {
        throw std::runtime_error{
            "JSON validation failed: Cable missing required 'inventory_Path' "
            "field"};
    }
    if (!cableJson["inventory_Path"].is_string())
    {
        throw std::runtime_error{
            "JSON validation failed: 'inventory_Path' field must be a string"};
    }

    // Check mandatory field: interfaces (must be object mapping to property
    // objects)
    if (!cableJson.contains("interfaces"))
    {
        throw std::runtime_error{"JSON validation failed: Cable missing "
                                 "required 'interfaces' field"};
    }
    if (!cableJson["interfaces"].is_object())
    {
        throw std::runtime_error{"JSON validation failed: Cable 'interfaces' "
                                 "field must be an object"};
    }

    for (const auto& [ifaceName, ifaceProps] : cableJson["interfaces"].items())
    {
        if (!ifaceProps.is_object())
        {
            throw std::runtime_error{std::format(
                "JSON validation failed: Properties map for interface '{}' "
                "must be an object",
                ifaceName)};
        }
    }

    // Check mandatory cable ends: uplink and downlink (must be objects with
    // string inventory_Path)
    for (const auto& endKey : {"uplink", "downlink"})
    {
        if (!cableJson.contains(endKey))
        {
            throw std::runtime_error{std::format(
                "JSON validation failed: Cable missing required '{}' field",
                endKey)};
        }

        const auto& endObj = cableJson[endKey];
        if (!endObj.is_object())
        {
            throw std::runtime_error{std::format(
                "JSON validation failed: Cable '{}' field must be an object",
                endKey)};
        }

        if (!endObj.contains("inventory_Path"))
        {
            throw std::runtime_error{
                std::format("JSON validation failed: '{}' missing required "
                            "'inventory_Path' "
                            "field",
                            endKey)};
        }

        if (!endObj["inventory_Path"].is_string())
        {
            throw std::runtime_error{std::format(
                "JSON validation failed: '{}' 'inventory_Path' field must be a "
                "string",
                endKey)};
        }
    }
}

} // namespace cable
