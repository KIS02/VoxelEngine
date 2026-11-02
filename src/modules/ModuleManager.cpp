#include "modules/ModuleManager.h"

#include <stdexcept>
#include <utility>


namespace ve
{
    bool ModuleManager::registerModule( std::string name, std::unique_ptr<IModule> module, bool startOnSession ) {
        if (name.empty() || !module)
            return false;

        return modules_.emplace(std::move(name), Entry{ std::move(module), true, startOnSession }).second;
    }

    void ModuleManager::startConfiguredModules() {
        for (auto& [name, entry] : modules_) {
            if (entry.enabled && entry.startOnSession)
                start(name);
        }
    }

    void ModuleManager::processInput( const ModuleInput& input ) {
        const bool runningAtStart = anyRunning();
        for (auto& [name, entry] : modules_) {
            if (!entry.enabled || (runningAtStart && !entry.module->running()))
                continue;

            const ModuleCommand command = entry.module->processInput(input);
            if (command == ModuleCommand::Start) {
                if (start(name))
                    break;
            } else if (command == ModuleCommand::Stop) {
                stop(name);
            }
        }
    }

    IModule* ModuleManager::find( const std::string& name ) {
        const auto it = modules_.find(name);
        return it == modules_.end() ? nullptr : it->second.module.get();
    }

    const IModule* ModuleManager::find( const std::string& name ) const {
        const auto it = modules_.find(name);
        return it == modules_.end() ? nullptr : it->second.module.get();
    }

    bool ModuleManager::setEnabled( const std::string& name, bool enabledValue ) {
        const auto it = modules_.find(name);
        if (it == modules_.end())
            return false;

        if (!enabledValue && it->second.module->running())
            it->second.module->stop();

        it->second.enabled = enabledValue;
        return true;
    }

    bool ModuleManager::enabled( const std::string& name ) const {
        const auto it = modules_.find(name);
        return it != modules_.end() && it->second.enabled;
    }

    bool ModuleManager::start( const std::string& name ) {
        const auto it = modules_.find(name);
        if (it == modules_.end() || !it->second.enabled || it->second.module->running())
            return false;

        // Only one scene-pausing presentation module may run at once.
        if (anyRunning())
            return false;

        it->second.module->start();
        return true;
    }

    bool ModuleManager::stop( const std::string& name ) {
        IModule* module = find(name);
        if (!module || !module->running())
            return false;

        module->stop();
        return true;
    }

    bool ModuleManager::pausesScene() const {
        for (const auto& [name, entry] : modules_) {
            if (entry.enabled && entry.module->running() && entry.module->pausesScene())
                return true;
        }
        return false;
    }

    bool ModuleManager::anyRunning() const {
        for (const auto& [name, entry] : modules_) {
            if (entry.enabled && entry.module->running())
                return true;
        }
        return false;
    }

    void ModuleManager::update( float deltaTime ) {
        if (deltaTime < 0.0f)
            throw std::invalid_argument("Negative module delta time");

        for (auto& [name, entry] : modules_) {
            if (entry.enabled && entry.module->running())
                entry.module->update(deltaTime);
        }
    }

    void ModuleManager::processFrame( RenderFrame& frame, int width, int height ) {
        for (auto& [name, entry] : modules_) {
            if (entry.enabled && entry.module->running())
                entry.module->processFrame(frame, width, height);
        }
    }
}
