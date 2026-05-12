#pragma once
#include"regex"
#include "string"

using namespace std;
class Compiler
{

protected:
	regex match = regex("^([\\s]*[a-zA-Z]+)[\\s]+([a-zA-Z]+)[\\,\\s]+([a-zA-Z]+|[0-9]+)$");
	regex single_op_match = regex("^([\\s]*[a-zA-Z]+)[\\s]*([a-zA-Z]+|[0-9]+)$");
	smatch result;
	vector<string> logs;

public:
	Compiler();
	~Compiler();
	void compile(string kod, cpu& cpu);
	vector<string> getLog();
	void addLog(string log);
	void clearLog();
};

Compiler::Compiler()
{
}
vector<string> Compiler::getLog(){
	return this->logs;
}
void Compiler::clearLog() {
	this->logs = vector<string>();
}
Compiler::~Compiler() = default;
void Compiler::addLog(string log) {
	this->logs.push_back(log);
}


// a sorok vectorba szervezese
// vegre lehet hajtani a soronkenti ugralast,
// ill. konnyebb a valtozokat, fuggvenyeket futtatni
// a regex mukodik, ki tud olvasni szamokat ill valtozo neveket
// (persze a valtozo nevek csak betuket tartalmaznak)

// akkor nem fut le a az utolso sor
// 
//ezt a fuggvenyt kell boviteni ha uj kulcsszavakat akarunk hozzaadni
//VVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVVV
void Compiler::compile(string kod, cpu& cpu) {
	string temp = "";
	this->logs = vector<string>();
	vector<string> sorok;
	string sor;
	temp = kod;
	sorok.clear();
	size_t pos = 0;

	// a sorok vectorba szervezese
	// vegre lehet hajtani a soronkenti ugralast,
	// ill. konnyebb a valtozokat, fuggvenyeket futtatni
	// a regex mukodik, ki tud olvasni szamokat ill valtozo neveket
	// (persze a valtozo nevek csak betuket tartalmaznak)
	while ((pos = temp.find("\n")) != std::string::npos) {
		sor = temp.substr(0, pos);
		sorok.push_back(sor);
		temp.erase(0, pos + 1);
	}

	//utolso sor
	sorok.push_back(temp);

	addLog("Kod Beolvasva:");


	for (size_t i = 0; i < sorok.size(); i++)
	{
		regex_search(sorok[i], result, match);
		
		if (result.size() == 0)
		{
			regex_search(sorok[i], result, single_op_match);
		}
		if (result.str(1) == "mov") {
			if (cpu.registerExists(result.str(3)) && cpu.registerExists(result.str(2))) {
				cpu.mov(result.str(2), result.str(3));
				addLog(result.str(2) + " regiszter helyere lett mozgatva a " + result.str(3)  + " erteke");
				continue;
			}
			try
			{
				if (cpu.registerExists(result.str(2))) {
					// a stoi dob exceptiont, ha nem szamot kap stringkent
					int num = stoi(result.str(3));
					cpu.mov(result.str(2), num);
					this->logs.push_back("mov eredmenye a " + result.str(2) + " regiszteren: " + to_string(num));
					continue;
				}
			}
			catch (const std::exception&) {
				addLog("Ervenytelen erteket kapott a regiszter! (Biztos szamot adtal meg?): " + result.str(3)); continue;
			};
		}
		 if (result.str(1) == "add") {
			if (cpu.registerExists(result.str(3)) && cpu.registerExists(result.str(2))){
				cpu.add(result.str(2), result.str(3));
				this->logs.push_back("add eredmenye a kovetkezo regiszterre kerult: " + result.str(2));
				continue;
			}
			else
			{
				try
				{
					if (cpu.registerExists(result.str(2))) {
						// a stoi dob exceptiont, ha nem szamot kap stringkent
						int num = stoi(result.str(3));
						cpu.add(result.str(2), result.str(3));
						this->logs.push_back("add eredmenye a kovetkezo regiszterre kerult: " + result.str(2));
					}
					
					
				}
				catch (const std::exception&) {
					this->logs.push_back("Ervenytelen erteket kapott a regiszter! (Biztos szamot/regiszter nevet adtal meg?): " + result.str(3));
				};
			}
		}
		 if (result.str(1) == "mul") {
			if (result.size() == 3)
			{
				cpu.mul(result.str(2));
				addLog("Az eax regiszter erteke megszorzodott a(z) " + result.str(2) + " regiszter ertekevel. A maradek az edx regiszteren van.");
				continue;
			}try
			{
				if (cpu.registerExists(result.str(2)) && cpu.registerExists(result.str(3))){
					cpu.mul(result.str(2), result.str(3));
					addLog("A(z) " + result.str(2) + " regiszter erteke megszorzodott a(z) " + result.str(3) + " regiszter ertekevel."); continue;
				}
				int num = stoi(result.str(3));
				cpu.mul(result.str(2), num);
				addLog("A(z) " + result.str(2) + " regiszter erteke megszorzodott a(z) " + to_string(num) + " ertekkel."); continue;
			}
			catch (const std::exception&) {
				addLog("Ervenytelen erteket kapott a regiszter! (Biztos szamot adtal meg?): " + result.str(3)); continue;
			};
		}
		 if (result.str(1) == "imul") {
			if (result.size() == 3)
			{
				cpu.imul(result.str(2));
				addLog("Az eax regiszter erteke megszorzodott a(z) " + result.str(2) + " regiszter ertekevel.");
				continue;
			}try
			{
				if (cpu.registerExists(result.str(2)) && cpu.registerExists(result.str(3))) {
					cpu.imul(result.str(2), result.str(3));
					addLog("A(z) " + result.str(2) + " regiszter erteke megszorzodott a(z) " + result.str(3) + " regiszter ertekevel."); continue;
				}
				int num = stoi(result.str(3));
				cpu.imul(result.str(2), num);
				addLog("A(z) " + result.str(2) + " regiszter erteke megszorzodott a(z) " + to_string(num) + " ertekkel."); continue;
			}
			catch (const std::exception&) {
				addLog("Ervenytelen erteket kapott a regiszter! (Biztos szamot adtal meg?): " + result.str(3));
			};
		}
		 if (result.str(1) == "sub") {
			if (cpu.registerExists(result.str(3)) && cpu.registerExists(result.str(2))) {
				cpu.sub(result.str(2), result.str(3));
				addLog("Sub eredmenye a kovetkezo regiszterre kerult: " + result.str(2));
				continue;
			}
			else
			{
				try
				{
					if (cpu.registerExists(result.str(2))) {
						// a stoi dob exceptiont, ha nem szamot kap stringkent
						int num = stoi(result.str(3));
						cpu.sub(result.str(2), result.str(3));
						addLog("Sub eredmenye a kovetkezo regiszterre kerult: " + result.str(2));
					}


				}
				catch (const std::exception&) {
					this->logs.push_back("Ervenytelen erteket kapott a regiszter! (Biztos szamot/regiszter nevet adtal meg?): " + result.str(3));
				};
			}
		}
		 if (result.str(1) == "div") {
			if (cpu.registers["edx"].getFull() != 0)
			{
				addLog("Floating Point hiba! Az edx nem volt ures! Div nem lett vegrehajtva."); continue;
			}
			if (!cpu.registerExists(result.str(2)))
			{
				addLog("Nem letezik ilyen regiszter: " + result.str(2)); continue;
			}
			if (result.size() == 3)
			{
				cpu.div(result.str(2));
				addLog("Az eax regiszter erteke a(z) " + result.str(2) + " abszolut ertekevel lett osztva. Maradek az edx-be kerult.");
				continue;
			}
			
		}
		 if (result.str(1) == "idiv") {
			if (cpu.registers["edx"].getFull() != 0)
			{
				addLog("Floating Point hiba! Az edx nem volt ures! Div nem lett vegrehajtva."); continue;
			}
			if (!cpu.registerExists(result.str(2)))
			{
				addLog("Nem letezik ilyen regiszter: " + result.str(2)); continue;
			}
			if (result.size() == 3)
			{
				cpu.idiv(result.str(2));
				addLog("Az eax regiszter erteke a(z) " + result.str(2) + " valos(elojeles) ertekevel lett osztva. Maradek az edx-be kerult.");
				continue;
			}
			
			
		}
		
		 if (result.str(1) == "inc") {
			if (cpu.registerExists(result.str(2)))
			{
				cpu.inc(result.str(2));
				addLog(result.str(2) + " erteke 1-el novekedett.");
			}
			else
			{
				addLog("Nem letezik ilyen regiszter: " + result.str(2)); continue;
			}
		}
		 if (result.str(1) == "dec") {
			if (cpu.registerExists(result.str(2)))
			{
				cpu.dec(result.str(2));
				addLog(result.str(2) + " erteke 1-el csokkent.");
			}
			else
			{
				addLog("Nem letezik ilyen regiszter: " + result.str(2)); continue;
			}
		}
		 if (result.str(1) == "neg") {
			if (cpu.registerExists(result.str(2)))
			{
				cpu.neg(result.str(2));
				addLog("A(z) " + result.str(2) + " regiszter erteke elojelett valtott.");
			}
			else {
				addLog("Nem letezik ilyen regiszter: " + result.str(2)); continue;
			}
		}
		else if (result.str(0) == "")
		{
			 continue;
		}
		else
		 {
			 addLog("Ez a parancs jelenleg nem elerheto: " + result.str(1));
		 }
	}
}
