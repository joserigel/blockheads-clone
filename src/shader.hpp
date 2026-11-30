#ifndef BLOCKHEADS_SRC_SHADER_HPP_
#define BLOCKHEADS_SRC_SHADER_HPP_

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <string_view>

namespace blockheads {

class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    bool Compile(std::string_view vertex_source,
                 std::string_view fragment_source) noexcept;
    void Use() const noexcept;
    void SetInt(const char* name, int value) const noexcept;
    void SetFloat(const char* name, float value) const noexcept;
    void SetVec2(const char* name, const glm::vec2& value) const noexcept;
    void SetVec3(const char* name, const glm::vec3& value) const noexcept;
    void SetVec4(const char* name, const glm::vec4& value) const noexcept;
    void SetMat4(const char* name, const glm::mat4& value) const noexcept;
    void Reset() noexcept;
    bool IsValid() const noexcept;

private:
    unsigned int program_id_ = 0;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_SHADER_HPP_
