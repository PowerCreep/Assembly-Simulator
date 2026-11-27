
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
        //carry flag, true ha van maradek, false ha nincs
        bool carry;
		//sign flag, true ha a szam negativ, false ha pozitiv
        bool sign;
		//overflow flag, true ha a muvelet eredmenye nagyobb mint amit a regiszter tarolni tud, false ha nem
        bool overflow;
		//zero flag, true ha a muvelet eredmenye 0, false ha nem
        bool zero;
        //a parity flag, true ha paros, false ha paratlan
		bool parity;
        map<string, Register> registers;
        stack pit;
    public:
        cpu();
        void mov(string dest, int32_t val);
        void mov( string dest,  string source);
        void add(string target, int32_t val);
        void add(string target, string register_name);
        void sub(string target, int32_t val);
        void sub(string target, string register_name);

        void mul(string src);
        void mul(string target, int32_t val);
        void mul(string target, string src);
        void imul(string src);
        void imul(string target, string src);
        void imul(string target, int32_t val);
        void imul(string target, string src, int32_t val);


        void div(string target);

        void idiv(string target);

        void inc(string target);
        void dec(string target);

        void neg(string target);

        bool registerExists(string name);
        
        friend class Compiler;
        friend int main();
        vector<int32_t> getStack();
		void addRegister(string name);
        void cmp(string target, string src);
        
        void cmp(string target, int32_t src);
		void resetFlags();
        
		void sub(int& first, int& second);
        void mul(int first);
        void inc(int& target);
        void neg(int& target);
        void dec(int& target);
		void div(int first);
        void add(int& first, int& second);

        bool push(int target);
        bool push(string target);
        bool pop(string target);



        bool call(int& index, string target, map<string, int> segments);
        bool ret(int& index); 

        bool jmp(int& index, string target, map<string, int> segments);
        bool jno(int& index, string target, map<string, int> segments);
        bool jo(int& index, string target, map<string, int> segments);
        bool jnp(int& index, string target, map<string, int> segments);
        bool jp(int& index, string target, map<string, int> segments);
        bool jns(int& index, string target, map<string, int> segments);
        bool js(int& index, string target, map<string, int> segments);
        bool jnc(int& index, string target, map<string, int> segments);
        bool jc(int& index, string target, map<string, int> segments);
        bool jnz(int& index, string target, map<string, int> segments);
        bool jz(int& index, string target, map<string, int> segments);



        pair<string, int> getDataAtAddress(string base);
        pair<string, int> getDataAtAddress(string base, string index);
        pair<string, int> getDataAtAddress(string base, string displacement);
        pair<string, int> getDataAtAddress(string base, string index, string displacement);
    };



#endif //CPU_H
    