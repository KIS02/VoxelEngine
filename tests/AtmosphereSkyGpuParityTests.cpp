#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>

#include <GLFW/glfw3.h>

#include "render/backends/opengl/pipeline/sky/OpenGLSkyPass.h"
#include "render/backends/software/FrameBuffer.h"
#include "render/backends/software/pipeline/sky/SoftwareSkyPass.h"
#include "render/color/ColorSpace.h"

namespace
{
    constexpr int Width = 800;
    constexpr int Height = 600;
    using Clock = std::chrono::steady_clock;

    void require( bool condition, const char* message ) {
        if (!condition)
            throw std::runtime_error(message);
    }

    void checkSky() {
        const auto bakeStart = Clock::now();
        const auto daytime = ve::SkyLut::bake({ 0.6f, 0.8f, 0.0f });
        const auto bakeTime = Clock::now() - bakeStart;
        const auto sunset = ve::SkyLut::bake({ 1.0f, 0.025f, 0.0f });
        const auto midnight = ve::SkyLut::bake({ 0.0f, -1.0f, 0.0f });
        const auto blue = daytime->sample({ 0.0f, 1.0f, 0.0f });
        const auto warm = sunset->sample({ 1.0f, 0.02f, 0.0f });
        const auto away = sunset->sample({ -1.0f, 0.02f, 0.0f });
        require(blue.b > blue.r, "Day sky should be blue");
        require(warm.r > warm.b && warm.r > away.r, "Sunset should be warm toward the sun");
        require(midnight->sample({ 0.0f, 1.0f, 0.0f }).b < blue.b * 0.1f, "Night sky should darken");
        require(daytime->sunTransmittance.b > 0.6f, "High sun keeps most of its blue light");
        require(sunset->sunTransmittance.r < daytime->sunTransmittance.r &&
                sunset->sunTransmittance.r > 2.0f * sunset->sunTransmittance.b,
                "Direct sunlight should dim and warm as the path through air grows");
        require(midnight->sunTransmittance.r == 0.0f && midnight->sunTransmittance.b == 0.0f,
                "Direct sunlight cannot pass through the planet");

        ve::SkyView sky{ daytime, { 0.7f, 0.35f, 1.0f }, { 0.55f, 0.0f, -0.385f }, { 0.0f, 0.45f, 0.0f } };
        ve::FrameBuffer software(Width, Height);
        ve::SoftwareSkyPass softwarePass;
        softwarePass.draw(software, sky);
        const auto softwareStart = Clock::now();
        for (int i = 0; i < 5; ++i)
            softwarePass.draw(software, sky);
        const auto softwareTime = (Clock::now() - softwareStart) / 5;
        auto rotated = sky;
        const auto softwareRotateStart = Clock::now();
        for (int i = 0; i < 5; ++i) {
            rotated.forward.x += 0.01f;
            softwarePass.draw(software, rotated);
        }
        const auto softwareRotateTime = (Clock::now() - softwareRotateStart) / 5;
        softwarePass.draw(software, sky);

        glViewport(0, 0, Width, Height);
        glDisable(GL_DITHER);
        ve::OpenGLSkyPass pass;
        pass.draw(sky, false);
        require(glGetError() == GL_NO_ERROR, "Sky shader or texture upload failed");
        for (const auto& point : { std::array{ 240, 160 }, std::array{ 480, 240 }, std::array{ 580, 360 } }) {
            const int x = point[0];
            const int y = point[1];
            std::array<unsigned char, 4> gpu{};
            glReadPixels(x + 1, Height - 2 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, gpu.data());
            const auto cpu = software.pixel(x, y);
            require(std::abs(gpu[0] - ve::getRed(cpu)) <= 3 &&
                    std::abs(gpu[1] - ve::getGreen(cpu)) <= 3 &&
                    std::abs(gpu[2] - ve::getBlue(cpu)) <= 3,
                    "OpenGL and software must sample the same sky LUT");
        }

        GLuint query = 0;
        glGenQueries(1, &query);
        glBeginQuery(GL_TIME_ELAPSED, query);
        for (int i = 0; i < 5; ++i)
            pass.draw(sky, false);
        glEndQuery(GL_TIME_ELAPSED);
        GLuint64 elapsed = 0;
        glGetQueryObjectui64v(query, GL_QUERY_RESULT, &elapsed);
        glDeleteQueries(1, &query);
        const auto millis = []( auto duration ) { return std::chrono::duration<double, std::milli>(duration).count(); };
        std::cout << "128x64 bake: " << millis(bakeTime) << " ms, software cached sky: "
                  << millis(softwareTime) << " ms/frame, software rotating sky: " << millis(softwareRotateTime)
                  << " ms/frame, OpenGL GPU sky: " << (elapsed / 5.0e6) << " ms/frame\n";
    }
}

int main() {
    GLFWwindow* window = nullptr;
    int result = 0;
    try {
        require(glfwInit() == GLFW_TRUE, "GLFW initialization failed");
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        window = glfwCreateWindow(Width, Height, "Atmosphere Sky Test", nullptr, nullptr);
        require(window != nullptr, "Unable to create OpenGL test window");
        glfwMakeContextCurrent(window);
        require(gladLoadGL(glfwGetProcAddress) != 0, "Unable to load OpenGL");
        checkSky();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        result = 1;
    }
    if (window)
        glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
