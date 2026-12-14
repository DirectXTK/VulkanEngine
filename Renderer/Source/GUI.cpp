#include "GUI.h"
#include "Renderer.h"
#include "Application.h"
#include "RandomGenerator.h"
#include "FontSystem.h"

struct TooltipData{
	TooltipData(const std::string& str): tooltip(str) {}
	std::string tooltip{};
	Float2 MaxSize{};
	Float2 PosOffset{};
	GUUID ID{0};
	Float4 BorderColor{1.0f,1.0f,1.0f,1.0f};
	Float4 BackGroundColor{1.0f,1.0f,1.0f,0.0f};
};
		
GUIRenderer::GUIRenderer(Application* app,bool SaveState): m_Application(app),m_SaveState(SaveState)
{
	m_StylesInQueue.resize((uint32_t)(GUI::Style::NUMOFSTYLES)-1);

	m_FontSystem = app->m_FontSystem;
	//Push all the default styles



}
void GUIRenderer::BeginGUI()
{
	
	Renderer* renderer =Application::GetRenderer(); 
	
}


void GUIRenderer::Panel(const std::string& ID,Float2 Position, Float4 Color, Float2 Size, GUUID TextureHandle, bool Dragable,bool scrollable)
{
	InputSystem* inputSystem = &m_Application->m_InputSystem;
	Render* renderer = m_Application->GetRender();
	GUUID id(ID);
	

	if (m_PanelIDs.find(id) == m_PanelIDs.end()) {
		m_PanelIDs[id] = { Position,{0.0f,0.0f},Size,id ,scrollable};
	}

	if(m_CurrenPanelParent){
		bool Render =ApplyPanelPositionAndScale(Position,Size);
		m_PanelIDs[id].Position = Position;
		m_PanelIDs[id].Size = Size;
		m_PanelIDs[id].pParent = m_CurrenPanelParent;
	}

	if (!Dragable) {
		if (m_PanelDepth >= 1) {
		//	PanelData* PrevPanel = m_CurrenPanelParent;
			//Float2 currentPos{ (Position.x * PrevPanel->Size.x) + PrevPanel->Position.x , (Position.y * PrevPanel->Size.y) + PrevPanel->Position.y   };
			//m_PanelIDs[id] = {currentPos,{0.0f,0.0f}, Size,Core::RandomUInt64(0, std::numeric_limits<uint64_t>::max()),scrollable };
			//m_PanelIDs[id].pParent = PrevPanel;

		}
	
	}
	else {
		if (m_PanelDepth >= 1) {
			//PanelData* PrevPanel = m_CurrenPanelParent;
			//Float2 currentPos{ (m_PanelIDs[id].Position.x * PrevPanel->Size.x) + PrevPanel->Position.x , (m_PanelIDs[id].Position.y * PrevPanel->Size.y) + PrevPanel->Position.y   };
			//m_PanelIDs[id] = { currentPos,{0.0f,0.0f},m_PanelIDs[id].Size,Core::RandomUInt64(0, std::numeric_limits<uint64_t>::max()) ,scrollable};
			//m_PanelIDs[id].pParent = PrevPanel;
		}
	
	}
	m_CurrenPanelParent = &m_PanelIDs[id];



		



	if (Dragable) {
		
		
		if (m_DraggedPanel == id) 
		{	
			Float2 Pos = Application::GetMousePosNorm();
			
			m_PanelIDs[m_DraggedPanel].Position.x += Pos.x-m_PanelIDs[id].Offset.x;
			m_PanelIDs[m_DraggedPanel].Position.y += Pos.y-m_PanelIDs[id].Offset.y;
			m_PanelIDs[id].Offset = Pos;

		}
	}
	if(scrollable){
		


		Float2 scrollBarSize{Size.x*0.1f,Size.y};
		Float4 scrollBarColor{1.0f,1.0f,1.0f,1.0f};
		Float2 scrollBarPos{m_CurrenPanelParent->Position.x+Size.x,m_CurrenPanelParent->Position.y};

		renderer->DrawQuad(scrollBarPos,scrollBarColor,scrollBarSize,0);
		scrollBarColor.g = {0.0f};
		if(m_CurrenPanelParent->ScrollableMinItemPos.y == std::numeric_limits<float>::max()){
			scrollBarSize.y = {Size.y};
			scrollBarPos.y = 0.0f;
		}
		else{
			scrollBarSize.y ={Size.y*0.5f/std::fabs(m_CurrenPanelParent->ScrollableMinItemPos.y)};
			scrollBarPos.y = m_CurrenPanelParent->Position.y;
			float barLogicalLenMin{std::fabs(m_CurrenPanelParent->ScrollableMinItemPos.y)};
			scrollBarPos.y +=((Size.y)-scrollBarSize.y)*(1.0f-((m_CurrenPanelParent->LogicalPosition.y/barLogicalLenMin)*4.0f));
		}
		Core::Log(Size);
		Core::Log(scrollBarSize);
		Core::Log(m_CurrenPanelParent->ScrollableMinItemPos.y);
		scrollBarPos.y = std::clamp(scrollBarPos.y,m_CurrenPanelParent->Position.y-Size.y+scrollBarSize.y,m_CurrenPanelParent->Position.y+Size.y-(scrollBarSize.y));

		renderer->DrawQuad(scrollBarPos,scrollBarColor,scrollBarSize,0);
		m_CurrenPanelParent->ScrollableMinItemPos = {std::numeric_limits<float>::max(),std::numeric_limits<float>::max()};
	}

	ApplyCurrentStyles(m_PanelIDs[id].Position,Size,Color,ID);

	if(scrollable){
		uint32_t offset[2]{};
		uint32_t extent[2]{};

		Float2 topLeftCorn{};
		topLeftCorn.x = m_CurrenPanelParent->Position.x-(m_CurrenPanelParent->Size.x);
		topLeftCorn.y = m_CurrenPanelParent->Position.y+(m_CurrenPanelParent->Size.y);

		topLeftCorn = Core::ToScreenPixels(topLeftCorn);
		offset[0]=  (uint32_t)topLeftCorn.x;
		offset[1]=  (uint32_t)topLeftCorn.y;

		topLeftCorn.x = 2.0*m_CurrenPanelParent->Size.x*(Application::GetRenderer()->GetViewPortExtent().width*0.5f);
		topLeftCorn.y = 2.0*m_CurrenPanelParent->Size.y*(Application::GetRenderer()->GetViewPortExtent().height*0.5f);

		extent[0] =(uint32_t)topLeftCorn.x;
		extent[1] =(uint32_t)topLeftCorn.y;

		renderer->SetScissor(offset,extent);
	}

	if(TextureHandle !=0)
		renderer->DrawQuad({ m_PanelIDs[id].Position.x,m_PanelIDs[id].Position.y }, Color, Size,TextureHandle, m_PanelIDs[id].ID.ID,0);
	else
		renderer->DrawQuad({ m_PanelIDs[id].Position.x,m_PanelIDs[id].Position.y },Color, Size,m_PanelIDs[id].ID);


	m_PanelDepth++;
}
bool GUIRenderer::DropDownMenu(const std::string& strID, Float2 position, Float4 color, Float2 size,DropDowmMenuCustomSpecs* specs){
	Render* renderer = Application::GetRender();
	GUUID id =Core::GetStringHash(strID);
	GUUID idButton =Core::GetStringHash(strID+"Button");
	Float2 LPosition{position};
	DropDownMenuData* currentMenuData{};

	if(m_DropDownMenu.find(idButton) == m_DropDownMenu.end()){
		m_DropDownMenu[idButton] = {false};
		if(specs)
			m_DropDownMenu[idButton].selectionCount = specs->maxSelectedCheckBoxes;
		currentMenuData = &m_DropDownMenu[idButton];
	}else{
		currentMenuData = &m_DropDownMenu[idButton];
	}
	if (m_CurrenPanelParent) {
		LPosition = { (position.x * m_CurrenPanelParent->Size.x) + m_CurrenPanelParent->Position.x,(position.y * m_CurrenPanelParent->Size.y) + m_CurrenPanelParent->Position.y };
		
		size = {size.x*m_CurrenPanelParent->Size.x,size.y*m_CurrenPanelParent->Size.y};
		size.x = std::clamp(size.x,0.0f,m_CurrenPanelParent->Size.x);
		size.y = std::clamp(size.y,0.0f,m_CurrenPanelParent->Size.y);

		LPosition.x = std::clamp(LPosition.x,m_CurrenPanelParent->Position.x-m_CurrenPanelParent->Size.x+size.x,m_CurrenPanelParent->Position.x+m_CurrenPanelParent->Size.x-size.x);
		LPosition.y = std::clamp(LPosition.y,m_CurrenPanelParent->Position.y-m_CurrenPanelParent->Size.y+size.y,m_CurrenPanelParent->Position.y+m_CurrenPanelParent->Size.y-size.y);
	}

	m_CurrentDropDownMenu = currentMenuData;

	currentMenuData->pos = LPosition;
	currentMenuData->size = size;
	currentMenuData->offset = {0.0f,0.0f};

	
	//Draw window

	float aspectRation{};
	Float2 arrowSize{size.x*0.20f,size.y*0.20f};
	float arrowOffsetYFromTop{arrowSize.y*0.15f};
	Float2 arrowPos{LPosition.x+size.x-(arrowSize.x*1.5f),(LPosition.y+size.y-arrowSize.y-arrowOffsetYFromTop)};
	//draw menu arrow
	if(currentMenuData->IsExtended){
		ApplyCurrentStyles(LPosition,size,color,id);
		renderer->DrawQuad(LPosition,color,size,id);
		renderer->DrawQuad(arrowPos,{1.0f,1.0f,1.0f,1.0f},arrowSize,idButton,Core::GetStringHash("GUI/SCROLLBUTTON"),-1);

	}
	else{
		size = {size.x,arrowSize.y+arrowOffsetYFromTop};
		LPosition.y = arrowPos.y;
		ApplyCurrentStyles(LPosition,size,color,id);
		renderer->DrawQuad({LPosition.x,arrowPos.y},color,size,id);
		renderer->DrawQuad(arrowPos,{1.0f,1.0f,1.0f,1.0f},arrowSize,idButton,Core::GetStringHash("GUI/DropDownMenu"),-1);
	}
	return currentMenuData->IsExtended;
}
void CheckBoxCallback(bool ret,void* currentDropDownMenu){
	uint32_t* selectedCount = (uint32_t*)currentDropDownMenu;
	if(ret)
		*selectedCount+=1;
	else
		*selectedCount-=1;
}
bool GUIRenderer::DropDownMenuItem(const std::string& strID,const Float2& offset,const Float4& inColor,const Float2& size,const DropDownMenuItemType& type){
	DropDownMenuData* currentMenuData{};
	Float2 topPos{};
	Float2 realSize{size};
	Float2 basePadding{};
	bool result{false};
	Float4 color = inColor; 

	if(!m_CurrentDropDownMenu|| !m_CurrentDropDownMenu->IsExtended)
		return false;
	realSize.x *= m_CurrentDropDownMenu->size.x;
	realSize.y *= m_CurrentDropDownMenu->size.y;


	topPos = {m_CurrentDropDownMenu->pos.x,m_CurrentDropDownMenu->pos.y};
	topPos.x +=offset.x;
	topPos.y +=offset.y;

	topPos.y +=m_CurrentDropDownMenu->offset.y;
	topPos.x +=m_CurrentDropDownMenu->offset.x;

	basePadding.y=m_CurrentDropDownMenu->size.y*0.05f;

	ApplyCurrentStyles(topPos,realSize,color,Core::GetStringHash(strID));

	switch (type)
	{
	case DropDownMenuItemType::TEXT:{
		realSize.x = m_CurrentDropDownMenu->size.x;
		Text(strID,strID,topPos,{1.0f,1.0f,1.0f,1.0f},realSize);
		break;
	}	
	case DropDownMenuItemType::INPUTTEXT:{
		Core::Log(ErrorType::Warning,"Not implemented");
		break;
	}
	case DropDownMenuItemType::CHECKBOX:{
		if(m_CurrentDropDownMenu->currentlySelected >=m_CurrentDropDownMenu->selectionCount&& m_CurrentDropDownMenu->selectionCount !=0){
			result = CheckBox(strID,topPos,{realSize.x,realSize.y},color,0,true,CheckBoxCallback,&m_CurrentDropDownMenu->currentlySelected);

		}else{
			result = CheckBox(strID,topPos,{realSize.x,realSize.y},color,0,false,CheckBoxCallback,&m_CurrentDropDownMenu->currentlySelected);
		}
	m_CurrentDropDownMenu->offset.y -=realSize.y;

		break;
	}
	default:
		break;
	}

	m_CurrentDropDownMenu->offset.y -=realSize.y+basePadding.y;
	return result;
}
void GUIRenderer::Tooltip(const std::string& tooltip,const Float2& maxSize,const Float2& posOffset,const Float4& backGroundColor,const Float4& borderColor,GUUID id){
	TooltipData* data = new TooltipData(tooltip);
	data->MaxSize = maxSize;
	data->PosOffset = posOffset;
	data->BackGroundColor = backGroundColor;
	data->BorderColor = borderColor;
	data->ID = id;

	m_StylesInQueue[(uint32_t)GUI::Style::TOOLTIP-1].push({GUI::Style::TOOLTIP,data});
}
bool GUIRenderer::Button(const std::string& ID,const std::string& Text,Float2 Position,Float4 Color,Float2 Size,MouseCodes mousecode,GUUID TextureHandle,bool SavesState, bool Dragable,bool** IsPressed)
{
	Render* renderer = m_Application->GetRender();
	InputSystem* inputsystem = &m_Application->m_InputSystem;
	Float2 LPosition{ Position };
	ButtonData* CurrentButtonData{};
	GUUID CurrentButtonID{};
	bool Render{true};


	if (m_Buttons.find(ID) == m_Buttons.end())
		m_Buttons[ID] = { false };

	CurrentButtonData = &m_Buttons[ID];
	CurrentButtonID = Core::GetStringHash(ID);

	if (m_CurrenPanelParent) {
		//LPosition = { (Position.x * m_CurrenPanelParent->Size.x) + m_CurrenPanelParent->Position.x,(Position.y * m_CurrenPanelParent->Size.y) + m_CurrenPanelParent->Position.y };
		
		//Size = {Size.x*m_CurrenPanelParent->Size.x,Size.y*m_CurrenPanelParent->Size.y};
		//Size.x = std::clamp(Size.x,0.0f,m_CurrenPanelParent->Size.x);
		//Size.y = std::clamp(Size.y,0.0f,m_CurrenPanelParent->Size.y);

		//LPosition.x = std::clamp(LPosition.x,m_CurrenPanelParent->Position.x-m_CurrenPanelParent->Size.x+Size.x,m_CurrenPanelParent->Position.x+m_CurrenPanelParent->Size.x-Size.x);
		//LPosition.y = std::clamp(LPosition.y,m_CurrenPanelParent->Position.y-m_CurrenPanelParent->Size.y+Size.y,m_CurrenPanelParent->Position.y+m_CurrenPanelParent->Size.y-Size.y);
			 Render = ApplyPanelPositionAndScale(LPosition,Size);
	}
	if(!Render)
		return false;
	ApplyCurrentStyles(LPosition,Size,Color,CurrentButtonID);
	if(CurrentButtonData->IsPressed == true){
		//if(SavesState)
		//	renderer->DrawQuad({LPosition.x,LPosition.y,0.0f},m_CurrentOutlineData->Color,OutlineSize,0);
		//else{
		//	Color.r -=0.1f;
		//	Color.g -=0.1f;
		//	Color.b -=0.1f;
		//}
	}


	if(TextureHandle ==0)
		renderer->DrawQuad({ LPosition.x,LPosition.y}, Color, Size, CurrentButtonID.ID);
	else
		renderer->DrawQuad({ LPosition.x,LPosition.y }, Color, Size,  CurrentButtonID.ID,TextureHandle,0 );

	//draw text
	if (Text.size() != 0) {
		m_FontSystem->Text(CurrentButtonID, Text.c_str(), { LPosition.x  ,LPosition.y }, { Size.x,Size.y });
	}

	

		if (m_SelectedObjID == CurrentButtonID) {
			if (SavesState )
			{
				if(CurrentButtonData->IsPressed==true)
					CurrentButtonData->IsPressed=false;
				else
					CurrentButtonData->IsPressed=true;

				return CurrentButtonData->IsPressed;
			}
			else
			CurrentButtonData->IsPressed=true;
				
		}else{
			if(!SavesState)
				CurrentButtonData->IsPressed=false;

		}
	
	
	
	


	return CurrentButtonData->IsPressed;
}
void GUIRenderer::Quad(const Float2& position,const Float2& size,const Float4& color,GUUID textureID,GUUID id){

	Render* renderer = m_Application->GetRender();
	Float2 LPosition{ position };
	Float2 RSize{size};
	ButtonData* CurrentButtonData{};
	Float4 rColor{color};
	GUUID CurrentButtonID{};

	if (m_CurrenPanelParent) {
		LPosition = { (position.x * m_CurrenPanelParent->Size.x) + m_CurrenPanelParent->Position.x,(position.y * m_CurrenPanelParent->Size.y) + m_CurrenPanelParent->Position.y };
		
		RSize = {RSize.x*m_CurrenPanelParent->Size.x,size.y*m_CurrenPanelParent->Size.y};
		RSize.x = std::clamp(RSize.x,0.0f,m_CurrenPanelParent->Size.x);
		RSize.y = std::clamp(RSize.y,0.0f,m_CurrenPanelParent->Size.y);

		LPosition.x = std::clamp(LPosition.x,m_CurrenPanelParent->Position.x-m_CurrenPanelParent->Size.x-RSize.x,m_CurrenPanelParent->Position.x+m_CurrenPanelParent->Size.x-RSize.x);
		LPosition.y = std::clamp(LPosition.y,m_CurrenPanelParent->Position.y-m_CurrenPanelParent->Size.y-RSize.y,m_CurrenPanelParent->Position.y+m_CurrenPanelParent->Size.y-RSize.y);
	}
	ApplyCurrentStyles(LPosition,RSize,rColor);
	renderer->DrawQuad({LPosition.x,LPosition.y},rColor,RSize,id,textureID,-1);
}

