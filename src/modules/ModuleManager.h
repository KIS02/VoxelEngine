#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <string>

#include "modules/IModule.h"


namespace ve
{
    struct ModuleStartupContext
    {
        std::filesystem::path saveDirectory{ "saves" };
        std::uint64_t worldSeed = 0;
        bool proceduralTerrain = false;
    };


    class ModuleManager {
        private:
            struct Entry
            {
                std::unique_ptr<IModule> module;
                bool enabled = true;
                bool startOnSession = false;
            };

            std::map<std::string, Entry> modules_{};


        public:
            bool registerModule( std::string name, std::unique_ptr<IModule> module, bool startOnSession = false );
            void registerConfiguredModules( const ModuleStartupContext& context );
            void startConfiguredModules();
            void processInput( const ModuleInput& input );
            IModule* find( const std::string& name );
            const IModule* find( const std::string& name ) const;
            bool setEnabled( const std::string& name, bool enabled );
            bool enabled( const std::string& name ) const;
            bool start( const std::string& name );
            bool stop( const std::string& name );
            bool pausesScene() const;
            bool anyRunning() const;
            void update( float deltaTime );
            void processFrame( RenderFrame& frame, int width, int height );
    };
}
