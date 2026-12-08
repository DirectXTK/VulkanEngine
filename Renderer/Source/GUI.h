#pragma once
#include "AppCore.h"
#include "Event.h"
#include "GUIStyles.h"
#define GUI_HEADER
class Application;
class FontSystem;
enum class DropDownMenuItemType{NONE,TEXT,INPUTTEXT,CHECKBOX};
struct DropDowmMenuCustomSpecs{
	//0 means unlimited.
	uint32_t maxSelectedCheckBoxes{0};
};
class GUIRenderer
{
public:
	GUIRenderer(Application* app, bool SaveState);
	void BeginGUI();

	void Panel(const std::string& ID, Float2 Position, Float4 Color, Float2 Size, GUUID TextureHandle = 0, bool Dragable = false,bool scrollable = false);



	bool Button(const std::string& ID, const std::string& Text, Float2 Position, Float4 Color, Float2 Size, MouseCodes mousecode = MouseCodes::LEFT, GUUID TextureHandle = 0, bool SaveState = true, bool Dragable = false, bool** IsPressed = nullptr);


	void Text(const std::string& strID, const std::string& Text, Float2 Position, Float4 Color, Float2 Size);

	void Slider(const std::string& strID, float* number,const Float2& Position,const  Float4& color, const Float2& Size,const  float SlideAmount,const  Float2& MinMax,const  uint32_t DecimalPlaces=3);
	void Slider(const std::string& strID, int* number,const  Float2& Position,const Float4& color ,const Float2& Size,const  float SlideAmount=0.01f);

	void Quad(const Float2& position,const Float2& size,const Float4& color,GUUID textureID=0);

	//returns true if checkbox is currently checked
	bool CheckBox(const std::string& id,const Float2& position,const Float2& size,const Float4& color,GUUID customCheckBoxTexture = 0,bool disableTurningOn= false,void(*OnClickCallback)(bool,void*) = nullptr,void* customCallbackData = nullptr);

	void InputText(const char* ID,const char* Buffer, uint64_t BufferSize, Float2 Position, Float2 Size,bool scrollable = false);

	//Applies this only to the next object/item.Size is dependent on on char count and font size.
	void Tooltip(const std::string& tooltip,const Float2& maxSize,const Float2& posOffset={0.0f,0.0f},const Float4& backGroundColor={0.0f,0.0f,0.0f,0.0f},const Float4& borderColor={0.0f,0.0f,0.0f,0.0f},GUUID id =0);

	//returns true if drop down menu is extended
	bool DropDownMenu(const std::string& strID,  Float2 position, Float4 color, Float2 size,DropDowmMenuCustomSpecs* specs = nullptr);
	//returns according to itemType like for checkbox returns true if checked.
	bool DropDownMenuItem(const std::string& strID,const Float2& offset,const Float4& color,const Float2& size,const DropDownMenuItemType& type=DropDownMenuItemType::TEXT);

	void EndPanel();

	void PushStyle(const GUI::Style& style,void* Data);

	void PopStyle();


	bool IsObjectHovered(GUUID objID);
	bool IsObjectHovered(const std::string& strID);
	bool IsObjectHovered(const Float2& objPos,const Float2& size);
	
	uint32_t GetFontSize();

	void EndGUI();

	//BackEnd function used to clear hash maps
	void ResetGUIData();

	~GUIRenderer();
protected:
	void OnEvent(Event& event);
	void OnKeyBoardEvent(KeyBoardEvent& event);
	void OnMouseEvent(MouseEvent& event);
	void OnInputTextEvent(InputTextEvent& event);
private:
	void DrawBorder(const Float2& Position, const Float2& Size, const Float4& BorderColor, const Float4& BackGroundColor,float BorderWidth);
	void ReapplyStyles(const GUI::Style& removedStyle);

	void ApplyCurrentStyles( Float2& position, Float2& size, Float4& color,GUUID id =0);

