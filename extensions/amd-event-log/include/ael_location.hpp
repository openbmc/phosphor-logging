#pragma once

#include <sdbusplus/bus.hpp>
#include <sdbusplus/bus/match.hpp>
#include <sdbusplus/slot.hpp>

#include <optional>
#include <string>
#include <vector>

namespace phosphor::logging::extensions::ael
{

/**
 * @brief The LocationCode of the inventory object that the reverse LUT names
 *        as rackUnitPosition.
 *
 * The value is cached and kept current from D-Bus signals and non-blocking
 * reads, so reporting it never waits on D-Bus.
 */
class RackUnitLocation
{
  public:
    /** @param[in] configured - The LUT rackUnitPosition object path.
     *  @param[in] fallbackCode - Reported while the location code is unknown;
     *                            empty reports nothing.
     */
    explicit RackUnitLocation(const std::string& configured,
                              std::string fallbackCode = {});

    /** @brief The cached location code, or the fallback while it is unknown.
     *
     *  While it is unknown, a background read is started for later events.
     *  The configured object path itself is never returned.
     */
    std::optional<std::string> get();

    /** @brief Record the object's LocationCode; empty means unknown. */
    void set(const std::string& code);

    /** @brief Forget the location code, as when the object goes away. */
    void clear();

    /** @brief Read the location code and follow its changes on a bus. */
    void watch(sdbusplus::bus_t&& bus);

  private:
    void refresh();
    void fetchFrom(const std::string& service);

    std::string objectPath;
    std::string fallback;
    std::optional<std::string> locationCode;
    std::optional<sdbusplus::bus_t> bus;
    std::vector<sdbusplus::bus::match_t> matches;
    std::optional<sdbusplus::slot_t> ownerCall;
    std::optional<sdbusplus::slot_t> valueCall;
    bool lookingUp = false;
    bool reading = false;
};

/** @brief The rack unit location for this platform's LUT. */
RackUnitLocation& rackUnitLocation();

} // namespace phosphor::logging::extensions::ael
