#pragma once
#include <memory_resource>
#include <map>
#include <cstddef>
#include <new>
#include <stdexcept>
#include <algorithm>
#include <iterator>

class HeapMemoryResource : public std::pmr::memory_resource {
    private:
        std::map<void*, size_t> allocated_blocks_;
    protected:
        void* do_allocate(size_t bytes, size_t alignment) override {
            void* ptr = ::operator new(bytes);

            allocated_blocks_[ptr] = bytes;

            return ptr;
        }

        void do_deallocate(void* p, size_t bytes, size_t alignment) override {
            if (!p) return;

            auto it = allocated_blocks_.find(p);
            if (it != allocated_blocks_.end()) {
                ::operator delete(p, it->second);

                allocated_blocks_.erase(it);

            }
        }

        bool do_is_equal(const memory_resource& other) const noexcept override {
            return this == &other;
        }

    public:
        ~HeapMemoryResource() {
            for (auto& [ptr, size] : allocated_blocks_) {
                ::operator delete(ptr, size);
            }
            allocated_blocks_.clear();
        }
};

template<typename T>
class pmr_vector {
private:
    T* data_ = nullptr;
    size_t size_ = 0;
    size_t capacity_ = 0;
    std::pmr::polymorphic_allocator<T> allocator_;

    void reallocate(size_t new_capacity) {
        T* new_data = allocator_.allocate(new_capacity);
    
        for (size_t i = 0; i < size_; ++i) {
            allocator_.construct(new_data + i, std::move(data_[i]));
            allocator_.destroy(data_ + i);
        }
        
        if (data_) {
            allocator_.deallocate(data_, capacity_);
        }
        
        data_ = new_data;
        capacity_ = new_capacity;
    }

public:
    class iterator {
    private:
        T* ptr_;
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        explicit iterator(T* ptr = nullptr) : ptr_(ptr) {}

        reference operator*() const { return *ptr_; }
        pointer operator->() const { return ptr_; }

        iterator& operator++() {
            ++ptr_;
            return *this;
        }

        iterator operator++(int) {
            iterator tmp = *this;
            ++ptr_;
            return tmp;
        }

        bool operator==(const iterator& other) const { return ptr_ == other.ptr_; }
        bool operator!=(const iterator& other) const { return ptr_ != other.ptr_; }
    };

    explicit pmr_vector(std::pmr::memory_resource* resource = std::pmr::get_default_resource())
        : allocator_(resource) {}

    pmr_vector(size_t count, const T& value, std::pmr::memory_resource* resource = std::pmr::get_default_resource())
        : allocator_(resource) {
        resize(count, value);
    }

    explicit pmr_vector(size_t count, std::pmr::memory_resource* resource = std::pmr::get_default_resource())
        : allocator_(resource) {
        resize(count);
    }

    pmr_vector(std::initializer_list<T> init, std::pmr::memory_resource* resource = std::pmr::get_default_resource())
        : allocator_(resource) {
        reserve(init.size());
        for (const auto& item : init) {
            push_back(item);
        }
    }

    ~pmr_vector() {
        clear();
        if (data_) {
            allocator_.deallocate(data_, capacity_);
        }
    }

    pmr_vector(const pmr_vector& other)
        : allocator_(other.allocator_) {
        reserve(other.size_);
        for (size_t i = 0; i < other.size_; ++i) {
            push_back(other.data_[i]);
        }
    }

    pmr_vector(pmr_vector&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_), allocator_(std::move(other.allocator_)) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    pmr_vector& operator=(const pmr_vector& other) {
        if (this != &other) {
            clear();
            reserve(other.size_);
            for (size_t i = 0; i < other.size_; ++i) {
                push_back(other.data_[i]);
            }
        }
        return *this;
    }

    pmr_vector& operator=(pmr_vector&& other) noexcept {
        if (this != &other) {
            clear();
            if (data_) {
                allocator_.deallocate(data_, capacity_);
            }
            
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            allocator_ = std::move(other.allocator_);
            
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    T& operator[](size_t index) { return data_[index]; }
    const T& operator[](size_t index) const { return data_[index]; }

    T& at(size_t index) {
        if (index >= size_) throw std::out_of_range("pmr_vector::at");
        return data_[index];
    }

    const T& at(size_t index) const {
        if (index >= size_) throw std::out_of_range("pmr_vector::at");
        return data_[index];
    }

    T& front() { return data_[0]; }
    const T& front() const { return data_[0]; }
    T& back() { return data_[size_ - 1]; }
    const T& back() const { return data_[size_ - 1]; }
    T* data() { return data_; }
    const T* data() const { return data_; }

    bool empty() const { return size_ == 0; }
    size_t size() const { return size_; }
    size_t capacity() const { return capacity_; }

    void reserve(size_t new_capacity) {
        if (new_capacity > capacity_) {
            reallocate(new_capacity);
        }
    }

    void resize(size_t new_size, const T& value = T()) {
        if (new_size > capacity_) {
            reserve(std::max(new_size, capacity_ * 2));
        }
        
        if (new_size > size_) {
            for (size_t i = size_; i < new_size; ++i) {
                allocator_.construct(data_ + i, value);
            }
        } else {
            for (size_t i = new_size; i < size_; ++i) {
                allocator_.destroy(data_ + i);
            }
        }
        size_ = new_size;
    }

    void push_back(const T& value) {
        if (size_ >= capacity_) {
            reserve(capacity_ == 0 ? 4 : capacity_ * 2);
        }
        allocator_.construct(data_ + size_, value);
        ++size_;
    }

    void push_back(T&& value) {
        if (size_ >= capacity_) {
            reserve(capacity_ == 0 ? 4 : capacity_ * 2);
        }
        allocator_.construct(data_ + size_, std::move(value));
        ++size_;
    }

    void pop_back() {
        if (size_ > 0) {
            --size_;
            allocator_.destroy(data_ + size_);
        }
    }

    void clear() {
        for (size_t i = 0; i < size_; ++i) {
            allocator_.destroy(data_ + i);
        }
        size_ = 0;
    }
    
    iterator begin() { return iterator(data_); }
    iterator end() { return iterator(data_ + size_); }
};