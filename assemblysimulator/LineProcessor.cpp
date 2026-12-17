#pragma once
#include "regex"
#include "string.h"
#include <cpu.h>
#include "LineProcessor.h"
//using namespace LineProcessor;



using namespace std;

 
//hogy ez menjen kell neki a friend class cpu, ezt a cpu.hbe lehet beletenni
LineProcessor::LineProcessor() {
	this->currentLine = 0;
	
	this->logs = vector<string>();
	
	this->segments = map < string, int>();
	//zero op
	this->commandPatterns.push_back(regex("^[\\s]*([a-zA-Z]+)[\\s]*$"));
	//single op
	this->commandPatterns.push_back(regex("^[\\s]*([a-zA-Z]+)[\\s]*([a-zA-Z]+||[0-9]+||\\[[\\s\\S]*\\])[\\s]*$"));
	//double op
	this->commandPatterns.push_back(regex("^[\\s]*([a-zA-Z]+)[\\s]+([a-zA-Z]+||\\[[\\s\\S]+\\])[\\s]*[,][\\s]*([a-zA-Z]+||[0-9]+||\\[[\\s\\S]+\\])[\\s]*$"));
	//three op
	this->commandPatterns.push_back(regex("^[\\s]*([a-zA-Z]+)[\\s]+([a-zA-Z]+)[\\s]*[\\,][\\s]*([a-zA-Z]+||\\[[\\s\\S]+\\])[\\s]*[\\,][\\s]*([0-9]+)$"));
	// dotName
	this->commandPatterns.push_back(regex("^[\\s]*([\\.])([a-zA-Z]+)[\\s]*$"));
	// segment/label
	this->commandPatterns.push_back(regex("[\\s]*([a-zA-Z]+)([\\:])[\\s]*$"));



	//memory address structures/types
	
	//ezek a komplikaltabb memoriacimek regexei
	//this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*\(([a-zA-Z]+)[\\s]*\*[\\s]*([0-9]+)[\\s]*\)[\\s]*\][\\s]*$"));
	//this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*\(([a-zA-Z]+)[\\s]*\*[\\s]*([1|2|4|8])[\\s]*\)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$"));
	//this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*\([\\s]*([a-zA-Z]+)[\\s]*\*[\\s]*([1|2|4|8])[\\s]*\)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$"));
	

	
}



vector<string> LineProcessor::formLinesVector(string code) {
	vector<string> ret = vector<string>();
	string line;
	size_t pos = 0;
	while ((pos = code.find("\n")) != string::npos) {
		line = code.substr(0, pos);
		ret.push_back(line);
		code.erase(0, pos + 1);
	}
	if (!code.empty())
	{
		ret.push_back(code);
	}
	return ret;
}

void LineProcessor::processAllLines(string code, cpu& cpu) {
	vector<string> lines = formLinesVector(code);
	findSegments(lines);
	declareData(lines, cpu);
	if (segmentExists("main")){
		addLog("Nincs main szegmens a kodban, nem lehet elinditani a programot!");
		return;
	}
	if (segmentExists("main") && nextSegment("main") != "")
	{
		for (size_t i = this->segments["main"]; i < this->segments[nextSegment("main")]; i++)
		{
			processSingleLine(lines[i], cpu);
		}
	}
	else if (segmentExists("main"))
	{
		for (size_t i = this->segments["main"]; i < lines.size(); i++)
		{
			processSingleLine(lines[i], cpu);
		}
	}
}

void LineProcessor::processSingleLine(string line, cpu& cpu1) {
	vector<string> command = lineToCommand(line);
	//meghivja a fuggvenyeket amik parancsokat keresnek es hivnak.
	//a fuggvenyek szetszedik a ~300-500 sor if/else-et.
	//UI: 870 - 316 = 554 sor volt az if/else
	if (command[0] == "label" || command[0] == "segment")
	{
		return;
	}
	if (callArithmeticCommands(command, cpu1) || callProgramCommands(command, cpu1) || callUtilCommands(command, cpu1)) {
		return;
	}
	addLog("Nem letezik ilyen parancs: " + command[0]);
}

