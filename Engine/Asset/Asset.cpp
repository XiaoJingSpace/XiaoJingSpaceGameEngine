#include "Asset.h"

namespace Engine {
namespace Asset {

Asset::Asset() {
    m_guid = Utils::GUID::Generate();
}

Asset::~Asset() {
}

} // namespace Asset
} // namespace Engine
