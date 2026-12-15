#include "config.h"

#include "ael_location.hpp"
#include "extensions.hpp"

#include <nlohmann/json.hpp>

#include <map>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

namespace phosphor::logging::extensions::ael
{
namespace
{

constexpr auto boardPath = "/xyz/openbmc_project/inventory/system/board/MB";

const std::string thresholdEvent =
    "xyz.openbmc_project.Sensor.Threshold.ReadingAboveLowerCriticalThreshold";
const std::map<std::string, std::string> gpuTemp{{"SENSOR_NAME", "GPU0_TEMP"}};

// The AMD block the runtime metadata providers build for an event.
nlohmann::json amdBlock(const std::string& message,
                        const std::map<std::string, std::string>& data)
{
    nlohmann::json metadata = nlohmann::json::object();
    for (auto& provider : Extensions::getRuntimeMetadataFunctions())
    {
        provider(metadata, message, Entry::Level::Critical, data);
    }
    return metadata.value("AMD", nlohmann::json());
}

} // namespace

TEST(RackUnitLocation, ReportsTheLocationCode)
{
    RackUnitLocation location{boardPath};
    location.set("C05");
    EXPECT_EQ(location.get(), "C05");
}

// An empty or absent LocationCode is unknown; it is never replaced by the
// object path or a made-up position.
TEST(RackUnitLocation, EmptyOrMissingIsUnknown)
{
    RackUnitLocation location{boardPath};
    EXPECT_EQ(location.get(), std::nullopt);
    location.set("C05");
    location.set("");
    EXPECT_EQ(location.get(), std::nullopt);
}

// EntityManager may publish the board after logging has started; events
// logged after that must carry the location.
TEST(RackUnitLocation, PicksUpALateLocation)
{
    RackUnitLocation location{boardPath};
    ASSERT_EQ(location.get(), std::nullopt);
    location.set("C07");
    EXPECT_EQ(location.get(), "C07");
}

TEST(RackUnitLocation, FollowsChanges)
{
    RackUnitLocation location{boardPath};
    location.set("C05");
    location.set("S02");
    EXPECT_EQ(location.get(), "S02");
}

// An inventory service restart removes the object and adds it back.
TEST(RackUnitLocation, RecoversFromInventoryRestart)
{
    RackUnitLocation location{boardPath};
    location.set("C05");
    location.clear();
    EXPECT_EQ(location.get(), std::nullopt);
    location.set("C05");
    EXPECT_EQ(location.get(), "C05");
}

// The LUT names the inventory object that holds the location; any other
// configured value is not a location source.
TEST(RackUnitLocation, NeedsAnObjectPath)
{
    RackUnitLocation location{"C03"};
    location.set("C05");
    EXPECT_EQ(location.get(), std::nullopt);
}

// A platform may define what an unknown position reads as (for example
// "C00" when no tag can be read) instead of null.
TEST(RackUnitLocation, ReportsTheFallbackWhileUnknown)
{
    RackUnitLocation location{boardPath, "C00"};
    EXPECT_EQ(location.get(), "C00");
    location.set("C05");
    EXPECT_EQ(location.get(), "C05");
    location.set("");
    EXPECT_EQ(location.get(), "C00");
    location.set("C05");
    location.clear();
    EXPECT_EQ(location.get(), "C00");
}

// An event with an AFID carries the location code, or the configured
// fallback (null if none) while it is unknown, and never the LUT's object
// path.
TEST(RackUnitLocation, AFIDEventCarriesTheLocationCode)
{
    rackUnitLocation().clear();
    auto block = amdBlock(thresholdEvent, gpuTemp);
    ASSERT_TRUE(block.contains("AMDFieldIdentifiers"));
    if (std::string_view{RACK_UNIT_POSITION_FALLBACK}.empty())
    {
        EXPECT_TRUE(block["RackUnitPosition"].is_null());
    }
    else
    {
        EXPECT_EQ(block["RackUnitPosition"], RACK_UNIT_POSITION_FALLBACK);
    }

    rackUnitLocation().set("C05");
    block = amdBlock(thresholdEvent, gpuTemp);
    EXPECT_EQ(block["RackUnitPosition"], "C05");
    EXPECT_EQ(block.dump().find(boardPath), std::string::npos);
    rackUnitLocation().clear();
}

// An event without an AFID still gets no AMD block, so carrying a location
// never marks an entry as holding CPER data.
TEST(RackUnitLocation, EventWithoutAFIDGetsNoBlock)
{
    rackUnitLocation().set("C05");
    EXPECT_TRUE(amdBlock("xyz.openbmc_project.Common.Error.InternalFailure", {})
                    .is_null());
    rackUnitLocation().clear();
}

} // namespace phosphor::logging::extensions::ael
