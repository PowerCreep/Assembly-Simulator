#pragma once
#include "regex"
#include "string.h"
#include <cpu.h>
#include "LineProcessor.h"
//using namespace LineProcessor;



using namespace std;

 
//hogy ez menjen kell neki a friend class cpu, ezt a cpu.hbe lehet beletenni
LineProcessor::LineProcessor() {
	//zero op
	this->commandPatterns.push_back(regex("^[\\s]*([a-zA-Z]+)[\\s]*$"));
	//single op
	this->commandPatterns.push_back(regex("^[\\s]*([a-zA-Z]+)[\\s]+(([a-zA-Z]+|[0-9]+)|(([a-zA-Z]+)\\[([a-zA-Z]+|[0-9]+)\\]\\[([0-9]+)\\*([a-zA-Z]+|[0-9]+)\\]))[\\s]*$"));
	//double op
	this->commandPatterns.push_back(regex("^[\\s]*([a-zA-Z]+)[\\s]+([a-zA-Z]+)[\\s]*[\\,][\\s]*([a-zA-Z]+|[0-9]+)[\\s]*$"));
	// dotName_segment
	this->commandPatterns.push_back(regex("^[\\s]*([.])([a-zA-Z]+)[\\s]*$"));
	//
	this->commandPatterns.push_back(regex("[\\s]*([a-zA-Z]+)([:])[\\s]*$"));
	//
	this->commandPatterns.push_back(regex(""));
	this->commandPatterns.push_back(regex(""));
	this->commandPatterns.push_back(regex(""));
	this->commandPatterns.push_back(regex(""));
}




void LineProcessor::processAllLines(vector<string> lines, cpu& cpu) {
	for (size_t i = 0; i < lines.size(); i++)
	{
		processSingleLine("", cpu);
	}
}

void LineProcessor::processSingleLine(string line, cpu& cpu1) {
	vector<string> command = lineToVector(line);
	//meghivja a fuggvenyeket amik parancsokat keresnek es hivnak.
	//a fuggvenyek szetszedik a ~300-500 sor if/else-et.
	//UI: 870 - 316 = 554 sor volt az if/else
	if (callArithmeticCommands(command, cpu1) || callProgramCommands(command, cpu1) || callUtilCommands(command, cpu1)) {
		return;
	}
	addLog("Nem letezik ilyen parancs: " + command[0]);
}


/*
LOWERCASE-re konvertalja a kapott sort, regex_matchel megkeresi a paracsot majd vektorban visszaadja.
A [0] mindig a parancs neve.
*/
vector<string> LineProcessor::lineToVector(string line) {
	line = toLowerCase(line);
	for (size_t i = 0; i < this->commandPatterns.size(); i++)
	{
		smatch result = smatch();
		regex_match(line, result, this->commandPatterns[i]);
		if (result.empty())
		{
			continue;
			addLog("Nem talahato ilyen parancs (Biztos helyes a szintaxis?): " + line);
		}

		vector<string> ret = vector<string>();
		//minden masik parancs eseten a ret(0) a parancs neve,
		//ennel a kettonel az egyszeruseg kedveert csak skip lesz
		if (result.str(1) == ".")
		{
			ret.push_back("skip");
			ret.push_back("segment");
			return ret;
		}
		if (result.str(2) == ":")
		{
			ret.push_back("skip");
			ret.push_back("label");
			return ret;
		}
		for (size_t i = 1; i < result.size(); i++)
		{
			ret.push_back(result.str(i));
		}
		return ret;
	}
}
void LineProcessor::clearLog() {
	this->logs = vector<string>();
}
void LineProcessor::addLog(string log) {
	this->logs.push_back(log);
}	
vector<string> LineProcessor::getLogs() {
	return this->logs;
}

string LineProcessor::toLowerCase(string str) {
	string temp = str;
	transform(temp.begin(), temp.end(), temp.begin(),
		[](unsigned char c) { return tolower(c); });
	return temp;
}


