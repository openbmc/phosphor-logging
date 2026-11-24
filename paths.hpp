#pragma once

#include <filesystem>

extern const char* PERSIST_PATH_ROOT;

namespace phosphor::logging::paths
{

auto error() -> std::filesystem::path;
auto error_json() -> std::filesystem::path;
auto extension() -> std::filesystem::path;
auto artifact() -> std::filesystem::path;
auto clearing() -> std::filesystem::path;
auto trash() -> std::filesystem::path;

} // namespace phosphor::logging::paths
