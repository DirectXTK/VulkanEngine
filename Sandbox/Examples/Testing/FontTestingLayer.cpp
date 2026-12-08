#include "FontTestingLayer.h"
#include "DefaultCameraControlls.h"
FontTestingLayer::FontTestingLayer(): Layer("FontTestingLayer")
{
}

void FontTestingLayer::OnCreate()
{
	GUIRenderer* guiRenderer= Application::GetGUIRenderer();
	//guiRenderer->SetFont("",46);
	//Application::m_AssetManager.LoadAsset(fontatlas, AssetType::TEXTURE, "FONTAtlas");
	Application::GetApplication()->m_FontSystem->LoadTrueTypeFont("EngineResources/Fonts/Daydream.ttf");
	m_Fonts[0] = Application::GetApplication()->m_FontSystem->LoadFontNotSet();
	Application::GetApplication()->m_FontSystem->LoadTrueTypeFont("EngineResources/Fonts/JetBrainsMono-Bold.ttf");
	m_Fonts[1] = Application::GetApplication()->m_FontSystem->LoadFontNotSet();
	Application::GetApplication()->m_FontSystem->LoadTrueTypeFont("EngineResources/Fonts/LoveBox-VmXy.ttf");
	m_Fonts[2] = Application::GetApplication()->m_FontSystem->LoadFontNotSet();
	Application::GetApplication()->m_FontSystem->LoadTrueTypeFont("EngineResources/Fonts/Paintingwithchocolate-K5mo.ttf");
	m_Fonts[3] = Application::GetApplication()->m_FontSystem->LoadFontNotSet();
	Application::GetRender()->SetFont(m_Fonts[0]);
	//Application::m_Renderer->SetCurrentFont(fontatlas);
}

