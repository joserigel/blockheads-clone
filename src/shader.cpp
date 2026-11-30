#include "shader.hpp"

#include <GL/glew.h>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <string>

namespace blockheads {

namespace {

GLuint CompileStage(GLenum stage,
                    std::string_view source,
                    const char* stage_name) noexcept {
    const GLuint shader = glCreateShader(stage);
    if (shader == 0) {
        std::cerr << "Failed to allocate OpenGL " << stage_name
                  << " shader.\n";
        return 0;
    }

    const char* source_ptr = source.data();
    const GLint source_length = static_cast<GLint>(source.size());
    glShaderSource(shader, 1, &source_ptr, &source_length);
    glCompileShader(shader);

    GLint compile_status = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compile_status);
    if (compile_status == GL_TRUE) {
        return shader;
    }

    GLint log_length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);
    std::string info_log(static_cast<std::size_t>(log_length > 0 ? log_length : 1),
                         '\0');
    glGetShaderInfoLog(shader, log_length, nullptr, info_log.data());
    std::cerr << "Failed to compile " << stage_name << " shader: " << info_log
              << '\n';
    glDeleteShader(shader);
    return 0;
}

}  // namespace

Shader::~Shader() {
    Reset();
}

Shader::Shader(Shader&& other) noexcept : program_id_(other.program_id_) {
    other.program_id_ = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        Reset();
        program_id_ = other.program_id_;
        other.program_id_ = 0;
    }
    return *this;
}

bool Shader::Compile(std::string_view vertex_source,
                     std::string_view fragment_source) noexcept {
    const GLuint vertex_shader =
        CompileStage(GL_VERTEX_SHADER, vertex_source, "vertex");
    if (vertex_shader == 0) {
        return false;
    }

    const GLuint fragment_shader =
        CompileStage(GL_FRAGMENT_SHADER, fragment_source, "fragment");
    if (fragment_shader == 0) {
        glDeleteShader(vertex_shader);
        return false;
    }

    const GLuint program = glCreateProgram();
    if (program == 0) {
        std::cerr << "Failed to create OpenGL shader program.\n";
        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);
        return false;
    }

    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);
    glLinkProgram(program);

    glDetachShader(program, vertex_shader);
    glDetachShader(program, fragment_shader);
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    GLint link_status = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &link_status);
    if (link_status != GL_TRUE) {
        GLint log_length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);
        std::string info_log(
            static_cast<std::size_t>(log_length > 0 ? log_length : 1), '\0');
        glGetProgramInfoLog(program, log_length, nullptr, info_log.data());
        std::cerr << "Failed to link shader program: " << info_log << '\n';
        glDeleteProgram(program);
        return false;
    }

    Reset();
    program_id_ = program;
    return true;
}

void Shader::Use() const noexcept {
    if (program_id_ != 0) {
        glUseProgram(program_id_);
    }
}

void Shader::SetInt(const char* name, int value) const noexcept {
    if (program_id_ == 0) {
        return;
    }
    const GLint location = glGetUniformLocation(program_id_, name);
    if (location >= 0) {
        glUniform1i(location, value);
    }
}

void Shader::SetFloat(const char* name, float value) const noexcept {
    if (program_id_ == 0) {
        return;
    }
    const GLint location = glGetUniformLocation(program_id_, name);
    if (location >= 0) {
        glUniform1f(location, value);
    }
}

void Shader::SetVec2(const char* name, const glm::vec2& value) const noexcept {
    if (program_id_ == 0) {
        return;
    }
    const GLint location = glGetUniformLocation(program_id_, name);
    if (location >= 0) {
        glUniform2fv(location, 1, glm::value_ptr(value));
    }
}

void Shader::SetVec3(const char* name, const glm::vec3& value) const noexcept {
    if (program_id_ == 0) {
        return;
    }
    const GLint location = glGetUniformLocation(program_id_, name);
    if (location >= 0) {
        glUniform3fv(location, 1, glm::value_ptr(value));
    }
}

void Shader::SetVec4(const char* name, const glm::vec4& value) const noexcept {
    if (program_id_ == 0) {
        return;
    }
    const GLint location = glGetUniformLocation(program_id_, name);
    if (location >= 0) {
        glUniform4fv(location, 1, glm::value_ptr(value));
    }
}

void Shader::SetMat4(const char* name, const glm::mat4& value) const noexcept {
    if (program_id_ == 0) {
        return;
    }
    const GLint location = glGetUniformLocation(program_id_, name);
    if (location >= 0) {
        glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
    }
}

void Shader::Reset() noexcept {
    if (program_id_ != 0) {
        glDeleteProgram(program_id_);
        program_id_ = 0;
    }
}

bool Shader::IsValid() const noexcept {
    return program_id_ != 0;
}

}  // namespace blockheads