/*
	parancsok ertelmezese kesz
	checkParams fuggvenyt ha van ido implementalni kell (fuzetben a reszlet)
	szovegek potlasa
	f cloutier alapjan esetleg cpu-ba es ide boviteni a parancsokat, ahol
	lemaradt a mas parameteres valtozat
*/
bool LineProcessor::callArithmeticCommands(vector<string> command, cpu& cpu2){
	//add 2 operatoros kesz
	//szovegre szukseg van
	//3p add kell cpuba
	if (command[0] == "add"){
		if (command.size() == 3)
		{
			if (canStoI(command[2]))
			{
				cpu2.add(command[1], stoi(command[2]));
				return true;
			}
			
				cpu2.add(command[1], command[2]);
				return true;
			
		}
		return false;
	}
	//sub kesz
	//szoveg kell
	//cpuba 3p sub kell
	if (command[0] == "sub") {
		if (command.size() == 3)
		{
			if (canStoI(command[2]))
			{
				cpu2.sub(command[1], stoi(command[2]));
				return true;
			}
			cpu2.sub(command[1], command[2]);
			return true;
		}
		return false;
	}

	//mul kesz, szoveg kell
	if (command[0] == "mul") {
		
		if (command.size() == 3)
		{
			if (canStoI(command[2]))
			{
				cpu2.mul(command[1], stoi(command[2]));
				return true;
			}
			cpu2.mul(command[1], command[2]);
			return true;
		}
		if (command.size() == 2)
		{
			cpu2.mul(command[1]);
			return true;
		}
		return false;
	}

	//imul kesz, szoveget potolni kell
	if (command[0] == "imul") {
		if (command.size() == 4)
		{
			cpu2.imul(command[1], command[2], stoi(command[3]));
			return true;
		}
		if (command.size() == 3)
		{
			if (canStoI(command[2]))
			{
				cpu2.mul(command[1], stoi(command[2]));
				return true;
			}
			cpu2.mul(command[1], command[2]);
			return true;
		}
		if (command.size() == 2)
		{
			cpu2.mul(command[1]);
			return true;
		}
		return false;
	
	}

	//divbe szoveg
	if (command[0] == "div") {
		cpu2.div(command[1]);
		return true;
	}

	//idiv kesz, szoveg kell
	if (command[0] == "idiv") {
		cpu2.idiv(command[1]);
		return true;
	}
	if (command[0] == "inc") {
		cpu2.inc(command[1]);
		return true;
	}

	//decbe is szoveg
	if (command[0] == "dec") {
		cpu2.dec(command[1]);
		return true;
	}
	//neg kesz + szoveg kell
	if (command[0] == "neg") {
		cpu2.neg(command[1]);
		return true;
	}
	return false;
}


//rethez canstoi kell elotte mindenkeppen
bool LineProcessor::callProgramCommands(vector<string> command, cpu& cpu2) {
	if (command[0] == "call") {
		if (cpu2.call(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}

	}

	//stacket at kell irni ehhez, placeholderkent itt a kidolgozas
	if (command[0] == "ret") {
		if (cpu2.ret(this->currentLine))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "jmp") {
		if (cpu2.jmp(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "jno") {
		if (cpu2.jno(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "jo") {
		if (cpu2.jo(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "jnp") {
		if (cpu2.jnp(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "jp") {
		if (cpu2.jp(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "jns") {
		if (cpu2.jns(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "js") {
		if (cpu2.js(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "jnc") {
		if (cpu2.jnc(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "jc") {
	
		if (cpu2.jc(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "jnz") {
		if (cpu2.jnz(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	if (command[0] == "jz") {
		if (cpu2.jz(this->currentLine, command[1], this->segments))
		{
			//szoveg
			return true;
		}
	}
	return false;
}


//cpu-ban kell majd meg push es pop verziokat irni
bool LineProcessor::callUtilCommands(vector<string> command, cpu& cpu2) {
	//flagek: nincs
	if (command[0] == "push") {
		cpu2.push(command[1]);
	}
	//flagek: nincs
	if (command[0] == "pop") {
		cpu2.pop(command[1]);
	}
	//flagek: mindegyik
	if (command[0] == "cmp") {
		if (canStoI(command[2]))
		{
			cpu2.cmp(command[1], stoi(command[2]));
			return true;
		}else
		{
			cpu2.cmp(command[1], command[2]);
			return true;
		}
		return false;
	}
	//flagek: nincs
	if (command[0] == "mov") {
		if (canStoI(command[2]))
		{
			cpu2.mov(command[1], stoi(command[2]));
			return true;
		}else
		{
			cpu2.mov(command[1], command[2]);
			return true;
		}
		return false;
	}
	return false;
}



//TBD, ez csak egy otlet
//konvertalnanak inttet bites formara es vissza
pair<int, string> LineProcessor::ItoBinary(int num) {}
int LineProcessor::BinaryToI(string binary) {}
int LineProcessor::BinaryToI(int binary) {}

bool LineProcessor::canStoI(string str) {
	try
	{
		stoi(str);
		return true;
	}
	catch (const std::exception&)
	{
		return false;
	}
}


LineProcessor::~LineProcessor() {
	this->commandPatterns.clear();
	this->memoryPatterns.clear();
	this->logs.clear();
	this->data.clear();
	this->segments.clear();
}