int LineProcessor::getCurrentLine() {
	return this->currentLine;
}
int LineProcessor::getMainSegmentLine() {
	if (segmentExists("main"))
	{
		return this->segments["main"];
	}
	return -1;
}
/*
LOWERCASE-re konvertalja a kapott sort, regex_matchel megkeresi a paracsot majd vektorban visszaadja.
A [0] mindig a parancs neve.
*/
vector<string> LineProcessor::lineToCommand(string line) {
	line = toLowerCase(line);
	smatch result = smatch();
	vector<string> ret = vector<string>();
	for (size_t i = 0; i < this->commandPatterns.size(); i++)
	{
		
		regex_match(line, result, this->commandPatterns[i]);
		if (result.empty())
		{
			continue;
		}

		ret = vector<string>();
		//minden masik parancs eseten a ret(0) a parancs neve,
		//ennel a kettonel az egyszeruseg kedveert csak skip lesz, de benne lesz a teljes parancs utana
		if (result.str(1) == ".")
		{
			ret.push_back("segment");
			ret.push_back(result.str(2));
			return ret;
		}
		if (result.str(2) == ":")
		{
			ret.push_back("label");
			ret.push_back(result.str(1));
			return ret;
		}
		for (size_t i = 1; i < result.size(); i++)
		{
			ret.push_back(result.str(i));
		}
	}
	if (result.empty())
	{
		addLog("Nem felismerheto ilyen parancs (Biztos helyes a szintaxis?): " + line);
	}
	return ret;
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
	transform(temp.begin(), temp.end(), temp.begin(), [](unsigned char c) { return tolower(c); });
	return temp;
}
bool LineProcessor::segmentExists(string name) {
	if (this->segments.find(name) != this->segments.end())
	{
		return true;
	}
	return false;
}



