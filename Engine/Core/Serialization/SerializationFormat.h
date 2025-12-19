#pragma once

namespace Engine {
namespace Serialization {

/**
 * @brief Serialization format types
 */
enum class SerializationFormat {
    JSON,    // JSON format (human-readable, good for editor)
    Binary   // Binary format (compact, fast for runtime)
};

} // namespace Serialization
} // namespace Engine
