#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "Exception.hpp"

namespace Aonir
{
    struct ExistingFilePath
    {
        std::filesystem::path value;
    };

    class FileSystemError : public Exception
    {
    public:
        using Exception::Exception;
    };

    [[nodiscard]] AONIR_CORE_API auto ReadFileAsText(const ExistingFilePath &path) -> std::string;
    [[nodiscard]] AONIR_CORE_API auto ReadFileAsBytes(const ExistingFilePath &path) -> std::vector<std::byte>;
}
