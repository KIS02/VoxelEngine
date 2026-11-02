#include <iostream>
#include <memory>
#include <stdexcept>

#include "modules/ModuleManager.h"
#include "ui/UIFrameData.h"


namespace
{
    void check( bool condition, const char* message ) {
        if (!condition)
            throw std::runtime_error(message);
    }

    class TestModule final : public ve::IModule {
        private:
            bool running_ = false;
            bool pause_ = false;
            int* updates_ = nullptr;
            int* frames_ = nullptr;

        public:
            TestModule( bool pause, int& updates, int& frames )
                : pause_(pause), updates_(&updates), frames_(&frames) { }

            ve::ModuleCommand processInput( const ve::ModuleInput& input ) override {
                if (input.down(ve::Key::F4) && !running_)
                    return ve::ModuleCommand::Start;
                if (input.down(ve::Key::F5) && running_)
                    return ve::ModuleCommand::Stop;
                return ve::ModuleCommand::None;
            }

            void start() override { running_ = true; }
            void stop() override { running_ = false; }
            bool running() const override { return running_; }
            bool pausesScene() const override { return running_ && pause_; }
            void update( float ) override { ++(*updates_); }
            void processFrame( ve::RenderFrame&, int, int ) override { ++(*frames_); }
    };
}


int main() {
    using namespace ve;
    int updates = 0;
    int frames = 0;
    ModuleManager manager{};
    manager.registerConfiguredModules(ModuleStartupContext{});
    check(!manager.anyRunning(), "Configured modules must not start until explicitly requested");
    // The generic isolation test may run with or without optional modules compiled in.
    manager.setEnabled("graphics_pipeline", false);

    RenderFrame frame{};
    frame.ui.additionalDebugOverlays.push_back(DebugOverlaySettings{ true, { "generic status" }, 15, 25 });
    frame.ui.additionalDebugOverlays.push_back(DebugOverlaySettings{ true, { "another consumer" }, 30, 40 });
    check(frame.ui.additionalDebugOverlays.size() == 2, "Generic UI overlays must support multiple producers");
    check(!frame.ui.screenTriangles.size(), "No implicit visualization geometry");

    check(manager.registerModule("test", std::make_unique<TestModule>(true, updates, frames), true),
          "Generic module registration failed");
    check(!manager.registerModule("test", std::make_unique<TestModule>(true, updates, frames)),
          "Duplicate registration must fail");
    manager.startConfiguredModules();
    check(manager.anyRunning() && manager.pausesScene(), "Auto-start policy is not generic");
    manager.update(0.016f);
    manager.processFrame(frame, 800, 600);
    check(updates == 1 && frames == 1, "Module callbacks not dispatched");

    ModuleInput input{};
    input.set(Key::F5, true);
    manager.processInput(input);
    check(!manager.anyRunning(), "Generic stop command not dispatched");
    input.set(Key::F5, false);
    input.set(Key::F4, true);
    manager.processInput(input);
    check(manager.anyRunning(), "Generic start command not dispatched");
    check(manager.setEnabled("test", false), "Disabling module failed");
    check(!manager.pausesScene() && !manager.anyRunning(), "Disabled module remained running");
    check(frame.ui.additionalDebugOverlays.size() == 2, "Independent UI overlays changed");

    std::cout << "[PASS] ModuleManagerIsolationTests\n";
}
