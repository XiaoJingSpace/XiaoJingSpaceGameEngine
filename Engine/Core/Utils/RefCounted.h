#pragma once
#include <atomic>

namespace Engine {
namespace Utils {

/**
 * @brief Reference counted base class
 * 
 * Provides thread-safe reference counting for resource management.
 */
class RefCounted {
public:
    RefCounted() : m_refCount(1) {}
    virtual ~RefCounted() = default;

    // Add reference
    void AddRef() const {
        m_refCount.fetch_add(1, std::memory_order_relaxed);
    }

    // Release reference (returns true if should be deleted)
    bool ReleaseRef() const {
        if (m_refCount.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            return true; // Last reference, should delete
        }
        return false;
    }

    // Get reference count
    int GetRefCount() const {
        return m_refCount.load(std::memory_order_acquire);
    }

protected:
    mutable std::atomic<int> m_refCount;
};

/**
 * @brief Smart pointer for reference counted objects
 */
template<typename T>
class RefPtr {
public:
    RefPtr() : m_ptr(nullptr) {}
    
    explicit RefPtr(T* ptr) : m_ptr(ptr) {
        if (m_ptr) {
            m_ptr->AddRef();
        }
    }
    
    RefPtr(const RefPtr& other) : m_ptr(other.m_ptr) {
        if (m_ptr) {
            m_ptr->AddRef();
        }
    }
    
    RefPtr(RefPtr&& other) noexcept : m_ptr(other.m_ptr) {
        other.m_ptr = nullptr;
    }
    
    ~RefPtr() {
        Reset();
    }
    
    RefPtr& operator=(const RefPtr& other) {
        if (this != &other) {
            Reset();
            m_ptr = other.m_ptr;
            if (m_ptr) {
                m_ptr->AddRef();
            }
        }
        return *this;
    }
    
    RefPtr& operator=(RefPtr&& other) noexcept {
        if (this != &other) {
            Reset();
            m_ptr = other.m_ptr;
            other.m_ptr = nullptr;
        }
        return *this;
    }
    
    T* Get() const { return m_ptr; }
    T* operator->() const { return m_ptr; }
    T& operator*() const { return *m_ptr; }
    
    explicit operator bool() const { return m_ptr != nullptr; }
    
    void Reset(T* ptr = nullptr) {
        if (m_ptr) {
            if (m_ptr->ReleaseRef()) {
                delete m_ptr;
            }
        }
        m_ptr = ptr;
        if (m_ptr) {
            m_ptr->AddRef();
        }
    }
    
    T* Release() {
        T* ptr = m_ptr;
        m_ptr = nullptr;
        return ptr;
    }

private:
    T* m_ptr;
};

} // namespace Utils
} // namespace Engine
