#pragma once

#include <cstdint>
#include <filesystem>


namespace ve
{
    class PipelineStartupPolicy {
        public:
            static bool hasExistingSave( const std::filesystem::path& saveDirectory, std::uint64_t seed );
            static bool shouldAutoStart( const std::filesystem::path& saveDirectory, std::uint64_t seed,
                                         bool proceduralTerrain, bool enabled );
    };
}