	//returns offset for current line is more characters are added
	uint32_t UpdateLineStarts(std::vector<uint64_t>& lineStarts,const char* buffer,uint64_t bufferSize,uint64_t arrowPosition);
	//returns false if rendering should be skipped altogether
	void ApplyPanelPositionAndScale(Float2& position,Float2& size,Float2* boundingBoxOffset);

	void DrawTooltips();
	friend Application;

	Application* m_Application{};
	struct PanelData {
		Float2 Position{};
		//Used for scrolling
		Float2 LogicalPosition{};
		Float2 Size{};
		GUUID ID{};
		bool Scrollable{false};
		PanelData* pParent{};
		Float2 Offset{};
		Float2 ScrollableMinItemPos{std::numeric_limits<float>::max(),std::numeric_limits<float>::max()};
		Float2 ScrollableMaxItemPos{std::numeric_limits<float>::lowest(),std::numeric_limits<float>::lowest()};
	};
	struct ButtonData {
		bool IsPressed{ false };
		Float2 DragPosition{};
		float LastClicked{};
	};
	struct SliderData {
		bool IsClicked{false};
		float MousePosChange{};
	};
	struct InputTextData{
		int64_t ScrollYIndex{};
		//shows which line starts where.
		std::vector<uint64_t> LineStarts{};
	};
	struct CheckBoxData{
		bool IsClicked{false};
	};
	struct DropDownMenuData{
		bool IsExtended{false};
		Float2 pos{};
		Float2 size{};
		Float2 offset{};
		//max number of selection .0- means all
		uint32_t selectionCount{};
		uint32_t currentlySelected{0};
	};

	void CalculateInputTextScrollYIndex(GUIRenderer::InputTextData& data,InputTextEvent& event);
	Float2 CalculateRecSizeWithText(const char* str,uint32_t strSize,const Float2& initSize);



	std::unordered_map<std::string, ButtonData> m_Buttons{};
	std::unordered_map<std::string, PanelData> m_Panels{};
	std::unordered_map<std::string, SliderData> m_Sliders{};
	std::unordered_map<std::string, CheckBoxData> m_CheckBoxes{};
	std::unordered_map<GUUID, InputTextData> m_InputTextData{};
	std::unordered_map<GUUID, DropDownMenuData> m_DropDownMenu{};

	bool m_InputTextInputEvent{false};

	
	//std::unordered_map<uint32_t, ButtonData> m_ButtonIDs{};
	std::unordered_map<GUUID, PanelData> m_PanelIDs{};
	
	//styles 
	struct StyleContainer {
		//heap allocated
		GUI::Style StyleType{};
		void* StyleData{};
	};
	std::vector<std::stack<StyleContainer>> m_StylesInQueue{};
	std::stack<GUI::Style> m_AddedStylesStack{};

	struct TooltipBackEndData{
		std::string tooltip{};
		Float2 Pos{};
		GUUID ID{0};
		Float2 Size{};
		Float4 BorderColor{1.0f,1.0f,1.0f,1.0f};
		Float4 BackGroundColor{1.0f,1.0f,1.0f,0.0f};
	};
	std::stack<TooltipBackEndData> m_TooltipStack{};

	//Scroll 0 means no scrolling happend.
	float m_Scroll{};

	//Clicked object.
	GUUID m_SelectedObjID{0};
	//Currently selected obj.
	GUUID m_CurrentlySelectedObject{0};

	DropDownMenuData* m_CurrentDropDownMenu{};

	uint32_t m_PanelDepth{};
	PanelData* m_CurrenPanelParent{};
	uint32_t m_CurrentPanel{};
	GUUID m_DraggedPanel{ 0 };
	//uint32_t m_CurrentButton{};
	//If true when saves position of the buttons
	bool m_SaveState{};
	//consts
	//in milliseconds
	const float m_ButtonClickCooldowm{50.f};

	FontSystem* m_FontSystem{};
};

