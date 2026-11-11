	#pragma once
	#include "cstdint"
	#include <string>
using namespace std;

class Register
{
protected:
	int32_t full;
	int16_t x;
	int8_t low;
	int8_t high;
public:


	void operator=(const Register& other);
	
	//Constructors
	Register();

	//Destructor
	~Register();
	
	//Setters
	void setFull(int32_t& newFull);
	void setLow(int8_t& newLow);
	void setUpper(int16_t& newUpper);
	void setHigh(int8_t& newHigh);
	


	//Getters
	int32_t getFull()const;
	int16_t getUpper()const;
	int8_t getLow()const;
	int8_t getHigh()const;

	//util
	string toBits(int8_t& num);
	
};
