#include <cstdint>
#include <vector>
#pragma once

using namespace std;


//TBA
class stack {
	friend class cpu;

protected:
	vector<int32_t> data;
public:
	stack();
	void push();
	void pop();
};
