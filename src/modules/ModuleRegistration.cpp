#include "modules/ModuleManager.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

#if defined(VE_ENABLE_GRAPHICS_PIPELINE_VISUALIZER)
#include "modules/graphics_pipeline/GraphicsPipelineVisualizer.h"
#include "modules/graphics_pipeline/PipelineStartupPolicy.h"
#endif


namespace ve
{
    void ModuleManager::registerConfiguredModules( const ModuleStartupContext& context ) {
#if defined(VE_ENABLE_GRAPHICS_PIPELINE_VISUALIZER)
        GraphicsPipelineSettings settings{};
        if (const char* value = std::getenv("VOXELENGINE_PIPELINE_STAGE_SECONDS"))
            settings.transformSeconds = std::stof(value);
        if (const char* value = std::getenv("VOXELENGINE_PIPELINE_RASTER_SECONDS"))
            settings.rasterSeconds = std::stof(value);
        if (const char* value = std::getenv("VOXELENGINE_PIPELINE_MAX_TRIANGLES"))
            settings.maxTriangles = std::stoi(value);
        if (const char* value = std::getenv("VOXELENGINE_PIPELINE_WIRE_PIXELS"))
            settings.wireThicknessPixels = std::stof(value);
        if (const char* value = std::getenv("VOXELENGINE_PIPELINE_POINT_PIXELS"))
            settings.pointSizePixels = std::stof(value);
        if (const char* value = std::getenv("VOXELENGINE_PIPELINE_UI"))
            settings.showModuleUi = std::string(value) != "0";
        if (const char* value = std::getenv("VOXELENGINE_PIPELINE_GAME_UI"))
            settings.showGameplayUi = std::string(value) == "1";
        if (const char* value = std::getenv("VOXELENGINE_PIPELINE_INTERRUPT"))
            settings.keyboardInterrupt = std::string(value) != "0";

        const char* flag = std::getenv("VOXELENGINE_PIPELINE_VISUALIZER");
        const bool enabled = flag == nullptr || std::string(flag) != "0";
        const bool autoStart = PipelineStartupPolicy::shouldAutoStart(
            context.saveDirectory, context.worldSeed, context.proceduralTerrain, enabled
        );
        if (!registerModule("graphics_pipeline", std::make_unique<GraphicsPipelineVisualizer>(settings), autoStart))
            throw std::runtime_error("Unable to register graphics pipeline module");

        std::cout << "[Module] F4: Start/Skip Pipeline | F5: Module UI | F6: Game HUD | F7: Interrupt\n";
#else
        (void)context;
#endif
    }
}
