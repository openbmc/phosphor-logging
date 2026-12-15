#include "config.h"

#include "ael_location.hpp"

#include "amd_afid_utils.hpp"

#include <phosphor-logging/lg2.hpp>
#include <sdbusplus/message.hpp>

#include <algorithm>
#include <map>
#include <utility>
#include <variant>

namespace phosphor::logging::extensions::ael
{

namespace
{
constexpr auto mapperService = "xyz.openbmc_project.ObjectMapper";
constexpr auto mapperPath = "/xyz/openbmc_project/object_mapper";
constexpr auto mapperInterface = "xyz.openbmc_project.ObjectMapper";
constexpr auto locationCodeInterface =
    "xyz.openbmc_project.Inventory.Decorator.LocationCode";
constexpr auto locationCodeProperty = "LocationCode";
} // namespace

RackUnitLocation::RackUnitLocation(const std::string& configured,
                                   std::string fallbackCode) :
    objectPath(configured.starts_with('/') ? configured : std::string{}),
    fallback(std::move(fallbackCode))
{}

std::optional<std::string> RackUnitLocation::get()
{
    if (!locationCode)
    {
        refresh();
        if (!fallback.empty())
        {
            return fallback;
        }
    }
    return locationCode;
}

void RackUnitLocation::set(const std::string& code)
{
    if (objectPath.empty() || code.empty())
    {
        locationCode.reset();
        return;
    }
    locationCode = code;
}

void RackUnitLocation::clear()
{
    locationCode.reset();
}

void RackUnitLocation::watch(sdbusplus::bus_t&& newBus)
{
    if (objectPath.empty())
    {
        return;
    }
    bus.emplace(std::move(newBus));

    namespace rules = sdbusplus::bus::match::rules;
    matches.emplace_back(
        *bus, rules::interfacesAddedAtPath(objectPath),
        [this](sdbusplus::message_t& msg) { fetchFrom(msg.get_sender()); });
    matches.emplace_back(
        *bus, rules::interfacesRemovedAtPath(objectPath),
        [this](sdbusplus::message_t& msg) {
            try
            {
                sdbusplus::object_path path;
                std::vector<std::string> interfaces;
                msg.read(path, interfaces);
                if (std::ranges::contains(interfaces, locationCodeInterface))
                {
                    clear();
                }
            }
            catch (const std::exception& e)
            {
                lg2::error("Bad InterfacesRemoved for {PATH}: {ERROR}", "PATH",
                           objectPath, "ERROR", e.what());
            }
        });
    matches.emplace_back(
        *bus, rules::propertiesChanged(objectPath, locationCodeInterface),
        [this](sdbusplus::message_t& msg) {
            try
            {
                std::string interface;
                std::map<std::string, std::variant<std::string>> changed;
                msg.read(interface, changed);
                if (auto it = changed.find(locationCodeProperty);
                    it != changed.end())
                {
                    set(std::get<std::string>(it->second));
                }
            }
            catch (const std::exception& e)
            {
                lg2::error("Bad PropertiesChanged for {PATH}: {ERROR}", "PATH",
                           objectPath, "ERROR", e.what());
            }
        });

    refresh();
}

void RackUnitLocation::refresh()
{
    if (!bus || lookingUp || reading)
    {
        return;
    }
    lookingUp = true;

    try
    {
        auto method = bus->new_method_call(mapperService, mapperPath,
                                           mapperInterface, "GetObject");
        method.append(objectPath,
                      std::vector<std::string>{locationCodeInterface});
        ownerCall = method.call_async([this](sdbusplus::message_t reply) {
            lookingUp = false;
            if (reply.is_method_error())
            {
                return;
            }
            try
            {
                std::map<std::string, std::vector<std::string>> owners;
                reply.read(owners);
                if (!owners.empty())
                {
                    fetchFrom(owners.begin()->first);
                }
            }
            catch (const std::exception& e)
            {
                lg2::error("Bad GetObject reply for {PATH}: {ERROR}", "PATH",
                           objectPath, "ERROR", e.what());
            }
        });
    }
    catch (const std::exception& e)
    {
        lookingUp = false;
        lg2::error("Failed to look up the owner of {PATH}: {ERROR}", "PATH",
                   objectPath, "ERROR", e.what());
    }
}

void RackUnitLocation::fetchFrom(const std::string& service)
{
    reading = true;

    try
    {
        auto method =
            bus->new_method_call(service.c_str(), objectPath.c_str(),
                                 "org.freedesktop.DBus.Properties", "Get");
        method.append(locationCodeInterface, locationCodeProperty);
        valueCall = method.call_async([this](sdbusplus::message_t reply) {
            reading = false;
            if (reply.is_method_error())
            {
                return;
            }
            try
            {
                std::variant<std::string> value;
                reply.read(value);
                set(std::get<std::string>(value));
            }
            catch (const std::exception& e)
            {
                lg2::error("Bad LocationCode reply for {PATH}: {ERROR}", "PATH",
                           objectPath, "ERROR", e.what());
            }
        });
    }
    catch (const std::exception& e)
    {
        reading = false;
        lg2::error("Failed to read the LocationCode of {PATH}: {ERROR}", "PATH",
                   objectPath, "ERROR", e.what());
    }
}

RackUnitLocation& rackUnitLocation()
{
    static RackUnitLocation location{getStaticData().rackUnitPosition,
                                     RACK_UNIT_POSITION_FALLBACK};
    return location;
}

} // namespace phosphor::logging::extensions::ael