/*
	parancsok ertelmezese kesz
	checkParams fuggvenyt ha van ido implementalni kell (fuzetben a reszlet)
	szovegek potlasa
	f cloutier alapjan esetleg cpu-ba es ide boviteni a parancsokat, ahol
	lemaradt a mas parameteres valtozat
*/
bool LineProcessor::callArithmeticCommands(vector<string> command, cpu& cpu2){
	if (command[0] == "add"){
		if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]))
			{
				cpu2.add(command[1], command[2]);
				addLog("A " + command[1] + " regiszter erteke novelodott a " + command[2] + " regiszter ertekevel.");
				return true;
			}
		if (cpu2.registerExists(command[1]) && canStoI(command[2]))
			{
				cpu2.add(command[1], stoi(command[2]));
				addLog("A " + command[1] + " regiszter erteke novelodott a " + command[2] + " ertekkel.");
				return true;
			}
		if (cpu2.registerExists(command[1]) && isAddress(command[2]))
			{
				if (cpu2.memoryExists(toAddress(command[2], cpu2)))
				{
					cpu2.add(command[1], cpu2.getRam(toAddress(command[2], cpu2)));
					addLog("A " + command[1] + " regiszter erteke novelodott a " + command[2] + " cim ertekevel.");
					return true;
				}
				if (cpu2.variableExists(removeBrackets(command[2])))
				{
					cpu2.add(command[1], cpu2.getRam(removeBrackets(command[2])));
					addLog("A " + command[1] + " regiszter erteke novelodott a " + command[2] + " valtozo ertekevel.");
					return true;
				}

			}
		if (isAddress(command[1]) && cpu2.registerExists(command[2]))
			{
				if (cpu2.memoryExists(toAddress(command[1], cpu2)))
				{
					cpu2.add(cpu2.getRam(toAddress(command[1], cpu2)), command[2]);
					addLog("A " + command[1] + " cim erteke novelodott a " + command[2] + " regiszter ertekevel.");
					return true;
				}
				if (cpu2.variableExists(removeBrackets(command[1])))
				{
					cpu2.add(cpu2.getRam(removeBrackets(command[1])), command[2]);
					addLog("A " + command[1] + " valtozo erteke novelodott a " + command[2] + " regiszter ertekevel.");
					return true;
				}
			}
		if (isAddress(command[1]) && canStoI(command[2]))
			{
				if (cpu2.memoryExists(toAddress(command[1], cpu2)))
				{
					cpu2.add(cpu2.getRam(toAddress(command[1], cpu2)), stoi(command[2]));
					addLog("A " + command[1] + " cim erteke novelodott a " + command[2] + " ertekkel.");
					return true;
				}
				if (cpu2.variableExists(removeBrackets(command[1])))
				{
					cpu2.add(cpu2.getRam(removeBrackets(command[1])), stoi(command[2]));
					addLog("A " + command[1] + " valtozo erteke novelodott a " + command[2] + " ertekkel.");
					return true;
				}
			}
		addLog("Nem letezo regiszter/memora/szamot adtal meg az add parancshoz, operandusok OP1: Reg/Mem, OP2: Reg/Mem/szam. Kapott parameterek:  " + command[1] + ", " + command[2]);
		return false;
	}
	if (command[0] == "sub") {
		if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]))
		{
			cpu2.sub(command[1], command[2]);
			addLog("A " + command[1] + " regiszter erteke csokkent a " + command[2] + " regiszter ertekevel.");
			return true;
		}
		if (cpu2.registerExists(command[1]) && isAddress(command[2]))
		{
			if (cpu2.memoryExists(toAddress(command[2], cpu2)))
			{
				cpu2.sub(command[1], cpu2.getRam(toAddress(command[2], cpu2)));
				addLog("A " + command[1] + " regiszter erteke csokkent a " + command[2] + " cim ertekevel.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[2])))
			{
				cpu2.sub(command[1], cpu2.getRam(removeBrackets(command[2])));
				addLog("A " + command[1] + " regiszter erteke csokkent a " + command[2] + " valtozo ertekevel.");
				return true;
			}
		}
		if (cpu2.registerExists(command[1]) && canStoI(command[2]))
		{
			cpu2.sub(command[1], stoi(command[2]));
			addLog("A " + command[1] + " regiszter erteke csokkent a " + command[2] + " ertekkel.");
			return true;
		}
		if (isAddress(command[1]) && cpu2.registerExists(command[2]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.sub(cpu2.getRam(toAddress(command[1], cpu2)), command[2]);
				addLog("A " + command[1] + " cim erteke csokkent a " + command[2] + " regiszter ertekevel.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.sub(cpu2.getRam(removeBrackets(command[1])), command[2]);
				addLog("A " + command[1] + " valtozo erteke csokkent a " + command[2] + " regiszter ertekevel.");
				return true;
			}
		}
		if (isAddress(command[1]) && canStoI(command[2]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.sub(cpu2.getRam(toAddress(command[1], cpu2)), stoi(command[2]));
				addLog("A " + command[1] + " cim erteke csokkent a " + command[2] + " ertekkel.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.sub(cpu2.getRam(removeBrackets(command[1])), stoi(command[2]));
				addLog("A " + command[1] + " valtozo erteke csokkent a " + command[2] + " ertekkel.");
				return true;
			}
		}
		addLog("Nem letezo regiszter/memora/szamot adtal meg az add parancshoz, operandusok OP1: Reg/Mem, OP2: Reg/Mem/szam. Kapott parameterek:  " + command[1] + ", " + command[2]);
		return false;
	}

	
	if (command[0] == "mul") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.mul(command[1]);
			addLog("Az eax regiszter erteke megszorzodott a " + command[1] + " regiszter ertekevel.");
			return true;
		}
		if (isAddress(command[1]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.mul(cpu2.getRam(toAddress(command[1], cpu2)));
				addLog("Az eax regiszter erteke megszorzodott a " + command[1] + " cim ertekevel.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.mul(cpu2.getRam(removeBrackets(command[1])));
				addLog("Az eax regiszter erteke megszorzodott a " + command[1] + " valtozo ertekevel.");
				return true;
			}
			
		}
		addLog("Nem letezo regiszter/memoriat adtal meg a mul parancshoz, kapott operandus: " + command[1]);
		return false;
	}

	
	if (command[0] == "imul") {
		if (command.size() == 2)
		{
			if (cpu2.registerExists(command[1]))
			{
				cpu2.imul(command[1]);
				addLog("Az eax regiszter erteke megszorzodott a " + command[1] + " regiszter ertekevel.");
				return true;
			}
			if (isAddress(command[1]))
			{
				if (cpu2.memoryExists(toAddress(command[1], cpu2)))
				{
					cpu2.imul(cpu2.getRam(toAddress(command[1], cpu2)));
					addLog("Az eax regiszter erteke megszorzodott a " + command[1] + " cim ertekevel.");
					return true;
				}
				if (cpu2.variableExists(removeBrackets(command[1])))
				{
					cpu2.imul(cpu2.getRam(removeBrackets(command[1])));
					addLog("Az eax regiszter erteke megszorzodott a " + command[1] + " valtozo ertekevel.");
					return true;
				}
			}
		}
		if (command.size() == 3)
		{
			if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]))
			{
				cpu2.imul(command[1], command[2]);
				addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " regiszter ertekevel.");
				return true;
			}
			if (cpu2.registerExists(command[1]) && isAddress(command[2]))
			{
				if (cpu2.memoryExists(toAddress(command[1], cpu2 )))
				{
					cpu2.imul(command[1], cpu2.getRam(toAddress(command[2], cpu2)));
					addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " cim ertekevel.");
					return true;
				}
				if (cpu2.variableExists(removeBrackets(command[2])))
				{
					cpu2.imul(command[1], cpu2.getRam(removeBrackets(command[2])));
					addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " valtozo ertekevel.");
					return true;
				}
			}

			if (cpu2.registerExists(command[1]) && canStoI(command[2]))
			{
				cpu2.imul(command[1], stoi(command[2]));
				addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " valtozo ertekevel.");
				return true;
			}
		}
		if (command.size() == 4)
		{
			if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]) && canStoI(command[3]))
			{
				cpu2.imul(command[1], command[2], stoi(command[3]));
				addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " regiszter ertekevel, majd az eredmeny megszorozva a " + command[3] + " ertekkel.");
				return true;
			}
			if (cpu2.registerExists(command[1]) && isAddress(command[2]) && canStoI(command[3]))
			{
				if (cpu2.memoryExists(toAddress(command[2], cpu2)))
				{
					cpu2.imul(command[1], cpu2.getRam(removeBrackets(command[2])), stoi(command[3]));
					addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " cim ertekevel, majd az eredmeny megszorozva a " + command[3] + " ertekkel.");
					return true;
				}
				if (cpu2.variableExists(removeBrackets(command[2])))
				{
					cpu2.imul(command[1], cpu2.getRam(removeBrackets(command[2])), stoi(command[3]));
					addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " valtozo ertekevel, majd az eredmeny megszorozva a " + command[3] + " ertekkel.");
					return true;
				}
			}
		}
		addLog(("Nem letezo regiszter/memoriat adtal meg az imul parancshoz, operandusok OP1: Reg OP2: Reg/Mem OP3: Reg/Mem/szam"));
		return false;
	}

	
	if (command[0] == "div") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.div(command[1]);
			addLog("Az eax regiszter erteke elosztodott a " + command[1] + " regiszter ertekevel, a maradek az edx regiszterbe lett helyezve.");
			return true;
		}
		if (isAddress(command[1]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.div(cpu2.getRam(removeBrackets(command[1])));
				addLog("Az eax regiszter erteke elosztodott a " + command[1] + " cim ertekevel, a maradek az edx regiszterbe lett helyezve.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.div(cpu2.getRam(removeBrackets(command[1])));
				addLog("Az eax regiszter erteke elosztodott a " + command[1] + " valtozo ertekevel, a maradek az edx regiszterbe lett helyezve.");
				return true;
			}
		}
		addLog("Nem letezo regisztert vagy szamot adtal meg a div parancshoz: " + command[1]);
		return false;
	}

	
	if (command[0] == "idiv") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.idiv(command[1]);
			addLog("Az eax regiszter erteke elosztodott a " + command[1] + " regiszter ertekevel, a maradek az edx regiszterbe lett helyezve.");
			return true;
		}
		if (isAddress(command[1]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.idiv(cpu2.getRam(toAddress(command[1], cpu2)));
				addLog("Az eax regiszter erteke elosztodott a " + command[1] + " cim ertekevel, a maradek az edx regiszterbe lett helyezve.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.idiv(cpu2.getRam(removeBrackets(command[1])));
				addLog("Az eax regiszter erteke elosztodott a " + command[1] + " valtozo ertekevel, a maradek az edx regiszterbe lett helyezve.");
				return true;
			}
		}
		addLog("Nem letezo regisztert/memoriat adtal meg a div parancshoz: " + command[1]);
		return false;
	}
	if (command[0] == "inc") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.inc(command[1]);
			addLog("A " + command[1] + " regiszter erteke 1-el novekedett.");
			return true;
		}
		if (isAddress(command[1]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.inc(cpu2.getRam(toAddress(command[1], cpu2)));
				addLog("A " + command[1] + " cim erteke 1-el novekedett.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.inc(cpu2.getRam(removeBrackets(command[1])));
				addLog("A " + command[1] + " valtozo erteke 1-el novekedett.");
				return true;
			}
		}
		addLog("Nem letezo regisztert/memoriat adtal meg az inc parancshoz: " + command[1]);
		return false;
	}

	
	if (command[0] == "dec") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.dec(command[1]);
			addLog("A " + command[1] + " regiszter erteke 1-el csokkent.");
			return true;
		}
		if (isAddress(command[1]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.dec(cpu2.getRam(toAddress(command[1], cpu2)));
				addLog("A " + command[1] + " cim erteke 1-el csokkent.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.dec(cpu2.getRam(removeBrackets(command[1])));
				addLog("A " + command[1] + " valtozo erteke 1-el csokkent.");
				return true;
			}
		}
		addLog("Nem letezo regisztert/memoriat adtal meg az dec parancshoz: " + command[1]);
		return false;
	}
	
	if (command[0] == "neg") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.neg(command[1]);
			addLog("A " + command[1] + " regiszter erteke meg lett szorozva [-1] -el (negalas)");
			return true;
		}
		if (isAddress(command[1]))
		{
			if (cpu2.memoryExists(toAddress(command[1],cpu2)))
			{
				cpu2.neg(cpu2.getRam(toAddress(command[1], cpu2)));
				addLog("A " + command[1] + " cim erteke meg lett szorozva [-1] -el (negalas)");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.neg(cpu2.getRam(removeBrackets(command[1])));
				addLog("A " + command[1] + " valtozo erteke meg lett szorozva [-1] -el (negalas)");
				return true;
			}
		}
		addLog("Nem letezo regisztert/memoriat adtal meg a neg parancshoz: " + command[1]);
		return false;
	}
	return false;
}


