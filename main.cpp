
#include<iostream>
#include "string"
#include"vector"
#include"regex"
#include"map"
#include "assemblysimulator/cpu.h"
#include "compiler.h"
#include "LineProcessor.h"
#include "Ram.h"



//windows muveletek
//#define WIN32_LEAN_AND_MEAN
//#define NOMINMAX
//#include "windows.h"
//#include "commdlg.h"



//imgui extensions
#include<imgui.h>
#include"imgui_impl_glfw.h"
#include"imgui_impl_opengl3.h"
#include"imgui_stdlib.h"




//opengl+glad extensions
#include "Libraries/include/glad/glad.h"
#include "Libraries/include/GLFW/glfw3.h"

using namespace ImGui;
using namespace std;
LineProcessor lineProcessor = LineProcessor();

cpu sys = cpu();
//Compiler compiler = Compiler();
string kod = "";
bool processing = false;
vector<string>lines = vector<string>();

int main() {

	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(1000, 600, "Assembly Simulator", NULL, NULL);

	if (window == NULL)
	{
		cout << "A programot nem sikerult elinditani" << endl;
		glfwTerminate();
		return 0;
	}

	glfwMakeContextCurrent(window);



	IMGUI_CHECKVERSION();
	CreateContext();
	ImGuiIO& io = GetIO();
	//(void)io;
	StyleColorsDark();
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330");




	//TBA uj kezdoszoveg a lineprocessorban

	//compiler.addLog("Udvozollek!");
	//compiler.addLog("Ez az AssemblySzimulator, amit arra terveztek, hogy egyszeruen");
	//compiler.addLog("es konnyen ertelmezhetoen bemutassa az x86 Intel Assembly mukodeset.");
	//compiler.addLog("Fontos tudnivalok:");
	//compiler.addLog("A foglalt memoriablokkokra a cimzesi forma: eltolas[bazis][skala*index]");
	
	//compiler.addLog("Pelda: ADAT1 DD 8, ADAT1 memoriacim-erteke: 4, ezutan ADAT2 DD 13, ADAT2 memoriacim-erteke: 8");
	//compiler.addLog("Operandusai: ELTOLAS: memoriacim, BAZIS regiszter, memoriacim neve vagy szam, SKALA: szam, INDEX: regiszter, memoriacim vagy szam");
	
	while (!glfwWindowShouldClose(window)) {

		float x = GetIO().DisplaySize.x;
		float y = GetIO().DisplaySize.y;

		//imgui + opengl init
		glfwPollEvents();

		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		NewFrame();


		ImGuiWindowFlags flags =
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoResize;


		SetNextWindowSize(ImVec2(600, -1));
		SetNextWindowPos(ImVec2(GetIO().DisplaySize.x - 200, 0));

		//TODO
		// a windows-native filemuveletek nem mukodnek/conflictokat okoznak
		//at kell terni az ImGuiDialog-ra kesobbi buildeken,
		// amitol platformfuggetlen is lesz a szoftver.
		// https://github.com/aiekick/ImGuiFileDialog



		
	

		
		// regiszterek tartalma
		SetNextWindowPos(ImVec2(0, 0));
		SetNextWindowSize(ImVec2(float(x * 0.25), float(y*0.25)));
		Begin("Regiszterek", nullptr, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_AlwaysHorizontalScrollbar | ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoResize); {
			Text("Regiszterek: ");
			Separator();
			for (auto& pair : sys.registers)
			{
				const std::string& name = pair.first;
				Register& val = pair.second;
				ImGui::SameLine();
				BeginChild(
					name.c_str(),
					ImVec2(150, 100),
					true
					//,ImGuiWindowFlags_NoScrollbar
				);

				Text(name.c_str());
				Separator();
				Text("Ertek: %d", val.getFull());

				EndChild();
				ImGui::SameLine();
			}
		} End();
		
		
		Spacing();
		// verem tartalma
		Text("Verem: ");
		Separator();
		SetNextWindowPos(ImVec2(0, float(y*0.25)));
		SetNextWindowSize(ImVec2(float(x * 0.25), float(y*0.25)));
		Begin("Verem", nullptr, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_AlwaysHorizontalScrollbar | ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoMove | 
			ImGuiWindowFlags_NoResize); {
			Text("Verem: ");
			Separator();
			BeginChild(
				"verem_teteje",
				ImVec2(145, 90),
				true
				//ImGuiWindowFlags_NoScrollbar
			);
			Text("Verem Teteje");
			EndChild();
			ImGui::SameLine();
			for (unsigned int i = sys.getStack().size() - 1; 0 < i; i--)
			{

				string name = to_string(i) + ". hely";
				BeginChild(
					name.c_str(),
					ImVec2(140, 95),
					true
					//ImGuiWindowFlags_NoScrollbar
				);
				ImGui::SameLine();

				Text(name.c_str());
				Separator();
				Text("Ertek: %d", sys.pit[i]);

				EndChild();
				ImGui::SameLine();
			}

			BeginChild(
				"verem_alja",
				ImVec2(145, 90),
				true
				//ImGuiWindowFlags_NoScrollbar
			);
			Text("Verem Alja");
			EndChild();

		}End();

		// memoriacimek
		SetNextWindowPos(ImVec2(0, float(y*0.5)));
		SetNextWindowSize(ImVec2(float(x * 0.25), float(y * 0.25)));
		Begin("Memoriacimek", nullptr, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_AlwaysHorizontalScrollbar | ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoResize); {
			Text("Memoriacimek: ");
			Separator();
			
			for (auto& pair : sys.memory)
			{
				const std::string& name = to_string(pair.first);
				int val = pair.second.getNumerical();
				ImGui::SameLine();
				BeginChild(
					name.c_str(),
					ImVec2(145, 90),
					true
					//,ImGuiWindowFlags_NoScrollbar
				);

				Text(name.c_str());
				Separator();
				Text("Ertek: %d", val);

				EndChild();
				ImGui::SameLine();
			}
		} End();


		// felhasznalo altalt definialt valtozok
		SetNextWindowPos(ImVec2(0, float(y * 0.75)));
		SetNextWindowSize(ImVec2(float(x * 0.25), float(y * 0.25)));
		Begin("Valtozok", nullptr, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_AlwaysHorizontalScrollbar | ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoResize); {
			Text("Valtozok: ");
			Separator();
			
			for (auto& pair : sys.variables)
			{
				const std::string& name = pair.first;
				int val = pair.second.getNumerical();
				ImGui::SameLine();
				BeginChild(
					name.c_str(),
					ImVec2(145, 90),
					true
					//,ImGuiWindowFlags_NoScrollbar
				);

				Text(name.c_str());
				Separator();
				Text("Ertek: %d", val);

				EndChild();
				ImGui::SameLine();
			}
		} End();
		









		SetNextWindowPos(ImVec2(float(x * 0.25), 0));
		SetNextWindowSize(ImVec2(float(x * 0.75), float(y * 0.7)));
		Begin("Editor", nullptr, flags + ImGuiWindowFlags_NoScrollbar + ImGuiWindowFlags_NoScrollWithMouse);

		InputTextMultiline("##", &kod, ImVec2(x * 0.72, y * 0.575));
		if (Button("Ures lap")) {
			lineProcessor.clearLog();
			lineProcessor.addLog("Uj ures lap!");
			kod = "";
			sys = cpu();
		}
		ImGui::SameLine();
		if (Button("Kod forditas"))
		{
			lineProcessor.processAllLines(kod, sys);
			//compiler.compile(kod, sys);
		}
		Spacing();
		Text("A program soronkenti forditasa a 'Main'-tol:");
		ImGui::SameLine();
		if (Button("Kovetkezo sor"))
		{
			if (!processing)
			{
				 lines = lineProcessor.formLinesVector(kod);
				lineProcessor.findSegments(lines);
				lineProcessor.setCurrentLine(lineProcessor.getMainSegmentLine());
				lineProcessor.declareData(lines, sys);
				if (lineProcessor.getCurrentLine() == -1) {
					lineProcessor.addLog("Nincs main szegmens a kodban, nem lehet elinditani a programot!");
				
				}
				processing = true;
			}
			if (lineProcessor.getCurrentLine() < lines.size() && lineProcessor.getCurrentLine() != -1)
			{
				lineProcessor.nextLine();
				lineProcessor.processSingleLine(lines[lineProcessor.getCurrentLine()], sys);
			}
			
		}
		ImGui::SameLine();
		if (Button("Forditas ujra"))
		{
			lines = vector<string>();
			processing = false;
			lineProcessor.clearLog();
			lineProcessor.addLog("A program ujrainditva, a regiszterek, verem, memoriacimek es valtozok alapertelmezett erteket kaptak.");
		}
		End();
		

		SetNextWindowPos(ImVec2(float(x * 0.25), float(y * 0.7)));
		SetNextWindowSize(ImVec2(float(x * 0.75), float(y * 0.3)));
		Begin("Uzenetek", nullptr, flags);
		BeginChild("Scroll Bar",
			ImVec2(0, 0),
			false,
			ImGuiWindowFlags_AlwaysVerticalScrollbar);
		for (int i = 0; i < lineProcessor.getLogs().size(); i++)
		{

			TextWrapped(lineProcessor.getLogs()[i].c_str());

			Spacing();
		}
		EndChild();
		End();









		//felette osszerakta az ui-t, end befejezi a "rajzolast", render backbufferbe rakja,
		//swapbuffers kicsereli a frontbuffert a backbufferrel
		

		Render();
		ImGui_ImplOpenGL3_RenderDrawData(GetDrawData());
		glfwSwapBuffers(window);


	}






	//ha a program vegez, bezarja magat es az eroforrasait
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();


	//sok DestroyContext van a program eleresi koreben, muszaly kifejezetten az ImGui kontextus
	ImGui::DestroyContext();



	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}