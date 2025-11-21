#include "../include/queue.h"
#include <iostream>
#include <string>

// Сложный тип данных для теста
struct Person {
    int id;
    std::string name;

    friend std::ostream& operator<<(std::ostream& os, const Person& p) {
        return os << "{ID:" << p.id << ", Name:" << p.name << "}";
    }
};

int main() {
    // 1. Создаем наш кастомный ресурс памяти
    LoggingMemoryResource mem_res;

    std::cout << "=== TEST 1: Simple Type (int) ===\n";
    {
        // Передаем ресурс в очередь
        Queue<int> intQueue(&mem_res);
        
        intQueue.push(10);
        intQueue.push(20);
        intQueue.push(30);

        std::cout << "Queue contents: ";
        for (auto val : intQueue) { // Используем реализованный итератор
            std::cout << val << " -> ";
        }
        std::cout << "end\n";

        // Проверка работы pop
        std::cout << "Popping front: " << intQueue.front() << "\n";
        intQueue.pop();
    } // Тут вызывается деструктор очереди -> память освобождается корректно

    std::cout << "\n=== TEST 2: Complex Type (Person struct) ===\n";
    {
        Queue<Person> personQueue(&mem_res);
        
        personQueue.push({1, "Alice"});
        personQueue.push({2, "Bob"});
        personQueue.push({3, "Charlie"});

        std::cout << "Queue contents: \n";
        for (const auto& p : personQueue) {
            std::cout << "  " << p << "\n";
        }
    }

    std::cout << "\n=== TEST 3: Memory Leak Simulation ===\n";
    {
        // Прямое выделение памяти через ресурс без освобождения
        // Это нужно, чтобы проверить, сработает ли защита в деструкторе LoggingMemoryResource
        void* ptr = mem_res.allocate(100); 
        std::cout << "Allocated 100 bytes manually and forgot to free them...\n";
    } 
    
    std::cout << "\nExiting main... (Watch for cleanup messages below)\n";
    return 0;
}