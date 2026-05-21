#include "stack.h"
#include <vector>
#include <memory.h>








//TBA
stack::stack() {
	this->data = vector<int32_t>();
	this->data.push_back(-1);
}
void stack::push(memory& target) {
	this->data.push_back(target.getFull());
	target = memory(-1);
}
void stack::pop(memory& target) {
	if (data.empty())
	{
		return;
	}
	target = memory(this->data.back());
	this->data.pop_back();
}
void stack::push(int32_t target) {
	this->data.push_back(target);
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

/*/
int32_t stack::getValAt(int index) {
	if (index < 0 || index >= this->data.size())
	{
		return 0;
	}
	return this->data[index];
}*/