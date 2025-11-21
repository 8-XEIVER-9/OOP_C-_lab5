#pragma once

#include <memory_resource>
#include <vector>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <iterator>


class LoggingMemoryResource : public std::pmr::memory_resource {
private:
    struct BlockInfo {
        void* ptr;
        size_t size;
        size_t alignment;
    };

    std::vector<BlockInfo> _allocated_blocks;

protected:
    void* do_allocate(size_t bytes, size_t alignment) override {
        // Выделяем память стандартным оператором new
        void* ptr = ::operator new(bytes, std::align_val_t(alignment));
        
        // Сохраняем информацию в вектор
        _allocated_blocks.push_back({ptr, bytes, alignment}); 
        return ptr;
    }

    void do_deallocate(void* p, size_t bytes, size_t alignment) override {
        // Ищем блок в нашем векторе
        auto it = std::find_if(_allocated_blocks.begin(), _allocated_blocks.end(), 
            [p](const BlockInfo& info) { return info.ptr == p; });

        if (it != _allocated_blocks.end()) {
            // Если нашли — удаляем запись и физически освобождаем память
            _allocated_blocks.erase(it);
            ::operator delete(p, std::align_val_t(alignment));
        } else {
            // Попытка удалить то, чего нет в списке (double free или чужой указатель)
            throw std::logic_error("Attempt to deallocate unknown memory block");
        }
    }

    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }

public:
    virtual ~LoggingMemoryResource() {
        if (!_allocated_blocks.empty()) {
            std::cerr << "!!! Memory leak detected within resource. Cleaning up " 
                      << _allocated_blocks.size() << " blocks.\n";
            
            for (const auto& block : _allocated_blocks) {
                ::operator delete(block.ptr, std::align_val_t(block.alignment));
            }
            _allocated_blocks.clear();
        }
    }
};


template <typename T>
class Queue {
private:
    struct Node {
        T value;
        Node* next;
    };

    Node* _head = nullptr; // Начало очереди (отсюда забираем - pop)
    Node* _tail = nullptr; // Конец очереди (сюда добавляем - push)
    
    std::pmr::polymorphic_allocator<Node> _allocator;

public:
    // Конструктор принимает указатель на ресурс памяти
    Queue(std::pmr::memory_resource* mr = std::pmr::get_default_resource())
        : _allocator(mr) {}

    ~Queue() {
        while (!empty()) {
            pop();
        }
    }

    bool empty() const { return _head == nullptr; }

    // Добавление в конец очереди
    void push(const T& value) {
        Node* newNode = _allocator.allocate(1);
        _allocator.construct(newNode, Node{value, nullptr});

        if (!_head) {
            _head = newNode;
            _tail = newNode;
        } else {
            _tail->next = newNode;
            _tail = newNode;
        }
    }

    // Удаление из начала очереди
    void pop() {
        if (empty()) return;

        Node* oldHead = _head;
        _head = _head->next;

        if (_head == nullptr) {
            _tail = nullptr;
        }

        _allocator.destroy(oldHead);
        _allocator.deallocate(oldHead, 1);
    }

    T& front() {
        if (empty()) throw std::out_of_range("Queue is empty");
        return _head->value;
    }

    
    class Iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        Iterator(Node* ptr) : _ptr(ptr) {}

        reference operator*() const { return _ptr->value; }
        pointer operator->() const { return &_ptr->value; }

        Iterator& operator++() { // ++it
            if (_ptr) _ptr = _ptr->next;
            return *this;
        }

        Iterator operator++(int) { // it++
            Iterator temp = *this;
            ++(*this);
            return temp;
        }

        bool operator==(const Iterator& other) const { return _ptr == other._ptr; }
        bool operator!=(const Iterator& other) const { return _ptr != other._ptr; }

    private:
        Node* _ptr;
    };

    Iterator begin() { return Iterator(_head); }
    Iterator end() { return Iterator(nullptr); }
};