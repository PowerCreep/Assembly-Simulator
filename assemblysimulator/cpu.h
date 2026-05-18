
#ifndef CPU_H
#define CPU_H
#include <cstdint>
#include <map>
#include <cstdio>
#include <string>
#include "stack.h"
#include "memory.h"
#pragma once
    class cpu {
    protected:
        bool carry;
        bool sign;
        bool overflow;
        bool zero;
        map<string, memory> registers;
        stack pit;
    public:
        cpu();
        void mov( string dest,  string source);
        void add(string target, int32_t val);
        void add(string target, string register_name);
        void sub(string target, int32_t val);
        void sub(string target, string register_name);

        void mul(string src);
        void mul(string target, int val);
        void mul(string target, string src);
        void imul(string src);
        void imul(string target, string src);
        void imul(string target, int val);
        void imul(string target, string src, int val);


        void div(string target);

        void idiv(string target);

        void inc(string target);
        void dec(string target);

        void neg(string target);

        bool registerExists(string name);
        void mov(string dest, int32_t val);
        friend class Compiler;
        friend int main();
        vector<int32_t>& getStack();
		void addRegister(string name);
        //void cwd();
        //void cdq();
    };



#endif //CPU_H
 