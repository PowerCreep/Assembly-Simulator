#pragma once
#include"regex"
#include "string"
#include <cpu.h>

using namespace std;
class Compiler
{

protected:
	//eltaroja a regex_Search vegeredmenyet
	smatch result;
	vector<regex> commandPatterns;
	//a felhasznalonak szant logokat tarolja, pl a vegrehajtott parancsok eredmenyeit, hibauzeneteket
	vector<string> logs;
	// eltarolja a program altal talalt szegmenseket es helyeit, pl ".data" : 0, "main:" : 5
	map<string, int> segments;
	//ezek a kapott kod sorokba rendezett valtozatai
	vector<string> lines;

public:
	Compiler();
	~Compiler();
	void compile(string kod, cpu& cpu);
	vector<string> getLog();
	void addLog(string log);
	void clearLog();
	void findSegments();
	void singleLineCompile(string sor, cpu& cpu);
	int numOfParams(string sor);
	void formLinesVector(string code);

};

Compiler::Compiler()
{
	this->result = smatch();
	this->logs = vector<string>();
	this->lines = vector<string>();
	this->segments = map<string, int>();
	//megtal egy 2 parameteres utasítást, pl "mov eax, 5" vagy "mov eax, ebx"
	//regi:^([\\s]*[a-zA-Z]+)[\\s]+([a-zA-Z]+)[\\,\\s]+([a-zA-Z]+|[0-9]+)$
	//uj:  ^([\\s]*[a-zA-Z]+)[\\s]+([a-zA-Z]+)[\\s]*[\\,][\\s]*([a-zA-Z]+|[0-9]+)[\\s]*
	regex doubleOp = regex("^([\\s]*[a-zA-Z]+)[\\s]+([a-zA-Z]+)[\\s]*[\\,][\\s]*([a-zA-Z]+|[0-9]+)[\\s]*$");
	// megtal egy parameter nelkuli utasítást, pl "ret"
	regex zeroOp = regex("^[\\s]*([a-zA-Z]+)[\\s]*$");
	//megtalal egy  1 parameteres utasítást, pl "inc eax"
	regex singleOp = regex("^[\\s]*([a-zA-Z]+)[\\s]+([a-zA-Z]+|[0-9]+)[\\s]*$");
	//megtalal egy .nev formatumu szegmenst, pl ".data"
	regex dotName_segment = regex("^[\\s]*([.][a-zA-Z]+)[\\s]*$");
	//megtalal egy nev: formatumu szegmenst, pl "main:"
	regex nameColon_segment = regex("[\\s]*([a-zA-Z]+)[:][\\s]*$");
	this->commandPatterns = vector<regex>{ zeroOp, singleOp, doubleOp,  dotName_segment, nameColon_segment };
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



void Compiler::compile(string kod, cpu& cpu) {
	formLinesVector(kod);
	addLog("Kod Beolvasva:");
	for (size_t i = 0; i < this->lines.size(); i++)
	{	
		singleLineCompile(this->lines[i], cpu);
		continue;
	}
	

}

void Compiler::findSegments() {
	for (size_t i = 0; i < this->lines.size(); i++)
	{
		result = smatch();
		regex_search(this->lines[i], result, this->commandPatterns[3]);
		if (!result.empty()) {
			this->segments[result.str(1)] = i;
			continue;
		}
		regex_search(this->lines[i], result, this->commandPatterns[4]);
		if (!result.empty())
		{
			this->segments[result.str(1)] = i;
			continue;
		}
	}
}
void Compiler::formLinesVector(string code) {
	string temp = "";
	this->logs = vector<string>();
	vector<string> sorok;
	string sor;
	temp = code;
	this->lines.clear();
	size_t pos = 0;

	while ((pos = temp.find("\n")) != string::npos) {
		sor = temp.substr(0, pos);
		this->lines.push_back(sor);
		temp.erase(0, pos + 1);
	}

	//utolso sor
	this->lines.push_back(temp);
}	
void Compiler::singleLineCompile(string sor, cpu& cpu) {
	for (size_t i = 0; i < this->commandPatterns.size(); i++)
	{
		this->result = smatch();
		regex_match(sor,this->result, this->commandPatterns[i]);
		
		//parameter nelkuli utasitasok, pl "ret", "pop"
		if (result.size() == 1) {
			if (result.str() == "pop")
			{
				cpu.pit.pop(); 
				continue;
			}
		}
		//mov, add,mul mukodik
		if (result.str(1) == "mov") {
			if (cpu.registerExists(result.str(3)) && cpu.registerExists(result.str(2))) {
				cpu.mov(result.str(2), result.str(3));
				addLog(result.str(2) + " regiszter helyere lett mozgatva a " + result.str(3) + " erteke");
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
			if (cpu.registerExists(result.str(3)) && cpu.registerExists(result.str(2))) {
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
						cpu.add(result.str(2),num);
						this->logs.push_back("add eredmenye a kovetkezo regiszterre kerult: " + result.str(2) +", eredmenye: " + to_string(int(cpu.registers[result.str(2)].getFull())));
						continue;
					}


				}
				catch (const std::exception&) {
					this->logs.push_back("Ervenytelen regiszter cimet adtal meg (elso parameter)! : " + result.str(2));
					continue;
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
				int before = int(cpu.registers[result.str(2)].getFull());
				if (cpu.registerExists(result.str(2)) && cpu.registerExists(result.str(3))) {
					cpu.mul(result.str(2), result.str(3));
					string first = result.str(2);
					string second = result.str(3);
					int firstVal = int(cpu.registers[first].getFull());
					int secondVal = int(cpu.registers[second].getFull());
					addLog(("A(z) %s regiszter erteke (%d) megszorzodott a(z) %s regiszter ertekevel (%d), az eredmenye az elso regiszterbe kerult: %d", first, to_string(before), second, to_string(secondVal), to_string(firstVal)));
					//addLog("A(z) " + result.str(2) + " regiszter erteke (" + to_string(int(cpu.registers[result.str(2)].getFull()))  + ") megszorzodott a(z) " + result.str(3) + " regiszter ertekevel."); continue;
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
		
		//sub mukodik
		if (result.str(1) == "sub") {
			if (cpu.registerExists(result.str(3)) && cpu.registerExists(result.str(2))) {
				cpu.sub(result.str(2), result.str(3));
				addLog("Sub eredmenye a kovetkezo regiszterre kerult: " + result.str(2) + ", eredmenye: " + to_string(int(cpu.registers[result.str(2)].getFull())));
				continue;
			}
			else
			{
				try
				{
					if (cpu.registerExists(result.str(2))) {
						// a stoi dob exceptiont, ha nem szamot kap stringkent
						int num = stoi(result.str(3));
						cpu.sub(result.str(2), num);
						addLog("Sub eredmenye a kovetkezo regiszterre kerult: " + result.str(2) + ", eredmenye: " + to_string(int(cpu.registers[result.str(2)].getFull())));
						continue;
					}


				}
				catch (const std::exception&) {
					this->logs.push_back("Ervenytelen regiszter cimet adtal meg (elso parameter)! : " + result.str(2));
					continue;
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





		//tesztelt, mukodik
		if (result.str(1) == "inc") {
			if (cpu.registerExists(result.str(2)))
			{
				cpu.inc(result.str(2));
				addLog(result.str(2) + " erteke 1-el novekedett.");
				continue;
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
				continue;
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
				continue;
			}
			else {
				addLog("Nem letezik ilyen regiszter: " + result.str(2)); continue;
			}
		}
		if (result.str(1) == "push") {
			try {
				addLog("Push meghivva");
				if (cpu.registerExists(result.str(2)))
				{
					cpu.pit.push(cpu.registers[result.str(2)]);
					addLog(result.str(2));
					continue;
				}
				else
				{
					cpu.pit.push(stoi(result.str(2)));
					continue;
				}
			}
			catch (const std::exception&) {
				addLog("A push parancs csak egy regiszter erteket vagy szamot tud a verembe rakni! Kapott szam/regiszter: " + result.str(2)); continue;
			};
		}
		if (result.str(1) == "pop") {
			try {
				if (cpu.registerExists(result.str(2)))
				{
					cpu.pit.pop(cpu.registers[result.str(2)]);
					continue;
				}
				else
				{
					cpu.pit.pop();
					continue;
				}
			}
			catch (const std::exception&) {
				addLog("A pop parancs csak regiszterbe tud erteket rakni! Kapott regiszter: " + result.str(2)); continue;
			};
		}

		else if (result.str(0) == "")
		{
			continue;
		}
		else
		{
			addLog("Ez a parancs jelenleg nem elerheto/nem letezik: " + result.str(1));
		}
	}
}
int Compiler::numOfParams(string line) {
	for (size_t i = 0; i < this->commandPatterns.size(); i++)
	{
		result = smatch();
		regex_match(line, result, this->commandPatterns[i]);
		if (!result.empty()) {
			return i;
		}
	}
	return -1;
}
