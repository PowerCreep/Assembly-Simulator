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
	vector<regex> commandPatterns;

	vector<string> logs;
	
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

	vector<string> getLogs();
	void clearLog();
	void addLog(string log);
	int getCurrentLine();
	void nextLine();
	void setCurrentLine(int line);
	static bool canStoI(string str);
	string removeBrackets(string str);
	string toLowerCase(string str);
	void findSegments(vector<string> lines);
	int getMainSegmentLine();
	string nextSegment(string name);


	/*Feldolgozza a kapott sort, visszaadja string vektorban az elemeit
	Index elemei:
	*/
	vector<string> lineToCommand(string line);
	
	


	

	

	pair<int, string> ItoBinary(int num);
	int BinaryToI(string binary);
	int BinaryToI(int binary);
	vector<string> formLinesVector(string code);
	
	static int toAddress(string str, cpu cpu3);

	void declareData(vector<string> lines, cpu sys);

	
	
};




 
