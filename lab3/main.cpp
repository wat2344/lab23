#include <iostream>
using namespace std;
struct Test {
    int id;
    Test(int i) : id(i) { cout << "Test(" << id << ") создан\n"; }
    ~Test() { cout << "Test(" << id << ") испепелён (Test(" << id << ") ist zertört!)\n"; }
    void say() const { cout << "Я Test" << id << "\n"; }
};

template <typename T>
class MyUnique {
    T* ptr = nullptr;
public:
    MyUnique(T* p = nullptr) : ptr(p) {}
    ~MyUnique() { delete ptr; }
    MyUnique(const MyUnique&) = delete;
    MyUnique& operator=(const MyUnique&) = delete;
    MyUnique(MyUnique&& other) noexcept : ptr(other.ptr) { other.ptr = nullptr; }
    MyUnique& operator=(MyUnique&& other) noexcept {
        if (this != &other) {
            delete ptr;
            ptr = other.ptr;
            other.ptr = nullptr;
        }
        return *this;
    }
    T* get() { return ptr; }
    T& operator*() { return *ptr; }
    T* operator->() { return ptr; }
};

template <typename T>
class MyShared {
    T* ptr = nullptr;
    size_t* counter = nullptr;

    void release() {
        if (counter) {
            --(*counter);
            if (*counter == 0) {
                delete ptr;
                delete counter;
            }
            ptr = nullptr;
            counter = nullptr;
        }
    }

public:
    explicit MyShared(T* p = nullptr) : ptr(p), counter(p ? new size_t(1) : nullptr) {}

    ~MyShared() { release(); }

    MyShared(const MyShared& other) : ptr(other.ptr), counter(other.counter) {
        if (counter) ++(*counter);
    }

    MyShared& operator=(const MyShared& other) {
        if (this != &other) {
            release();
            ptr = other.ptr;
            counter = other.counter;
            if (counter) ++(*counter);
        }
        return *this;
    }

    MyShared(MyShared&& other) noexcept : ptr(other.ptr), counter(other.counter) {
        other.ptr = nullptr;
        other.counter = nullptr;
    }

    MyShared& operator=(MyShared&& other) noexcept {
        if (this != &other) {
            release();
            ptr = other.ptr;
            counter = other.counter;
            other.ptr = nullptr;
            other.counter = nullptr;
        }
        return *this;
    }

    T* get() const { return ptr; }
    T& operator*() const { return *ptr; }
    T* operator->() const { return ptr; }
};

int main() {
    cout << "=== Демонстрация MyUnique ===\n";
    MyUnique<int> pint(new int(10));
    cout << *pint << endl;
    cout << pint.get() << endl;

    MyUnique<Test> ptest(new Test(1));
    ptest->say();

    MyUnique<Test> ptest3(std::move(ptest));
    if (ptest.get() == nullptr) cout << "ptest теперь пуст\n";
    ptest3->say();

    cout << "\n=== Демонстрация MyShared ===\n";
    MyShared<Test> a(new Test(2));
    cout << "Создан a, счётчик = 1\n";
    {
        MyShared<Test> b = a;            // копирование
        cout << "b скопирован из a, счётчик = 2\n";
        MyShared<Test> c;
        c = a;                           // присваивание копированием
        cout << "c присвоен a, счётчик = 3\n";
        c->say();
        cout << "Выход из блока: b и c уничтожаются\n";
    } // здесь b и c уничтожаются, счётчик становится 1
    cout << "a всё ещё существует, счётчик = 1\n";
    a->say();

    MyShared<Test> d(std::move(a));      // перемещение
    cout << "d создан перемещением из a, a теперь пуст\n";
    if (a.get() == nullptr) cout << "a пуст\n";
    d->say();
    cout << "Конец main: d уничтожается, объект Test удалится\n";
    return 0;
}