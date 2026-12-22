#pragma once

namespace cable::constants
{
// Cable Manager service
constexpr auto serviceName = "xyz.openbmc_project.Cable.Manager";
constexpr auto pimService = "xyz.openbmc_project.Inventory.Manager";

constexpr auto rootPath = "/xyz/openbmc_project/inventory/cable";
constexpr auto systemVpdInvPath = "/xyz/openbmc_project/inventory/system";
constexpr auto pimRootPath = "/xyz/openbmc_project/inventory";
constexpr auto pimInterface = "xyz.openbmc_project.Inventory.Manager";
constexpr auto pimNotifyMethod = "Notify";

// GPIO line names for CDFP0 cable presence detection
constexpr auto cdfp0GpioFarEndPresN = "CDFP0_FE_CABLE_PRES_N";
constexpr auto cdfp0GpioNearEndPresN = "CDFP0_NE_CABLE_PRES_N";
constexpr auto cdfp0GpioPresLeftN = "CDFP0_PRES_LEFT_N";

// GPIO line names for CDFP1 cable presence detection
constexpr auto cdfp1GpioFarEndPresN = "CDFP1_FE_CABLE_PRES_N";
constexpr auto cdfp1GpioNearEndPresN = "CDFP1_NE_CABLE_PRES_N";
constexpr auto cdfp1GpioPresRightP = "CDFP1_PRES_RIGHT_P";

// GPIO line name for BMC position (SLED ID)
constexpr auto huygensSysBmcPosGpio = "SLED_ID";

constexpr auto bmcPositionFile = "/run/openbmc/bmc_position";

constexpr auto redundancyService = "xyz.openbmc_project.State.BMC.Redundancy";
constexpr auto redundancyObjectPath = "/xyz/openbmc_project/state/bmc0";
constexpr auto redundancyInterface = "xyz.openbmc_project.State.BMC.Redundancy";
constexpr auto positionInterface =
    "xyz.openbmc_project.Inventory.Decorator.Position";

constexpr auto roleProperty = "Role";
constexpr auto rolePassive =
    "xyz.openbmc_project.State.BMC.Redundancy.Role.Passive";

// com.ibm.Cables Scope values
constexpr auto scopeNode0 = "com.ibm.Cables.Scope.Node0";
constexpr auto scopeNode1 = "com.ibm.Cables.Scope.Node1";
constexpr auto scopeSystem = "com.ibm.Cables.Scope.System";
constexpr auto scopeNodePrefix = "com.ibm.Cables.Scope.Node";
} // namespace cable::constants
