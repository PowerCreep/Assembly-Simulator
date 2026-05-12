#include "string.h"
#include "memory.h"



    //Ellenorzesre var 

    memory::memory() {
        this->low = 0;
        this->high = 0;
        this->full = 0;
    }
    memory::memory(int32_t newFull) {
        this->low = 0;
        this->high = 0;
        this->full = newFull;
    }
    memory::memory(int8_t& newLow, int8_t& newHigh) {
        this->full = 0;
        this->low = newHigh;
        this->high = newLow;
    }
    void memory::operator=(const memory& other) {
        this->upper = other.getUpper();
        this->full = other.getFull();
        this->low = other.getLow();
        this->high = other.getHigh();
    }

    //Setters

    void memory::setFull(int32_t& newFull) {
        this->full = newFull;
    }
    void memory::setUpper(int16_t& newUpper) {
        this->upper = newUpper;
    }
    void memory::setLow(int8_t& newLow) {
        this->low = newLow;
    }
    void memory::setHigh(int8_t& newHigh) {
        this->high = newHigh;
    }

    //Getters
    int16_t memory::getUpper()const{
        return this->upper;
    }

    int32_t memory::getFull()const{
        return this->full;
    }
    int8_t memory::getLow()const{
        return this->low;
    }
    int8_t memory::getHigh()const{
        return this->high;
    }