//rethez canstoi kell elotte mindenkeppen
bool LineProcessor::callProgramCommands(vector<string> command, cpu& cpu2) {
	
	if (command[0] == "call") {
		if (segmentExists(command[1]) && cpu2.call(this->currentLine, command[1], this->segments))
		{
			addLog("Call meghivta a " + command[1] + " szegmenst, ret hivasahoz a call elott a stackre kell tenni a jelenlegi sort!");
			return true;
		}
		addLog("A call parancs csak letezo fuggvenyekre/szegmensekre tud ugrani: " + command[1]);
		return false;
	}
	if (command[0] == "ret") {
		if (cpu2.getStack().empty() && cpu2.ret(this->currentLine))
		{
			addLog("A ret meghivva, visszateres a stack tetejen levo sorhoz: " + to_string(cpu2.getStack().back()));
			return true;
		}
		addLog("A ret parancs csak akkor hivhato, ha a stack nem ures/helyes programsort kap! A stack ures, igy a ret parancs nem hivhato.");
		return false;
	}
	if (command[0] == "jmp") {
		if (segmentExists(command[1]) && cpu2.jmp(this->currentLine, command[1], this->segments))
		{
			addLog(command[1] + " szegmens meghivva, a program a szegmensre ugrott.");
			return true;
		}
		addLog("A jmp parancs csak letezo szegmensekre tud ugrani: " + command[1]);
		return false;
	}
	
	if (command[0] == "jno") {
		addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
		if (segmentExists(command[1]))
		{
			if (cpu2.jno(this->currentLine, command[1], this->segments))
			{
				addLog("JNO  meghivva, ugras a szegmensre: " + command[1]);
				return true;
			} addLog("JNO  meghivva, de a szegmensre nem lehetett ugrani, mert a flagek szerint van overflow.");
			return true;
		}
		addLog("A JNO parancs csak letezo szegmensekre tud ugrani: " + command[1]);
		return false;
	}
	if (command[0] == "jo") {
		addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
		if (segmentExists(command[1]))
		{
			if (cpu2.jo(this->currentLine, command[1], this->segments))
			{
				addLog("JO meghivva, ugras a szegmensre: " + command[1]);
				return true;
			} addLog("JO meghivva, de a szegmensre nem lehetett ugrani, mert a flagek szerint nincs overflow.");
			return true;
		}
		addLog("A JO parancs csak letezo szegmensekre tud ugrani: " + command[1]);
		return false;
	}
	if (command[0] == "jnp") {
		addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
			if (segmentExists(command[1]))
			{
				if (cpu2.jnp(this->currentLine, command[1], this->segments))
				{
					addLog("JNP meghivva, ugras a szegmensre: " + command[1]);
					return true;
				} addLog("JNP meghivva, de a szegmensre nem lehetett ugrani, mert a flagek szerint van paritas.");
				return true;
			}
			addLog("A JNP parancs csak letezo szegmensekre tud ugrani: " + command[1]);
			return false;
		
	}
	if (command[0] == "jp") {
		addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
			if (segmentExists(command[1]))
			{
				if (cpu2.jp(this->currentLine, command[1], this->segments))
				{
					addLog("JP meghivva, ugras a szegmensre: " + command[1]);
					return true;
				} addLog("JP meghivva, de a szegmensre nem lehetett ugrani, mert a flagek szerint nincs paritas.");
				return true;
			}
			addLog("A JP parancs csak letezo szegmensekre tud ugrani: " + command[1]);
			return false;
	}
	if (command[0] == "jns") {
		addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
			if (segmentExists(command[1]))
			{
				if (cpu2.jns(this->currentLine, command[1], this->segments))
				{
					addLog("JNS meghivva, ugras a szegmensre: " + command[1]);
					return true;
				} addLog("JNS meghivva, de a szegmensre nem lehetett ugrani, mert a flagek szerint van elojel (sign).");
				return true;
			}
			addLog("A JNS parancs csak letezo szegmensekre tud ugrani: " + command[1]);
			return false;
	}
	if (command[0] == "js") {
		addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
		if (segmentExists(command[1]))
		{
			if (cpu2.js(this->currentLine, command[1], this->segments))
			{
				addLog("JS meghivva, ugras a szegmensre: " + command[1]);
				return true;
			} addLog("JS meghivva, de a szegmensre nem lehetett ugrani, mert a flagek szerint nincs elojel (sign).");
			return true;
		}
		addLog("A JS parancs csak letezo szegmensekre tud ugrani: " + command[1]);
		return false;
	}
	if (command[0] == "jnc") {
		addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
		if (segmentExists(command[1]))
		{
			if (cpu2.jnc(this->currentLine, command[1], this->segments))
			{
				addLog("JNC meghivva, ugras a szegmensre: " + command[1]);
				return true;
			} addLog("JNC meghivva, de a szegmensre nem lehetett ugrani, mert a flagek szerint van maradek.");
			return true;
		}
		addLog("A JNC parancs csak letezo szegmensekre tud ugrani: " + command[1]);
		return false;
	}
	if (command[0] == "jc") {
		addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
		if (segmentExists(command[1]))
		{
			if (cpu2.jc(this->currentLine, command[1], this->segments))
			{
				addLog("JC meghivva, ugras a szegmensre: " + command[1]);
				return true;
			} addLog("JC meghivva, de a szegmensre nem lehetett ugrani, mert a flagek szerint nincs maradek.");
			return true;
		}
		addLog("A JC parancs csak letezo szegmensekre tud ugrani: " + command[1]);
		return false;
	}
	if (command[0] == "jnz") {
		addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
		if (segmentExists(command[1]))
		{
			if (cpu2.jnz(this->currentLine, command[1], this->segments))
			{
				addLog("JNZ meghivva, ugras a szegmensre: " + command[1]);
				return true;
			} addLog("JNZ meghivva, de a szegmensre nem lehetett ugrani, mert a flagek szerint van nulla.");
			return true;
		}
		addLog("A JNZ parancs csak letezo szegmensekre tud ugrani: " + command[1]);
		return false;
	}
	if (command[0] == "jz") {
		addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
		if (segmentExists(command[1]))
		{
			if (cpu2.jz(this->currentLine, command[1], this->segments))
			{
				addLog("JZ meghivva, ugras a szegmensre: " + command[1]);
				return true;
			} addLog("JZ meghivva, de a szegmensre nem lehetett ugrani, mert a flagek szerint nincs nulla.");
			return true;
		}
		addLog("A JZ parancs csak letezo szegmensekre tud ugrani: " + command[1]);
		return false;
	}
	return false;
}




