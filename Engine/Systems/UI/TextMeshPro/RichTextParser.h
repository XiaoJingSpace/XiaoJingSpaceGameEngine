#pragma once

#include "../../../Core/Math/Color.h"
#include <string>
#include <vector>
#include <memory>

namespace Engine {
namespace Systems {
namespace UI {
namespace TextMeshPro {

/**
 * @brief 富文本标签类型
 */
enum class RichTextTagType {
    Color,          // <color=#RRGGBB>
    Size,           // <size=12>
    Bold,           // <b>
    Italic,         // <i>
    Underline,      // <u>
    Strikethrough,  // <s>
    Link,           // <link=id>
    Sprite,         // <sprite=name>
    Material,       // <material=name>
    NoParse,        // <noparse>
    Align,          // <align=left|center|right>
    Indent,         // <indent=10>
    LineHeight,     // <line-height=1.2>
    Margin,         // <margin=10>
    Alpha,          // <alpha=0.5>
    Gradient,       // <gradient=color1,color2>
    Rotate,         // <rotate=45>
    Scale,          // <scale=1.5>
    Offset          // <offset=x,y>
};

/**
 * @brief 富文本标签
 */
struct RichTextTag {
    RichTextTagType type;
    std::string value;              // 标签值（如颜色值、大小值等）
    int startIndex;                 // 标签开始位置
    int endIndex;                   // 标签结束位置
    bool isClosing;                 // 是否为闭合标签
};

/**
 * @brief 富文本字符信息（带样式）
 */
struct RichTextCharacter {
    int characterId;                // 字符ID
    Math::Color color;              // 字符颜色
    int fontSize;                   // 字体大小
    bool bold;                      // 粗体
    bool italic;                    // 斜体
    bool underline;                 // 下划线
    bool strikethrough;             // 删除线
    double alpha;                   // 透明度
    Math::Vector2d offset;          // 偏移
    double rotation;                // 旋转
    double scale;                   // 缩放
};

/**
 * @brief RichTextParser - 富文本解析器
 * 
 * 解析TextMeshPro富文本标签
 */
class RichTextParser {
public:
    RichTextParser();
    ~RichTextParser();
    
    /**
     * @brief 解析富文本
     * @param text 输入文本（包含标签）
     * @param characters 输出的字符信息列表
     * @return 解析后的纯文本
     */
    std::string Parse(const std::string& text, std::vector<RichTextCharacter>& characters);
    
    /**
     * @brief 提取标签
     */
    std::vector<RichTextTag> ExtractTags(const std::string& text);
    
    /**
     * @brief 移除所有标签，返回纯文本
     */
    std::string StripTags(const std::string& text);

private:
    // 解析单个标签
    RichTextTag ParseTag(const std::string& tagText, int startIndex);
    
    // 应用标签到字符
    void ApplyTag(const RichTextTag& tag, std::vector<RichTextCharacter>& characters, int startIndex, int endIndex);
    
    // 解析颜色值
    Math::Color ParseColor(const std::string& colorStr);
    
    // 解析数值
    double ParseNumber(const std::string& numStr);
};

} // namespace TextMeshPro
} // namespace UI
} // namespace Systems
} // namespace Engine
