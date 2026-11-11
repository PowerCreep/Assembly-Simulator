
#include<iostream>
#include "string"
#include"vector"
#include"regex"
#include"map"
#include "assemblysimulator/cpu.h"
#include "compiler.h"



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


cpu sys = cpu();
Compiler compiler = Compiler();
string kod = "";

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




	compiler.addLog("Udvozollek!");
	compiler.addLog("Ez az AssemblySzimulator, amit arra terveztek, hogy egyszeruen");
	compiler.addLog("es konnyen ertelmezhetoen bemutassa az x86 Intel Assembly mukodeset.");
	compiler.addLog("Fontos tudnivalok:");
	compiler.addLog("A foglalt memoriablokkokra a cimzesi forma: eltolas[bazis][skala*index]");
	
	compiler.addLog("Pelda: ADAT1 DD 8, ADAT1 memoriacim-erteke: 4, ezutan ADAT2 DD 13, ADAT2 memoriacim-erteke: 8");
	//compiler.addLog("Operandusai: ELTOLAS: memoriacim, BAZIS regiszter, memoriacim neve vagy szam, SKALA: szam, INDEX: regiszter, memoriacim vagy szam");
	compiler.addLog("Minden operandusra szukseg van a helyes cimzeshez, pelda: 4[0][0*4] az ADAT1-ben tarolt ertek (8)");
	compiler.addLog("Masodik pelda: 4[4][0*1] ADAT2-ben tarolt ertek: (13)");
	compiler.addLog("Probald ki!");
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

		/*
		SetNextWindowSize(ImVec2(x, y * 0.005));
		SetNextWindowPos(ImVec2(0, 0));

		Begin("menu", nullptr, ImGuiWindowFlags_MenuBar + ImGuiWindowFlags_NoMove + ImGuiWindowFlags_NoTitleBar + ImGuiWindowFlags_NoResize );

		if (BeginMenuBar())
		{
			if (BeginMenu("File"))
			{
				if (MenuItem("Open")) {
					char filename[MAX_PATH] = { 0 };

					OPENFILENAMEA ofn = { 0 };
					ofn.lStructSize = sizeof(ofn);
					ofn.hwndOwner = nullptr;
					ofn.lpstrFilter = "All Files\0*.*\0";
					ofn.lpstrFile = filename;
					ofn.nMaxFile = MAX_PATH;
					ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST;

					if (GetOpenFileNameA(&ofn))
						compiler.addLog("File successfully loaded!");
				}
				if (MenuItem("Save")) {
					compiler.addLog("File saved!");
				}

				ImGui::EndMenu();
			}
			EndMenuBar();
		}

		End();*/

		// regiszterek blokkjait tároló sáv
		SetNextWindowPos(ImVec2(0, 0));
		SetNextWindowSize(ImVec2(x * 0.25, y));

		Begin("stats", nullptr, flags);
		/*BeginChild("##",
			ImVec2(0, 0),
			false,
			ImGuiWindowFlags_AlwaysVerticalScrollbar);
		EndChild();*/
		Text("Regiszterek: ");
		Separator();
		// regiszterek tartalma
		for (auto& pair : sys.registers)
		{
			const std::string& name = pair.first;
			Register& val = pair.second;
			BeginChild(
				name.c_str(),
				ImVec2(0, 50),
				true,
				ImGuiWindowFlags_NoScrollbar
			);

			Text(name.c_str());
			Separator();

			Text("Ertek: %d", val.getFull());

			EndChild();
			Spacing();
		}
		Spacing();
		// verem tartalma
		Text("Verem: ");
		Separator(); 
		BeginChild(
			"verem_teteje",
			ImVec2(0, 50),
			true,
			ImGuiWindowFlags_NoScrollbar
		);
		Text("Verem teteje");
		EndChild();
		for (unsigned int i = sys.getStack().size() - 1; 0 < i; i--)
		{
			
			string name = to_string(i) + ". hely";
			BeginChild(
				name.c_str(),
				ImVec2(0, 50),
				true,
				ImGuiWindowFlags_NoScrollbar
			);

			Text(name.c_str());
			Separator();
			Text( "Ertek: %d", sys.pit[i]);

			EndChild();
			Spacing();
		}
		BeginChild(
			"verem_alja",
			ImVec2(0, 50),
			true,
			ImGuiWindowFlags_NoScrollbar
		);
		Text("Verem Alja");
		EndChild();
		Spacing();
		End();


		SetNextWindowPos(ImVec2(x * 0.25, 0));
		SetNextWindowSize(ImVec2(x * 0.75, y * 0.7));
		Begin("Editor", nullptr, flags + ImGuiWindowFlags_NoScrollbar + ImGuiWindowFlags_NoScrollWithMouse);

		InputTextMultiline("##", &kod, ImVec2(x * 0.72, y * 0.575));
		if (Button("Ures lap")) {
			compiler.clearLog();
			compiler.addLog("Uj ures lap!");
			kod = "";
			sys = cpu();
		}
		if (Button("Kod forditas"))
		{
			compiler.compile(kod, sys);
		}
		End();


		SetNextWindowPos(ImVec2(x * 0.25, y * 0.7));
		SetNextWindowSize(ImVec2(x * 0.75, y * 0.3));
		Begin("Uzenetek", nullptr, flags);
		BeginChild("Scroll Bar",
			ImVec2(0, 0),
			false,
			ImGuiWindowFlags_AlwaysVerticalScrollbar);
		for (int i = 0; i < compiler.getLog().size(); i++)
		{

			TextWrapped(compiler.getLog()[i].c_str());

			Spacing();
		}
		EndChild();
		End();









		//felette osszerakta az ui-t, end befejezi a "rajzolast", render backbufferbe rakja,
		//swapbuffers kicsereli a frontbuffert a backbufferrel
		//több "render" van a program eleresi koreben, scope nelkul "ambiguous"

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