#include "PropertyDrawer.h"
#include "../../Core/Math/Vector2d.h"
#include <imgui.h>
#include <algorithm>

namespace Engine {
namespace UI {

// Static registry storage
std::unordered_map<std::string, PropertyDrawer*> PropertyDrawerRegistry::drawers_;

void PropertyDrawerRegistry::RegisterDrawer(const std::string& propertyType, PropertyDrawer* drawer) {
    drawers_[propertyType] = drawer;
}

void PropertyDrawerRegistry::UnregisterDrawer(const std::string& propertyType) {
    drawers_.erase(propertyType);
}

PropertyDrawer* PropertyDrawerRegistry::GetDrawer(const std::string& propertyType) {
    auto it = drawers_.find(propertyType);
    if (it != drawers_.end()) {
        return it->second;
    }
    return nullptr;
}

bool PropertyDrawerRegistry::HasDrawer(const std::string& propertyType) {
    return drawers_.find(propertyType) != drawers_.end();
}

void PropertyDrawerRegistry::Clear() {
    drawers_.clear();
}

// RangePropertyDrawer implementation
bool RangePropertyDrawer::OnGUI(SerializedProperty& property, const std::string& label) {
    bool changed = false;
    
    if (property.GetPropertyType() == SerializedProperty::PropertyType::Float) {
        float value = property.GetFloatValue();
        if (ImGui::SliderFloat(label.c_str(), &value, min_, max_)) {
            property.SetFloatValue(value);
            changed = true;
        }
    } else if (property.GetPropertyType() == SerializedProperty::PropertyType::Integer) {
        int value = property.GetIntValue();
        if (ImGui::SliderInt(label.c_str(), &value, static_cast<int>(min_), static_cast<int>(max_))) {
            property.SetIntValue(value);
            changed = true;
        }
    }
    
    return changed;
}

float RangePropertyDrawer::GetPropertyHeight(const SerializedProperty& property, const std::string& label) {
    return ImGui::GetFrameHeight();
}

// MinMaxSliderPropertyDrawer implementation
bool MinMaxSliderPropertyDrawer::OnGUI(SerializedProperty& property, const std::string& label) {
    // MinMaxSlider works with Vector2 properties (x=min, y=max)
    if (property.GetPropertyType() == SerializedProperty::PropertyType::Vector2) {
        Math::Vector2d value = property.GetVector2Value();
        float minValue = static_cast<float>(value.x);
        float maxValue = static_cast<float>(value.y);
        
        // Clamp values to min/max range
        minValue = std::max(minValue, min_);
        maxValue = std::min(maxValue, max_);
        minValue = std::min(minValue, maxValue); // Ensure min <= max
        
        bool changed = false;
        
        // Use ImGui::DragFloatRange2 for min-max slider
        if (ImGui::DragFloatRange2(label.c_str(), &minValue, &maxValue, 0.01f, min_, max_, "Min: %.2f", "Max: %.2f")) {
            // Clamp again after drag
            minValue = std::clamp(minValue, min_, max_);
            maxValue = std::clamp(maxValue, min_, max_);
            minValue = std::min(minValue, maxValue);
            
            Math::Vector2d newValue(static_cast<double>(minValue), static_cast<double>(maxValue));
            property.SetVector2Value(newValue);
            changed = true;
        }
        
        return changed;
    }
    
    return false;
}

float MinMaxSliderPropertyDrawer::GetPropertyHeight(const SerializedProperty& property, const std::string& label) {
    return ImGui::GetFrameHeight();
}

// HeaderPropertyDrawer implementation
bool HeaderPropertyDrawer::OnGUI(SerializedProperty& property, const std::string& label) {
    ImGui::Separator();
    ImGui::Text("%s", text_.c_str());
    ImGui::Separator();
    return false; // Header doesn't modify property
}

float HeaderPropertyDrawer::GetPropertyHeight(const SerializedProperty& property, const std::string& label) {
    return ImGui::GetTextLineHeight() + ImGui::GetStyle().ItemSpacing.y * 2;
}

// SpacePropertyDrawer implementation
bool SpacePropertyDrawer::OnGUI(SerializedProperty& property, const std::string& label) {
    ImGui::Spacing();
    return false; // Space doesn't modify property
}

float SpacePropertyDrawer::GetPropertyHeight(const SerializedProperty& property, const std::string& label) {
    return height_;
}

// TooltipPropertyDrawer implementation
bool TooltipPropertyDrawer::OnGUI(SerializedProperty& property, const std::string& label) {
    // Tooltip is shown on hover, doesn't modify property
    // The actual property rendering is done by the default drawer
    // This drawer just adds tooltip support
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", tooltip_.c_str());
    }
    return false;
}

float TooltipPropertyDrawer::GetPropertyHeight(const SerializedProperty& property, const std::string& label) {
    return 0.0f; // Tooltip doesn't add height
}

// MultilinePropertyDrawer implementation
bool MultilinePropertyDrawer::OnGUI(SerializedProperty& property, const std::string& label) {
    bool changed = false;
    
    if (property.GetPropertyType() == SerializedProperty::PropertyType::String) {
        std::string value = property.GetStringValue();
        static char buffer[1024] = {0};
        strncpy_s(buffer, sizeof(buffer), value.c_str(), _TRUNCATE);
        
        ImGui::Text("%s:", label.c_str());
        if (ImGui::InputTextMultiline(("##" + label).c_str(), buffer, sizeof(buffer), 
                                     ImVec2(-1, ImGui::GetTextLineHeight() * lines_))) {
            property.SetStringValue(buffer);
            changed = true;
        }
    }
    
    return changed;
}

float MultilinePropertyDrawer::GetPropertyHeight(const SerializedProperty& property, const std::string& label) {
    return ImGui::GetTextLineHeight() * (lines_ + 1) + ImGui::GetStyle().ItemSpacing.y;
}

// TextAreaPropertyDrawer implementation
bool TextAreaPropertyDrawer::OnGUI(SerializedProperty& property, const std::string& label) {
    bool changed = false;
    
    if (property.GetPropertyType() == SerializedProperty::PropertyType::String) {
        std::string value = property.GetStringValue();
        static char buffer[4096] = {0};
        strncpy_s(buffer, sizeof(buffer), value.c_str(), _TRUNCATE);
        
        ImGui::Text("%s:", label.c_str());
        float height = ImGui::GetTextLineHeight() * maxLines_;
        if (ImGui::InputTextMultiline(("##" + label).c_str(), buffer, sizeof(buffer), 
                                     ImVec2(-1, height))) {
            property.SetStringValue(buffer);
            changed = true;
        }
    }
    
    return changed;
}

float TextAreaPropertyDrawer::GetPropertyHeight(const SerializedProperty& property, const std::string& label) {
    return ImGui::GetTextLineHeight() * (maxLines_ + 1) + ImGui::GetStyle().ItemSpacing.y;
}

} // namespace UI
} // namespace Engine
