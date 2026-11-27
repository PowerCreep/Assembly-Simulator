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
	this->commandPatterns.push_back(regex("^[\\s]*([a-zA-Z]+)[\\s]*([a-zA-Z]+||[0-9]+)[\\s]*$"));
	//double op
	this->commandPatterns.push_back(regex("^[\\s]*([a-zA-Z]+)[\\s]+([a-zA-Z]+||[0-9]+)[\\s]*[,][\\s]*([a-zA-Z]+||[0-9]+)[\\s]*$"));
	// dotName
	this->commandPatterns.push_back(regex("^[\\s]*([.])([a-zA-Z]+)[\\s]*$"));
	// segment/label
	this->commandPatterns.push_back(regex("[\\s]*([a-zA-Z]+)([:])[\\s]*$"));




	//memory address structures/types
	//displacement
	this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*([0-9]+)[\\s]*\][\\s]*$"));
	this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\][\\s]*$"));
	this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([a-zA-Z]+)[\\s]*\][\\s]*$"));
	this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$"));
	this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$"));
	this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*\(([a-zA-Z]+)[\\s]*\*[\\s]*([0-9]+)[\\s]*\)[\\s]*\][\\s]*$"));
	this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*\(([a-zA-Z]+)[\\s]*\*[\\s]*([1|2|4|8])[\\s]*\)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$"));
	this->memoryPatterns.push_back(regex("^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*\([\\s]*([a-zA-Z]+)[\\s]*\*[\\s]*([1|2|4|8])[\\s]*\)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$"));
	this->currentLine = 0;
	this->memoryPatterns = vector<regex>();
	this->logs = vector<string>();
	this->data = map<string, int>();
	this->segments = map < string, int>();

	
}



vector<string> LineProcessor::formLinesVector(string code) {
	string temp = "";
	temp = code;
	vector<string> ret = vector<string>();
	string sor;
	size_t pos = 0;
	while ((pos = temp.find("\n")) != string::npos) {
		sor = temp.substr(0, pos);
		ret.push_back(sor);
		temp.erase(0, pos + 1);
	}
	//utolso sor
	ret.push_back(temp);

	return ret;
}
void LineProcessor::processAllLines(string code, cpu& cpu) {
	vector<string> lines = formLinesVector(code);
	findSegments(lines);
	
	for (size_t i = 0; i < lines.size(); i++)
	{
		processSingleLine(lines[i], cpu);
	}
}