bool GUIRenderer::CheckBox(const std::string& id,const Float2& position,const Float2& size,const Float4& color,GUUID customCheckBoxTexture,bool disableTurningOn,void(*OnClickCallback)(bool,void*),void* customCallbackData){
	Render* renderer = m_Application->GetRender();
	Float2 LPosition{ position };
	Float2 RSize{size};
	CheckBoxData* currentCheckBoxData{};
	GUUID CurrentButtonID{Core::GetStringHash(id)};
	Float4 rColor = color;

	if (m_CheckBoxes.find(id) == m_CheckBoxes.end())
		m_CheckBoxes[id] = { false };

	currentCheckBoxData = &m_CheckBoxes[id];
	CurrentButtonID = Core::GetStringHash(id);

	if(m_SelectedObjID == CurrentButtonID){
		if(currentCheckBoxData->IsClicked){
			currentCheckBoxData->IsClicked = false;
			if(OnClickCallback)
				OnClickCallback(currentCheckBoxData->IsClicked,customCallbackData);
		}
		else {
			if(!disableTurningOn){
				currentCheckBoxData->IsClicked = true;
				if(OnClickCallback)
					OnClickCallback(currentCheckBoxData->IsClicked,customCallbackData);
			}
		}
	
	}

	if (m_CurrenPanelParent) {
		LPosition = { (position.x * m_CurrenPanelParent->Size.x) + m_CurrenPanelParent->Position.x,(position.y * m_CurrenPanelParent->Size.y) + m_CurrenPanelParent->Position.y };
		
		RSize = {RSize.x*m_CurrenPanelParent->Size.x,size.y*m_CurrenPanelParent->Size.y};
		RSize.x = std::clamp(RSize.x,0.0f,m_CurrenPanelParent->Size.x);
		RSize.y = std::clamp(RSize.y,0.0f,m_CurrenPanelParent->Size.y);

		LPosition.x = std::clamp(LPosition.x,m_CurrenPanelParent->Position.x-m_CurrenPanelParent->Size.x+RSize.x,m_CurrenPanelParent->Position.x+m_CurrenPanelParent->Size.x-RSize.x);
		LPosition.y = std::clamp(LPosition.y,m_CurrenPanelParent->Position.y-m_CurrenPanelParent->Size.y+RSize.y,m_CurrenPanelParent->Position.y+m_CurrenPanelParent->Size.y-RSize.y);
	}
	ApplyCurrentStyles(LPosition,RSize,rColor,CurrentButtonID);
	if(currentCheckBoxData->IsClicked){
		renderer->DrawQuad({LPosition.x,LPosition.y},color,RSize,CurrentButtonID.ID,Core::GetStringHash("GUI/CheckBoxTrue"),-1);
	}
	else{
		renderer->DrawQuad({LPosition.x,LPosition.y},color,RSize,CurrentButtonID.ID,Core::GetStringHash("GUI/CheckBoxFalse"),-1);
	}
	return currentCheckBoxData->IsClicked;
}
bool GUIRenderer::ApplyPanelPositionAndScale(Float2& position,Float2& size){

	Float2 sizeBeyongBorder{0.0f,0.0f};
	Float2 oldPos{position};
	Float2 oldSize{size};
	size = {size.x*m_CurrenPanelParent->Size.x,size.y*m_CurrenPanelParent->Size.y};
	position = {m_CurrenPanelParent->Size.x*position.x+m_CurrenPanelParent->Position.x,m_CurrenPanelParent->Size.y*position.y+m_CurrenPanelParent->Position.y};

	if(!m_CurrenPanelParent->Scrollable)
		return true;
	position.x +=m_CurrenPanelParent->LogicalPosition.x;
	position.y +=m_CurrenPanelParent->LogicalPosition.y+m_CurrenPanelParent->Size.y;


	//find the smallest
	if(oldPos.y-(size.y*2.0f)< m_CurrenPanelParent->ScrollableMinItemPos.y)
		m_CurrenPanelParent->ScrollableMinItemPos.y = oldPos.y;

	if(position.y-(size.y)<(m_CurrenPanelParent->Position.y-(m_CurrenPanelParent->Size.y))){
		sizeBeyongBorder.y =std::fabs(position.y-size.y)-std::fabs(m_CurrenPanelParent->Position.y-(m_CurrenPanelParent->Size.y));
		position.y +=(sizeBeyongBorder.y*0.5f);	
		size.y -= sizeBeyongBorder.y*0.5f;
		
	}else if(position.y+(size.y)>(m_CurrenPanelParent->Position.y+(m_CurrenPanelParent->Size.y))){
		sizeBeyongBorder.y =position.y+(size.y)-(m_CurrenPanelParent->Position.y+(m_CurrenPanelParent->Size.y));
		//position.y -=(sizeBeyongBorder.y*0.5f);	

	}
	if(sizeBeyongBorder.y >=oldSize.y*2.0f)
		return false;
	return true;
}
void GUIRenderer::Text(const std::string& strID, const std::string& Text, Float2 Position, Float4 Color, Float2 Size) {
	Float2 boudingBoxOffset[4]{};
	bool render{true};
	if (Text.size() != 0) {
		
	

		if (m_CurrenPanelParent) {
			render= ApplyPanelPositionAndScale(Position,Size);
		}
		if(render){
			ApplyCurrentStyles(Position,Size,Color);
			m_FontSystem->Text(Core::GetStringHash(strID), Text.c_str(), Position,Size,nullptr);
		}
	}
}
void GUIRenderer::DrawBorder(const Float2& Position, const Float2& Size, const Float4& BorderColor,const Float4& BackGroundColor, float BorderWidth) {
	Render* renderer = m_Application->GetRender();
	Float2 BorderSize{ Size.x+ BorderWidth,Size.y+ BorderWidth };
	Float2 RealPosition= {Position.x,Position.y};
	
	renderer->DrawQuad({ RealPosition.x,RealPosition.y }, BorderColor, BorderSize, 0);
	renderer->DrawQuad({ RealPosition.x,RealPosition.y }, BackGroundColor, Size, 0);
}
void GUIRenderer::Slider(const std::string& strID,  float* number,const  Float2& Position,const Float4& color,const  Float2& Size,const  float SlideAmount,const Float2& MinMax,const  uint32_t DecimalPlaces)
{
	Float4 Color{color};
	Render* renderer= m_Application->GetRender();
	std::string StringNumber = std::to_string(*number);
	SliderData* CurrentSlider = &m_Sliders[strID];
	 float sliderClickedColorMin{.2f};
	Float2 lPosition{Position};
	Float2 rSize{Size};

	
	if (CurrentSlider->IsClicked == true)
		sliderClickedColorMin=0.2f;
	else
		sliderClickedColorMin=0;

	Color = { Color.r - sliderClickedColorMin,Color.g - sliderClickedColorMin,Color.b - sliderClickedColorMin,Color.a};

	ApplyPanelPositionAndScale(lPosition,rSize);
	if (false) {
		lPosition = { (Position.x * m_CurrenPanelParent->Size.x) + m_CurrenPanelParent->Position.x,(Position.y * m_CurrenPanelParent->Size.y) + m_CurrenPanelParent->Position.y };

		rSize = {rSize.x*m_CurrenPanelParent->Size.x,Size.y*m_CurrenPanelParent->Size.y};
		rSize.x = std::clamp(rSize.x,0.0f,m_CurrenPanelParent->Size.x);
		rSize.y = std::clamp(rSize.y,0.0f,m_CurrenPanelParent->Size.y);
		lPosition.x = std::clamp(lPosition.x,m_CurrenPanelParent->Position.x-m_CurrenPanelParent->Size.x-rSize.x,m_CurrenPanelParent->Position.x+m_CurrenPanelParent->Size.x+rSize.x);
		lPosition.y = std::clamp(lPosition.y,m_CurrenPanelParent->Position.y-m_CurrenPanelParent->Size.y-rSize.y,m_CurrenPanelParent->Position.y+m_CurrenPanelParent->Size.y+rSize.y);
	}

	

	ApplyCurrentStyles(lPosition,rSize,Color);


	if (Button(strID, StringNumber.substr(0, StringNumber.size() - (6 - DecimalPlaces)), Position, { Color }, Size, MouseCodes::LEFT, 0, false)) {
		if (!CurrentSlider->IsClicked) {
			CurrentSlider->IsClicked = true;
			CurrentSlider->MousePosChange = Application::GetMousePos().x;
		}
	}

	


	
	if (CurrentSlider->IsClicked == true && m_Application->m_InputSystem.IsMouseClicked(MouseCodes::LEFT, true)) {
		float deltaPos = Application::GetMousePos().x -CurrentSlider->MousePosChange;
		CurrentSlider->MousePosChange =  Application::GetMousePos().x ;
		*number += deltaPos * SlideAmount;
		*number=std::clamp(*number,MinMax.x,MinMax.y);
	}
	else {
		CurrentSlider->IsClicked = false;

	}

}
void GUIRenderer::Slider(const std::string& strID, int* number,const  Float2& Position,const Float4& color ,const Float2& Size,const  float SlideAmount )
{
	Float4 Color{color};

	std::string StringNumber = std::to_string(*number);
	SliderData* CurrentSlider = &m_Sliders[strID];
	Core::Log(ErrorType::Error,"Not implemented yet Slider(INT)");
	return;
	if (CurrentSlider->IsClicked == true)
		Color = { Color.r - 0.15f,Color.g - 0.15f,Color.b - 0.15f};

	if (Button(strID, StringNumber.substr(0, StringNumber.size() - (6 - 2)), Position, { Color }, Size, MouseCodes::LEFT,0,false)) {
		if (!CurrentSlider->IsClicked) {
			CurrentSlider->IsClicked = true;

		}
	}

	
	if (CurrentSlider->IsClicked == true && m_Application->m_InputSystem.IsMouseClicked(MouseCodes::LEFT, true)) {
		*number += m_Application->m_InputSystem.GetMousePosChange().x * SlideAmount;
	}
	else {
		CurrentSlider->IsClicked = false;

	}

}
uint32_t GUIRenderer::UpdateLineStarts(std::vector<uint64_t>& lineStarts,const char* buffer,uint64_t bufferSize,uint64_t arrowPosition){
	lineStarts.clear();
	lineStarts.push_back(0);
	uint32_t increment{};

	for(uint32_t i=0 ;i < bufferSize;i++){
		if(buffer[i] =='\0')
			break;
		if(buffer[i] == '\n')
			lineStarts.push_back(i+1);
	}
	return increment;
}
void GUIRenderer::InputText(const char* ID,const char* Buffer,uint64_t BufferSize,Float2 Position,Float2 Size,bool scrollable) {
	Float2 rSize{Size};
	Float2 lPosition{Position};
	GUUID id = Core::GetStringHash(ID);
	Render* renderer  = Application::GetRender();
	Float4 color{};
	Float4 sliderBarColor{0.3f,0.45,0.39f,0.9f};
	Float4 sliderButtonColor{0.35f,0.4,0.4f,0.9f};
	
	
	//BufferSize-=1;

	if (m_CurrenPanelParent) {
		//lPosition = { (Position.x * m_CurrenPanelParent->Size.x) + m_CurrenPanelParent->Position.x,(Position.y * m_CurrenPanelParent->Size.y) + m_CurrenPanelParent->Position.y };
		
		//rSize = {rSize.x*m_CurrenPanelParent->Size.x,Size.y*m_CurrenPanelParent->Size.y};
		//rSize.x = std::clamp(rSize.x,0.0f,m_CurrenPanelParent->Size.x);
		//rSize.y = std::clamp(rSize.y,0.0f,m_CurrenPanelParent->Size.y);

		//lPosition.x = std::clamp(lPosition.x,m_CurrenPanelParent->Position.x-m_CurrenPanelParent->Size.x-rSize.x,m_CurrenPanelParent->Position.x+m_CurrenPanelParent->Size.x+rSize.x);
		//lPosition.y = std::clamp(lPosition.y,m_CurrenPanelParent->Position.y-m_CurrenPanelParent->Size.y-rSize.y,m_CurrenPanelParent->Position.y+m_CurrenPanelParent->Size.y+rSize.y);
		ApplyPanelPositionAndScale(lPosition,rSize);
	}
	ApplyCurrentStyles(lPosition,rSize,color,id);
	if(scrollable){

		
		float totalLogicalPosYSize{rSize.y};
		float logicalPosY{};

		auto it = m_InputTextData.find(id);
		if(it == m_InputTextData.end())
		{
			m_InputTextData[id] ={0};
			UpdateLineStarts(m_InputTextData[id].LineStarts,Buffer,BufferSize,0);
		}else{
			if(m_CurrentlySelectedObject == Core::GetStringHash(ID)){
				it->second.ScrollYIndex -= m_Scroll;
				
			}
			it->second.ScrollYIndex =std::clamp(it->second.ScrollYIndex ,(int64_t)0,(int64_t)m_InputTextData[id].LineStarts.size()-1);
			totalLogicalPosYSize =m_InputTextData[id].LineStarts.size();
			if(m_Scroll !=0.0f && m_CurrentlySelectedObject == id){
					m_FontSystem->ChangeArrowOffset(m_InputTextData[id].LineStarts[it->second.ScrollYIndex]);
				}
		}
		if(m_InputTextInputEvent){

		UpdateLineStarts(m_InputTextData[id].LineStarts,Buffer,BufferSize,m_FontSystem->GetArrowPosition());
		
		//make the pointer functional again with added scrolling.
		m_InputTextInputEvent = false;
		}
		//calculate how much chars fit in this window 
		int64_t lineIndex = m_InputTextData[id].ScrollYIndex;	

		if(lineIndex+1 >= m_InputTextData[id].LineStarts.size())
		lineIndex =m_InputTextData[id].LineStarts.size()-1;
		//logicalPosY= (lPosition.y+(Size.y*0.5f*0.1f/totalLogicalPosYSize));
		logicalPosY = lPosition.y+rSize.y-(lineIndex*rSize.y/totalLogicalPosYSize*2.0f)-rSize.y/totalLogicalPosYSize;

		m_FontSystem->InputText(ID, (char*)Buffer, BufferSize, lPosition, rSize,m_InputTextData[id].LineStarts[lineIndex]);

		//scroll bar
		Float2 scrollbarBarSize{rSize.x*0.05f,rSize.y};
		float scrollBarOffsetFromSideX{scrollbarBarSize.x};


		renderer->DrawQuad({lPosition.x+rSize.x+scrollBarOffsetFromSideX,lPosition.y},sliderBarColor,scrollbarBarSize,0);

		//scroll bar button itself
		renderer->DrawQuad({lPosition.x+rSize.x+scrollBarOffsetFromSideX,logicalPosY},sliderButtonColor,{scrollbarBarSize.x,scrollbarBarSize.y/totalLogicalPosYSize},0);



	}else{
		m_FontSystem->InputText(ID, (char*)Buffer, BufferSize, lPosition, rSize);
	}


}
bool GUIRenderer::IsObjectHovered(const std::string& strID){
	return IsObjectHovered(Core::GetStringHash(strID));
}
bool GUIRenderer::IsObjectHovered(GUUID objID){
	GUUID id = Application::GetCurrentlyHoveredPixelID();
	if(id == objID)
		return true;
	return false;
}
bool GUIRenderer::IsObjectHovered(const Float2& objPos,const Float2& size){
	Float2 mouseWorldPos = Application::GetWorldMousePos();
	if(mouseWorldPos.x >= objPos.x - size.x&& mouseWorldPos.x <= objPos.x +size.x){
		if(mouseWorldPos.y >= objPos.y - size.y&& mouseWorldPos.y <= objPos.y +size.y)
			return true;
	}
	return false;
}
void GUIRenderer::ApplyCurrentStyles( Float2& position, Float2& size, Float4& color,GUUID id){
	Render* renderer= Application::GetRender();
	for(uint32_t i=0 ; i < m_StylesInQueue.size();i++){
		if(m_StylesInQueue[i].empty())
			continue;
		StyleContainer& container = m_StylesInQueue[i].top();
		switch(container.StyleType){
			case GUI::Style::BORDER:{
				GUI::BorderStyle& border = *(GUI::BorderStyle*)container.StyleData;

				if(border.DrawBorder)
					renderer->DrawQuad({position.x,position.y},border.BorderColor,{size.x+border.BorderWidth,size.y+border.BorderWidth},id.ID);
				renderer->DrawQuad({position.x,position.y},border.BackGroundColor,{size.x,size.y},id.ID);
				break;
			}
			case GUI::Style::TOOLTIP:{
				
				TooltipBackEndData backEndData{};
				for(uint32_t j=0 ;j < m_StylesInQueue[(uint32_t)GUI::Style::TOOLTIP-1].size();){	
				TooltipData& tooltip = *(TooltipData*)m_StylesInQueue[(uint32_t)GUI::Style::TOOLTIP-1].top().StyleData;
				m_StylesInQueue[(uint32_t)GUI::Style::TOOLTIP-1].pop();
				
				if(!IsObjectHovered(position,size))
					continue;
				backEndData.tooltip = tooltip.tooltip;
				backEndData.Pos = {position.x+tooltip.PosOffset.x,position.y+tooltip.PosOffset.y};
				backEndData.Size = tooltip.MaxSize;
				backEndData.BackGroundColor = tooltip.BackGroundColor;
				backEndData.BorderColor = tooltip.BorderColor;
				backEndData.ID = tooltip.ID;

				m_TooltipStack.push(backEndData);

			
				delete &tooltip;
				}
				break;
			}
			case GUI::Style::HIGHLIGHTWHENHOVERED:{
				GUI::HighLightCoveredStyle& highlight = *(GUI::HighLightCoveredStyle*)container.StyleData;
				if(IsObjectHovered(position,size)){
					switch(highlight.colorOpera){
						case Core::Operations::ADD:{
							color.r+= highlight.colorChange.r;
							color.g+= highlight.colorChange.g;
							color.b+= highlight.colorChange.b;
							color.a+= highlight.colorChange.a;
							break;
						}
						case Core::Operations::MULTI:{
							color.r*= highlight.colorChange.r;
							color.g*= highlight.colorChange.g;
							color.b*= highlight.colorChange.b;
							color.a*= highlight.colorChange.a;
							break;
						}
						case Core::Operations::DIVIDE:{
							color.r/= highlight.colorChange.r;
							color.g/= highlight.colorChange.g;
							color.b/= highlight.colorChange.b;
							color.a/= highlight.colorChange.a;
							break;
						}
						case Core::Operations::SUBTRACT:{
							color.r-= highlight.colorChange.r;
							color.g-= highlight.colorChange.g;
							color.b-= highlight.colorChange.b;
							color.a-= highlight.colorChange.a;
							break;
						}
						default:{
							Core::Log(ErrorType::Warning,"GUIRenderer::ApplyCurrentStyles() invalid highlight color operation ",(int32_t)highlight.colorOpera);
							break;
						}
					}
				}
				break;
			}

			default:{
				Core::Log("This type is not valid or is not implemented type =",(uint32_t)container.StyleType);
				break;
			}
		}



	}
}
void GUIRenderer::ResetGUIData(){
	m_Buttons.clear();
	m_Panels.clear();
	m_Sliders.clear();
	m_CheckBoxes.clear();
	m_InputTextData.clear();
	m_PanelIDs.clear();
}

