#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <algorithm> // Для std::equal

// Подключаем наш заголовочный файл
#include "queue.h"

// ==========================================
// Тесты Очереди (Queue Logic)
// ==========================================

// Проверка пустой очереди
TEST(QueueTest, InitiallyEmpty) {
    Queue<int> q;
    EXPECT_TRUE(q.empty());
    // Проверка, что front() на пустой очереди кидает исключение
    EXPECT_THROW(q.front(), std::out_of_range);
}

// Проверка FIFO (First In, First Out)
TEST(QueueTest, PushAndPopOrder) {
    Queue<int> q;
    
    q.push(10);
    q.push(20);
    q.push(30);

    EXPECT_FALSE(q.empty());
    EXPECT_EQ(q.front(), 10); // Первым зашел 10

    q.pop();
    EXPECT_EQ(q.front(), 20); // Теперь первый 20

    q.pop();
    EXPECT_EQ(q.front(), 30); // Теперь первый 30

    q.pop();
    EXPECT_TRUE(q.empty());
}

// Работа со сложными типами данных
TEST(QueueTest, ComplexTypes) {
    struct User {
        int id;
        std::string name;
        bool operator==(const User& other) const {
            return id == other.id && name == other.name;
        }
    };

    Queue<User> q;
    q.push({1, "Alice"});
    q.push({2, "Bob"});

    EXPECT_EQ(q.front().name, "Alice");
    q.pop();
    EXPECT_EQ(q.front().name, "Bob");
}

// ==========================================
// Тесты Итератора (Iterator Logic)
// ==========================================

TEST(IteratorTest, RangeBasedForLoop) {
    Queue<int> q;
    q.push(1);
    q.push(2);
    q.push(3);

    std::vector<int> expected = {1, 2, 3};
    std::vector<int> actual;

    // Проверяем, что range-based for работает
    for (int val : q) {
        actual.push_back(val);
    }

    EXPECT_EQ(actual, expected);
}

TEST(IteratorTest, StdAlgorithmCompatibility) {
    Queue<int> q;
    q.push(10);
    q.push(20);
    q.push(30);

    // Проверяем совместимость с std::find (требует InputIterator или выше)
    auto it = std::find(q.begin(), q.end(), 20);
    
    ASSERT_NE(it, q.end()); // Должны найти
    EXPECT_EQ(*it, 20);

    it = std::find(q.begin(), q.end(), 99);
    EXPECT_EQ(it, q.end()); // Не должны найти
}

// ==========================================
// Тесты Аллокатора (Memory Resource)
// ==========================================

// Тест проверяет, что Очередь корректно использует переданный ресурс
TEST(AllocatorTest, CustomResourceUsage) {
    LoggingMemoryResource mr;
    {
        Queue<int> q(&mr);
        q.push(42);
        // При выходе из скоупа очередь удалится.
        // Если аллокатор сработает правильно, он освободит память через do_deallocate.
        // Если бы память не освободилась, деструктор mr (ниже) вывел бы сообщение об ошибке.
    }
    // Здесь mr уничтожается. Если тесты проходят тихо, значит утечек нет.
}

// СПЕЦИАЛЬНЫЙ ТЕСТ: Проверка обнаружения утечек
// Мы специально "забываем" освободить память и проверяем, что аллокатор ругается в stderr.
TEST(AllocatorTest, DetectsMemoryLeak) {
    // Захватываем вывод stderr
    testing::internal::CaptureStderr();

    {
        LoggingMemoryResource mr;
        // Выделяем память "вручную" и не освобождаем
        void* p = mr.allocate(100); 
        (void)p; // подавляем warning unused variable
        
        // mr уничтожается здесь -> должен обнаружить утечку
    }

    std::string output = testing::internal::GetCapturedStderr();
    
    // Проверяем, что в выводе есть наше сообщение об ошибке
    // (Текст сообщения должен совпадать с тем, что в my_queue.hpp)
    EXPECT_NE(output.find("Memory leak detected"), std::string::npos) 
        << "Allocator failed to report memory leak!";
}