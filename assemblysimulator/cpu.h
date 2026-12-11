
#ifndef CPU_H
#define CPU_H
#include <cstdint>
#include <map>
#include <cstdio>
#include <string>
#include "stack.h"
#include "register.h"
#include "Ram.h"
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
        map<int, Ram> memory;
        map<string, Ram> variables;
        stack pit;
        Ram getRamTrap;
    public:
        cpu();
        void mov(string destReg, int32_t val);
        void mov( string destReg,  string srcReg);
        void mov(string destReg, Ram& srcMem);
		void mov(Ram& destMem, string srcReg);
		void mov(Ram& destMem, int32_t val);

        void add(string target, int32_t val);
        void add(string target, string register_name);
        void add(string destReg, Ram& srcMem);
        void add(Ram& destMem, string srcReg);
        void add(Ram& destMem, int32_t val);

        void sub(string target, int32_t val);
        void sub(string target, string srcReg);
        void sub(string destReg, Ram srcMem);
        void sub(Ram& destMem, string srcReg);
        void sub(Ram& destMem, int32_t val);

        void cmp(string destReg, int32_t val);
        void cmp(string destReg, string srcReg);
        void cmp(string destReg, Ram& srcMem);
        void cmp(Ram& destMem, string srcReg);
        void cmp(Ram& destMem, int32_t val);

        bool push(int target);
        bool push(string target);
        void push(Ram& src);

        void mul(string srcReg);
        void mul(Ram& srcMem);

        void div(string target);
        void div(Ram& target);

        void idiv(string target);
		void idiv(Ram& target);

        void inc(string target);
        void inc(Ram& target);

        void dec(string target);
        void dec(Ram& target);

        void neg(string target);
        void neg(Ram& target);

        bool pop(string target);
		bool pop(Ram& src);
        
        
        
        
        
        
        
        



        void imul(string srcReg);
		void imul(Ram srcMem);
        void imul(string targetReg, string srcReg);
        void imul(string targetReg, Ram& srcMem);
        void imul(string targetReg, string srcReg, int32_t val);
        void imul(string targetReg, Ram& srcMem, int32_t val);




        

        bool registerExists(string name);
        



        friend class Compiler;
        friend int main();
        vector<int32_t> getStack();
		void addRegister(string name);
       



        
		void resetFlags();
        

        



        bool call(int& index, string target, map<string, int> segments);
        bool ret(int& index); 

        bool jmp(int& index, string target, map<string, int> segments) const;
        bool jno(int& index, string target, map<string, int> segments) const;
        bool jo(int& index, string target, map<string, int> segments) const;
        bool jnp(int& index, string target, map<string, int> segments) const;
        bool jp(int& index, string target, map<string, int> segments) const;
        bool jns(int& index, string target, map<string, int> segments) const;
        bool js(int& index, string target, map<string, int> segments) const;
        bool jnc(int& index, string target, map<string, int> segments) const;
        bool jc(int& index, string target, map<string, int> segments) const;
        bool jnz(int& index, string target, map<string, int> segments) const;
        bool jz(int& index, string target, map<string, int> segments) const;

        Register& getRegister(string name);

       //memoriaval foglalkozo fuggvenyek
		bool memoryExists(int address);
        bool variableExists(string name);
		void defineVariable(string name, int32_t value);
		void defineMemory(int address, int32_t value);
 
		Ram& getRam(string address);




        //ezek egy korabbi verzio tesztelesebol maradtak itt, torlesre varnak
        void sub(int& first, int& second);
        void mul(int first);
        void inc(int& target);
        void neg(int& target);
        void dec(int& target);
        void div(int first);
        void add(int& first, int& second);

        //ez csak tesztelesbol maradt itt
        void mul(string target, int32_t val);
        void mul(string target, string src);

		void setflags(bool carry, bool sign, bool overflow, bool zero, bool parity);
        int getVariableValue(string name);
		Ram& getRam(int address);
    };



#endif CPU_H
    
