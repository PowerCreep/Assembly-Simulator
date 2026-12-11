#include "string.h"
#include "register.h"
#include <cstdint>


    //Ellenorzesre var 

    Register::Register() {
        this->low = 0;
        this->high = 0;
        this->full = 0;
    }
    Register::Register(int32_t newFull) {
        this->low = 0;
        this->high = 0;
        this->full = newFull;
    }
    Register::Register(int8_t& newLow, int8_t& newHigh) {
        this->full = 0;
        this->low = newHigh;
        this->high = newLow;
    }
    void Register::operator=(const Register& other) {
        this->upper = other.getUpper();
        this->full = other.getFull();
        this->low = other.getLow();
        this->high = other.getHigh();
    }

    //Setters

    void Register::setFull(int32_t& newFull) {
        this->full = newFull;
    }
    void Register::setUpper(int16_t& newUpper) {
        this->upper = newUpper;
    }
    void Register::setLow(int8_t& newLow) {
        this->low = newLow;
    }
    void Register::setHigh(int8_t& newHigh) {
        this->high = newHigh;
    }

    //Getters
    int16_t Register::getUpper()const{
        return this->upper;
    }

    int32_t Register::getFull()const{
        return this->full;
    }
    int8_t Register::getLow()const{
        return this->low;
    }
    int8_t Register::getHigh()const{
        return this->high;
    }







