#include "ObjectID.h"

namespace Engine {
namespace Utils {

std::atomic<ObjectID::IDType> ObjectID::s_nextID(1);

} // namespace Utils
} // namespace Engine
