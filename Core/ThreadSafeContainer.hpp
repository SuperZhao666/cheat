#pragma once
#include <vector>
#include <shared_mutex>
#include <mutex>
#include <atomic>
#include <memory>
#include <functional>
#include <algorithm>

namespace Core
{
/**
 * @brief 线程安全的向量容器
 * 
 * 使用读写锁实现线程安全，支持并发读和互斥写。
 * 适用于读多写少的场景。
 * 
 * @tparam T 元素类型
 */
template<typename T>
class ThreadSafeVector
{
private:
    std::vector<T> m_data;
    mutable std::shared_mutex m_mutex;

public:
    ThreadSafeVector() = default;
    
    explicit ThreadSafeVector(size_t capacity)
    {
        m_data.reserve(capacity);
    }
    
    ThreadSafeVector(const ThreadSafeVector&) = delete;
    ThreadSafeVector& operator=(const ThreadSafeVector&) = delete;
    
    ThreadSafeVector(ThreadSafeVector&& other) noexcept
    {
        std::unique_lock lock(other.m_mutex);
        m_data = std::move(other.m_data);
    }
    
    ThreadSafeVector& operator=(ThreadSafeVector&& other) noexcept
    {
        if (this != &other)
        {
            std::unique_lock lock1(m_mutex, std::defer_lock);
            std::unique_lock lock2(other.m_mutex, std::defer_lock);
            std::lock(lock1, lock2);
            m_data = std::move(other.m_data);
        }
        return *this;
    }

    /**
     * @brief 获取数据快照
     * 
     * 返回数据的完整副本，适用于遍历等操作。
     * 
     * @return std::vector<T> 数据副本
     */
    std::vector<T> GetSnapshot() const
    {
        std::shared_lock lock(m_mutex);
        return m_data;
    }
    
    /**
     * @brief 更新整个数据集
     * 
     * @param newData 新数据
     */
    void Update(const std::vector<T>& newData)
    {
        std::unique_lock lock(m_mutex);
        m_data = newData;
    }
    
    /**
     * @brief 移动更新数据
     * 
     * @param newData 新数据（移动语义）
     */
    void Update(std::vector<T>&& newData)
    {
        std::unique_lock lock(m_mutex);
        m_data = std::move(newData);
    }
    
    /**
     * @brief 清空数据
     */
    void Clear()
    {
        std::unique_lock lock(m_mutex);
        m_data.clear();
    }
    
    /**
     * @brief 获取元素数量
     * 
     * @return size_t 元素数量
     */
    size_t Size() const
    {
        std::shared_lock lock(m_mutex);
        return m_data.size();
    }
    
    /**
     * @brief 检查是否为空
     * 
     * @return true 为空
     * @return false 不为空
     */
    bool Empty() const
    {
        std::shared_lock lock(m_mutex);
        return m_data.empty();
    }
    
    /**
     * @brief 安全访问元素
     * 
     * @param index 索引
     * @param outValue 输出值
     * @return true 成功
     * @return false 索引越界
     */
    bool TryGet(size_t index, T& outValue) const
    {
        std::shared_lock lock(m_mutex);
        if (index < m_data.size())
        {
            outValue = m_data[index];
            return true;
        }
        return false;
    }
    
    /**
     * @brief 添加元素
     * 
     * @param value 要添加的元素
     */
    void PushBack(const T& value)
    {
        std::unique_lock lock(m_mutex);
        m_data.push_back(value);
    }
    
    /**
     * @brief 添加元素（移动语义）
     * 
     * @param value 要添加的元素
     */
    void PushBack(T&& value)
    {
        std::unique_lock lock(m_mutex);
        m_data.push_back(std::move(value));
    }
    
    /**
     * @brief 预留容量
     * 
     * @param capacity 容量
     */
    void Reserve(size_t capacity)
    {
        std::unique_lock lock(m_mutex);
        m_data.reserve(capacity);
    }
    
    /**
     * @brief 使用读锁执行操作
     * 
     * @param callback 回调函数，参数为const引用的vector
     */
    void WithReadLock(std::function<void(const std::vector<T>&)> callback) const
    {
        std::shared_lock lock(m_mutex);
        callback(m_data);
    }
    
    /**
     * @brief 使用写锁执行操作
     * 
     * @param callback 回调函数，参数为vector的引用
     */
    void WithWriteLock(std::function<void(std::vector<T>&)> callback)
    {
        std::unique_lock lock(m_mutex);
        callback(m_data);
    }
};

/**
 * @brief 双缓冲向量容器
 * 
 * 使用双缓冲技术实现无锁读取。
 * 写入操作在后台缓冲区进行，完成后原子切换。
 * 
 * @tparam T 元素类型
 */
template<typename T>
class DoubleBufferedVector
{
private:
    std::vector<T> m_buffers[2];
    std::atomic<int> m_readIndex{0};
    mutable std::mutex m_writeMutex;

public:
    DoubleBufferedVector() = default;
    
    explicit DoubleBufferedVector(size_t capacity)
    {
        m_buffers[0].reserve(capacity);
        m_buffers[1].reserve(capacity);
    }

    /**
     * @brief 获取读缓冲区（无锁）
     * 
     * @return const std::vector<T>& 只读引用
     */
    const std::vector<T>& GetReadBuffer() const
    {
        return m_buffers[m_readIndex.load(std::memory_order_acquire)];
    }
    
    /**
     * @brief 获取写缓冲区
     * 
     * @return std::vector<T>& 可写引用
     */
    std::vector<T>& GetWriteBuffer()
    {
        std::lock_guard lock(m_writeMutex);
        return m_buffers[1 - m_readIndex.load(std::memory_order_acquire)];
    }
    
    /**
     * @brief 交换缓冲区
     * 
     * 原子操作，将写缓冲区切换为读缓冲区。
     */
    void Swap()
    {
        std::lock_guard lock(m_writeMutex);
        m_readIndex.store(1 - m_readIndex.load(std::memory_order_release), 
                          std::memory_order_release);
    }
    
    /**
     * @brief 更新数据并交换
     * 
     * @param newData 新数据
     */
    void UpdateAndSwap(const std::vector<T>& newData)
    {
        {
            std::lock_guard lock(m_writeMutex);
            m_buffers[1 - m_readIndex.load(std::memory_order_acquire)] = newData;
        }
        Swap();
    }
    
    /**
     * @brief 更新数据并交换（移动语义）
     * 
     * @param newData 新数据
     */
    void UpdateAndSwap(std::vector<T>&& newData)
    {
        {
            std::lock_guard lock(m_writeMutex);
            m_buffers[1 - m_readIndex.load(std::memory_order_acquire)] = std::move(newData);
        }
        Swap();
    }
    
    /**
     * @brief 获取当前读缓冲区大小
     * 
     * @return size_t 元素数量
     */
    size_t Size() const
    {
        return m_buffers[m_readIndex.load(std::memory_order_acquire)].size();
    }
    
    /**
     * @brief 检查读缓冲区是否为空
     * 
     * @return true 为空
     * @return false 不为空
     */
    bool Empty() const
    {
        return m_buffers[m_readIndex.load(std::memory_order_acquire)].empty();
    }
};

}
