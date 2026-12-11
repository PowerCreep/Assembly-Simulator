#include "stack.h"
#include <vector>
#include <register.h>








//TBA
stack::stack() {
	this->data = vector<int32_t>();
	this->data.push_back(-1);
}
void stack::push(Register& target) {
	this->data.push_back(target.getFull());
	target = Register(-1);
}
void stack::pop(Register& target) {
	if (data.empty())
	{
		return;
	}
	target = Register(this->data.back());
	this->data.pop_back();
}
void stack::push(int& target) {
	this->data.push_back(target);
	target = 0;
}

void stack::pop(int32_t& target) {
	if (data.empty())
	{
		return;
	}
	target = this->data.back();
	this->data.pop_back();
}
void stack::pop() {
	if (data.empty())
	{
		return;
	}
	this->data.pop_back();
}
string stack::getLast() {
	
	
	return to_string(this->data.back());
}
int32_t stack::operator[](int index) {
	if (index < 0 || index >= this->data.size())
	{
		return 0;
	}
	return this->data[index];
}
