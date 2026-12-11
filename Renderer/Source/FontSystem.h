#pragma once
#include "GUIStyles.h"
#include "ft2build.h"
#include "Texture.h"
#include "AssetManager.h"
#include "Event.h"

#include FT_FREETYPE_H
class Application;
class Renderer;

struct Font {
	Asset<Texture> TextureAsset{};
	//the first uint32_t is the char code in unicode the second is the fonts index to texture.
	std::unordered_map<uint32_t,uint32_t> CharMap{};
	std::string FontName{"NONE"};
	std::string FullFontPath{};
	GUUID TextureID{};
	uint32_t FontSize{};
	Float2* Advance{};
	TextureCoords* Coords{};
	Float2* MinCord{};
	Float2* MaxCord{};
	float NewLineSize{};
	uint32_t GlyphCount{};
	Float4 Color{};
	~Font(){
		delete[] Coords;
		delete[] MinCord;
		delete[] MaxCord;
		delete[] Advance;
	}
};

class FontSystem
{
public:
	//tries to load default font.
	FontSystem();

	//Only loads the file but doesn't create or load the font
	void LoadTrueTypeFont(const std::string& path);
	//Loads the font but doesn't set it in the renderer.
	Asset<Font> LoadFontNotSet();

	void Run(void* app,void* Renderer);

	void SetCharcterSize(uint32_t CharSize);

	uint32_t GetWidthOfChar();
	uint32_t GetHeightOfChar();
	uint64_t GetArrowPosition(){return m_ArrowPosition;}

	Texture* GetFontAtlas();

	void PushStyle(const GUI::Style& style,void* StyleData=nullptr);
	void PopStyle();

	Asset<Font> GetCurrentFont(){return m_CurrentFont;}

	void SetFont(GUUID fontAssetID);
	void SetFont(Asset<Font> fontAsset);

	void SetFontSize(uint32_t fontSize);
	void SetFontColor(const Float4& color);
	//Renders simple text.
	// MaxCharacters 0 means unlimited.
	//Returns true then max characters has been reached.
	void InputText(const char* ID,char* Buffer,uint64_t BufferSize,Float2 Position,Float2 Size,uint64_t stringOffset=0);
	

	void Text(const char* StrID,const char* Message, Float2 Position, Float2 MaxSize = {0.f,0.f});
	void Text(GUUID id, const char* Message, Float2 Position,Float2 MaxSize, Float2 boundingBoxOffset[4]=nullptr,float* startRenderAfterThisPointTEXT=nullptr);

	uint32_t GetFontSize() { return m_CharacterSize;}

	void KeyBoardCallback(KeyBoardEvent* event);

	void OnEvent(Event& event);

	Float2 CalculateRecSizeWithText(const char* str,uint32_t strSize,const Float2& initSize);

	void ChangeArrowOffset(int32_t offset);

	~FontSystem();
private:
	//Character size is used for the pointer size

	void SpecialCases(KeyCodes& Code, EventState& State,char* Buffer,uint64_t Size);
	int64_t CalculateCharBeingEditedIndex();
	void DrawPointer(Float2 Position,float CharacterSize,float SizeY);
	void DrawBorder(Float2& Position, Float2& Size, GUUID ID);

	bool LoadLibrary(const std::string& path);
	void OnTextEvent(TextEvent& event);
	void OnMouseEvent(MouseEvent& event);
	void OnKeyBoardEvent(KeyBoardEvent& event);

	uint64_t FindMousePosInText(const Float2& mousePos,char* Buffer,uint64_t BufferSize,const Float2& Position,const Float2& size);

	struct InputTextData{
		uint64_t bufferSize{};
		char* buffer{};
		//Drawable window size
		Float2 Size{};
	};

	//coeficient used for normalizing char size.
	const float m_CharSizeNormCoe{ 0.000043f };

	
	Renderer* m_Renderer{};
	Float2 m_TextureSize{};
	Asset<Font> ReRenderFaces(GUUID fontID,const std::string& fontName);
	FT_Library m_Library{};

	uint32_t m_FaceCount{};
	FT_Face m_Face{};

	Texture* m_FontAtlas{};
	Texture* m_Texture1{};
	float m_Padding{ 0.1f };
	float m_PaddingY{0.1f};
	uint32_t m_CharacterSize{14};

	uint32_t m_FontAtlasSize{};
	Texture* m_FontTexture{};

	std::unordered_map<GUUID,InputTextData> m_InputTextData{};

	//Pointer
	//Typing
	float m_TypingCooldown{};
	uint32_t m_ArrowPositionOffset{0};

	std::queue<EventState> m_KeyStates{};
	std::queue<KeyCodes> m_KeyCodes{};
	bool m_KeyAlreadyPressed[300];
	
	//copying
	bool m_ControlKey{false};
	bool m_CopyTriggered{false};


	//styles
	std::stack<GUI::Style> m_Style{};
	std::stack<void*> m_StyleData{};


	const float m_CharEditCooldownConst{SEC(0.15f)};
	const float m_DeleteCharCooldownConst{ m_CharEditCooldownConst };
	const float m_PointerBlinkCooldownConst{ SEC(0.5f) };
	float m_DeleteCharCooldown{};

	Float2 m_PointerLocation{};
	int64_t m_CharEditedIndex{-1};
	float m_PointerCooldown{0.0f};
	
	
	bool m_IsArrowActive{false};
	uint64_t m_ArrowPosition{}; 	
	GUUID m_CurrentlySelectedInputData{0};

	struct TextData {
		const char* Message{};
	};
	//Stored data
	std::string m_CurrentFontPath{};
	Asset<Font> m_CurrentFont{};
	std::string m_TrueTypeFontName{};
	Float4 m_FontColor{0.0f,0.0f,0.0f,1.0f};
	std::unordered_map<GUUID, TextData> m_StoredData{};
	//float m_FixedPadding{ 0.1018f  };
	//Cache

};