void GUIRenderer::EndPanel()
{
	if(!m_CurrenPanelParent)
		return;
	if(m_CurrenPanelParent->Scrollable){
		uint32_t offset[2]{};
		uint32_t extent[2]{Application::GetRenderer()->GetViewPortExtent().width,Application::GetRenderer()->GetViewPortExtent().height};
		Application::GetRender()->SetScissor(offset,extent);
	}
	if (m_CurrenPanelParent->pParent)
		m_CurrenPanelParent = m_CurrenPanelParent->pParent;
	else{
	
		m_CurrenPanelParent = nullptr;
	}
	m_PanelDepth--;
}
void GUIRenderer::PushStyle(const GUI::Style& style, void* Data)
{
	m_StylesInQueue[(uint32_t)style-1].push({style,Data});
	m_AddedStylesStack.push(style);


}
void GUIRenderer::PopStyle() {
	GUI::Style lastAdded = m_AddedStylesStack.top();
	m_AddedStylesStack.pop();

	if(!m_StylesInQueue[(uint32_t)lastAdded-1].empty())
		m_StylesInQueue[(uint32_t)lastAdded-1].pop();
	
}
uint32_t GUIRenderer::GetFontSize() {
	return m_FontSystem->GetFontSize();
}
void GUIRenderer::OnEvent(Event& event){
	if(event.GetEventType() == EventType::KEYBOARD)
		OnKeyBoardEvent((KeyBoardEvent&)event);
	else if(event.GetEventType() == EventType::MOUSE)
		OnMouseEvent((MouseEvent&)event);
	else if(event.GetEventType() == EventType::INPUTTEXTEVENT)
		OnInputTextEvent((InputTextEvent&)event);
}
void GUIRenderer::CalculateInputTextScrollYIndex(GUIRenderer::InputTextData& data,InputTextEvent& event){
	if(event.AddedChar == '\n')
	{
		data.ScrollYIndex++;
		return;
	}

	if(data.ScrollYIndex !=0){
		if(event.RemovedChar !=0){
			uint64_t beginCharIndex =data.LineStarts[data.ScrollYIndex];
			uint64_t penPos = m_FontSystem->GetArrowPosition();
			if(penPos < beginCharIndex)
				data.ScrollYIndex--;
		}
	}
	uint32_t addedCharIndex{};
	uint32_t lineIndex{0};
	for(uint32_t i=0 ;i < data.LineStarts.size();i++){
		if(addedCharIndex >data.LineStarts[i])
		{
			if(i ==0){
				lineIndex =0;
				break;
			}
			if(i ==data.LineStarts.size()-1){
				lineIndex = data.LineStarts.size()-1;
				break;
			}
			lineIndex = data.LineStarts[i-1];
			break;
		}
	}
}
void GUIRenderer::OnInputTextEvent(InputTextEvent& event){
	if(m_CurrentlySelectedObject !=0){
		auto it = m_InputTextData.find(m_CurrentlySelectedObject);
		if(it != m_InputTextData.end()){
			CalculateInputTextScrollYIndex(it->second,event);
			m_InputTextInputEvent = true;
		}

	}
}
void GUIRenderer::OnKeyBoardEvent(KeyBoardEvent& event){
}
void GUIRenderer::OnMouseEvent(MouseEvent& event){
	Renderer* renderer = Application::GetRenderer();
	if(event.Code == MouseCodes::LEFT && event.State == EventState::PRESSED){
		GUUID id =Application::GetCurrentlyHoveredPixelID();	
		if(id.ID !=0 ){
			m_SelectedObjID = id;
			m_CurrentlySelectedObject = m_SelectedObjID;
			m_DraggedPanel = m_SelectedObjID;
		}else{
			
			m_SelectedObjID = 0;
			m_CurrentlySelectedObject=0;
			m_DraggedPanel = 0;

		}
		if(m_PanelIDs.find(m_DraggedPanel) != m_PanelIDs.end()){
			m_PanelIDs[id].Offset.x = m_Application->GetMousePosNorm().x;
			m_PanelIDs[id].Offset.y =m_Application->GetMousePosNorm().y;

		}

		if(m_DropDownMenu.find(id) != m_DropDownMenu.end()){
			if(m_DropDownMenu[id].IsExtended)
				m_DropDownMenu[id].IsExtended = false;
			else 
				m_DropDownMenu[id].IsExtended = true;


		}
	}

	if(event.Code == MouseCodes::LEFT && event.State == EventState::RELEASED){
		m_SelectedObjID = 0;
		m_DraggedPanel =0;
	}
	if(event.Code == MouseCodes::SCROLL){
		

		if(event.ScrollY > 0.0f)
		m_Scroll = 1.0f;
		else 
		m_Scroll = -1.0f;

		//For panels
		auto index = m_PanelIDs.find(m_CurrentlySelectedObject.ID);
		if(index != m_PanelIDs.end()){
			if(index->second.Scrollable){
				Core::Log("TRIKST",std::fabs(index->second.ScrollableMinItemPos.y));
				index->second.LogicalPosition.y -=m_Scroll*0.05f;
			}
			index->second.LogicalPosition.y = std::clamp(index->second.LogicalPosition.y,0.0f,std::fabs(index->second.ScrollableMinItemPos.y)*0.5f);
		}
	}


}