bool LineProcessor::callUtilCommands(vector<string> command, cpu& cpu2) {
	//flagek: nincs
	if (command[0] == "push") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.push(command[1]);
			addLog("A " + command[1] + " regiszter erteke a verembe kerult.");
			return true;
		}
		if (canStoI(command[1]))
		{
			cpu2.push(stoi(command[1]));
			addLog("A " + command[1] + " szam a verembe kerult.");
			return true;
		}
		if (isAddress(command[1]))
		{
			if (cpu2.memoryExists(toAddress(command[2], cpu2)))
			{
				cpu2.push(cpu2.getRam(toAddress(command[1], cpu2)));
				addLog("A " + command[1] + " memoriacimrol olvasott ertek a verembe kerult.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.push(cpu2.getRam(removeBrackets(command[1])));
				addLog("A " + command[1] + " memoriacimrol olvasott ertek a verembe kerult.");
				return true;
			}
		}
		addLog("A push parancs csak (letezo) regiszter/memoriacim/szam verembe helyezesere alkalmas! Kapott regiszter/memoria/szam: " + command[1]);
		return false;
		
	}
	//flagek: nincs
	if (command[0] == "pop") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.pop(command[1]);
			addLog("A stack tetejerol a kovetkezo regiszterbe kerult ertek: " + command[1]);
			return true;
		}
		if (isAddress(command[1]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.pop(cpu2.getRam(toAddress(command[1], cpu2)));
				addLog("A stack tetejerol a kovetkezo memoriacimre kerult ertek: " + command[1]);
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.pop(cpu2.getRam(removeBrackets(command[1])));
				addLog("A stack tetejerol a kovetkezo memoriacimre kerult ertek: " + command[1]);
				return true;
			}
		}
		addLog("A pop parancs regiszterbe/memoriaba tud erteket olvasni a verembol, kapott regiszter/memoria: " + command[1]);
		return false;
	}
	//flagek: mindegyik
	if (command[0] == "cmp") {
		if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]))
		{
			cpu2.cmp(command[1], command[2]);
			addLog("A " + command[1] + " regiszter erteke osszehasonlitva a " + command[2] + " regiszter ertekevel, a flagek beallitva.");
			return true;
		}
		if (cpu2.registerExists(command[1]) && isAddress(command[2]))
		{
			if (cpu2.variableExists(removeBrackets(command[2])))
			{
				cpu2.cmp(command[1], cpu2.getRam(removeBrackets(command[2])));
				addLog("A " + command[1] + " regiszter erteke osszehasonlitva a " + command[2] + " memoriacimrol olvasott ertekkel, a flagek beallitva.");
				return true;
			}
			if (cpu2.memoryExists(toAddress(command[2], cpu2)))
			{
				cpu2.cmp(command[1], cpu2.getRam(toAddress(command[2], cpu2)));
				addLog("A " + command[1] + " regiszter erteke osszehasonlitva a " + command[2] + " memoriacimrol olvasott ertekkel, a flagek beallitva.");
				return true;
			}
		}
		if (cpu2.registerExists(command[1]) && canStoI(command[2]))
		{
			cpu2.cmp(command[1], stoi(command[2]));
			addLog("A " + command[1] + " regiszter erteke osszehasonlitva a " + command[2] + " szammal, a flagek beallitva.");
			return true;
		}
		if (isAddress(command[1]) && cpu2.registerExists(command[2]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.cmp(cpu2.getRam(toAddress(command[1], cpu2)), command[2]);
				addLog("A " + command[1] + " memoriacimrol olvasott ertek osszehasonlitva a " + command[2] + " regiszter ertekevel, a flagek beallitva.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.cmp(cpu2.getRam(removeBrackets(command[1])), command[2]);
				addLog("A " + command[1] + " memoriacimrol olvasott ertek osszehasonlitva a " + command[2] + " regiszter ertekevel, a flagek beallitva.");
				return true;
			}
		}
		if (isAddress(command[1]) && canStoI(command[1]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.cmp(cpu2.getRam(toAddress(command[1], cpu2)), stoi(command[2]));
				addLog("A " + command[1] + " memoriacimrol olvasott ertek osszehasonlitva a " + command[2] + " szammal, a flagek beallitva.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.cmp(cpu2.getRam(removeBrackets(command[1])), stoi(command[2]));
				addLog("A " + command[1] + " memoriacimrol olvasott ertek osszehasonlitva a " + command[2] + " szammal, a flagek beallitva.");
				return true;
			}
		}
		addLog("A cmp parancs regiszterek/memoriacimek/szamok osszehasonlitasara alkalmas, operandusok OP1: Reg/mem, OP2: Reg/Mem/szam. Kapott operandusok: " + command[1] + ", " + command[2]);
		return false;
	}
	//flagek: nincs
	if (command[0] == "mov") {
		if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]))
		{
			cpu2.mov(command[1], command[2]);
			addLog("A " + command[1] + " regiszter erteke a " + command[2] + " regiszter erteke lett.");
			return true;
		}
		if (cpu2.registerExists(command[1]) && (isAddress(command[2]))) {

			if (cpu2.memoryExists(toAddress(command[2], cpu2)))
			{
				cpu2.mov(command[1], cpu2.getRam(toAddress(command[2], cpu2)));
				addLog("A " + command[1] + " regiszter erteke a " + command[2] + " memoriacimrol lett olvasva.");
				return true;
			}
			else if (cpu2.variableExists(removeBrackets(command[2]))) {
				cpu2.mov(command[1], cpu2.getRam(removeBrackets(command[2])));
				addLog("A " + command[1] + " regiszter erteke a " + command[2] + " memoriacimrol lett olvasva.");
				return true;
			}
		}
		if (cpu2.registerExists(command[1]) && canStoI(command[2]))
		{
			cpu2.mov(command[1], stoi(command[2]));
			addLog("A " + command[1] + " regiszter erteke a " + command[2] + " szam lett.");
			return true;
		}
		if ((isAddress(command[1])) && canStoI(command[2]))
		{
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.mov(cpu2.getRam(toAddress(command[1], cpu2)), stoi(command[2]));
				addLog("A " + command[1] + " memoriacim erteke a " + command[2] + " szam lett.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.mov(cpu2.getRam(removeBrackets(command[1])), stoi(command[2]));
				addLog("A " + command[1] + " memoriacim erteke a " + command[2] + " szam lett.");
				return true; 
			}
		}
		if ((isAddress(command[1])) && cpu2.registerExists(command[2])){
			
			if (cpu2.memoryExists(toAddress(command[1], cpu2)))
			{
				cpu2.mov(cpu2.getRam(toAddress(command[1], cpu2)), command[2]);
				addLog("A " + command[1] + " memoriacim erteke a " + command[2] + " szam lett.");
				return true;
			}
			if (cpu2.variableExists(removeBrackets(command[1])))
			{
				cpu2.mov(cpu2.getRam(removeBrackets(command[1])), command[2]);
				addLog("A " + command[1] + " memoriacim erteke a " + command[2] + " regiszter erteke lett.");
				return true;
			}
		}
		addLog("Helytelen ertekeket kapott a mov parancs, az operandusok OP1: Reg/Mem, OP2: Reg/Mem/szam. Kapott operandusok: " + command[1] + ", " + command[2]);
		return false;
	}
	return false;
}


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
void LineProcessor::findSegments(vector<string> lines) {
	for (size_t i = 0; i < lines.size(); i++)
	{
		vector<string> temp = lineToCommand(lines[i]);
		if (temp[1] == "label" || temp[1] == "segment")
		{
			this->segments[temp[2]] == i;
		}
	}
}

