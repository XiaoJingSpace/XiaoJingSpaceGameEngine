#pragma once

#include <string>
#include <vector>
#include <map>

namespace Engine {
namespace UI {

/**
 * @brief Version Control System
 * 
 * Provides integration with version control systems (Git, SVN)
 * Similar to Unity's version control integration
 */
class VersionControl {
public:
    enum class VCSProvider {
        None,
        Git,
        SVN
    };
    
    struct FileStatus {
        std::string path;
        enum Status {
            Unchanged,
            Modified,
            Added,
            Deleted,
            Conflicted,
            Untracked
        } status = Unchanged;
    };
    
    VersionControl();
    ~VersionControl() = default;
    
    /**
     * @brief Initialize version control
     */
    bool Initialize(VCSProvider provider);
    
    /**
     * @brief Check if version control is active
     */
    bool IsActive() const { return currentProvider_ != VCSProvider::None; }
    
    /**
     * @brief Get current provider
     */
    VCSProvider GetProvider() const { return currentProvider_; }
    
    /**
     * @brief Get file status
     */
    FileStatus::Status GetFileStatus(const std::string& filePath);
    
    /**
     * @brief Get all changed files
     */
    std::vector<FileStatus> GetChangedFiles();
    
    /**
     * @brief Add file to version control
     */
    bool AddFile(const std::string& filePath);
    
    /**
     * @brief Remove file from version control
     */
    bool RemoveFile(const std::string& filePath);
    
    /**
     * @brief Commit changes
     */
    bool Commit(const std::string& message);
    
    /**
     * @brief Revert file changes
     */
    bool RevertFile(const std::string& filePath);
    
    /**
     * @brief Get current branch/revision
     */
    std::string GetCurrentBranch();
    
    /**
     * @brief Checkout branch/revision
     */
    bool Checkout(const std::string& branchOrRevision);
    
    /**
     * @brief Update (pull changes)
     */
    bool Update();
    
    /**
     * @brief Push changes
     */
    bool Push();

private:
    VCSProvider currentProvider_ = VCSProvider::None;
    std::string repositoryPath_;
    
    // Git operations
    bool ExecuteGitCommand(const std::string& command, std::string& output);
    bool ExecuteSVNCommand(const std::string& command, std::string& output);
    
    // Helper methods
    std::string GetRepositoryRoot();
    bool IsGitRepository();
    bool IsSVNRepository();
};

} // namespace UI
} // namespace Engine
