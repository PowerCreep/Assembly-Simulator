	#pragma once
#include "regex"
#include "string.h"
#include <cpu.h>

using namespace std;
//Ez az osztaly felelos a sorok feldolgozasaert.
//A feldolgozas Regex hasznalataval tortenik, ehhez az osztaly tarol egy vector-t ami tartalmazza
// az utasitasok tipusait (0-1-2 op, szegmensnevek stb)



class LineProcessor {
protected:
	//Tarolja a regex mintakat, amikkel fel lehet ismerni a beerkezo sorokban az utasitasokat,
	//szegmenseket, deklaraciokat, stb. A tarolt mintak: 
	//[0]: 0 argumentumos utasítások, pl "ret", "hlt", stb
	//[1]: 1 argumentumos utasítások, pl "inc eax", "dec ebx", stb
	//[2]: 2 argumentumos utasítások, pl "mov eax, 5", "add ebx, ecx", stb
	//[3]: ".név" formatumu szegmensek
	//[4]: "név:" formatumu szegmensek
	//[5]: 1 argumentumos utasítások, amik memóriacímeket használnak, pl "mov eax, [ebx+4*ecx]", "add [eax], ebx", stb
	//[6]: 2 argumentumos utasítások, amik memóriacímeket használnak, pl "mov [eax], ebx", "add [ebx+4*ecx], edx", stb
	vector<regex> commandPatterns;
	
	vector<regex> memoryPatterns;
	vector<string> logs;
	map<string, int > data;
	map<string, int> segments;
	int currentLine;
public:
	LineProcessor();
	~LineProcessor();
	bool segmentExists(string name);
	bool isAddress(string name);
	

	
	void processSingleLine(string line, cpu& cpu);
	void processAllLines(string lines, cpu& cpu);



	/* Megkeresi a kapott sorban, hogy vannak-e benne aritmetikai utasitasok,
	ha igen akkor meghivja az adott aritmetikai utasitast, pl add, sub stb.
	* 
	* Tarolt parancosk:
	* 
	processSingleLine hivja, hogy el legyenek kulonitve szepen a parancsok keresese
	*/
	bool callArithmeticCommands(vector<string> command, cpu& cpu);

	/* Megkeresi a kapott sorban, hogy vannak-e benne programvezerlesi utasitasok,
	ha igen akkor meghivja az adott programvezerlesi utasitast, pl jmp, call stb.
	* 
	* Tarolt parancosk:
	* 
	processSingleLine hivja, hogy el legyenek kulonitve szepen a parancsok keresese
	*/
	bool callProgramCommands(vector<string> command, cpu& cpu);

	/* Megkeresi a kapott sorban, hogy vannak-e benne seged utasitasok
	* 
	* Tarolt parancosk:
	* 
	processSingleLine hivja, hogy el legyenek kulonitve szepen a parancsok keresese
	*/
	bool callUtilCommands(vector<string> command, cpu& cpu);

	
	
	
	
	
	
	/*Feldolgozza a kapott sort, visszaadja string vektorban az elemeit
	Index elemei:
	*/
	vector<string> lineToVector(string line);

	bool canStoI(string str);

	vector<string> getLogs();
	void clearLog();
	void addLog(string log);

	string toLowerCase(string str);

	pair<int, string> ItoBinary(int num);
	int BinaryToI(string binary);
	int BinaryToI(int binary);
	vector<string> formLinesVector(string code);
	void findSegments(vector<string> lines);
};




 
