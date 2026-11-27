#include <cpu.h>
#include <map>
#include <string>
#include <unordered_map>
#include<regex>
#include <memory.h>
#include <iostream>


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
        if (registerExists(src) && registerExists(target)) {
            int first = this->registers[target].full;
            int second = this->registers[src].full;
            this->carry = first < second;
            this->sign = (first - second) < 0;
            this->overflow = (first > 0 && second < 0 && (first - second) < 0) || (first < 0 && second > 0 && (first - second) > 0);
            this->zero = (first - second) == 0;
        }
    }
    //cmp utasitas, csak osszeveti az ertekeket, nem valtoztatja oket, flageket allit
    void cpu::cmp(string target, int32_t src) {
        int first = this->registers[target].full;
        this->carry = first < src;
        this->sign = (first - src) < 0;
        this->overflow = (first > 0 && src < 0 && (first - src) < 0) || (first < 0 && src > 0 && (first - src) > 0);
        this->zero = (first - src) == 0;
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
	//mov nem okoz semilyen flaget, csak atmasolja a source erteket a dest regiszterre
    void cpu::mov(string dest,string source) {
        this->registers[dest] = this->registers[source];
    }
    //mov nem okoz semilyen flag-et, csak atmasolja a source erteket a dest regiszterre
    void cpu::mov(string dest, int32_t val) {
        this->registers[dest] = val;
    }
    //carry es overflow flageket tud okozni ha tul nagyok az ertekek
    void cpu::add(string target,   int32_t val) {
        
        if (registers[target].getFull() + val > INT32_MAX)
        {
			this->overflow = true;
			this->carry = true;
			registers[target].full = (registers[target].getFull() - INT32_MAX) + val;
        }
        this->registers[target].full += val;
    }
    //carry es overflow flageket tud okozni ha tul nagyok az ertekek
    void cpu::add( string target,   string other) {
        if (registers[target].getFull() + registers[other].getFull() > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            registers[target].full = ((registers[target].getFull() - (INT32_MAX)+registers[other].getFull()));
            return;
        }
        this->registers[target].full += this->registers[other].full;
    }
    //carry es overflow flageket tud okozni ha tul kicsik az ertekek
    void cpu::sub( string target,   int32_t val){
        if (registers[target].getFull() - val > INT32_MAX)
        {
            this->overflow = true;
			this->carry = true;
			registers[target].full = (registers[target].getFull() + INT32_MAX) - val;
            return;
        }
        this->registers[target].full -= val;
    }
    //carry es overflow flageket tud okozni ha tul kicsik az ertekek
    void cpu::sub( string target,  string other) {
        if (registers[target].getFull() - this->registers[other].getFull() > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            registers[target].full = (registers[target].getFull() + INT32_MAX) - this->registers[other].getFull();
            return;
        }
        this->registers[target].full -= this->registers[other].full;
    }
	//igazat ad vissza, ha letezik a megadott nevu regiszter
    //megszorozza az elso paramtereben kapott regisztert a masodik parameteres szamertekkel, carry es overflow flageket rak
    void cpu::mul(string target, int32_t val) {
        if (registers[target].getFull() * val > INT32_MAX)
        {
			this->overflow = true;
			this->carry = true;
            registers[target].full = INT32_MAX;
			registers["edx"].full = (registers[target].getFull() * val) - INT32_MAX;
            return;
        }
        this->registers[target].full = abs(this->registers[target].full)* abs(val);
    }
    //megszorozza az elso paramtereben kapott regisztert a masodik parameteres regiszterrel, carry es overflow flageket rak
    void cpu::mul(string target, string src) {
        if (registers[target].getFull() * registers[src].getFull() > INT32_MAX)
        {
            this->overflow = true;
            this->carry = true;
            registers[target].full = INT32_MAX;
            registers["edx"].full = (registers[target].getFull() * registers[src].getFull()) - INT32_MAX;
            return;
        }
        this->registers[target].full = abs(this->registers[target].full) *abs(this->registers[src].full);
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
    void cpu::imul(string target, int32_t val) {
        this->registers[target].full *= val;
    }
    void cpu::imul(string target, string src, int32_t val) {
        this->registers[target].full *= (this->registers[src].full * val);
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

    bool cpu::jmp(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0)
        {
            index = segments[target]; return true;
        }
        return false;
    }
    bool cpu::jno(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0 && !this->overflow)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jo(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0 && this->overflow)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jnp(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0 && !this->parity)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jp(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0 && this->parity)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jns(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0 && !this->sign)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::js(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0 && this->sign)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jnc(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0 && !this->carry)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jc(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0 && this->carry)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jnz(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0 && !this->zero)
        {
            index = segments[target];
            return true;
        }
        return false;
    }
    bool cpu::jz(int& index, string target, map<string, int> segments) {
        if (segments[target] != 0 && this->zero)
        {
            index = segments[target];
            return true;
        }
        return false;
    }

