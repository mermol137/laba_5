#include <iostream>
#include "MemoryResource.h"

struct Point3D {
    int x, y, z;
    Point3D(int x = 0, int y = 0, int z = 0) : x(x), y(y), z(z) {}
};

int main() {
    std::cout << "=== Демонстрация pmr_vector ===" << std::endl;
    
    HeapMemoryResource resource;
    
    std::cout << "\n--- Тест с int ---" << std::endl;
    pmr_vector<int> int_vec(&resource);
    
    int_vec.push_back(10);
    int_vec.push_back(20);
    int_vec.push_back(30);
    
    std::cout << "Элементы: ";
    for (auto it = int_vec.begin(); it != int_vec.end(); ++it) {
        std::cout << *it << " ";
    }
    std::cout << std::endl;
    
    std::cout << "\n--- Тест с Point3D ---" << std::endl;
    pmr_vector<Point3D> point_vec(&resource);
    
    point_vec.push_back(Point3D(1, 2, 3));
    point_vec.push_back(Point3D(4, 5, 6));
    point_vec.push_back(Point3D(7, 8, 9));
    
    std::cout << "Элементы: ";
    for (const auto& point : point_vec) {
        std::cout << "(" << point.x << "," << point.y << "," << point.z << ") ";
    }
    std::cout << std::endl;
    
    std::cout << "\n=== Программа завершена ===" << std::endl;
    return 0;
}