#pragma once

#include "../../Core/Component/Component.h"

namespace Engine {
namespace Systems {
namespace Audio {

/**
 * @brief Audio Listener Component
 * 
 * Unity-style AudioListener component (usually attached to Camera)
 */
class AudioListener : public Core::Component {
public:
    AudioListener();
    ~AudioListener() override;
    
    /**
     * @brief Initialize listener
     */
    void Initialize();
    
    /**
     * @brief Update listener position/orientation
     */
    void Update();

private:
    bool m_initialized = false;
};

} // namespace Audio
} // namespace Systems
} // namespace Engine