void FontTestingLayer::OnUpdate(double DeltaTime)
{
	Renderer* renderer = Application::GetRenderer();
	DefaultCameraControlls(Application::GetCurrentCamera());

	for(uint32_t i=0;i < 1000;i++)
		renderer->DrawQuad({ 0.01f*i,0.0f,0.0f }, { 1.0f,1.0f,1.0f,1.0f }, { 0.1f,0.1f }, 0);

}
void FontTestingLayer::OnRender(double deltime){

}
void FontTestingLayer::OnGUI()
{
	static char Buffer[255];
	static char Buffer1[255]{"THIS IS FOR THE HOOORDE."};
	static char Buffer2[255]{"MAY THE ODDS BE EVER IN YOUR FAVOR!"};
	static bool Init{ true };
	if (Init) {
		Init = false;
		Buffer[0] = 'A';
		Buffer[1] = 'A';
		Buffer[2] = 'A';
		Buffer[3] = 'A';


	}
	//somehow th text hinting disapperas when adding more text to the input text
	static Float2 Pos{ -0.99f,-0.99f };
	Renderer* renderer = Application::GetRenderer();
	GUIRenderer* guiRenderer = Application::GetGUIRenderer();
	static float FontSize{ 16.f };
	Application::GetRender()->SetFont(m_Fonts[3],FontSize,{1.0f,0.0f,0.0f,1.0f});
	//Application::GetRender()->SetFont(Asset<Font>(),FontSize,{1.0f,0.0f,0.0f,1.0f});


	guiRenderer->Text("FontSize", std::to_string(guiRenderer->GetFontSize()), { -0.5f,0.0f }, { 1.0f,1.0f,1.0f,1.0f }, { 0.1f,0.05f });
	//guiRenderer->Button("makt", "GALVA MAKT YRA", { 0.0f,0.0f }, { 1.0f,1.0f,1.0f,1.0f }, { 0.1f,0.1f });
	static float number{ 0.1f };
	GUI::BorderStyle BorderStyle{sizeof(GUI::BorderStyle)};


	BorderStyle.BorderColor = { 0.0f,0.0f,1.0f,1.0f };
	BorderStyle.BackGroundColor = { 0.0f,0.0f,0.7f,1.0f };
	BorderStyle.BorderWidth = 0.007f;

	

	guiRenderer->Text("FrameTime",std::to_string(Application::GetDeltaTime()),{-0.8f,-0.8f},{0.0f,0.0f,0.0f,1.0f},{0.1f,0.1f});

	guiRenderer->PushStyle(GUI::Style::BORDER, &BorderStyle);
	guiRenderer->Slider("Slider", &FontSize, { 0.0f,0.0f },{1.0f,1.0f,1.0f,1.0f}, { 0.1f,0.1f }, 1.0f,{0.0f,100.f},1);
	guiRenderer->InputText("Mkat", Buffer, ARRAYSIZE(Buffer), { 0.0f, -0.5f },{0.5f,0.1f});
	guiRenderer->PopStyle();
	
	guiRenderer->Panel("BookPanel",{0.0f,.0f},{0.1f,1.0f,1.0f,1.0f},{0.3f,0.5f},0,true,true);
	float offset{};
	for(uint32_t i=0 ;i <10 ;i++){
		//WORKING HERE CURRENTLY OR SCROLLABLE PANELS.think of a clipping solution
	//	guiRenderer->Text("TEXT1"+std::to_string(i), Buffer1,  { 0.0f, 0.0f+offset },{1.0f,1.0f,1.0f,1.0f},{0.9f,0.1f});
		//guiRenderer->Text("TEXT2"+std::to_string(i), Buffer2, { 0.0f, 0.4f+offset },{1.0f,1.0f,1.0f,1.0f},{0.9f,0.1f});
		offset=0.8f*(i+1);
	}
		guiRenderer->Text("TEXT2", Buffer2, { 0.0f, 0.4f },{1.0f,1.0f,1.0f,1.0f},{0.9f,0.2f});
		guiRenderer->Text("TEXT23", Buffer1, { 0.0f, -0.8f },{1.0f,1.0f,1.0f,1.0f},{0.9f,0.2f});
		guiRenderer->Button("BLITZ","BLITZ",{0.0f,0.0f},{1.0f,0.0f,0.0f,1.0f},{0.1f,0.1f},MouseCodes::LEFT,0,true);
		guiRenderer->Button("BLITZ","BLITZ",{0.0f,-2.0f},{0.0f,1.0f,0.0f,1.0f},{0.1f,0.1f},MouseCodes::LEFT,0,true);
	guiRenderer->InputText("Mkat2", Buffer, ARRAYSIZE(Buffer), { 0.0f, -0.5f },{0.5f,0.1f});


	guiRenderer->EndPanel();
	
	
	guiRenderer->Slider("Slider1", &FontSize, { 0.5f,0.0f },{1.0f,1.0f,1.0f,1.0f}, { 0.1f,0.1f }, 0.01f, {0.0f,100.f});
	guiRenderer->Slider("ldwad", &FontSize, { 0.5f,0.5f },{1.0f,1.0f,1.0f,1.0f}, { 0.1f,0.1f }, 1.0f, {0.0f,100.f});
	
	static float TestNumber{ -1.0f };
	guiRenderer->Slider("Test123", &TestNumber, { 0.0f,0.5f },{1.0f,1.0f,1.0f,1.0f}, { 0.1f,0.1f }, 1.0f, {0.0f,100.f});
	guiRenderer->Text("Number",std::to_string(Application::GetAssetCount(AssetType::FONT)),{-0.5f,0.5f},{0.0f,0.0f,0.0f,1.0f},{0.1f,0.1f});
	guiRenderer->Text("Number",std::to_string(Application::GetAssetCount(AssetType::TEXTURE)),{-0.5f,0.8f},{0.0f,0.0f,0.1f,1.0f},{0.1f,0.1f});

	//guiRenderer->Text("Number",std::to_string(Application::m_AssetManager.GetAsset<Font>(Core::GetStringHash("Font46")).GetRefCount()),{-0.5f,0.4f},{0.0f,0.0f,0.0f,1.0f},{0.1f,0.1f});

	Application::GetRender()->SetFont(m_Fonts[1],14,{0.0f,0.0f,0.0f,1.0f});


	//m_FontSystem->PopStyle();

	//Application::m_Renderer->DrawOutline({ 0.45f,0 .525f }, { 0.5f,0.05f }, { 1.0f,1.0f,1.0f,1.0f }, 0.001f);
}

void FontTestingLayer::OnDestroy()
{
}
