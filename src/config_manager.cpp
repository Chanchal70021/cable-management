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

        // TODO: Add validation for mandatory tags (id, inventory_Path,
        // interfaces)
        // TODO: Add validation for cable ends (uplink, downlink)
    }
}

} // namespace cable
