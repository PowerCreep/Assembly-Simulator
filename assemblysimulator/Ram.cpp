#include "Ram.h"


using namespace std;

Ram::operator int(){
	return this->numerical;
}



Ram::Ram() {
	this->numerical = 0;
}
Ram::Ram(int num){
	this->numerical = num;
}
int& Ram::getNumerical() {
	return this->numerical;
}
void Ram::setNumerical(int num) {
	this->numerical = num;
}