void LineProcessor::processSingleLine(string line, cpu& cpu1) {
	vector<string> command = lineToVector(line);
	//meghivja a fuggvenyeket amik parancsokat keresnek es hivnak.
	//a fuggvenyek szetszedik a ~300-500 sor if/else-et.
	//UI: 870 - 316 = 554 sor volt az if/else
	if (command[1] == "skip")
	{
		return;
	}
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
		//ennel a kettonel az egyszeruseg kedveert csak skip lesz, de benne lesz a teljes parancs utana
		if (result.str(0) == ".")
		{
			ret.push_back("skip");
			ret.push_back("segment");
			return ret;
		}
		if (result.str(1) == ":")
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

	if (command[0] == "add"){
		if (command.size() == 3)
		{
			if (canStoI(command[2]) && cpu2.registerExists(command[1]))
			{
				cpu2.add(command[1], stoi(command[2]));
				addLog("A " + command[1] + " regiszter erteke megnovekedett a " + command[2] + " ertekkel.");
				return true;
			}
			else if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2])) {
				cpu2.add(command[1], command[2]);
				return true;
			}
		}
		addLog("Nem letezo regisztert vagy szamot adtal meg az add parancshoz: " + command[1] + ", " + command[2]);
		return false;
	}

	if (command[0] == "sub") {
		if (command.size() == 3)
		{
			if (canStoI(command[2]) && cpu2.registerExists(command[1]))
			{
				cpu2.sub(command[1], stoi(command[2]));
				addLog("A " + command[1] + " regiszter erteke csokkent a " + command[2] + " ertekkel.");
				return true;
			}
			else if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]))
			{
				cpu2.sub(command[1], command[2]);
				addLog("A " + command[1] + " regiszter erteke csokkent a " + command[2] + " regiszter ertekevel.");
				return true;
			}
		}
		addLog("Nem letezo regisztert vagy szamot adtal meg a sub parancshoz: " + command[1] + ", " + command[2]);
		return false;
	}

	
	if (command[0] == "mul") {
		
		if (command.size() == 3)
		{
			if (canStoI(command[2]) && cpu2.registerExists(command[1]))
			{
				cpu2.mul(command[1], stoi(command[2]));
				addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " ertekkel.");
				return true;
			}
			else if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]))
			{
				cpu2.mul(command[1], command[2]);
				addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " regiszter ertekevel.");
				return true;
			}
			addLog("Nem letezo regisztert vagy szamot adtal meg a mul parancshoz: " + command[1] + ", " + command[2]);
			return false;
		}
		if (command.size() == 2)
		{
			cpu2.mul(command[1]);
			addLog("Az eax regiszter erteke megszorzodott a " + command[1] + " regiszter ertekevel.");
			return true;
		}
		addLog("Nem letezo regisztert adtal meg a mul parancshoz: " + command[1]);
		return false;
	}

	
	if (command[0] == "imul") {
		if (command.size() == 4)
		{
			if (canStoI(command[3]) && cpu2.registerExists(command[1]) &&cpu2.registerExists(command[2]))
			{
				cpu2.imul(command[1], command[2], stoi(command[3]));
				addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " es " + command[3] + " szorzataval.");
				return true;
			}
			addLog("Nem letezo regisztert vagy szamot adtal meg az imul parancshoz: " + command[1] + ", " + command[2] + ", " + command[3]);
			return false;
		}
		if (command.size() == 3)
		{
			if (canStoI(command[2]) && cpu2.registerExists(command[1]))
			{
				cpu2.mul(command[1], stoi(command[2]));
				addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " ertekkel.");
				return true;
			}
			else if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]))
			{
				cpu2.mul(command[1], command[2]);
				addLog("A " + command[1] + " regiszter erteke megszorzodott a " + command[2] + " regiszter ertekevel.");
				return true;
			}
			addLog("Nem letezo regisztert vagy szamot adtal meg az imul parancshoz: " + command[1] + ", " + command[2]);
			return false;
		}
		if (command.size() == 2)
		{
			if (cpu2.registerExists(command[1]))
			{
				cpu2.mul(command[1]);
				addLog("Az eax regiszter erteke megszorzodott a " + command[1] + " regiszter ertekevel.");
				return true;
			}
			addLog("Nem letezo regisztert adtal meg az imul parancshoz: " + command[1]);
			return false;
		}
		return false;
	}

	
	if (command[0] == "div") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.div(command[1]);
			addLog("Az eax regiszter erteke elosztodott a " + command[1] + " regiszter ertekevel, a maradek az edx regiszterbe lett helyezve.");
			return true;
		}
		else if (canStoI(command[1]))
		{
			cpu2.div(stoi(command[1]));
			addLog("Az eax regiszter erteke elosztodott a " + command[1] + " ertekkel, a maradek az edx regiszterbe lett helyezve.");
			return true;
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
		addLog("Nem letezo regisztert adtal meg a div parancshoz: " + command[1]);
		return false;
	}
	if (command[0] == "inc") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.inc(command[1]);
			addLog("A " + command[1] + " regiszter erteke 1-el novekedett.");
			return true;
		}
		addLog("Nem letezo regisztert adtal meg az inc parancshoz: " + command[1]);
		return false;
	}

	
	if (command[0] == "dec") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.dec(command[1]);
			addLog("A " + command[1] + " regiszter erteke 1-el csokkent.");
			return true;
		}
		addLog("Nem letezo regisztert adtal meg az dec parancshoz: " + command[1]);
		return false;
	}
	
	if (command[0] == "neg") {
		if (cpu2.registerExists(command[1]))
		{
			cpu2.neg(command[1]);
			addLog("A " + command[1] + " regiszter erteke meg lett szorozva [-1] -el (negalas)");
			return true;
		}
		addLog("Nem letezo regisztert adtal meg a neg parancshoz: " + command[1]);
		return false;
	}
	return false;
}

