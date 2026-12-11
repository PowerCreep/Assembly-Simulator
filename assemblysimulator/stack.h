#include <cstdint>
#include <vector>
#pragma once
#include <register.h>

using namespace std;


//Nagyreszt deprecated, kovi alkalommal fixeles
class stack {
	friend class cpu;

protected:
	vector<int32_t> data;
public:
	stack();
	void push(Register& target);
	void pop(Register& target);
	void push(string target);
	void pop(string target);
	void push(int&);
	void pop();
	string getLast();
	int32_t operator[](int index);
	void pop(int32_t& target);

};
