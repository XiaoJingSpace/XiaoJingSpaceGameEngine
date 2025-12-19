#include "RichTextParser.h"
#include "../../../Core/Log.h"
#include <sstream>
#include <regex>
#include <algorithm>
#include <cmath>

namespace Engine {
namespace Systems {
namespace UI {
namespace TextMeshPro {

RichTextParser::RichTextParser() {
}

RichTextParser::~RichTextParser() {
}

std::string RichTextParser::Parse(const std::string& text, std::vector<RichTextCharacter>& characters) {
    characters.clear();
    
    // Extract tags
    std::vector<RichTextTag> tags = ExtractTags(text);
    
    // Build plain text and character info
    std::string plainText;
    plainText.reserve(text.length());
    
    int textIndex = 0;
    for (size_t i = 0; i < text.length(); ++i) {
        if (text[i] == '<') {
            // Skip tag
            size_t tagEnd = text.find('>', i);
            if (tagEnd != std::string::npos) {
                i = tagEnd;
                continue;
            }
        }
        plainText += text[i];
    }
    
    // Initialize characters with default style
    RichTextCharacter defaultChar;
    defaultChar.color = Math::Color::white();
    defaultChar.fontSize = 16;
    defaultChar.bold = false;
    defaultChar.italic = false;
    defaultChar.underline = false;
    defaultChar.strikethrough = false;
    defaultChar.alpha = 1.0;
    defaultChar.offset = Math::Vector2d::zero;
    defaultChar.rotation = 0.0;
    defaultChar.scale = 1.0;
    
    characters.resize(plainText.length());
    for (size_t i = 0; i < plainText.length(); ++i) {
        characters[i] = defaultChar;
        characters[i].characterId = static_cast<int>(plainText[i]);
    }
    
    // Apply tags
    int plainTextIndex = 0;
    for (size_t i = 0; i < text.length(); ++i) {
        if (text[i] == '<') {
            size_t tagEnd = text.find('>', i);
            if (tagEnd != std::string::npos) {
                std::string tagText = text.substr(i + 1, tagEnd - i - 1);
                RichTextTag tag = ParseTag(tagText, static_cast<int>(i));
                
                if (!tag.isClosing) {
                    int startIdx = plainTextIndex;
                    int endIdx = static_cast<int>(plainText.length());
                    
                    // Find closing tag
                    for (const auto& closingTag : tags) {
                        if (closingTag.type == tag.type && closingTag.isClosing && closingTag.startIndex > tag.startIndex) {
                            // Calculate end index in plain text
                            endIdx = startIdx + (closingTag.startIndex - tag.endIndex - 1);
                            break;
                        }
                    }
                    
                    ApplyTag(tag, characters, startIdx, endIdx);
                }
                
                i = tagEnd;
                continue;
            }
        }
        plainTextIndex++;
    }
    
    return plainText;
}

std::vector<RichTextTag> RichTextParser::ExtractTags(const std::string& text) {
    std::vector<RichTextTag> tags;
    
    std::regex tagRegex(R"(<([^>]+)>)");
    std::sregex_iterator iter(text.begin(), text.end(), tagRegex);
    std::sregex_iterator end;
    
    for (; iter != end; ++iter) {
        std::smatch match = *iter;
        std::string tagText = match[1].str();
        int startIndex = static_cast<int>(match.position());
        
        RichTextTag tag = ParseTag(tagText, startIndex);
        tag.endIndex = startIndex + static_cast<int>(match.length());
        tags.push_back(tag);
    }
    
    return tags;
}

RichTextTag RichTextParser::ParseTag(const std::string& tagText, int startIndex) {
    RichTextTag tag;
    tag.startIndex = startIndex;
    tag.isClosing = false;
    
    // Check if closing tag
    if (tagText[0] == '/') {
        tag.isClosing = true;
        std::string tagName = tagText.substr(1);
        
        if (tagName == "color") tag.type = RichTextTagType::Color;
        else if (tagName == "size") tag.type = RichTextTagType::Size;
        else if (tagName == "b") tag.type = RichTextTagType::Bold;
        else if (tagName == "i") tag.type = RichTextTagType::Italic;
        else if (tagName == "u") tag.type = RichTextTagType::Underline;
        else if (tagName == "s") tag.type = RichTextTagType::Strikethrough;
        
        return tag;
    }
    
    // Parse opening tag
    size_t eqPos = tagText.find('=');
    std::string tagName = (eqPos != std::string::npos) ? tagText.substr(0, eqPos) : tagText;
    std::string tagValue = (eqPos != std::string::npos) ? tagText.substr(eqPos + 1) : "";
    
    // Remove quotes
    if (tagValue.length() >= 2 && tagValue[0] == '"' && tagValue.back() == '"') {
        tagValue = tagValue.substr(1, tagValue.length() - 2);
    }
    
    tag.value = tagValue;
    
    // Determine tag type
    if (tagName == "color") tag.type = RichTextTagType::Color;
    else if (tagName == "size") tag.type = RichTextTagType::Size;
    else if (tagName == "b") tag.type = RichTextTagType::Bold;
    else if (tagName == "i") tag.type = RichTextTagType::Italic;
    else if (tagName == "u") tag.type = RichTextTagType::Underline;
    else if (tagName == "s") tag.type = RichTextTagType::Strikethrough;
    else if (tagName == "link") tag.type = RichTextTagType::Link;
    else if (tagName == "sprite") tag.type = RichTextTagType::Sprite;
    else if (tagName == "material") tag.type = RichTextTagType::Material;
    else if (tagName == "noparse") tag.type = RichTextTagType::NoParse;
    else if (tagName == "align") tag.type = RichTextTagType::Align;
    else if (tagName == "indent") tag.type = RichTextTagType::Indent;
    else if (tagName == "line-height") tag.type = RichTextTagType::LineHeight;
    else if (tagName == "margin") tag.type = RichTextTagType::Margin;
    else if (tagName == "alpha") tag.type = RichTextTagType::Alpha;
    else if (tagName == "gradient") tag.type = RichTextTagType::Gradient;
    else if (tagName == "rotate") tag.type = RichTextTagType::Rotate;
    else if (tagName == "scale") tag.type = RichTextTagType::Scale;
    else if (tagName == "offset") tag.type = RichTextTagType::Offset;
    
    return tag;
}

void RichTextParser::ApplyTag(const RichTextTag& tag, std::vector<RichTextCharacter>& characters, int startIndex, int endIndex) {
    if (startIndex < 0 || endIndex > static_cast<int>(characters.size()) || startIndex >= endIndex) {
        return;
    }
    
    for (int i = startIndex; i < endIndex; ++i) {
        switch (tag.type) {
            case RichTextTagType::Color:
                characters[i].color = ParseColor(tag.value);
                break;
            case RichTextTagType::Size:
                characters[i].fontSize = static_cast<int>(ParseNumber(tag.value));
                break;
            case RichTextTagType::Bold:
                characters[i].bold = !tag.isClosing;
                break;
            case RichTextTagType::Italic:
                characters[i].italic = !tag.isClosing;
                break;
            case RichTextTagType::Underline:
                characters[i].underline = !tag.isClosing;
                break;
            case RichTextTagType::Strikethrough:
                characters[i].strikethrough = !tag.isClosing;
                break;
            case RichTextTagType::Alpha:
                characters[i].alpha = ParseNumber(tag.value);
                break;
            case RichTextTagType::Rotate:
                characters[i].rotation = ParseNumber(tag.value);
                break;
            case RichTextTagType::Scale:
                characters[i].scale = ParseNumber(tag.value);
                break;
            case RichTextTagType::Offset: {
                size_t commaPos = tag.value.find(',');
                if (commaPos != std::string::npos) {
                    characters[i].offset.x = ParseNumber(tag.value.substr(0, commaPos));
                    characters[i].offset.y = ParseNumber(tag.value.substr(commaPos + 1));
                }
                break;
            }
            default:
                break;
        }
    }
}

Math::Color RichTextParser::ParseColor(const std::string& colorStr) {
    if (colorStr.empty()) {
        return Math::Color::white();
    }
    
    // Parse hex color (#RRGGBB or #RRGGBBAA)
    if (colorStr[0] == '#') {
        std::string hex = colorStr.substr(1);
        if (hex.length() == 6 || hex.length() == 8) {
            unsigned int colorValue = 0;
            std::stringstream ss;
            ss << std::hex << hex;
            ss >> colorValue;
            
            if (hex.length() == 6) {
                float r = ((colorValue >> 16) & 0xFF) / 255.0f;
                float g = ((colorValue >> 8) & 0xFF) / 255.0f;
                float b = (colorValue & 0xFF) / 255.0f;
                return Math::Color(r, g, b, 1.0f);
            } else {
                float r = ((colorValue >> 24) & 0xFF) / 255.0f;
                float g = ((colorValue >> 16) & 0xFF) / 255.0f;
                float b = ((colorValue >> 8) & 0xFF) / 255.0f;
                float a = (colorValue & 0xFF) / 255.0f;
                return Math::Color(r, g, b, a);
            }
        }
    }
    
    // Parse named colors
    if (colorStr == "white") return Math::Color::white();
    if (colorStr == "black") return Math::Color::black();
    if (colorStr == "red") return Math::Color::red();
    if (colorStr == "green") return Math::Color::green();
    if (colorStr == "blue") return Math::Color::blue();
    if (colorStr == "yellow") return Math::Color::yellow();
    
    return Math::Color::white();
}

double RichTextParser::ParseNumber(const std::string& numStr) {
    if (numStr.empty()) {
        return 0.0;
    }
    
    try {
        return std::stod(numStr);
    } catch (...) {
        return 0.0;
    }
}

std::string RichTextParser::StripTags(const std::string& text) {
    std::string result;
    result.reserve(text.length());
    
    bool inTag = false;
    for (char c : text) {
        if (c == '<') {
            inTag = true;
        } else if (c == '>') {
            inTag = false;
        } else if (!inTag) {
            result += c;
        }
    }
    
    return result;
}

} // namespace TextMeshPro
} // namespace UI
} // namespace Systems
} // namespace Engine