LineProcessor::~LineProcessor() {
	this->commandPatterns.clear();
	this->logs.clear();
	this->segments.clear();
}

bool LineProcessor::isAddress(string name) {
	return (name.find('[') != string::npos && name.find(']') != string::npos);
}
/*
1. Displacement: egyszeru szam 
2. Base: regiszter nev (benne tarolt ertek)
3. Base + Index: regiszter nev + regiszter nev (tarolt ertekeik)
4. Base + Displacement: regiszter nev + szam 
5. Base + Index + Displacement: 2 regiszterben tarolt ertek + szam
6. //Base + (Index * Scale)
7. //(Index * Scale) + Displacement
8. //Base + (Index * Scale) + Displacement

pl map <string, int> addr, addr[base] = 16, addr[index] = 3



Memory patterns tartalma, ezek a lehetseges definiciok memoriacimekre
 1. ^[\\s]*\[[\\s]*([0-9]+)[\\s]*\][\\s]*$
 2. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\][\\s]*$
 3. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([a-zA-Z]+)[\\s]*\][\\s]*$
 4. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$
 5. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$
 6. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*\(([a-zA-Z]+)[\\s]*\*[\\s]*([0-9]+)[\\s]*\)[\\s]*\][\\s]*$
 7. ^[\\s]*\[[\\s]*\(([a-zA-Z]+)[\\s]*\*[\\s]*([1|2|4|8])[\\s]*\)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$
 8. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*\([\\s]*([a-zA-Z]+)[\\s]*\*[\\s]*([1|2|4|8])[\\s]*\)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$

parancsokban implementalni kell a memoriacimeket (cpu), be kell kotni az ertelmezo fuggvenyekbe utana az isAddress csekkel,
valamit kezdeni a szamozott memoriaval, kellenek majd az interpreterbe a memoriacimek feldolgozasa is (toAddress)

memoriakezelest mar jegyeztem korabban, de azt a cpu-ba kell tenni, polimorfikus fuggvenyekkel, valszeg ez lesz a helyzet a memoriacimeknel is,
hogy a cpu-ban parancsok fuggvenyei mas fejlecet kapnak, vagy lesz erre egy kifejezett osztaly-objektum "memory" hogy polimorfikusan mukodjon.

felhasznalo altal definialt memoriacimeket is at kell nezni

GUI-ba majd meg memoria es step-by-step compile is, de errol majd kesobb
fajlkezeles perpill folos


*/



