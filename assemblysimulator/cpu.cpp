#include <cpu.h>
#include <map>
#include <string>
#include <unordered_map>
#include<regex>
#include <memory.h>
#include <iostream>

using namespace std;



    cpu::cpu() {
        memory eax = memory();
        memory ebx = memory();
        memory ecx = memory();
        memory edx = memory();
        memory esp = memory();
        memory ebp = memory();
        memory esi = memory();
        memory edi = memory();
        this->carry = false;
        this->sign = false;
        this->overflow = false;
        this->zero = false;
        this->registers.insert(pair<string,memory>("eax",eax));
        this->registers.insert(pair<string,memory>("ebx",ebx));
        this->registers.insert(pair<string,memory>("ecx",ecx));
        this->registers.insert(pair<string,memory>("edx",edx));
        this->registers.insert(pair<string,memory>("esp", esp));
        this->registers.insert(pair<string,memory>("ebp", ebp));
        this->registers.insert(pair<string,memory>("esi", esi));
        this->registers.insert(pair<string,memory>("edi", edi));
        this->pit = stack();
    }

    vector<int32_t> cpu::getStack() {
        return this->pit.data;
    }
    void cpu::mov(string dest,string source) {
        this->registers[dest] = this->registers[source];
    }
    void cpu::mov(string dest, int32_t val) {
        this->registers[dest] = val;
    }
    
    void cpu::add(string target,   int32_t val) {
        this->registers[target].full += val;
    }
    void cpu::add( string target,   string other) {
        this->registers[target].full += this->registers[other].full;
    }
    void cpu::sub( string target,   int32_t val){
        this->registers[target].full -= val;
    }
    void cpu::sub( string target,  string other) {
        this->registers[target].full -= this->registers[other].full;
    }
    bool cpu::registerExists(string name) {
        if (registers.find(name) != registers.end())
        {
            return true;
        }
        return false;
    }
    void cpu::addRegister(string name) {
        memory newReg = memory();
        this->registers.insert(pair<string, memory>(name, newReg));
	}





    void cpu::mul(string target, int32_t val) {
        this->registers[target].full = abs(this->registers[target].full)* abs(val);
    }
    void cpu::mul(string target, string src) {
        
        this->registers[target].full = abs(this->registers[target].full) *abs(this->registers[src].full);
    }
    void cpu::mul(string src) {
        
        this->registers["eax"].full = abs(this->registers[src].full) * abs(this->registers["eax"].full);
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


    //implementalasra var compilerben
    void cpu::neg(string target) {
        this->registers[target].full *= -1;
    }
    void cpu::dec(string target) {
        this->registers[target].full -= 1;
    }
    void cpu::inc(string target) {
        this->registers[target].full += 1;
    }

    //implementalasra var compilerben
    //na ezt nem lesz valami jó implementálni
    void cpu::imul(string target, string src) {
        this->registers[target].full *= this->registers[src].full;
    }
    void cpu::imul(string target, int32_t val) {
        this->registers[target].full *= val;
    }
    void cpu::imul(string target, string src, int32_t val) {
        this->registers[target].full *= (this->registers[src].full * val);
    }
    void cpu::imul(string src) {
        this->registers["eax"].full *= this->registers[src].full;
    }


