#include "render/backends/opengl/pipeline/sky/OpenGLSkyPass.h"

namespace ve
{
    namespace
    {
        constexpr char VertexSource[] = R"(#version 330 core
out vec2 screen;
void main() {
    vec2 corner = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    screen = corner * 2.0 - 1.0;
    gl_Position = vec4(screen, 0.0, 1.0);
}
)";

        constexpr char FragmentSource[] = R"(#version 330 core
in vec2 screen;
out vec4 color;
uniform sampler2D skyLut;
uniform vec3 forward;
uniform vec3 right;
uniform vec3 up;
uniform vec3 sunAzimuth;
uniform int hdr;

float srgb(float linear) {
    linear = clamp(linear, 0.0, 1.0);
    return linear <= 0.0031308 ? linear * 12.92 : 1.055 * pow(linear, 1.0 / 2.4) - 0.055;
}

void main() {
    vec3 ray = normalize(forward + right * screen.x + up * screen.y);
    float horizontal = length(ray.xz);
    float cosine = horizontal > 0.000001 ? clamp(dot(ray.xz, sunAzimuth.xz) / horizontal, -1.0, 1.0) : 1.0;
    vec2 grid = vec2(sqrt(0.5 * (1.0 - cosine)), clamp(ray.y, 0.0, 1.0));
    vec2 size = vec2(textureSize(skyLut, 0));
    vec3 sky = texture(skyLut, (grid * (size - 1.0) + 0.5) / size).rgb;
    color = vec4(hdr != 0 ? sky : vec3(srgb(sky.r), srgb(sky.g), srgb(sky.b)), 1.0);
}
)";
    }

    OpenGLSkyPass::~OpenGLSkyPass() {
        if (texture_ != 0)
            glDeleteTextures(1, &texture_);
        if (vao_ != 0)
            glDeleteVertexArrays(1, &vao_);
    }

    void OpenGLSkyPass::draw( const SkyView& sky, bool hdr ) {
        if (!sky.lut)
            return;
        if (shader_.id() == 0) {
            shader_.initialize(VertexSource, FragmentSource);
            glGenVertexArrays(1, &vao_);
            glGenTextures(1, &texture_);
        }

        GLint previousProgram = 0;
        GLint previousVao = 0;
        GLint previousActiveTexture = 0;
        GLint previousTexture = 0;
        glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVao);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
        glBindTexture(GL_TEXTURE_2D, texture_);

        if (uploaded_ != sky.lut) {
            static_assert(sizeof(LinearRGB) == 3 * sizeof(float));
            if (!uploaded_) {
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB32F, SkyLut::Width, SkyLut::Height,
                             0, GL_RGB, GL_FLOAT, sky.lut->radiance.data());
            } else {
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, SkyLut::Width, SkyLut::Height,
                                GL_RGB, GL_FLOAT, sky.lut->radiance.data());
            }
            uploaded_ = sky.lut;
        }

        const GLboolean depth = glIsEnabled(GL_DEPTH_TEST);
        const GLboolean blend = glIsEnabled(GL_BLEND);
        const GLboolean cull = glIsEnabled(GL_CULL_FACE);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        shader_.use();
        glUniform1i(glGetUniformLocation(shader_.id(), "skyLut"), 0);
        glUniform1i(glGetUniformLocation(shader_.id(), "hdr"), hdr ? 1 : 0);
        const auto setVector = [&]( const char* name, const Vec3& v ) {
            glUniform3f(glGetUniformLocation(shader_.id(), name), v.x, v.y, v.z);
        };
        setVector("forward", sky.forward);
        setVector("right", sky.right);
        setVector("up", sky.up);
        setVector("sunAzimuth", sky.lut->sunAzimuth);
        glBindVertexArray(vao_);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        if (depth)
            glEnable(GL_DEPTH_TEST);
        if (blend)
            glEnable(GL_BLEND);
        if (cull)
            glEnable(GL_CULL_FACE);
        glBindVertexArray(static_cast<GLuint>(previousVao));
        glUseProgram(static_cast<GLuint>(previousProgram));
        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
        glActiveTexture(static_cast<GLenum>(previousActiveTexture));
    }
}
