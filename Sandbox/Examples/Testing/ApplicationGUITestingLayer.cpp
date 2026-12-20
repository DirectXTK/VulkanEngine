#include "ApplicationGUITestingLayer.h"
ApplicationGUITestingLayer::ApplicationGUITestingLayer():Layer("ApplicationGUITestingLayer"){

}
void ApplicationGUITestingLayer::OnUpdate(double deltaTime){
    //starship
    m_RocketShip.Position.x +=m_RocketShip.Velocity.x;
    m_RocketShip.Position.y +=m_RocketShip.Velocity.y;

    for(uint32_t i=0 ;i < m_Asteriods.size();i++){
        if(m_Asteriods[i].Alive){
            m_Asteriods[i].Position.x +=m_Asteriods[i].Velocity.x;
            m_Asteriods[i].Position.y +=m_Asteriods[i].Velocity.y;
        }
    }

    const float Gravity{0.00001f};
    if(m_RocketShip.Velocity.y > Gravity*7){
        m_RocketShip.Velocity.y-=Gravity;
    }
     if(m_RocketShip.Velocity.y < Gravity*7){
        m_RocketShip.Velocity.y+=Gravity;
    }

    
}
void ApplicationGUITestingLayer::OnDestroy(){

}
void ApplicationGUITestingLayer::OnCreate(){
   static  uint32_t pixels[]={
        {0xFFFFFFFF},{0xFFF00FFF},{0xFF00FFFF},{0xFFFFFF00}
    };
    uint32_t width{2},height{2};



    Texture* texture{};
    TextureCreateInfo createInfo{};
    createInfo.Width = width;
    createInfo.Height = height;
    createInfo.Pixels = pixels;

    texture = new Texture(Application::GetRenderer()->GetContext(),createInfo,TextureType::Texture);
    texture->Upload(pixels);
    m_GeneratedTexture = Application::GetAssetManager()->LoadAsset<Texture>(texture,AssetType::TEXTURE,"Map");



    Asset<Texture> temp = Application::GetAssetManager()->LoadAssetPerma<Texture>(texture,AssetType::TEXTURE,"Map2");
}
void ApplicationGUITestingLayer::GenerateAsteriods(){

}
void ApplicationGUITestingLayer::OnRender(double deltaTime){
    Render* render = Application::GetRender();
    render->DrawQuad({0.0f,0.0f},{1.0f,1.0f,1.0f,1.0f},{0.1f,0.1f},0,m_GeneratedTexture.GetID(),0);
    render->DrawQuad({0.5f,0.0f},{1.0f,1.0f,1.0f,1.0f},{0.1f,0.1f},0,Core::GetStringHash("Map2"),0);
    return;
  uint32_t pixels[]={
        {0xFFFFFFFF},{0xFFFFFFFF},{0xFF00FFFF},{0xFFFFFF00}
    };
    uint32_t width{2},height{2};



    Texture* texture{};
    TextureCreateInfo createInfo{};
    createInfo.Width = width;
    createInfo.Height = height;
    Texture* text = m_GeneratedTexture.GetData();
//    text->CopyFromBuffer(pixels,width*height*4);
    if(m_PlayingGame){
        Render* render = Application::GetRender();
        GenerateAsteriods();


        render->DrawQuad(m_RocketShip.Position,{1.0f,1.0f,1.0f,1.0f},m_RocketShip.Size,0);





    

    }
}
void CheckIfTextIsEntered(char* buffer,uint64_t bufferSize,std::string& stream){
    uint32_t endIndex{};
    for(uint32_t i=0 ;i < bufferSize;i++){
        if(buffer[i] == '\n'){
            endIndex = i;
            uint32_t oldSize = stream.size();
            stream.resize(stream.size()+i+1);
            memcpy(stream.data()+oldSize,buffer,(i+1)*sizeof(char));
            memset(buffer,0,bufferSize*sizeof(char));
            Core::Log(stream);
            return;
        }
    }
}
void ApplicationGUITestingLayer::OnGUI(){
    return;
    GUIRenderer& gui = *Application::GetGUIRenderer();

    if(m_PlayingGame)
        return;
    static char buffer[100]{"SEXYS"};
    static std::string stream{};

    GUI::BorderStyle border{};
    border.DrawBorder = true;
    border.BorderColor = {0.f,0.f,0.f,0.5f};
    border.BorderWidth = 0.01f; 
    Application::GetRender()->SetFont(Asset<Font>(),12,{1.0f,1.0f,1.0f,1.0f});

    gui.Panel("MainMenu",{0.0f,0.0f},{1.0f,1.0f,1.0f,m_Alpha},{1.0f,1.0f},Core::GetStringHash("Examples/Textures/windowXP"));
    gui.PushStyle(GUI::Style::BORDER,&border);  

    //chat box
    gui.Panel("ChatMenu",{0.75f- (border.BorderWidth),-0.75f+ (border.BorderWidth)},{0.5f,0.5f,0.5f,0.9f},{0.25f,0.25f},0,false,true);
    gui.PopStyle();
    gui.Text("ChatBox",stream,{0.0f,-8.0f},{0.5f,0.5f,0.5f,1.0f},{1.0f,8.0f});
    gui.EndPanel();

    border.BorderColor = {0.4f,0.4f,0.4f,0.5f};
    border.BackGroundColor = {0.6f,0.7f,0.5f,0.5f};
    gui.PushStyle(GUI::Style::BORDER,&border);
    gui.InputText("ChatBoxInput",buffer,ARRAYSIZE(buffer),{0.75f- (border.BorderWidth),-0.95f+ (border.BorderWidth)},{0.25f,0.05f},false);
    CheckIfTextIsEntered(buffer,ARRAYSIZE(buffer),stream);
    gui.PopStyle();

    gui.Panel("UpperUI",{0.0f,0.95f},{0.5f,0.5f,0.5f,0.9f},{1.0f,0.05f},0);

    if(gui.Button("PlayB","Play",{0.0f,0.0f},{0.6f,0.6f,0.6f,0.95f},{0.1f,0.5f},MouseCodes::LEFT,0,false)&& !m_PlayingGame){
        m_PlayingGame = true;
        m_Alpha = 0.0f;
        m_RocketShip.Size = {0.05f,0.05f};
        m_RocketShip.Position = {0.0f,0.0f};
        m_RocketShip.Alive = true;
    }
    gui.Button("Multiplayer","Multiplayer",{0.25f,0.0f},{0.6f,0.6f,0.6f,0.95f},{0.1f,0.5f});
    gui.Button("Options","Options",{0.50f,0.0f},{0.6f,0.6f,0.6f,0.95f},{0.1f,0.5f});
    if(gui.Button("Exit","Exit",{0.75f,0.0f},{0.6f,0.6f,0.6f,0.95f},{0.1f,0.5f},MouseCodes::LEFT,0,false)){
        AppShutdownEvent event{};
        Application::DispatchEvent(event);
      
    }
    gui.EndPanel();

    gui.EndPanel();
    gui.Quad({0.0f,0.0f},{0.1f,0.1f},{1.0f,1.0f,1.0f,1.0f},m_GeneratedTexture.GetID());


    Application::GetRender()->SetFont(Asset<Font>(),0,{0.0f,0.0f,0.0f,1.0f});
}
void ApplicationGUITestingLayer::OnEvent(Event& event){
        if(event.GetEventType() == EventType::MOUSE)
            OnMouseEvent((MouseEvent&)event);
        if(event.GetEventType() == EventType::KEYBOARD)
            OnKeyBoardEvent((KeyBoardEvent&)event);
}
void ApplicationGUITestingLayer::OnKeyBoardEvent(KeyBoardEvent& event){
    if(event.State == EventState::PRESSED|| event.State == EventState::HOLD){

        if(event.Key == KeyCodes::W){
            m_RocketShip.Velocity.y += 0.0002f;
        }
        if(event.Key == KeyCodes::S){
            m_RocketShip.Velocity.y -= 0.0002f;
        }
        if(event.Key == KeyCodes::A){

        }
        if(event.Key == KeyCodes::D){

        }

    }
}
void ApplicationGUITestingLayer::OnMouseEvent(MouseEvent& event){
    if(event.State == EventState::PRESSED&& event.Code == MouseCodes::LEFT){
        ParticleSystem& particleSys =  Application::GetParticleSystem();

        ParticleProps props{};
        props.Alive = true;
        props.Size = {0.01f,0.01f};
        props.Pos= m_RocketShip.Position;
        props.LifeTime = SEC(Core::RandomUInt32(0,6));
        props.Velocity = {Core::RandomFloat(-0.1f,1.1f),Core::RandomFloat(-0.1f,0.1f)};
        props.Color = {1.0f,0.4f,0.2f,1.0f};
        particleSys.DrawParticle(props);
    }
}
