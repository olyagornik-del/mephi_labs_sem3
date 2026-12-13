#ifndef LAB2_DYNAMICARRAY_H
#define LAB2_DYNAMICARRAY_H

#include <limits> // std::numeric_limits для безопасного удвоения вместимости
#include <memory> // std::make_unique держит новый массив до конца копирования
#include <utility> // std::swap для обмена массивами при присваивании
#include "../my_except.h" // ошибки размера массива и индекса

template <class T>

class DynamicArray {
private:
    T *data;
    int size;
    int capacity;

public:
    // конструктор по умолчанию
    DynamicArray(): data(nullptr), size(0), capacity(0) {}
    // конструктор куда передаём только размер, заполняем нулями
    explicit DynamicArray(int size) {
        if (size<0)
            throw InvalidArgument("size");
        this->size = size;
        data = new T [size]{};
        capacity = size;
    }
    // конструктор с размером и переданными данными
    DynamicArray(T *items, int size) {
        if (size<0) {
            throw InvalidArgument("size");
        }
        this->size = size;
        data = new T [size]{};
        for (int i=0; i<size; i++) {
            data[i] = items[i];
        }
        capacity = size;
    }
    //копирующий конструктор
    DynamicArray(const DynamicArray<T> &other_arr): size(other_arr.size) {
        data = new T[size]{};
        for (int i=0; i<size; i++) {
            data[i] = other_arr.data[i];
        }
        capacity = size;
    }
    // присваивание: без него C++ копирует только указатель data,
    // и два массива делят одну память (а потом оба делают delete[]).
    // сначала полная копия, потом меняемся с ней — старое удалит деструктор copy
    DynamicArray<T>& operator=(const DynamicArray<T> &other_arr) {
        if (this == &other_arr) { // a = a;
            return *this;
        }
        DynamicArray<T> copy(other_arr);
        std::swap(data, copy.data);
        std::swap(size, copy.size);
        std::swap(capacity, copy.capacity);
        return *this;
    }

    //получаем размер списка
    int GetSize() const {
        return size;
    }
    // достаём элемент по индексу (копию)
    T Get(int index) const {
        if (index < 0 || index >= size) {
            throw OutOfRange("index", index, 0, size - 1);
        }
        return data[index];
    }
    // достаём сам элемент (ссылку), а не копию: через неё можно менять элемент на месте.
    // нужно, когда элемент большой (например список-корзина в хеш-таблице)
    T& GetRef(int index) {
        if (index < 0 || index >= size) {
            throw OutOfRange("index", index, 0, size - 1);
        }
        return data[index];
    }
    // то же для const-массива: читать можно, менять нельзя
    const T& GetRef(int index) const {
        if (index < 0 || index >= size) {
            throw OutOfRange("index", index, 0, size - 1);
        }
        return data[index];
    }
    //изменить элемент по номеру
    void Set(int index, T value) {
        if (index < 0 || index >= size) {
            throw OutOfRange("index", index, 0, size - 1);
        }
        data[index] = value;
    }
    // изменение размера
    void Resize(int new_size) {
        if (new_size > capacity) {
            int new_capacity = new_size;
            // удваиваем вместимость для запаса, если результат помещается в int
            // берём запрошенный размер, если удвоения недостаточно или оно вызовет переполнение
            if (capacity <= std::numeric_limits<int>::max() / 2 && capacity * 2 > new_size)
                new_capacity = capacity * 2;

            auto new_data = std::make_unique<T[]>(new_capacity);
            for (int i = 0; i < size; i++)
                new_data[i] = data[i];

            // обновляем массив и вместимость после выделения и копирования
            // при сбое старый массив остаётся пригодным для работы
            delete[] data;
            data = new_data.release();
            capacity = new_capacity;
        }
        size = new_size;
    }

    //удаляем элемент по индексу
    void RemoveAt(int index) {
        if (size == 0) {
            throw OutOfRange("ну нельзя у пустого массива что-то удалить");
        }
        if (index < 0 || index >= size) {
            throw OutOfRange("index", index, 0, size - 1);
        }
        for (int i = index+1; i < size; i++ ) {
            data[i-1] = data[i]; //можно и Set(i-1, Get(i)); но это влечёт доп проверки, а зачем
        }
        Resize(size-1);
    }

    ~DynamicArray() {
        delete[] data;
    }
};

#endif //LAB2_DYNAMICARRAY_H
