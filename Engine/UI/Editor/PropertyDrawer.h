#pragma once

#include "SerializedObject.h"
#include <string>
#include <functional>
#include <unordered_map>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Property Drawer Base Class
 * 
 * Unity-style property drawer for custom property rendering
 * Similar to Unity's PropertyDrawer
 */
class PropertyDrawer {
public:
    PropertyDrawer() = default;
    virtual ~PropertyDrawer() = default;
    
    /**
     * @brief Render property
     * @param property Serialized property to render
     * @param label Property label
     * @return True if property value changed
     */
    virtual bool OnGUI(SerializedProperty& property, const std::string& label) = 0;
    
    /**
     * @brief Get property height (for layout)
     */
    virtual float GetPropertyHeight(const SerializedProperty& property, const std::string& label) {
        return 20.0f; // Default height
    }
};

/**
 * @brief Property Drawer Registry
 * 
 * Registers property drawers for custom property types
 */
class PropertyDrawerRegistry {
public:
    /**
     * @brief Register property drawer for a property type
     */
    static void RegisterDrawer(const std::string& propertyType, PropertyDrawer* drawer);
    
    /**
     * @brief Unregister property drawer
     */
    static void UnregisterDrawer(const std::string& propertyType);
    
    /**
     * @brief Get property drawer for type
     */
    static PropertyDrawer* GetDrawer(const std::string& propertyType);
    
    /**
     * @brief Check if drawer exists for type
     */
    static bool HasDrawer(const std::string& propertyType);
    
    /**
     * @brief Clear all drawers
     */
    static void Clear();

private:
    static std::unordered_map<std::string, PropertyDrawer*> drawers_;
};

/**
 * @brief Range Property Drawer
 * 
 * Draws a slider for Range(min, max) attribute
 */
class RangePropertyDrawer : public PropertyDrawer {
public:
    RangePropertyDrawer(float min, float max) : min_(min), max_(max) {}
    
    bool OnGUI(SerializedProperty& property, const std::string& label) override;
    float GetPropertyHeight(const SerializedProperty& property, const std::string& label) override;

private:
    float min_ = 0.0f;
    float max_ = 1.0f;
};

/**
 * @brief MinMaxSlider Property Drawer
 * 
 * Draws a min-max slider for MinMaxSlider(min, max) attribute
 */
class MinMaxSliderPropertyDrawer : public PropertyDrawer {
public:
    MinMaxSliderPropertyDrawer(float min, float max) : min_(min), max_(max) {}
    
    bool OnGUI(SerializedProperty& property, const std::string& label) override;
    float GetPropertyHeight(const SerializedProperty& property, const std::string& label) override;

private:
    float min_ = 0.0f;
    float max_ = 1.0f;
};

/**
 * @brief Header Property Drawer
 * 
 * Draws a header label (decorator, doesn't edit property)
 */
class HeaderPropertyDrawer : public PropertyDrawer {
public:
    HeaderPropertyDrawer(const std::string& text) : text_(text) {}
    
    bool OnGUI(SerializedProperty& property, const std::string& label) override;
    float GetPropertyHeight(const SerializedProperty& property, const std::string& label) override;

private:
    std::string text_;
};

/**
 * @brief Space Property Drawer
 * 
 * Draws spacing (decorator, doesn't edit property)
 */
class SpacePropertyDrawer : public PropertyDrawer {
public:
    SpacePropertyDrawer(float height = 10.0f) : height_(height) {}
    
    bool OnGUI(SerializedProperty& property, const std::string& label) override;
    float GetPropertyHeight(const SerializedProperty& property, const std::string& label) override;

private:
    float height_ = 10.0f;
};

/**
 * @brief Tooltip Property Drawer
 * 
 * Adds tooltip to property (decorator, doesn't edit property)
 */
class TooltipPropertyDrawer : public PropertyDrawer {
public:
    TooltipPropertyDrawer(const std::string& tooltip) : tooltip_(tooltip) {}
    
    bool OnGUI(SerializedProperty& property, const std::string& label) override;
    float GetPropertyHeight(const SerializedProperty& property, const std::string& label) override;

private:
    std::string tooltip_;
};

/**
 * @brief Multiline Property Drawer
 * 
 * Draws multiline text input
 */
class MultilinePropertyDrawer : public PropertyDrawer {
public:
    MultilinePropertyDrawer(int lines = 3) : lines_(lines) {}
    
    bool OnGUI(SerializedProperty& property, const std::string& label) override;
    float GetPropertyHeight(const SerializedProperty& property, const std::string& label) override;

private:
    int lines_ = 3;
};

/**
 * @brief TextArea Property Drawer
 * 
 * Draws text area with scrollbar
 */
class TextAreaPropertyDrawer : public PropertyDrawer {
public:
    TextAreaPropertyDrawer(int minLines = 3, int maxLines = 10) 
        : minLines_(minLines), maxLines_(maxLines) {}
    
    bool OnGUI(SerializedProperty& property, const std::string& label) override;
    float GetPropertyHeight(const SerializedProperty& property, const std::string& label) override;

private:
    int minLines_ = 3;
    int maxLines_ = 10;
};

} // namespace UI
} // namespace Engine