void GUIRenderer::DrawTooltips(){
	Render* renderer = Application::GetRender();

	for(uint32_t i=0;i < m_TooltipStack.size();){
		TooltipBackEndData& data = m_TooltipStack.top();
		Float2 size = m_FontSystem->CalculateRecSizeWithText(data.tooltip.c_str(),data.tooltip.size(),data.Size);
		//Draw border
		if(data.BorderColor.a != 0.0f)
			renderer->DrawQuad({data.Pos.x,data.Pos.y},data.BorderColor,{size.x+0.01f,size.y+0.01f},data.ID.ID);
		//Draw background
		if(data.BackGroundColor.a !=0.0f)
			renderer->DrawQuad({data.Pos.x,data.Pos.y},data.BackGroundColor,size,data.ID.ID);
		m_FontSystem->Text(data.ID,data.tooltip.c_str(),data.Pos,size);
		m_TooltipStack.pop();

	}
	
}
void GUIRenderer::EndGUI()
{
	DrawTooltips();
	m_Scroll = 0.0f;
	m_SelectedObjID = 0;
	//Update the dragged panel/button
	m_CurrentPanel = 0;
	m_CurrentDropDownMenu = nullptr;

	//delete button that hasn't been used.
}
	GUIRenderer::~GUIRenderer(){

	}

