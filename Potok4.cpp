#include "stdafx.h"
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <mutex>
#include <iomanip>


class Data {
public:
	int value;
	double extra;
	std::mutex mtx;

	Data(int v = 0, double e = 0.0) : value(v), extra(e) {}

	void print(const std::string& name) const {
		std::cout << name << ": value=" << value
			<< ", extra=" << extra << std::endl;
	}
};


void swap_with_lock(Data& a, Data& b) {
	std::lock(a.mtx, b.mtx);

	try {
		std::swap(a.value, b.value);
		std::swap(a.extra, b.extra);
		a.mtx.unlock();
		b.mtx.unlock();
	}
	catch (...) {
		a.mtx.unlock();
		b.mtx.unlock();
		throw;
	}
}


void swap_with_scoped_lock(Data& a, Data& b) {
	std::swap(a.value, b.value);
	std::swap(a.extra, b.extra);
}


void swap_with_unique_lock(Data& a, Data& b) {
	std::unique_lock<std::mutex> lock_a(a.mtx, std::defer_lock);
	std::unique_lock<std::mutex> lock_b(b.mtx, std::defer_lock);
	std::lock(lock_a, lock_b);
	std::swap(a.value, b.value);
	std::swap(a.extra, b.extra);
}


void thread_function(Data& d1, Data& d2, int id) {
	for (int i = 0; i < 3; ++i) {
		if (id % 2 == 0) {
			swap_with_scoped_lock(d1, d2);
		}
		else {
			swap_with_unique_lock(d1, d2);
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}
}

int main() {
	setlocale(LC_ALL, "Russian");
	Data d1(10, 1.1);
	Data d2(20, 2.2);

	std::cout << "Исходное состояние:\n";
	d1.print("d1");
	d2.print("d2");
	std::cout << "\nОбмен через scoped_lock:\n";
	swap_with_scoped_lock(d1, d2);
	d1.print("d1");
	d2.print("d2");
	std::cout << "\nМногопоточный тест:\n";
	std::thread t1(thread_function, std::ref(d1), std::ref(d2), 1);
	std::thread t2(thread_function, std::ref(d1), std::ref(d2), 2);
	t1.join();
	t2.join();
	d1.print("d1 (итог)");
	d2.print("d2 (итог)");
	return 0;
}

