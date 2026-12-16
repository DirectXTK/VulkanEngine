#include "TestingLayer.h"
#include "Serializer.h"
#include "Profilling.h"

TestingLayer::TestingLayer() : Layer("TestingLayer")
{
    
}
void TestingLayer::OnCreate() {

    

}
void TestingLayer::OnUpdate(double deltatime)
{
    using namespace std::chrono_literals;


    std::this_thread::sleep_for(100ms);
}
void TestingLayer::OnEvent(Event& event){

    KeyBoardEvent& kEvent{(KeyBoardEvent&)event};
    if(event.GetEventType() == EventType::KEYBOARD){
        OnKeyBoardEvent(kEvent);
    }
    if(event.GetEventType() == EventType::TEXTEVENT)
        OnTextEvent((TextEvent&)event);

}

void TestingLayer::OnKeyBoardEvent(KeyBoardEvent& event){
    using namespace std::chrono_literals;

    if(event.State == EventState::PRESSED){ 
        if(event.Key == KeyCodes::SHIFT)
            m_Shift = true;
    
        Core::Log(GetLayerName(),":Pressed");
        if(event.Key == KeyCodes::N){
            TransitionLayer<MenuLayer>();
        }
              if(event.Key == KeyCodes::C){
            Application::AddLayer<MenuLayer>();
        }
          if(event.Key == KeyCodes::R){
            Application::RemoveLayer<MenuLayer>();
        }
    }
    if(event.State == EventState::RELEASED)
    {
        if(event.Key == KeyCodes::SHIFT)
            m_Shift = false;

    }

}
void TestingLayer::OnTextEvent(TextEvent& event){
    Core::Log("TextMessage",event.KeyChar);
}
void TestingLayer::OnRender(double deltime){
    Render* render= Application::GetRender();
    render->DrawQuad({0.0f,0.0f},{1.0f,0.0f,0.0f,1.0f},{0.1f,0.1f},0);
}
void TestingLayer::OnGUI()
{
    GUIRenderer* gui = Application::GetGUIRenderer();
    if(gui->Button("PAUSE","PAUSE",{-0.2f,0.0f},{1.0f,1.0f,1.0f,1.0f},{0.1f,0.1f},MouseCodes::LEFT,0,false)){
        PauseEvent event{};
        event.m_AllEvents = false;
        event.m_PausedLayer = Application::GetLayer<MenuLayer>();
        Application::SetCursor(Core::Cursor::HAND);
        Application::DispatchEvent(event);
    }
}

void TestingLayer::OnDestroy()
{
 
}

/////////////////////////////////////////////

MenuLayer::MenuLayer() : Layer("MenuLayer")
{
    
}
void MenuLayer::OnEvent(Event& event){
    KeyBoardEvent& kEvent{(KeyBoardEvent&)event};

    if(event.GetEventType() == EventType::KEYBOARD){
        OnKeyBoardEvent(kEvent);
    }
}
void MenuLayer::OnKeyBoardEvent(KeyBoardEvent& event){
    if(event.State == EventState::PRESSED){
        Core::Log(GetLayerName(),":Pressed");
        if(event.Key == KeyCodes::N){
            TransitionLayer<TestingLayer>();
        }
        if(event.Key == KeyCodes::C){
            Application::AddLayer<TestingLayer>();
        }
          if(event.Key == KeyCodes::R){
            Application::RemoveLayer<TestingLayer>();
        }
        event.Expend();
    }
}
void MenuLayer::OnRender(double deltaTime){
    Render* render= Application::GetRender();
    render->DrawQuad({0.3f,0.0f},{0.2f,1.0f,0.0f,1.0f},{0.1f,0.1f},0);
}