int LineProcessor::toAddress(string str, cpu cpu3) {
	smatch result = smatch();
	vector<regex> memoryPatterns = vector<regex>();
	memoryPatterns.push_back(regex("^[\\s]*\\[[\\s]*([0-9]+)[\\s]*\\][\\s]*$"));
	memoryPatterns.push_back(regex("^[\\s]*\\[[\\s]*([a-zA-Z]+)[\\s]*\\][\\s]*$"));
	memoryPatterns.push_back(regex("^[\\s]*\\[[\\s]*([a-zA-Z]+)[\\s]*\\+[\\s]*([a-zA-Z]+)[\\s]*\\][\\s]*$"));
	memoryPatterns.push_back(regex("^[\\s]*\\[[\\s]*([a-zA-Z]+)[\\s]*\\+[\\s]*([0-9]+)[\\s]*\\][\\s]*$"));
	memoryPatterns.push_back(regex("^[\\s]*\\[[\\s]*([a-zA-Z]+)[\\s]*\\+[\\s]*([a-zA-Z]+)[\\s]*\\+[\\s]*([0-9]+)[\\s]*\\][\\s]*$"));
	
	
	regex_match(str, result, memoryPatterns[0]);
	
	if (!result.empty() && canStoI(result[1]))
	{
		return stoi(result[1]);
	}
	
	regex_match(str, result, memoryPatterns[1]);
	if (!result.empty() && cpu3.registerExists(result[1]))
	{
		return cpu3.getRegister(result[1]).getFull();
	}
	
	regex_match(str, result, memoryPatterns[2]);
	if (!result.empty() && cpu3.registerExists(result[1]) && cpu3.registerExists(result[2]))
	{
		return cpu3.getRegister(result[1]).getFull() + cpu3.getRegister(result[2]).getFull();
	}
	
	regex_match(str, result, memoryPatterns[3]);
	if (!result.empty() && cpu3.registerExists(result[1]) && canStoI(result[2]))
	{
		return cpu3.getRegister(result[1]).getFull() + stoi(result[2]);
	}
	
	regex_match(str, result, memoryPatterns[4]);
	if (!result.empty() && cpu3.registerExists(result[1]) && cpu3.registerExists(result[2]) && canStoI(result[3]))
	{
		return cpu3.getRegister(result[1]).getFull() + cpu3.getRegister(result[2]).getFull() + stoi(result[3]);
	}
	return -1;
}
void LineProcessor::declareData(vector<string> lines, cpu sys) {
	regex dataPattern = regex("^\\s*([a-zA-Z0-9]+)\\s+(dw||db||dd||dq||dt)\\s+[0-9]+$");
	smatch temp = smatch();
	if (!this->segments.empty() && segmentExists("data"))
	{
		for (size_t i = this->segments["data"]; i < this->segments[nextSegment("data")]; i++)
		{
			regex_match(lines[i], temp, dataPattern);
			if (!temp.empty())
			{
				sys.defineVariable(temp[1], stoi(temp[3]));
			}
		}
	}
}
void LineProcessor::nextLine() {
	this->currentLine++;
}
void LineProcessor::setCurrentLine(int line) {
	this->currentLine = line;
}
string LineProcessor::nextSegment(string name) {
	int min = INT_MAX;
	string nextName = "";
	if (segmentExists(name))
	{
		for (auto const& [name, val] : this->segments) {
			if (this->segments[name] < val && val < min)
			{
				nextName = name;
			}
		}
	}
	return nextName;
}
string LineProcessor::removeBrackets(string str) {
	smatch result = smatch();
	regex pattern = regex("^[\\s]*\\[[\\s]*([a-zA-Z||0-9]+)[\\s]*\\][\\s]*$");
	regex_match(str, result, pattern);
	if (!result.empty())
	{
		return result[1];
	}
	return "";
}