bool LineProcessor::segmentExists(string name) {
	if (this->segments.find(name) != this->segments.end())
	{
		return true;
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
	addLog("Vigyazat! Felteteles ugras parancsok hasznalata elott gyozodj meg rola, hogy a flagek helyesen be vannak allitva (pl. CMP)!");
	if (command[0] == "jno") {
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


//cpu-ban kell majd meg push es pop verziokat irni
//kesz nagyreszt
bool LineProcessor::callUtilCommands(vector<string> command, cpu& cpu2) {
	//flagek: nincs
	if (command[0] == "push") {
			if (canStoI(command[1]) && cpu2.push(stoi(command[1])))
			{	
				addLog("A stackre kerult a kovetkezo ertek: " + command[1]);
				return true;
			}
			else if (cpu2.push(command[1]))
			{
				addLog("A stackre kerult a kovetkezo regiszter erteke: " + command[1]);
				return true;
			}
			addLog("A push parancs csak regiszterek es szamok stackre helyezesere alkalmas! Kapott regiszter/ertek: " + command[1]);
			return false;
		
	}
	//flagek: nincs
	if (command[0] == "pop") {
		if (cpu2.registerExists(command[1]) && cpu2.pop(command[1]))
		{
			addLog("A stackrol lekerult a kovetkezo regiszter erteke: " + command[1]);
			return true;
		}
		addLog("A pop parancs csak regiszterekbe tud erteket olvasni, kapott regiszter: " + command[1]);
		return false;
	}
	//flagek: mindegyik
	if (command[0] == "cmp") {
		if (canStoI(command[2]) && cpu2.registerExists(command[0]))
		{
			cpu2.cmp(command[1], stoi(command[2]));
			addLog("A cmp osszehasonlitotta a regiszter es szanm ertekeit: " + command[1] + " es " + command[2]);
			return true;
		}
		else if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]))
		{
			cpu2.cmp(command[1], command[2]);
			addLog("A cmp a kovetkezo regisztereket hasonlitotta ossze: " + command[1] + " es " + command[2]);
			return true;
		}
		addLog("A cmp parancs csak regiszterek osszehasonlitasara alkalmas! Kapott regiszterek/ertekek: " + command[1] + ", " + command[2]);
		return false;
	}
	//flagek: nincs
	if (command[0] == "mov") {
		if (canStoI(command[2]) && cpu2.registerExists(command[1]))
		{
			cpu2.mov(command[1], stoi(command[2]));
			addLog("A mov a kovetkezo regiszterbe irta az erteket: " + command[1] + ", erteke: " + command[2]);
			return true;
		}else if (cpu2.registerExists(command[1]) && cpu2.registerExists(command[2]))
		{
			cpu2.mov(command[1], command[2]);
			addLog("A mov az elso regiszterbe irta a masodik regiszter erteket: " + command[1] + ", erteke: " + command[2]);
			return true;
		}
		addLog("A mov parancs csak regiszterbe tud erteket irni! Kapott regiszterek/ertekek: " + command[1] + ", " + command[2]);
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
void LineProcessor::findSegments(vector<string> lines) {
	for (size_t i = 0; i < lines.size(); i++)
	{
		vector<string> temp = lineToVector(lines[i]);
		if (temp[1] == "label" || temp[1] == "segment")
		{
			this->segments[temp[2]] == i;
		}
	}
}

LineProcessor::~LineProcessor() {
	this->commandPatterns.clear();
	this->memoryPatterns.clear();
	this->logs.clear();
	this->data.clear();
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



Ezeknel a whitespace paddinget meg ellenorizni kell
kesz 1. ^[\\s]*\[[\\s]*([0-9]+)[\\s]*\][\\s]*$
kesz 2. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\][\\s]*$
kesz 3. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([a-zA-Z]+)[\\s]*\][\\s]*$
kesz 4. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$
kesz 5. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$
kesz 6. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*\(([a-zA-Z]+)[\\s]*\*[\\s]*([0-9]+)[\\s]*\)[\\s]*\][\\s]*$
kesz 7. ^[\\s]*\[[\\s]*\(([a-zA-Z]+)[\\s]*\*[\\s]*([1|2|4|8])[\\s]*\)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$
kesz 8. ^[\\s]*\[[\\s]*([a-zA-Z]+)[\\s]*\+[\\s]*\([\\s]*([a-zA-Z]+)[\\s]*\*[\\s]*([1|2|4|8])[\\s]*\)[\\s]*\+[\\s]*([0-9]+)[\\s]*\][\\s]*$

parancsokban implementalni kell a memoriacimeket (cpu), be kell kotni az ertelmezo fuggvenyekbe utana az isAddress csekkel,
valamit kezdeni a szamozott memoriaval, kellenek majd az interpreterbe a memoriacimek feldolgozasa is (toAddress), be kell
irni a regexekbe a "|| [..]" verziot is, hogy elkapjon a fordito memoriacimeket is parancsok feldolgozasakor,

memoriakezelest mar jegyeztem korabban, de azt a cpu-ba kell tenni, polimorfikus fuggvenyekkel, valszeg ez lesz a helyzet a memoriacimeknel is,
hogy a cpu-ban parancsok fuggvenyei mas fejlecet kapnak, vagy lesz erre egy kifejezett osztaly-objektum "memory" hogy polimorfikusan mukodjon.

felhasznalo altal definialt memoriacimeket is at kell nezni

GUI-ba majd meg memoria es step-by-step compile is, de errol majd kesobb
fajlkezeles perpill folos


*/
