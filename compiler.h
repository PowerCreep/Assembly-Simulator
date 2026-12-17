//LineProcessor elozo verzioja, torlesre fog kerulni tisztitaskor.
//Jelenleg csak azert letezik, hogy bemutassa az elozo mukodest,
//








/*/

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
	bool ranMain;
	//tarolja a regex mintakat, amikkel fel lehet ismerni a kodsorokban az utasitasokat, szegmenseket, deklaraciokat, stb
	vector<regex> commandPatterns;
	//a felhasznalonak szant logokat tarolja, pl a vegrehajtott parancsok eredmenyeit, hibauzeneteket
	vector<string> logs;
	// eltarolja a program altal talalt szegmenseket es helyeit, pl ".data" : 0, "main:" : 5
	map<string, int> segments;
	//ezek a kapott kod sorokba rendezett valtozatai
	vector<string> lines;
	//ez a map tarolja a deklaralt adatok neveit es a memoriacimeket, pl "YESSIR" : 1000, "ARRAY" : 1004, stb
	map<string, int> data;
	//elso int a cim, masodik int a tarolt ertek, pl 1000 : 12, 1001 : 0, stb
	map<int, int> addresses;
	int returnLine;
	//memoriakezeleshez hasznalt regex, felismeri a memoriacimeket
	regex singleOpMemory;
	regex multipleOpMemory;
public:
	Compiler();
	~Compiler();
	//vegigfut a parameterben kapott teljes programon, soronkent ertelmezve azt, es vegrehajtja az utasitasokat a cpu osztalyban levo muveletek segitsegevel, pl mov, add, mul, cmp, jmp, stb
	void compile(string kod, cpu& cpu);
	//visszaadja a felhasznalonak a parancsok eredmenyeit/hibait
	vector<string> getLog();
	//hozzaad egy sort a loghoz pl eredmenyek vagy hibak
	void addLog(string log);
	//kiuriti a logot
	void clearLog();
	//kikeresi a programbol a segmenseket es elmenti a helyuket a kodban pl "main" : 13
	void findSegments();
	//beolvas es ertelmez 1 sort, pl "mov eax, 5" vagy "inc ebx"
	void singleLineCompile(string sor, cpu& cpu, size_t& i);
	//visszaadja, hogy az adott sorban levo utasitas hanyadik utasitastipust koveti, pl "mov eax, 5" eseteben 2 parameteres utasitast, "inc eax" eseteben 1 parameteres utasitast, "ret" eseteben 0
	int numOfParams(string sor);
	// beszervezi a kapott kodot az osztalyban tarol "lines" vektorba soronkent
	void formLinesVector(string code);
	//atalakitja a kapott stringet kisbetusre majd visszaadja azt, nem valtoztat az eredeti stringen
	string LowerCase(string str);
	//elmenti a deklaralt adatokat a data mapbe, es a meretuket a sizeOfData-ba, pl "YESSIR DD 12" eseten a data["YESSIR"] = 12, sizeOfData["YESSIR"] = 4
	//tombok eseten ["YESSIR"] = 4 a sizeOfData-ban, databan ["YESSIR+0"], ["YESSIR+4"], ["YESSIR+8"]... ezek taroljak a tomb egyes elemeinek az ertekeit
	//Deklaracios utasitasok :
	//db = 1 byte (offset 1 meretu sizeOfDataban)
	//dw = 2 byte (offset 2 meretu sizeOfDataban)
	//dd = 4 byte (offset 4 meretu sizeOfDataban)
	void declareData(int begin, int end);
	//visszaadja a memoriacim nevet es erteket
	pair<string, int> getData(string offset, string base, string scale, string index, cpu cpu);
};


pair<string, int > Compiler::getData(string Offset, string Base, string Scale, string Index,cpu Cpu) {
	
	int scale;
	try
	{
		scale = stoi(Scale);
	}
	catch (const std::exception&) { addLog("Nem szamot adtal a skalazashoz!"); return make_pair("ures",0); }
	int base;
	int index;
	int offset;
	if (Cpu.registerExists(Index))
	{
		index = Cpu.registers[Index].getFull();
	}
	
	if (Cpu.registerExists(Base))
	{
		base = Cpu.registers[Base].getFull();
	}
	if (Cpu.registerExists(Offset))
	{
		offset = Cpu.registers[Offset].getFull();
	}
	if (this->data.contains(Offset))
	{
		offset = this->addresses[this->data[Offset]];
	}if (this->data.contains(Base))
	{
		base = this->addresses[this->data[Base]];
	}
	if (this->data.contains(Index))
	{
		index = this->addresses[this->data[Index]];
	}
	try
	{
		offset = stoi(Offset);
		if (this->addresses.contains(offset))
		{
			offset = this->addresses[offset];
		}
	}
	catch (const std::exception&) { addLog("Nem letezo referenciat adtal meg: " + Offset); return make_pair("ures", 0); }
	try
	{
		base = stoi(Base);
		if (this->addresses.contains(base))
		{
			base = this->addresses[base];
		}
	}
	catch (const std::exception&) { addLog("Nem letezo referenciat adtal meg: " + Base); return make_pair("ures", 0); }
	try
	{
		index = stoi(Index);
		if (this->addresses.contains(index))
		{
			index = this->addresses[index];
		}
	}
	catch (const std::exception&) { addLog("Nem letezo referenciat adtal meg: " + Index); return make_pair("ures", 0); }
	int address = offset + base + (scale * index);
	if (this->addresses.contains(address))
	{
		for (const auto& [name, value] : this->data)
			if (value == address) {
				return make_pair(name, this->addresses[address]);
			}
		
	}
	return make_pair("ures", address);
}
void Compiler::declareData(const int begin, const int end) {
	for (size_t i = begin; i < end; i++)
	{
		int offset = 0; 
		int bazis = 0;
		if (!this->addresses.empty())
		{
			bazis = this->addresses.end()->first;
		}
		regex_match(this->lines[i], this->result, this->singleOpMemory);
		if (result.ready())
		{

			if (LowerCase(result.str(2)) == "db") {
				offset = 1;
			}
			else if (LowerCase(result.str(2)) == "dw") {
				offset = 2;
			}
			else if (LowerCase(result.str(2)) == "dd") {
				offset = 4;
			}
	 
			try
			{
				this->data[result.str(1)] = (bazis+offset);
				this->addresses[bazis + offset] = stoi(LowerCase(result.str(3)));
				addLog("A " + result.str(1) + " memoria lefoglalva, erteke: " + LowerCase(result.str(3)));
			}
			catch (const std::exception&)
			{
				addLog("Nem szamerteket adtal meg! Nem lesz elmentve ez az adat: " + result.str(1));
			}
			continue;
		}
		regex_match(this->lines[i], this->result, this->multipleOpMemory);
		if (result.ready())
		{

			if (LowerCase(result.str(2)) == "db") {
				offset = 1;
			}
			else if (LowerCase(result.str(2)) == "dw") {
				offset = 2;
			}
			else if (LowerCase(result.str(2)) == "dd") {
				offset = 4;
			}
			//whitespace trim, mert itt tobszor is elofordulhat a tobbi regexel ellentetben
			string temp = LowerCase(result.str(3));

			auto f = [](unsigned char const c) { return std::isspace(c); };
			temp.erase(std::remove_if(temp.begin(), temp.end(), f), temp.end());


			string name = LowerCase(result.str(1));
			int val;
			int countOffset = 0;
			
			while (!temp.empty()) {
				if (temp.find(",") == string::npos)
				{
					try
					{
						val = stoi(temp);
					}
					catch (const std::exception&) { addLog("Nem szamot adtal meg! A maradek adat nem lett elmentve!"); break; }
					this->data[name + "+" + to_string(offset * countOffset)] = bazis + offset;
					this->addresses[bazis + offset] = val;
					break;
				}
				try
				{
					val = stoi(temp.substr(0, temp.find(",")));
				}
				catch (const std::exception&) { addLog("Nem szamot adtal meg! A maradek adat nem lett elmentve!"); break; }
				temp.erase(0, temp.find(",") + 1);
				this->data[name + "+" + to_string(offset * countOffset)] = bazis + offset;
				this->addresses[bazis + offset] = val;

				countOffset++;
			}

		}
	}
}
Compiler::Compiler()
{
	this->returnLine = -1;
	this->result = smatch();
	this->logs = vector<string>();
	this->lines = vector<string>();
	this->segments = map<string, int>();
	this->data = map<string, int>();
	this->addresses = map<int, int>();
	//megtal egy 2 parameteres utasítást, pl "mov eax, 5" vagy "mov eax, ebx"
	//regi:^([\\s]*[a-zA-Z]+)[\\s]+([a-zA-Z]+)[\\,\\s]+([a-zA-Z]+|[0-9]+)$
	//uj:  ^([\\s]*[a-zA-Z]+)[\\s]+([a-zA-Z]+)[\\s]*[\\,][\\s]*([a-zA-Z]+|[0-9]+)[\\s]*
	regex doubleOp = regex("^[\\s]*([a-zA-Z]+)[\\s]+([a-zA-Z]+)[\\s]*[\\,][\\s]*([a-zA-Z]+|[0-9]+)[\\s]*$");
	// megtal egy parameter nelkuli utasítást, pl "ret"
	regex zeroOp = regex("^[\\s]*([a-zA-Z]+)[\\s]*$");
	//megtalal egy  1 parameteres utasítást, pl "inc eax"
	regex singleOp = regex("^[\\s]*([a-zA-Z]+)[\\s]+(([a-zA-Z]+|[0-9]+)|(([a-zA-Z]+)\\[([a-zA-Z]+|[0-9]+)\\]\\[([0-9]+)\\*([a-zA-Z]+|[0-9]+)\\]))[\\s]*$");
	//megtalal egy .nev formatumu szegmenst, pl ".data"
	regex dotName_segment = regex("^[\\s]*([.])([a-zA-Z]+)[\\s]*$");
	//megtalal egy nev: formatumu szegmenst, pl "main:"
	regex nameColon_segment = regex("[\\s]*([a-zA-Z]+)([:])[\\s]*$");
	regex singleOpWithMemory = regex("^[\\s]*([a-zA-Z]+)[\\s]+([a-zA-Z]+|[0-9]+)[\\s]*$");
	regex singleOpMemory = regex("^[\\s]*([a-zA-Z]+)[\\s]+(([a-zA-Z]+)\\[([a-zA-Z]+|[0-9]+)\\]\\[([0-9]+)\\*([a-zA-Z]+|[0-9]+)\\])[\\s]*$");
	regex multipleOpMemory = regex("^[\\s]*([a-zA-Z]+[0-9]*)[\\s]*([dD][bB]|[dD][dD]|[dD][wW])[\\s]*(([0-9]+)[\\s|\\,]+([0-9]+[\\s|\\,]*)+)+$");
	regex twoOpWithMemory = regex("^[\\s]*([a-zA-Z]+)[\\s]+(([a-zA-Z]+)|(([a-zA-Z]+)\\[([a-zA-Z]+|[0-9]+)\\]\\[([0-9]+)\\*([a-zA-Z]+|[0-9]+)\\]))[\s]*[\\,][\\s]*(([a-zA-Z]+)\\[([a-zA-Z]+|[0-9]+)\\]\\[([0-9]+)\\*([a-zA-Z]+|[0-9]+)\\])[\\s]*$");
	bool ranMain = false;
	this->commandPatterns = vector<regex>{ zeroOp, singleOp, doubleOp,  dotName_segment, nameColon_segment,singleOpWithMemory, twoOpWithMemory };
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
string Compiler::LowerCase(string str) {
	string temp = str;
	transform(temp.begin(), temp.end(), temp.begin(),
		[](unsigned char c) { return tolower(c); });
	return temp;
}

void Compiler::compile(string kod, cpu& cpu) {
	formLinesVector(kod);
	findSegments();
	addLog("Kod Beolvasva:");	
	for (size_t i = 0; i < this->lines.size(); i++)
	{	
		singleLineCompile(this->lines[i], cpu, i); 
		continue;
	}
}
void Compiler::findSegments() {
	for (size_t i = 0; i < this->lines.size(); i++)
	{
		result = smatch();
		regex_search(this->lines[i], result, this->commandPatterns[3]);
		if (!result.empty()) {
			this->segments[LowerCase(result.str(1))] = i;
			continue;
		}
		regex_search(this->lines[i], result, this->commandPatterns[4]);
		if (!result.empty())
		{
			this->segments[LowerCase(result.str(1))] = i;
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


//ezt majdnem teljesen at kell dolgozni a memoriara felkeszulve

void Compiler::singleLineCompile(string sor, cpu& cpu, size_t& lineIndex) {
	for (size_t i = 0; i < this->commandPatterns.size(); i++)
	{
		this->result = smatch();
		regex_match(sor, this->result, this->commandPatterns[i]);
		if (result.str(0) == "")
		{
			break;
		}
		if (LowerCase(result.str(1)) == "cmp") {
			try
			{
				cpu.cmp(LowerCase(result.str(2)), stoi(LowerCase(LowerCase(result.str(3)))));
				//addLog(("A CMP megvaltoztatta a flag-eket, uj ertekek: CF = , SF = %d, PF = %d, OF = %d, ZF = %d", to_string(cpu.carry), to_string(cpu.sign), to_string(cpu.parity), to_string(cpu.overflow), to_string(cpu.zero)));

				addLog("A CMP megvaltoztatta a flag-eket, uj ertekek: CF = " + to_string(cpu.carry) + ", SF = " + to_string(cpu.sign) + ", PF = " + to_string(cpu.parity) + ", OF = " + to_string(cpu.overflow) + ", ZF = " + to_string(cpu.zero));
				addLog("cmp szammal");
				continue;
			}
			catch (const std::exception&) {
				cpu.cmp(LowerCase(result.str(2)), stoi(LowerCase(LowerCase(result.str(3)))));
				addLog(("A CMP megvaltoztatta a flag-eket, uj ertekek: CF = %s, SF = %s, PF = %s, OF = %s, ZF = %s", to_string(cpu.carry), to_string(cpu.sign), to_string(cpu.parity), to_string(cpu.overflow), to_string(cpu.zero)));
				addLog("cmp regiszterrel");
				continue;
			}
			addLog("A CMP nem kapott helyes parametereket! Kapott parameterek: " + LowerCase(result.str(2)) + ", " + LowerCase(LowerCase(result.str(3))));
			continue;
		}
		cpu.resetFlags();
		//ret implementalasra var
		if (LowerCase(result.str(1)) == "ret") {
			if (returnLine == -1)
			{
				continue;
			}
			addLog("visszaugras az elozo blokkhoz: " + to_string(returnLine) + ". sor");
			lineIndex = returnLine;
			continue;
		}
		if (LowerCase(result.str(1)) == ".") {
			int end = 0;

			auto iter = this->segments.upper_bound(LowerCase(result.str(2)));
			declareData(end, iter->second);
			lineIndex = iter->second;
			continue;
		}
		if (LowerCase(result.str(2)) == ":" && LowerCase(result.str(2)) != "main" && !ranMain) {
			continue;
		}
		if (LowerCase(result.str(2)) == ":" && LowerCase(result.str(2)) == "main") {
			this->ranMain = true;
		}
		//i a command patterns indexe, "i < 5" parancsok nem dolgoznak fel memoriacimeket, ezert elore vannak helyezve,
		//mashogy mukodnek a vezerleseik ezert nem is lehet oket egybevenni a memoriacimeket kezelokkel,
		//es konnyebb oket elkuloniteni a fejlesztokornyezetben (meg ha ez a megoldas nem is a legszebb)
		if (i < 5)
		{
			//programvezerles
			if (LowerCase(result.str(1)) == "call") {
				if (segments.count(LowerCase(result.str(2))))
				{
					returnLine = lineIndex;
					addLog("A program meghivta a(z) " + LowerCase(result.str(2)) + " fuggvenyt (CALL)!");
					cpu.getStack().push_back(lineIndex);
					lineIndex = segments[LowerCase(result.str(2))];
					continue;
				}
				addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				continue;
			}
			if (LowerCase(result.str(1)) == "jmp") {

				if (segments.count(LowerCase(result.str(2))))
				{
					returnLine = lineIndex;
					addLog("Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre! (JMP)");
					lineIndex = segments[LowerCase(result.str(2))];
					continue;
				}
				addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				continue;
			}


			if (LowerCase(result.str(1)) == "jno") {
				if (!cpu.overflow)
				{
					if (segments.count(LowerCase(result.str(2))))
					{
						returnLine = lineIndex;
						addLog("(JNO) Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre, mert nincs overflow (OF = 0)! ");
						lineIndex = segments[LowerCase(result.str(2))];
						continue;
					}addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				}
			}
			if (LowerCase(result.str(1)) == "jo") {
				if (cpu.overflow)
				{
					if (segments.count(LowerCase(result.str(2))))
					{
						returnLine = lineIndex;
						addLog("(JO) Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre, mert van overflow (OF = 1)! ");
						lineIndex = segments[LowerCase(result.str(2))];
						continue;
					}addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				}
			}
			if (LowerCase(result.str(1)) == "jnp" || LowerCase(result.str(1)) == "jpo") {
				if (!cpu.parity)
				{
					returnLine = lineIndex;
					if (segments.count(LowerCase(result.str(2))))
					{
						addLog("(JNP/JPO) Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre, mert az eredmeny paratlan (PF = 0)! ");
						lineIndex = segments[LowerCase(result.str(2))];
						continue;
					}addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				}
			}
			if (LowerCase(result.str(1)) == "jp" || LowerCase(result.str(1)) == "jpe") {
				if (cpu.overflow)
				{
					if (segments.count(LowerCase(result.str(2))))
					{
						returnLine = lineIndex;
						addLog("(JP/JPE) Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre, mert az eredmeny paros (PF = 1)! ");
						lineIndex = segments[LowerCase(result.str(2))];
						continue;
					}addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				}
			}
			if (LowerCase(result.str(1)) == "jns") {
				if (!cpu.sign)
				{
					if (segments.count(LowerCase(result.str(2))))
					{
						returnLine = lineIndex;
						addLog("(JNS) Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre, mert az eredmeny pozitiv (PF = 0)! ");
						lineIndex = segments[LowerCase(result.str(2))];
						continue;
					}addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				}
			}
			if (LowerCase(result.str(1)) == "js") {
				if (cpu.sign)
				{
					if (segments.count(LowerCase(result.str(2))))
					{
						returnLine = lineIndex;
						addLog("(JS) Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre, mert az eredmeny negativ (PF = 1)! ");
						lineIndex = segments[LowerCase(result.str(2))];
						continue;
					}addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				}
			}
			if (LowerCase(result.str(1)) == "jnc") {
				if (!cpu.carry)
				{
					if (segments.count(LowerCase(result.str(2))))
					{
						returnLine = lineIndex;
						addLog("(JNC) Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre, mert nincs maradek (CF = 0)! ");
						lineIndex = segments[LowerCase(result.str(2))];
						continue;
					}addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				}
			}
			if (LowerCase(result.str(1)) == "jc") {
				if (cpu.carry)
				{
					if (segments.count(LowerCase(result.str(2))))
					{
						returnLine = lineIndex;
						addLog("(JC) Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre, mert van maradek (CF = 1, True)! ");
						lineIndex = segments[LowerCase(result.str(2))];
						continue;
					}addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				}
			}
			if (LowerCase(result.str(1)) == "jnz" || LowerCase(result.str(1)) == "jne") {
				if (!cpu.zero)
				{
					if (segments.count(LowerCase(result.str(2))))
					{
						returnLine = lineIndex;
						addLog("(JNZ/JNE) Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre, mert az eredmeny nem nulla (ZF = 0)! ");
						lineIndex = segments[LowerCase(result.str(2))];
						continue;
					}addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				}
			}
			if (LowerCase(result.str(1)) == "jz" || LowerCase(result.str(1)) == "je") {
				if (cpu.zero)
				{
					if (segments.count(LowerCase(result.str(2))))
					{
						returnLine = lineIndex;
						addLog("(JZ/JE) Ugrás a(z) " + LowerCase(result.str(2)) + " szegmensre, mert az eredmeny nulla (ZF = 1)! ");
						lineIndex = segments[LowerCase(result.str(2))];
						continue;
					}addLog("Nem letezeik ilyen szegmens : " + LowerCase(result.str(2)));
				}
			}





			//mov, add,mul mukodik
			if (LowerCase(result.str(1)) == "mov") {
				if (cpu.registerExists(LowerCase(LowerCase(result.str(3)))) && cpu.registerExists(LowerCase(result.str(2)))) {
					cpu.mov(LowerCase(result.str(2)), LowerCase(LowerCase(result.str(3))));
					addLog(LowerCase(result.str(2)) + " regiszter helyere lett mozgatva a " + LowerCase(LowerCase(result.str(3))) + " erteke");
					continue;
				}
				try
				{
					if (cpu.registerExists(LowerCase(result.str(2)))) {
						// a stoi dob exceptiont, ha nem szamot kap stringkent
						int num = stoi(LowerCase(LowerCase(result.str(3))));
						cpu.mov(LowerCase(result.str(2)), num);
						this->logs.push_back("mov eredmenye a " + LowerCase(result.str(2)) + " regiszteren: " + to_string(num));
						continue;
					}
				}
				catch (const std::exception&) {
					addLog("Ervenytelen erteket kapott a regiszter! (Biztos szamot adtal meg?): " + LowerCase(LowerCase(result.str(3)))); continue;
				};
			}
			if (LowerCase(result.str(1)) == "add") {
				if (cpu.registerExists(LowerCase(LowerCase(result.str(3)))) && cpu.registerExists(LowerCase(result.str(2)))) {
					cpu.add(LowerCase(result.str(2)), LowerCase(LowerCase(result.str(3))));
					this->logs.push_back("add eredmenye a kovetkezo regiszterre kerult: " + LowerCase(result.str(2)));
					continue;
				}
				else
				{
					try
					{
						if (cpu.registerExists(LowerCase(result.str(2)))) {
							// a stoi dob exceptiont, ha nem szamot kap stringkent
							int num = stoi(LowerCase(LowerCase(result.str(3))));
							cpu.add(LowerCase(result.str(2)), num);
							this->logs.push_back("add eredmenye a kovetkezo regiszterre kerult: " + LowerCase(result.str(2)) + ", eredmenye: " + to_string(int(cpu.registers[LowerCase(result.str(2))].getFull())));
							continue;
						}


					}
					catch (const std::exception&) {
						this->logs.push_back("Ervenytelen regiszter cimet adtal meg (elso parameter)! : " + LowerCase(result.str(2)));
						continue;
					};
				}
			}
			if (LowerCase(result.str(1)) == "mul") {
				if (result.size() == 3)
				{
					cpu.mul(LowerCase(result.str(2)));
					addLog("Az eax regiszter erteke megszorzodott a(z) " + LowerCase(result.str(2)) + " regiszter ertekevel. A maradek az edx regiszteren van.");
					continue;
				}try
				{
					int before = int(cpu.registers[LowerCase(result.str(2))].getFull());
					if (cpu.registerExists(LowerCase(result.str(2))) && cpu.registerExists(LowerCase(LowerCase(result.str(3))))) {
						cpu.mul(LowerCase(result.str(2)), LowerCase(LowerCase(result.str(3))));
						string first = LowerCase(result.str(2));
						string second = LowerCase(LowerCase(result.str(3)));
						int firstVal = int(cpu.registers[first].getFull());
						int secondVal = int(cpu.registers[second].getFull());
						addLog(("A(z) %s regiszter erteke (%d) megszorzodott a(z) %s regiszter ertekevel (%d), az eredmenye az elso regiszterbe kerult: %d", first, to_string(before), second, to_string(secondVal), to_string(firstVal)));
					}
				}
				catch (const std::exception&) {
					addLog("Ervenytelen erteket kapott a regiszter! (Biztos szamot adtal meg?): " + LowerCase(LowerCase(result.str(3)))); continue;
				};
			}



			//sub mukodik
			if (LowerCase(result.str(1)) == "sub") {
				if (cpu.registerExists(LowerCase(LowerCase(result.str(3)))) && cpu.registerExists(LowerCase(result.str(2)))) {
					cpu.sub(LowerCase(result.str(2)), LowerCase(LowerCase(result.str(3))));
					addLog("Sub eredmenye a kovetkezo regiszterre kerult: " + LowerCase(result.str(2)) + ", eredmenye: " + to_string(int(cpu.registers[LowerCase(result.str(2))].getFull())));
					continue;
				}
				else
				{
					try
					{
						if (cpu.registerExists(LowerCase(result.str(2)))) {
							// a stoi dob exceptiont, ha nem szamot kap stringkent
							int num = stoi(LowerCase(LowerCase(result.str(3))));
							cpu.sub(LowerCase(result.str(2)), num);
							addLog("Sub eredmenye a kovetkezo regiszterre kerult: " + LowerCase(result.str(2)) + ", eredmenye: " + to_string(int(cpu.registers[LowerCase(result.str(2))].getFull())));
							continue;
						}


					}
					catch (const std::exception&) {
						this->logs.push_back("Ervenytelen regiszter cimet adtal meg (elso parameter)! : " + LowerCase(result.str(2)));
						continue;
					};
				}
			}


			//flagek implementaciojara var a cpu-ban
			if (LowerCase(result.str(1)) == "div") {
				if (cpu.registers["edx"].getFull() != 0)
				{
					addLog("Floating Point hiba! Az edx nem volt ures! Div nem lett vegrehajtva."); continue;
				}
				if (!cpu.registerExists(LowerCase(result.str(2))))
				{
					addLog("Nem letezik ilyen regiszter: " + LowerCase(result.str(2))); continue;
				}
				if (result.size() == 3)
				{
					cpu.div(LowerCase(result.str(2)));
					addLog("Az eax regiszter erteke a(z) " + LowerCase(result.str(2)) + " abszolut ertekevel lett osztva. Maradek az edx-be kerult.");
					continue;
				}

			}
			if (LowerCase(result.str(1)) == "idiv") {
				if (cpu.registers["edx"].getFull() != 0)
				{
					addLog("Floating Point hiba! Az edx nem volt ures! Div nem lett vegrehajtva."); continue;
				}
				if (!cpu.registerExists(LowerCase(result.str(2))))
				{
					addLog("Nem letezik ilyen regiszter: " + LowerCase(result.str(2))); continue;
				}
				if (result.size() == 3)
				{
					cpu.idiv(LowerCase(result.str(2)));
					addLog("Az eax regiszter erteke a(z) " + LowerCase(result.str(2)) + " valos(elojeles) ertekevel lett osztva. Maradek az edx-be kerult.");
					continue;
				}


			}
			if (LowerCase(result.str(1)) == "imul") {
				if (result.size() == 3)
				{
					cpu.imul(LowerCase(result.str(2)));
					addLog("Az eax regiszter erteke megszorzodott a(z) " + LowerCase(result.str(2)) + " regiszter ertekevel.");
					continue;
				}try
				{
					if (cpu.registerExists(LowerCase(result.str(2))) && cpu.registerExists(LowerCase(LowerCase(result.str(3))))) {
						cpu.imul(LowerCase(result.str(2)), LowerCase(LowerCase(result.str(3))));
						addLog("A(z) " + LowerCase(result.str(2)) + " regiszter erteke megszorzodott a(z) " + LowerCase(LowerCase(result.str(3))) + " regiszter ertekevel."); continue;
					}
					int num = stoi(LowerCase(LowerCase(result.str(3))));
					
					addLog("A(z) " + LowerCase(result.str(2)) + " regiszter erteke megszorzodott a(z) " + to_string(num) + " ertekkel."); continue;
				}
				catch (const std::exception&) {
					addLog("Ervenytelen erteket kapott a regiszter! (Biztos szamot adtal meg?): " + LowerCase(LowerCase(result.str(3))));
				};
			}




			//tesztelt, mukodik
			if (LowerCase(result.str(1)) == "inc") {
				if (cpu.registerExists(LowerCase(result.str(2))))
				{
					cpu.inc(LowerCase(result.str(2)));
					addLog(LowerCase(result.str(2)) + " erteke 1-el novekedett.");
					continue;
				}
				else
				{
					addLog("Nem letezik ilyen regiszter: " + LowerCase(result.str(2))); continue;
				}
			}
			if (LowerCase(result.str(1)) == "dec") {
				if (cpu.registerExists(LowerCase(result.str(2))))
				{
					cpu.dec(LowerCase(result.str(2)));
					addLog(LowerCase(result.str(2)) + " erteke 1-el csokkent.");
					continue;
				}
				else
				{
					addLog("Nem letezik ilyen regiszter: " + LowerCase(result.str(2))); continue;
				}
			}
			if (LowerCase(result.str(1)) == "neg") {
				if (cpu.registerExists(LowerCase(result.str(2))))
				{
					cpu.neg(LowerCase(result.str(2)));
					addLog("A(z) " + LowerCase(result.str(2)) + " regiszter erteke elojelett valtott.");
					continue;
				}
				else {
					addLog("Nem letezik ilyen regiszter: " + LowerCase(result.str(2))); continue;
				}
			}
			if (LowerCase(result.str(1)) == "push") {
				try {

					if (cpu.registerExists(LowerCase(result.str(2))))
					{
						addLog("Push meghivva, a stackre kerul: " + to_string(cpu.registers[LowerCase(result.str(2))].getFull()));
						cpu.pit.push(cpu.registers[LowerCase(result.str(2))]);
						continue;
					}
					else
					{
						addLog("Push meghivva, a stackre kerul: " + LowerCase(result.str(2)));
						int temp = stoi(LowerCase(result.str(2)));
						cpu.pit.push(temp);
						continue;
					}
				}
				catch (const std::exception&) {
					addLog("A push parancs csak egy regiszter erteket vagy szamot tud a verembe rakni! Kapott szam/regiszter: " + LowerCase(result.str(2))); continue;
				};
			}
			if (LowerCase(result.str(1)) == "pop") {
				try {
					if (cpu.registerExists(LowerCase(result.str(2))))
					{
						addLog("Verem tetejerol pop a regiszterbe: " + LowerCase(result.str(2)));
						cpu.pit.pop(cpu.registers[LowerCase(result.str(2))]);
						continue;
					}
					else
					{
						addLog("Verem tetejerol pop");
						cpu.pit.pop();
						continue;
					}
				}
				catch (const std::exception&) {
					addLog("A pop parancs csak regiszterbe tud erteket rakni! Kapott regiszter: " + LowerCase(result.str(2))); continue;
				};
			}
		}
		if (i >= 5)
		{
			cpu.resetFlags();
			if (LowerCase(result.str(1)) == "add") {
				pair<string, int> address = getData(LowerCase(result.str(10)), LowerCase(result.str(11)), LowerCase(result.str(12)), LowerCase(result.str(13)), cpu);
				if (cpu.registerExists(LowerCase(result.str(3))) && address.second != 0)
				{

					cpu.add(LowerCase(result.str(3)), this->addresses[address.second]);
					continue;
				}
				else
				{
					pair<string, int> firstAddress = getData(LowerCase(result.str(5)), LowerCase(result.str(6)), LowerCase(result.str(7)), LowerCase(result.str(8)), cpu);
					if (firstAddress.second != 0 && address.second != 0) {
						cpu.add(this->addresses[this->data[firstAddress.first]], this->addresses[this->data[address.first]]);
						continue;
					}
				}
				addLog("Ilyen regiszter/memoriacim nem letezik! : " + result.str(3) + ", " + result.str(9));
				continue;
			}

			pair<string, int> address = getData(LowerCase(result.str(5)), LowerCase(result.str(6)), LowerCase(result.str(7)), LowerCase(result.str(8)), cpu);
			if (LowerCase(result.str(1)) == "mov" && address.second != 0 && address.first != "ures") {
				if (cpu.registerExists(LowerCase(result.str(3))))
				{
					cpu.mov(LowerCase(result.str(3)), this->addresses[this->data[address.first]]);
					continue;
				}
				addLog("Nem letezik ilyen regiszter! : " + result.str(3));
				continue;
			}
			if (LowerCase(result.str(1)) == "sub") {
				pair<string, int> address = getData(LowerCase(result.str(10)), LowerCase(result.str(11)), LowerCase(result.str(12)), LowerCase(result.str(13)), cpu);
				if (cpu.registerExists(LowerCase(result.str(3))) && address.second != 0 && address.first != "ures")
				{

					cpu.sub(LowerCase(result.str(3)), this->addresses[address.second]);
					continue;
				}
				else
				{
					pair<string, int> firstAddress = getData(LowerCase(result.str(5)), LowerCase(result.str(6)), LowerCase(result.str(7)), LowerCase(result.str(8)), cpu);
					if (firstAddress.second != 0 && firstAddress.first != "ures" && address.second != 0 && address.first != "ures") {
						cpu.sub(this->addresses[this->data[firstAddress.first]], this->addresses[this->data[address.first]]);
						continue;
					}
				}
				addLog("Ilyen regiszter/memoriacim nem letezik! : " + result.str(3) + ", " + result.str(9));
				continue;
			}
			if (LowerCase(result.str(1)) == "push") {
				pair<string, int> address = getData(LowerCase(result.str(3)), LowerCase(result.str(4)), LowerCase(result.str(5)), LowerCase(result.str(6)), cpu);
				if (address.second != 0 && address.first != "ures")
				{
					cpu.pit.push(static_cast<int&>(this->addresses[this->data[address.first]]));
				}
			}
			if (LowerCase(result.str(1)) == "pop") {
				pair<string, int> address = getData(LowerCase(result.str(3)), LowerCase(result.str(4)), LowerCase(result.str(5)), LowerCase(result.str(6)), cpu);
				if (address.second != 0 && address.first != "ures")
				{
					cpu.pit.pop(this->addresses[this->data[address.first]]);
				}
			}
			if (LowerCase(result.str(1)) == "div") {
				pair<string, int> firstAddress = getData(LowerCase(result.str(5)), LowerCase(result.str(6)), LowerCase(result.str(7)), LowerCase(result.str(8)), cpu);
				if (address.second != 0 && address.first != "ures")
				{
					cpu.div(this->addresses[this->data[firstAddress.first]]);
					continue;
				}addLog("Ilyen memoriacim nem letezik! : " + result.str(2));
			}
			if (LowerCase(result.str(1)) == "neg" ) {
				pair<string, int> address = getData(LowerCase(result.str(3)), LowerCase(result.str(4)), LowerCase(result.str(5)), LowerCase(result.str(6)), cpu);
				if (address.second != 0 && address.first != "ures")
				{
					cpu.neg(this->addresses[this->data[address.first]]);
				}
			}
			if (LowerCase(result.str(1)) == "dec" ) {
				pair<string, int> address = getData(LowerCase(result.str(3)), LowerCase(result.str(4)), LowerCase(result.str(5)), LowerCase(result.str(6)), cpu);
				if (address.second != 0 && address.first != "ures")
				{
					cpu.dec(this->addresses[this->data[address.first]]);
				}
			}
			if (LowerCase(result.str(1)) == "inc" ) {
				pair<string, int> address = getData(LowerCase(result.str(3)), LowerCase(result.str(4)), LowerCase(result.str(5)), LowerCase(result.str(6)), cpu);
				if (address.second != 0 && address.first != "ures")
				{
					cpu.inc(this->addresses[this->data[address.first]]);
				}
			}

			if (LowerCase(result.str(1)) == "mul") {
				pair<string, int> firstAddress = getData(LowerCase(result.str(5)), LowerCase(result.str(6)), LowerCase(result.str(7)), LowerCase(result.str(8)), cpu);
				if (address.second != 0 && address.first != "ures")
				{
					cpu.mul(this->addresses[this->data[firstAddress.first]]);
					continue;
				}addLog("Ilyen memoriacim nem letezik! : " + result.str(2));
			}
			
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
*/