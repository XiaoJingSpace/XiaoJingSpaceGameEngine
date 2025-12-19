#pragma once

#include "../../../Core/Math/Vector2d.h"
#include "../../../Core/Math/Rect.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <memory>

namespace Engine {
namespace Systems {
namespace UI {
namespace TextMeshPro {

/**
 * @brief 字符信息
 */
struct CharacterInfo {
    int id;                         // 字符ID（Unicode）
    Math::Rect uvRect;              // UV坐标（在纹理图集中的位置）
    Math::Vector2d size;            // 字符尺寸（像素）
    Math::Vector2d bearing;         // 字符基线偏移
    double advance;                 // 字符前进距离
    int atlasIndex;                 // 图集索引（多图集支持）
};

/**
 * @brief 字距调整对
 */
struct KerningPair {
    int first;                      // 第一个字符ID
    int second;                     // 第二个字符ID
    double offset;                  // 字距调整偏移
};

/**
 * @brief Font Asset - 字体资源
 * 
 * 类似于Unity的TextMeshPro Font Asset，包含字体图集和字符信息
 */
class FontAsset {
public:
    FontAsset();
    ~FontAsset();
    
    /**
     * @brief 加载字体资源
     */
    bool LoadFromFile(const std::string& path);
    
    /**
     * @brief 创建字体资源（从系统字体）
     */
    bool CreateFromSystemFont(const std::string& fontName, int fontSize, int atlasWidth = 1024, int atlasHeight = 1024);
    
    /**
     * @brief 获取字符信息
     */
    const CharacterInfo* GetCharacterInfo(int characterId) const;
    
    /**
     * @brief 获取字距调整
     */
    double GetKerning(int firstChar, int secondChar) const;
    
    /**
     * @brief 获取行高
     */
    double GetLineHeight() const { return lineHeight_; }
    void SetLineHeight(double height) { lineHeight_ = height; }
    
    /**
     * @brief 获取基线偏移
     */
    double GetBaseline() const { return baseline_; }
    void SetBaseline(double baseline) { baseline_ = baseline; }
    
    /**
     * @brief 获取字体大小
     */
    int GetFontSize() const { return fontSize_; }
    
    /**
     * @brief 获取图集纹理
     */
    void* GetAtlasTexture(int index = 0) const;
    
    /**
     * @brief 获取图集数量
     */
    int GetAtlasCount() const { return static_cast<int>(atlasTextures_.size()); }
    
    /**
     * @brief 获取字体名称
     */
    const std::string& GetFontName() const { return fontName_; }
    
    /**
     * @brief 添加字符到图集（动态添加）
     */
    bool AddCharacter(int characterId);
    
    /**
     * @brief 生成图集纹理
     */
    void GenerateAtlas();

private:
    std::string fontName_;
    int fontSize_ = 16;
    double lineHeight_ = 0.0;
    double baseline_ = 0.0;
    
    // 字符信息映射
    std::unordered_map<int, CharacterInfo> characters_;
    
    // 字距调整映射
    std::unordered_map<int, std::unordered_map<int, double>> kerningPairs_;
    
    // 图集纹理（支持多图集）
    std::vector<void*> atlasTextures_; // Texture2D pointers
    
    // 图集尺寸
    int atlasWidth_ = 1024;
    int atlasHeight_ = 1024;
    
    // 当前图集使用情况（用于动态添加字符）
    std::vector<std::vector<bool>> atlasUsed_; // 标记已使用的区域
    
    // 创建字符纹理并添加到图集
    bool CreateCharacterTexture(int characterId, void* fontHandle);
    
    // 查找图集中的可用位置
    bool FindAtlasPosition(int width, int height, int& x, int& y, int& atlasIndex);
};

} // namespace TextMeshPro
} // namespace UI
} // namespace Systems
} // namespace Engine
