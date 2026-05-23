#include <cstdint>
#include <vector>
#pragma once
#include "memory.h"

using namespace std;


//TBA
class stack {
	friend class cpu;

protected:
	vector<int32_t> data;
public:
	stack();
	void push(memory& target);
	void pop(memory& target);
	void push(int&);
	void pop();
	string getLast();
	int32_t operator[](int index);
	void pop(int32_t& target);

};
