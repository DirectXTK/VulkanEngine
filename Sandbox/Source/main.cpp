#define DEMO_FEATURES
#include  "../Examples/Testing/CollisionTestingLayer.h"
#include  "../Examples/Testing/GUITesting.h"
#include "../Examples/Testing/TestingLayer.h"
#include "../Examples/Testing/AnimationTestingLayer.h"
#include "../Examples/Testing/ExampleMenu.h"
#include "../Examples/Testing/MultiThreadingLayer.h"
#include "../Examples/Testing/DLLLoadingLayer.h"
#include "../Examples/Testing/FontTestingLayer.h"
#include "../Examples/Testing/ApplicationGUITestingLayer.h"

int main() {

	ApplicationSpecs specs{};
	specs.WindowTitle = "Example";
	specs.WindowHeight = 800;
	specs.WindowWidth = 800;
	specs.ClearColor = { 0.5f,0.5f,0.5f,1.0f };
	specs.RendererDebugging = false;
	specs.IsWindowResizable = false;
	specs.ApplicationVersion = 0.001f;
	specs.AppDebugging = false;
	Application::InitApplication(specs);
	Application::AddLayer<ApplicationGUITestingLayer>();
	
	Application::Run();
	


    return 1;
}
