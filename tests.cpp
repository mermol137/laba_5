#include <gtest/gtest.h>
#include "MemoryResource.h"

// Добавляем определение Point3D для тестов
struct Point3D {
    int x, y, z;
    Point3D(int x = 0, int y = 0, int z = 0) : x(x), y(y), z(z) {}
};

class HeapMemoryResourceTest : public ::testing::Test {
protected:
    void SetUp() override {
        resource = new HeapMemoryResource();
    }

    void TearDown() override {
        delete resource;
    }

    HeapMemoryResource* resource;
};

TEST_F(HeapMemoryResourceTest, BasicAllocationDeallocation) {
    void* ptr1 = resource->allocate(100, alignof(int));
    void* ptr2 = resource->allocate(200, alignof(double));
    
    EXPECT_NE(ptr1, nullptr);
    EXPECT_NE(ptr2, nullptr);
    EXPECT_NE(ptr1, ptr2);
    
    resource->deallocate(ptr1, 100, alignof(int));
    resource->deallocate(ptr2, 200, alignof(double));
}

TEST_F(HeapMemoryResourceTest, IsEqual) {
    HeapMemoryResource resource2;
    
    // Тестируем через публичный метод is_equal, а не защищенный do_is_equal
    EXPECT_TRUE(resource->is_equal(*resource));
    EXPECT_FALSE(resource->is_equal(resource2));
}

TEST_F(HeapMemoryResourceTest, DestructorCleansMemory) {
    // Этот тест проверяет что нет утечек памяти
    // При разрушении resource в TearDown вся память должна освободиться
    resource->allocate(100, alignof(int));
    resource->allocate(200, alignof(double));
    // Деструктор автоматически вызовется в TearDown
}

class PMRVectorTest : public ::testing::Test {
protected:
    void SetUp() override {
        resource = new HeapMemoryResource();
    }

    void TearDown() override {
        delete resource;
    }

    HeapMemoryResource* resource;
};

TEST_F(PMRVectorTest, BasicOperations) {
    pmr_vector<int> vec(resource);
    
    EXPECT_TRUE(vec.empty());
    EXPECT_EQ(vec.size(), 0);
    
    vec.push_back(1);
    vec.push_back(2);
    vec.push_back(3);
    
    EXPECT_FALSE(vec.empty());
    EXPECT_EQ(vec.size(), 3);
    EXPECT_EQ(vec[0], 1);
    EXPECT_EQ(vec[1], 2);
    EXPECT_EQ(vec[2], 3);
}

TEST_F(PMRVectorTest, IteratorOperations) {
    pmr_vector<int> vec(resource);
    
    vec.push_back(10);
    vec.push_back(20);
    vec.push_back(30);
    
    auto it = vec.begin();
    EXPECT_EQ(*it, 10);
    ++it;
    EXPECT_EQ(*it, 20);
    it++;
    EXPECT_EQ(*it, 30);
    ++it;
    EXPECT_EQ(it, vec.end());
}

TEST_F(PMRVectorTest, ComplexType) {
    pmr_vector<Point3D> vec(resource);
    
    vec.push_back(Point3D(1, 2, 3));
    vec.push_back(Point3D(4, 5, 6));
    
    EXPECT_EQ(vec.size(), 2);
    EXPECT_EQ(vec[0].x, 1);
    EXPECT_EQ(vec[0].y, 2);
    EXPECT_EQ(vec[0].z, 3);
    EXPECT_EQ(vec[1].x, 4);
    EXPECT_EQ(vec[1].y, 5);
    EXPECT_EQ(vec[1].z, 6);
}

TEST_F(PMRVectorTest, CopyAndMoveSemantics) {
    pmr_vector<int> vec1(resource);
    vec1.push_back(1);
    vec1.push_back(2);
    
    // Тест копирования
    pmr_vector<int> vec2 = vec1;
    EXPECT_EQ(vec2.size(), 2);
    EXPECT_EQ(vec2[0], 1);
    EXPECT_EQ(vec2[1], 2);
    
    // Тест перемещения
    pmr_vector<int> vec3 = std::move(vec1);
    EXPECT_EQ(vec3.size(), 2);
    EXPECT_EQ(vec1.size(), 0);
    EXPECT_EQ(vec1.data(), nullptr);
}

TEST_F(PMRVectorTest, ReserveAndResize) {
    pmr_vector<int> vec(resource);
    
    vec.reserve(10);
    EXPECT_GE(vec.capacity(), 10);
    
    vec.resize(5, 42);
    EXPECT_EQ(vec.size(), 5);
    for (size_t i = 0; i < 5; ++i) {
        EXPECT_EQ(vec[i], 42);
    }
    
    vec.resize(3);
    EXPECT_EQ(vec.size(), 3);
}

TEST_F(PMRVectorTest, FrontBackData) {
    pmr_vector<int> vec(resource);
    vec.push_back(10);
    vec.push_back(20);
    vec.push_back(30);
    
    EXPECT_EQ(vec.front(), 10);
    EXPECT_EQ(vec.back(), 30);
    EXPECT_EQ(vec.data()[0], 10);
    EXPECT_EQ(vec.data()[1], 20);
}

TEST_F(PMRVectorTest, PopBack) {
    pmr_vector<int> vec(resource);
    vec.push_back(1);
    vec.push_back(2);
    vec.push_back(3);
    
    vec.pop_back();
    EXPECT_EQ(vec.size(), 2);
    EXPECT_EQ(vec.back(), 2);
    
    vec.pop_back();
    EXPECT_EQ(vec.size(), 1);
    EXPECT_EQ(vec.back(), 1);
}

TEST_F(PMRVectorTest, Clear) {
    pmr_vector<int> vec(resource);
    vec.push_back(1);
    vec.push_back(2);
    vec.push_back(3);
    
    EXPECT_EQ(vec.size(), 3);
    vec.clear();
    EXPECT_EQ(vec.size(), 0);
    EXPECT_TRUE(vec.empty());
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}