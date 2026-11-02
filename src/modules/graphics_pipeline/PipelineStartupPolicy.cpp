#include "modules/graphics_pipeline/PipelineStartupPolicy.h"

#include <array>
#include <string>


namespace ve
{
    bool PipelineStartupPolicy::hasExistingSave( const std::filesystem::path& saveDirectory, std::uint64_t seed ) {
        const std::string identifier = std::to_string(seed);
        const std::array<std::string, 5> filenames{
            "world_" + identifier + ".vew", "inventory_" + identifier + ".vei",
            "player_" + identifier + ".vep", "oriented_" + identifier + ".vbo",
            "time_" + identifier + ".vet"
        };

        for (const std::string& filename : filenames) {
            if (std::filesystem::exists(saveDirectory / filename))
                return true;
        }
        return false;
    }

    bool PipelineStartupPolicy::shouldAutoStart( const std::filesystem::path& saveDirectory, std::uint64_t seed,
                                                 bool proceduralTerrain, bool enabled ) {
        return enabled && proceduralTerrain && !hasExistingSave(saveDirectory, seed);
    }
}
