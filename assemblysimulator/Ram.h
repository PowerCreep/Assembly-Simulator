
#include <string>
#ifndef RAM_H
#define RAM_H
using namespace std;
class Ram {
protected:
	int numerical;
	
	
public:
	friend class cpu;
	friend class LineInterpreter;

	Ram();
	Ram(int);

	operator int();
	
	int& getNumerical();
	void setNumerical(int num);
};
#endif RAM_H