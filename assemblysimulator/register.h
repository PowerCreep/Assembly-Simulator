#ifndef REGISTER_H
#define REGISTER_H
#include <cstdint>
#pragma once
#include <string>


using namespace std;
class Register {
    friend class cpu;
protected:
    string content;
    union {
        int32_t full;
        struct {
            int16_t upper;
            int8_t low;
            int8_t high;
        };
    };

public:
    Register();
    Register(int32_t newFull);
    Register(int8_t& newLow, int8_t& newHigh);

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

    //Utilities
    void operator=(const Register& other);
};



#endif //MEMORY_H
