#include "Filesystem.hpp"

#include <cstddef>
#include <format>
#include <fstream>
#include <ios>
#include <string>
#include <vector>

namespace Aonir
{
    auto ReadFileAsText(const ExistingFilePath &path) -> std::string
    {
        auto stream = std::ifstream(path.value, std::ios::ate);

        if (!stream.is_open())
        {
            throw FileSystemError(std::format("Cannot open file as text '{}'", path.value.string()));
        }

        const auto size = stream.tellg();
        auto result = std::string(static_cast<std::size_t>(size), '\0');

        if (!stream.read(result.data(), size))
        {
            throw FileSystemError(std::format("Cannot read file as text '{}'", path.value.string()));
        }

        return result;
    }

    auto ReadFileAsBytes(const ExistingFilePath &path) -> std::vector<std::byte>
    {
        auto stream = std::ifstream(path.value, std::ios::ate | std::ios::binary); // NOLINT(bugprone-signed-bitwise)

        if (!stream.is_open())
        {
            throw FileSystemError(std::format("Cannot open file as bytes '{}'", path.value.string()));
        }

        const auto size = stream.tellg();
        auto result = std::vector<std::byte>(static_cast<std::size_t>(size));

        if (!stream.read(reinterpret_cast<char *>(result.data()), size))
        {
            throw FileSystemError(std::format("Cannot read file as bytes '{}'", path.value.string()));
        }

        return result;
    }
}
