#include <cpu.h>
#include <map>
#include <string>
#include <unordered_map>
#include<regex>
#include <register.h>
#include <iostream>
#include "Ram.h"
#include <LineProcessor.h>

using namespace std;

    

    cpu::cpu() {
        Register eax = Register();
        Register ebx = Register();
        Register ecx = Register();
        Register edx = Register();
        Register esp = Register();
        Register ebp = Register();
        Register esi = Register();
        Register edi = Register();
        this->carry = false;
        this->sign = false;
        this->overflow = false;
        this->zero = false;
        this->parity = false;
        this->registers.insert(pair<string,Register>("eax",eax));
        this->registers.insert(pair<string,Register>("ebx",ebx));
        this->registers.insert(pair<string,Register>("ecx",ecx));
        this->registers.insert(pair<string,Register>("edx",edx));
        this->registers.insert(pair<string,Register>("esp", esp));
        this->registers.insert(pair<string,Register>("ebp", ebp));
        this->registers.insert(pair<string,Register>("esi", esi));
        this->registers.insert(pair<string,Register>("edi", edi));
        this->pit = stack();

		this->variables = map<string, Ram>();
        this->memory = {
            {0, Ram(0)},          
            {256, Ram(0)},        
            {512, Ram(0)},         
            {1024, Ram(0)},      
            {2048, Ram(0)},      
            {4096, Ram(0)},        
            {8192, Ram(0)},      
            {16384, Ram(0)},   
            {32768, Ram(0)},    
            {65536, Ram(0)},      
            {1048576, Ram(0)},  
            {4194304, Ram(0)},     
            {8388608, Ram(0)}
        };
    }
   
    vector<int32_t> cpu::getStack() {
        return this->pit.data;
    }
    bool cpu::registerExists(string name) {
        if (registers.find(name) != registers.end())
        {
            return true;
        }
        return false;
    }
    //hozzaad egy ures regisztert az eddig taroltakhoz
    void cpu::addRegister(string name) {
        Register newReg = Register();
        this->registers.insert(pair<string, Register>(name, newReg));
    }
    //cmp utasitas, csak osszeveti az ertekeket, nem valtoztatja oket, flageket allit
    void cpu::cmp(string target, string src) {
        int first = this->registers[target].full;
        int second = this->registers[src].full;
        setflags(first < second, (first < 0 && (first - second) > 0 || (first > 0 && (first - second) < 0)), (first > 0 && second < 0 && (first - second) < 0) || (first < 0 && second > 0 && (first - second) > 0), first == second, (first - second) %2 == 0);
    }
    //cmp utasitas, csak osszeveti az ertekeket, nem valtoztatja oket, flageket allit
    void cpu::cmp(string target, int32_t src) {
        int first = this->registers[target].full;
        setflags(first < src, (first < 0 && (first - src) > 0 || (first > 0 && (first - src) < 0)), (first > 0 && src < 0 && (first - src) < 0) || (first < 0 && src > 0 && (first - src) > 0), first == src, (first - src) % 2 == 0);
    }
    //reseteli a flageket, minden flaget hamisra allit
    void cpu::resetFlags() {
		this->carry = false;
		this->sign = false;
		this->overflow = false;
		this->zero = false;
		this->parity = false;
    }
    void cpu::add(int& first, int& second) {
        if (first + second > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            first = (first - INT32_MAX) + second;
            return;
        }
		first += second;
	}

    void cpu::mov(string dest,string source) {
        this->registers[dest] = this->registers[source];
    }

    void cpu::mov(string dest, int32_t val) {
        this->registers[dest] = val;
    }

    void cpu::add(string target,   int32_t src) {
        
        
        int first = this->registers[target].full;
        setflags((first + src) > 255, (first < 0 && (first + src) > 0 || (first > 0 && (first + src) < 0)), (first + src) < -128 || (first + src) > 127, (first + src) == 0, (first + src) % 2 == 0);

        this->registers[target].full += src;
    }
    void cpu::add( string target,   string other) {
        
		int first = this->registers[target].full;
		int src = this->registers[other].full;
        setflags((first + src) > 255, (first < 0 && (first + src) > 0 || (first > 0 && (first + src) < 0)), (first + src) < -128 || (first + src) > 127, (first + src) == 0, (first + src) % 2 == 0);
        this->registers[target].full += this->registers[other].full;
    }
    //carry es overflow flageket tud okozni ha tul kicsik az ertekek
    void cpu::sub( string target,   int32_t src){
		int first = this->registers[target].full;
        setflags(first < src, (first < 0 && (first - src) > 0 || (first > 0 && (first - src) < 0)), first - src <  - 128 || first - src > 127, first - src == 0, (first - src) % 2 == 0);
        this->registers[target].full -= src;
    }
    //carry es overflow flageket tud okozni ha tul kicsik az ertekek
    void cpu::sub( string target,  string other) {
        int first = this->registers[target].full;
		int src = this->registers[other].full;
        setflags(first < src, (first < 0 && (first - src) > 0 || (first > 0 && (first - src) < 0)), first - src < -128 || first - src > 127, first - src == 0, (first - src) % 2 == 0);
        this->registers[target].full -= src;
    }
	//igazat ad vissza, ha letezik a megadott nevu regiszter
    //megszorozza az elso paramtereben kapott regisztert a masodik parameteres szamertekkel, carry es overflow flageket rak
    void cpu::mul(string target, int32_t val) {
		int first = abs(this->registers[target].full);
		int src = abs(val);
        setflags(first * src > INT32_MAX, this->sign, first*src > INT32_MAX, this->zero, this->parity);
        this->registers[target].full = first * src;
    }
    //megszorozza az elso paramtereben kapott regisztert a masodik parameteres regiszterrel, carry es overflow flageket rak
    void cpu::mul(string target, string src) {
        //int first = abs(this->registers[target].full);
        //int src = abs(this->registers[src].full);

        //setflags(first * src > INT32_MAX, this->sign, first * src > INT32_MAX, this->zero, this->parity);
        //this->registers[target].full = first * src;
        //this->registers[target].full = abs(this->registers[target].full) *abs(this->registers[src].full);
    }
    //megszorozza az eax regisztert a parameterben kapott regiszter ertekevel, carry es overflow flageket rak
    void cpu::mul(string src) {
		
        if (registers["eax"].getFull() * registers[src].getFull() > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            registers["eax"].full = INT32_MAX;
            registers["edx"].full = (registers["eax"].getFull() * registers[src].getFull()) - INT32_MAX;
            return;
        }
        this->registers["eax"].full = abs(this->registers[src].full) * abs(this->registers["eax"].full);
    }
    //negalja a paramterben kapott regiszter erteket,
    void cpu::neg(string target) {
        if (registers[target].getFull() == 0)
        {
            this->carry = 0;
            this->overflow = 0;
            this->sign = 0;
            this->parity = 0;
            this->zero = 0;
        }
        this->carry = 1;
        this->overflow = 1;
        this->sign = 1;
        this->parity = 1;
        this->zero = 1;
        registers[target].full *= -1;
    }
    //1-el csokkenti a paramterben kapott regiszter erteket
    void cpu::dec(string target) {
        sub(target, 1);
    }
    //1-el noveli a paramterben kapott regiszter erteket
    void cpu::inc(string target) {
        add(target, 1);
    }
    void cpu::mul(int first) {
        if (registers["eax"].getFull() * first > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            registers["eax"].full = INT32_MAX;
            registers["edx"].full = (registers["eax"].getFull() * first) - INT32_MAX;
            return;
        }
        this->registers["eax"].full = abs(first) * abs(this->registers["eax"].full);
    }
    void cpu::div(int first) {
        if (this->registers["edx"].full != 0)
        {
            return;
        }
        this->registers["edx"].full = abs(this->registers["eax"].full) % abs(first);
        this->registers["eax"].full = abs(this->registers["eax"].full) / abs(first);
    }

    void cpu::div(string target) {
        if (this->registers["edx"].full != 0)
        {
            return;
        }
        this->registers["edx"].full = abs(this->registers["eax"].full) % abs(this->registers[target].full);
        this->registers["eax"].full = abs(this->registers["eax"].full)/abs(this->registers[target].full);
    }
    void cpu::idiv(string target) {
        if (this->registers["edx"].full != 0)
        {
            return;
        }
        this->registers["edx"].full = (this->registers["eax"].full) % (this->registers[target].full);
        this->registers["eax"].full = (this->registers["eax"].full) / (this->registers[target].full);
    }
    void cpu::imul(string target, string src) {
        this->registers[target].full *= this->registers[src].full;
    }
    
    void cpu::imul(string target, string src, int32_t val) {
        if (val * this->registers[src].getFull() > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            registers[target].full = INT32_MAX;
            registers["edx"].full = (registers[src].getFull() * val) - INT32_MAX;
            return;
        }
        this->registers[target].full = abs(this->registers[target].getFull()) * abs(val);
    }
    void cpu::imul(string src) {
        this->registers[src].full *= this->registers["eax"].full;
    }
    void cpu::sub(int& first, int& second) {
        if (first - second > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            first = (first + INT32_MAX) - second;
            return;
        }
    }
    void cpu::inc(int& target) {
        if (target + 1 > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            target = (target - INT32_MAX) + 1;
			return;
        }
        target++;
    }
    void cpu::dec(int& target) {
        if (target - 1 > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            target = (target + INT32_MAX) - 1;
            return;
        }
    }
    void cpu::neg(int& target) {
        if (target == 0)
        {
            this->carry = 0;
            this->overflow = 0;
            this->sign = 0;
            this->parity = 0;
            this->zero = 0;
        }
        this->carry = 1;
        this->overflow = 1;
        this->sign = 1;
        this->parity = 1;
        this->zero = 1;
        target *= -1;
    }


    bool cpu::push(string target) {
        try
        {
            this->pit.data.push_back(this->registers[target].full);
            return true;
        }
        catch (const std::exception&)
        {
            return false;
        }
		
    }
    bool cpu::push(int target) {
        try
        {
            this->pit.data.push_back(target);
        }
        catch (const std::exception&)
        {
            return false;
        }
        

    }
    bool cpu::pop(string target) {
        if (!this->pit.data.empty())
        {
            this->registers[target].full = this->pit.data.back();
            return true;
        }
        return false;
    }

    bool cpu::call(int& index, string target, map<string,int> segments) {
        if (segments[target] != 0)
        {
			//this->pit.data.push_back(index);
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::ret(int& index) {
        if (!this->pit.data.empty())
        {
			index = stoi(this->pit.getLast()); return true;
        }
        return false;
    }

    bool cpu::jmp(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0)
        {
            index = segments[target]; return true;
        }
        return false;
    }
    bool cpu::jno(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0 && !this->overflow)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jo(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0 && this->overflow)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jnp(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0 && !this->parity)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jp(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0 && this->parity)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jns(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0 && !this->sign)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::js(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0 && this->sign)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jnc(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0 && !this->carry)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jc(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0 && this->carry)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jnz(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0 && !this->zero)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jz(int& index, string target, map<string, int> segments)const {
        if (segments[target] != 0 && this->zero)
        {
            index = segments[target];
            return true;
        }
        return false;
    }

    Register& cpu::getRegister(string name) {
        return this->registers[name];
    }




    //map<int, Ram> memory;
    //map<string, Ram> variables;

    bool cpu::memoryExists(int address) {
		return this->memory.find(address) != this->memory.end();
    }
    bool cpu::variableExists(string name) {
	    return this->variables.find(name) != this->variables.end();
    }
    void cpu::defineVariable(string name, int32_t value) {
		this->variables.insert(pair<string, Ram>(name, Ram(value)));
    
    }
    void cpu::defineMemory(int address, int32_t value) {
		this->memory.insert(pair<int, Ram>(address, value));
    }
    void cpu::setflags(bool carry, bool sign, bool overflow, bool zero, bool parity) {
		this->carry = carry;
		this->sign = sign;
		this->overflow = overflow;
		this->zero = zero;
		this->parity = parity;
    }
   


    void cpu::imul(string targetReg, Ram& srcMem, int32_t val) {
        if (val * srcMem > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            registers[targetReg].full = INT32_MAX;
            registers["edx"].full = (registers[targetReg].getFull() * srcMem) - INT32_MAX;
            return;
        }
        this->registers[targetReg].full = abs(srcMem) * abs(val);
    }
    void cpu::imul(string targetReg, Ram& srcMem) {
        if (registers[targetReg].getFull() * srcMem > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            registers[targetReg].full = INT32_MAX;
            registers["edx"].full = (registers[targetReg].getFull() * srcMem) - INT32_MAX;
            return;
        }
        this->registers[targetReg].full = abs(srcMem) * abs(this->registers[targetReg].full);
    }
    void cpu::imul(Ram srcMem) {
        if (registerExists("eax"))
        {
            if (registers["eax"].getFull() * srcMem > INT32_MAX)
            {
                this->overflow = true;
                this->carry = true;
                registers["eax"].full = INT32_MAX;
                registers["edx"].full = (registers["eax"].getFull() * srcMem) - INT32_MAX;
                return;
            }
            this->registers["eax"].full = abs(srcMem) * abs(this->registers["eax"].full);
        }
    }
    bool cpu::pop(Ram& src) {
		src.setNumerical(this->pit.data.back());
		this->pit.data.pop_back();
        return true;
    }
    void cpu::dec(Ram& target) {
		target.setNumerical(target.getNumerical() - 1);
		setflags(this->carry, target < 0, this->overflow, target == 0, target % 2 == 0);
        
    }
    void cpu::neg(Ram& target) {
        if (target == 0)
        {
            this->carry = 0;
            return;
        }
		this->parity * -1;
		target.setNumerical(target.getNumerical() * -1);
    }
    void cpu::idiv(Ram& target) {
        if (this->registers["edx"].full != 0)
        {
            return;
        }
        this->registers["edx"].full = (this->registers["eax"].full % target.getNumerical());
        this->registers["eax"].full = (this->registers["eax"].full / target.getNumerical());
        setflags(this->carry, this->registers["edx"].full >= 0 && target >= 0, this->overflow, this->registers["edx"].full == 0, abs(this->registers["edx"].full) % 2 == 0);
    }
    void cpu::div(Ram& target) {
        if (this->registers["edx"].full != 0)
        {
            return;
        }
        this->registers["edx"].full = abs(this->registers["eax"].full) % abs(target.getNumerical());
        this->registers["eax"].full = abs(this->registers["eax"].full) / abs(target.getNumerical());
        setflags(this->carry, this->registers["edx"].full >= 0 && target >= 0, this->overflow, this->registers["edx"].full == 0, abs(this->registers["edx"].full) % 2 == 0);
    }
    void cpu::mul(Ram& srcMem) {
		this->registers["eax"].full = abs(this->registers["eax"].full) * abs(srcMem.getNumerical());
        setflags(this->registers["eax"].getFull() == 0, this->sign, this->registers["eax"].getFull() == 0, this->zero, this->parity);
    }
    void cpu::push(Ram& src) {
		this->getStack().push_back(src.getNumerical());
        src.setNumerical(0);
    }
    void cpu::cmp(string destReg, Ram& srcMem) {
		int tempTarget = this->registers[destReg].full;
		int tempSource = srcMem.getNumerical();
        setflags((tempTarget - tempSource) <= INT32_MIN, (tempTarget - tempSource) < 0, (tempTarget - tempSource) <= INT32_MIN, (tempTarget - tempSource) == 0, abs(tempTarget - tempSource) % 2 == 0);
    }
    void cpu::cmp(Ram& destMem, string srcReg) {
        int tempTarget = destMem.getNumerical();
        int tempSource = this->registers[srcReg].getFull();
        setflags((tempTarget - tempSource) <= INT32_MIN, (tempTarget - tempSource) < 0, (tempTarget - tempSource) <= INT32_MIN, (tempTarget - tempSource) == 0, abs(tempTarget - tempSource) % 2 == 0);
    }
    void cpu::cmp(Ram& destMem, int32_t val) {
        int tempTarget = destMem.getNumerical();
        int tempSource = val;
        setflags((tempTarget - tempSource) <= INT32_MIN, (tempTarget - tempSource) < 0, (tempTarget - tempSource) <= INT32_MIN, (tempTarget - tempSource) == 0, abs(tempTarget - tempSource) % 2 == 0);
    }
    void cpu::sub(string destReg, Ram srcMem) {
		this->registers[destReg].full -= srcMem.getNumerical();
        setflags(this->registers[destReg].getFull() <= INT32_MIN, this->registers[destReg].getFull() < 0, this->registers[destReg].getFull() <= INT32_MIN, this->registers[destReg].getFull() == 0, abs(this->registers[destReg].getFull()) % 2 == 0);
    }
    void cpu::sub(Ram& destMem, string srcReg) {
            destMem.setNumerical(destMem.getNumerical() - this->registers[srcReg].getFull());
            setflags(destMem <= INT32_MIN, destMem < 0, destMem <= INT32_MIN, destMem == 0, abs(destMem) % 2 == 0);
 
    }
    void cpu::sub(Ram& destMem, int32_t val) {
        destMem.setNumerical(destMem.getNumerical() - val);
        setflags(destMem <= INT32_MIN, destMem < 0, destMem <= INT32_MIN, destMem == 0, abs(destMem) % 2 == 0);
    }
    void cpu::add(string destReg, Ram& srcMem) {
        this->registers[destReg].full += srcMem.getNumerical();
        setflags(this->registers[destReg].getFull() <= INT32_MIN, this->registers[destReg].getFull() < 0, this->registers[destReg].getFull() <= INT32_MIN, this->registers[destReg].getFull() == 0, abs(this->registers[destReg].getFull()) % 2 == 0);

    }
    void cpu::add(Ram& destMem, string srcReg) {
        destMem.setNumerical(destMem.getNumerical() + this->registers[srcReg].getFull());
        setflags(destMem <= INT32_MIN, destMem < 0, destMem <= INT32_MIN, destMem == 0, abs(destMem) % 2 == 0);
    }
    void cpu::add(Ram& destMem, int32_t val) {
        destMem.setNumerical(destMem.getNumerical() + val);
        setflags(destMem <= INT32_MIN, destMem < 0, destMem <= INT32_MIN, destMem == 0, abs(destMem) % 2 == 0);
    }



    void cpu::mov(string destReg, Ram& srcMem){
		this->registers[destReg].full = srcMem.getNumerical();
    }
    void cpu::mov(Ram& destMem, string srcReg){
		destMem.setNumerical(this->registers[srcReg].getFull());
    }
    void cpu::mov(Ram& destMem, int32_t val){
		destMem.setNumerical(val);
    }

    void cpu::inc(Ram& target) {
		target.setNumerical(target.getNumerical() + 1);
        setflags(this->carry, target < 0, target > INT32_MAX, target == 0, abs(target) % 2 == 0);
    }


    Ram& cpu::getRam(string name) {
        
            return this->variables[name];

    }

    int cpu::getVariableValue(string name) {
        return this->variables[name].getNumerical();
    }
    Ram& cpu::getRam(int address) {
        return this->memory[address];
	}
