#include "Application.h"
#include "AppTime.h"
#include "AssetManager.h"
#include "RendererThreadLoop.h"
 Application* Application::m_Application = nullptr;
void ChechCommands(Application* app,std::string Command){
    uint64_t argsStart = Command.find(" ");
    std::string Args{};
    if(argsStart == (uint64_t)-1){
        argsStart =0;
    }else{
        Args= Command.substr(argsStart+1,Command.size()-argsStart-1);
        Command = Command.substr(0,argsStart);
    }

    if(Command == "prtassets"){
        app->GetAssetManager()->DebugStatistics(false);
    }
    else if(Command == "find"){
        if(Args.size() ==0 || !Core::IsStringNumber(Args))
            return;
        uint64_t IdOfAsset = std::stoul(Args);
        if(Application::HasAsset(IdOfAsset))
            Core::Log("Has this asset Type:",Core::GetAssetTypeString(Application::GetAssetType(IdOfAsset)));

        else 
            Core::Log("This asset isn't loaded to asset manager.");

    }
    else if(Command == "pause"){
        Event event(EventType::PAUSE);
        Application::DispatchEvent(event);
    }
    else if(Command == "help"){
        Core::Log("prtassets -prints all loaded assets");
        Core::Log("exit -exits the program");
        Core::Log("pause -pauses the program or use again to unpause");
    }else if(Command == "exit"){
        app->QueueShutDown();
    }else{
        Core::Log("Invalid command type help for command list");
    }
}
void Application::CopyToClipBoard(const std::string_view& str){
    Application* app = GetApplication();
    glfwSetClipboardString(app->m_Window->GetHandle(),str.data());
}
std::string Application::GetClipBoardString(){
    Application* app = GetApplication();
    return std::string(glfwGetClipboardString(app->m_Window->GetHandle()));
}
void Application::LoadAllAssets(const std::string& path,const AssetType& typeToLoad){
    Application* app = Application::GetApplication();
    app->m_AssetManager.LoadAllAssets(path,typeToLoad);
    app->m_Renderer->WaitForIdle();
}

void RunCommandLineInputTemp(Application* inapp,std::atomic<bool>& threadRunning){
    std::string input{};
    while(threadRunning.load()){
        using namespace std::chrono_literals;
        std::this_thread::sleep_for(30ms);
        input =Core::ReadInputFromConsole(threadRunning);

        ChechCommands(inapp,input);

    
    if(input == "exit")
        return;
    }
}
AssetType Application::GetAssetType(GUUID id){
     Application* app = GetApplication();
    return app->GetAssetManager()->GetAssetType(id);
}
bool Application::HasAsset(GUUID id){
    Application* app = GetApplication();
    return app->GetAssetManager()->HasAsset(id);
}
bool Application::HasAsset(const std::string& str){
    Application* app = GetApplication();
    return app->GetAssetManager()->HasAsset(str);
}


bool Application::IsMouseClicked(const MouseCodes& codes,bool hold){
    Application* app = GetApplication();
    return app->m_InputSystem.IsMouseClicked(codes,hold);
} 
 bool Application::IsKeyPressed(const KeyCodes& codes){
      Application* app = GetApplication();
   return app->m_InputSystem.IsKeyPressed(codes);
}

 bool Application::IsKeyReleased(const KeyCodes& codes){
      Application* app = GetApplication();
    return app->m_InputSystem.IsKeyReleased(codes);
 }

 float Application::GetScroll(){
      Application* app = GetApplication();
    return app->m_InputSystem.GetScroll();
 }

Application::Application(){}
void Application::LogSystemAndAppInformation(){
    Core::Log("App information");
    std::cout << "  Build "<< Core::GetBuildConfiguration()<<"\n";
    std::cout << "  App version "<< GetApplicationSpecs().ApplicationVersion<<"\n";
    #ifdef __linux__
    std::cout << "  Platform LINUX\n";
    #elif __win32__
    std::cout << "  Platform WINDOWS\n";
    #endif
    Core::Log("Computer information");
    std::cout << "  RAM "<<Core::GetTotalAmountOfRam()/1024/1024<<"MB\n";
    std::cout << "  CPU "<<Core::GetCPUName()<<"\n";
    std::cout << "  Thread count "<<Core::GetCPUThreadCount()<<"\n";
    std::cout << "  Core count "<<Core::GetCPUCoreCount()<<"\n";
    std::cout << "  SSE "<<Core::GetCPUSupportedInscrutionSets().SSE<<"\n";
    std::cout << "  SSE2 "<<Core::GetCPUSupportedInscrutionSets().SSE2<<"\n";
    std::cout << "  SSE3 "<<Core::GetCPUSupportedInscrutionSets().SSE3<<"\n";
    std::cout << "  SSE4.1 "<<Core::GetCPUSupportedInscrutionSets().SSE41<<"\n";
    std::cout << "  SSE4.2 "<<Core::GetCPUSupportedInscrutionSets().SSE42<<"\n";
    std::cout << "  GPU "<<Core::GetGPUName();




}
bool Application::InitApplicationBackEnd(ApplicationSpecs specs){

    //Profilling
    if(std::filesystem::exists("ApplicationProfilling.txt")){
        std::filesystem::remove("ApplicationProfilling.txt");
    }

    m_Specs = specs;


    if(specs.OpenTerminal)
        OpenTerminalAndAttachToStream();
    m_ThreadPool.resize(Core::GetCPUThreadCount());

    tcgetattr(STDIN_FILENO,&m_DefaultConsoleSett);

     Core::EmptyLogFile();

#ifdef LINUXX11
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif
#ifdef LINUXWAYLAND
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_WAYLAND);
#endif
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);

     glfwInit();
     glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
     glfwWindowHint(GLFW_RESIZABLE, specs.IsWindowResizable);

    m_RendererDebugging = specs.RendererDebugging;

     m_Window = new Window(specs.WindowWidth, specs.WindowHeight, specs.WindowTitle);

     m_Camera.Init({ 0.0f,0.0f }, { 1.0f,1.0f },{(float)specs.WindowWidth,(float)specs.WindowHeight});

     RendererDesc desc{};
     desc.VertexCountPerDrawCall = 4*1000;
     desc.ClearColor = specs.ClearColor;
     desc.InitialCamera = &m_Camera;

     m_InputSystem.Init(m_Window->GetHandle());

   


     m_Renderer = new Renderer(desc, m_Window->GetHandle(), &m_InputSystem,&m_AssetManager);

     m_AssetManager.Init(this);
  
     //Init a* path finding algorith system
    // m_PathFinderSystem = new PathSystem(1000,1000,{0.025f,0.025f});

    //m_AssetManager.LoadAllAssets("/users/jimy/Repos/VulkanEngine/EngineResources/",AssetType::TEXTURE);
    m_AssetManager.LoadAllAssets("/users/jimy/Repos/VulkanEngine/EngineResources/",AssetType::SHADER);

     m_AssetManager.DebugStatistics(false);
     m_Renderer->InitializePipeline(500);
     
     m_FontSystem = new FontSystem();

     const std::string defaultFont{"FONTJetBrainsMono-Bold14"};

     Application::GetAssetManager()->LoadAllAssets("EngineResources/Fonts/",AssetType::FONT);
     m_FontSystem->SetFont(Core::GetStringHash(defaultFont));
     
     
     
     m_GUIRenderer = new GUIRenderer(this, false);
     m_Render = new Render(m_Renderer,m_GUIRenderer);
     //set default font
    m_Render->SetFont(m_FontSystem->GetCurrentFont(),m_FontSystem->GetCurrentFont().GetData()->FontSize,m_FontSystem->GetCurrentFont().GetData()->Color);
   

     m_PickBuffer = new Float2[m_Renderer->GetViewPortExtent().width*m_Renderer->GetViewPortExtent().height];
     m_PickBufferSize = m_Renderer->GetViewPortExtent().width*m_Renderer->GetViewPortExtent().height*sizeof(Float2);

     if(specs.AppDebugging)
        LogSystemAndAppInformation();
    LoadEngineResources();
    
     return true;

 }
     bool Application::DeleteApplication(){
        delete Application::GetApplication();
        return true;
    }
PathAgentHandle Application::CreatePathAgent(const Float2& position,const Float2& size,const AgentType& type){
    Application* app = Application::GetApplication();
    return app->m_PathFinderSystem->CreateAgent(position,size,type);
}
Float2 Application::GetMousePosChange(){
    Application* app = Application::GetApplication();
    return app->m_InputSystem.GetMousePosChange();
}
Float2 Application::GetMousePosChangeNorm(){
    Application* app = Application::GetApplication();
    return { (app->m_InputSystem.GetMousePosChange().x/app->m_Renderer->GetViewPortExtent().width*0.f),(app->m_InputSystem.GetMousePosChange().y / app->m_Renderer->GetViewPortExtent().height)};
}
    uint64_t Application::GetAssetCount(const AssetType& type){
        Application* app = Application::GetApplication();
        return app->m_AssetManager.GetAssetCount(type);
    } 

 Float2 Application::GetMousePos()
 {
    Application* app = GetApplication();
     return app->m_InputSystem.GetMousePos();
 }

 Float2 Application::GetMousePosNorm()
 {
    Application* app = GetApplication();
     return { (app->m_InputSystem.GetMousePos().x/app->m_Renderer->GetViewPortExtent().width*2.f)-1.0f,1.0f-(app->m_InputSystem.GetMousePos().y / app->m_Renderer->GetViewPortExtent().height*2.0f )};
 }

 Float2 Application::GetWorldMousePos()
 {
    Application* app = GetApplication();
     return app->m_InputSystem.GetWorldMousePos(app->m_Camera.GetPosition(), app->m_Camera.GetScale(), { (float)app->m_Renderer->GetViewPortExtent().width,(float)app->m_Renderer->GetViewPortExtent().height });
 }

 GUUID Application::GetCurrentlyHoveredPixelID()
 {
    Application* app = GetApplication();
    Float2 MousePos = GetMousePos();
    Float2 rawID{};
    if(!Core::ReadPixel(app->m_PickBuffer,app->m_Renderer->GetViewPortExtent().width,app->m_Renderer->GetViewPortExtent().height,MousePos.x,MousePos.y,&rawID)){
        return GUUID(0);
    }
    uint64_t* ID = (uint64_t*)&rawID;
     return GUUID(*ID);
 }

void Application::DrawRendererStatistics(){
       GUIRenderer* gui = (GUIRenderer*)Application::GetGUIRenderer();
        RendererStatistics& statistics = Application::GetApplication()->m_RendererStatistics;    
        
      //  Asset<Font> font = Application::GetAsset<Font>("EngineResources/Fonts/JetBrainsMono-Bold.ttf");
            gui->Panel("GuiStatistics",{-0.7f,0.7f},{1.0f,1.0f,0.5f,1.0f},{0.3f,0.3f});

            GUI::BorderStyle style{sizeof(GUI::BorderStyle)};
            style.BorderWidth = 0.01f;
            style.DrawBorder = true;
            style.BorderColor = {1.0f,0.0f,0.0f,1.0f};
            style.BackGroundColor = {0.0f,1.0f,1.0f,1.0f};
            gui->PushStyle(GUI::Style::BORDER,&style);

            if(gui->IsObjectHovered("DrawCallCount"))
                gui->Tooltip("Last frame total\ndraw call count",{0.2f,0.07f},{0.1f,-0.1f},{1.0f,1.0f,1.0f,0.9f},{0.0f,0.0f,0.0f,0.0f},Core::GetStringHash("DrawCallCount"));
            gui->Text("DrawCallCount","DRAWCALL: "+std::to_string(statistics.DrawCallCount),{0.0f,0.90f},{1.0f,1.0f,1.0f,1.0f},{1.0f,0.10f});
            if(gui->IsObjectHovered("TriangleCount"))
                gui->Tooltip("Last frame \ntotal triangle count",{0.2f,0.07f},{0.1f,-0.1f},{1.0f,1.0f,1.0f,0.9f},{0.0f,0.0f,0.0f,0.0f},Core::GetStringHash("TriangleCount"));
            gui->Text("TriangleCount","TRIANGLE: "+std::to_string(uint32_t(statistics.VertexCount/3.f)),{0.0f,0.70f},{1.0f,1.0f,1.0f,1.0f},{1.0f,0.10f});
            if(gui->IsObjectHovered("VertexCount"))
                gui->Tooltip("Last frame total vertex count",{0.2f,0.07f},{0.1f,-0.1f},{1.0f,1.0f,1.0f,0.9f},{0.0f,0.0f,0.0f,0.0f},Core::GetStringHash("VertexCount"));
            gui->Text("VertexCount","VERTEX: "+std::to_string(statistics.VertexCount),{0.0f,0.50f},{1.0f,1.0f,1.0f,1.0f},{1.0f,0.10f});
               if(gui->IsObjectHovered("Instance"))
                gui->Tooltip("Last frame total instance count",{0.2f,0.07f},{0.1f,-0.1f},{1.0f,1.0f,1.0f,0.9f},{0.0f,0.0f,0.0f,0.0f},Core::GetStringHash("Instance"));
            gui->Text("Instance","INSTANCE: "+std::to_string(statistics.InstanceCount),{0.0f,0.30f},{1.0f,1.0f,1.0f,1.0f},{1.0f,0.10f});

            std::string deltatimeString = std::to_string(statistics.ApplicationThreadFrameTime);

            uint64_t Index = deltatimeString.find_last_of(".");
            uint32_t Prec = 3;
            deltatimeString = deltatimeString.substr(0,Index+Prec);
            if(gui->IsObjectHovered("Frametime"))
                gui->Tooltip("Last frame time for the main thread",{0.2f,0.07f},{0.1f,-0.1f},{1.0f,1.0f,1.0f,0.9f},{0.0f,0.0f,0.0f,0.0f},Core::GetStringHash("Frametime"));
            gui->Text("Frametime","FRAMETIME: "+deltatimeString,{0.0f,0.10f},{1.0f,1.0f,1.0f,1.0f},{1.0f,0.10f});

            deltatimeString = std::to_string(statistics.RendererThreadFrameTime);
            Index = deltatimeString.find_last_of(".");
            deltatimeString = deltatimeString.substr(0,Index+Prec);
           if(gui->IsObjectHovered("RenderThreadTime"))
                gui->Tooltip("Last frame time \nfor the renderer\n thread",{0.2f,0.07f},{0.1f,-0.1f},{1.0f,1.0f,1.0f,0.9f},{0.0f,0.0f,0.0f,0.0f});
           gui->Text("RenderThreadTime","FRAMETIMERENDER"+deltatimeString,{0.0f,-0.1f},{1.0f,1.0f,1.0f,1.0f},{1.0f,0.10f});

            gui->PopStyle();
            gui->EndPanel();



}
void Application::Shutdown(){
    Application* app = GetApplication();
    
    //set the  font color of cout to default.
    tcsetattr(STDIN_FILENO,TCSANOW,&app->m_DefaultConsoleSett);
    std::cout << "\033[0m"<<std::flush;
    std::cout << "Shutting Down...\n";

    app->m_RendererThread->join();

    app->m_LayerController.DestroyLayers();
    app->m_Running = false;
    app->m_Renderer->FinishExecution();

    
    app->DeleteApplication();
}
void Application::QueueShutDown(){
    Application::GetApplication()->m_Running =false;
    Event event(EventType::WINDOWSHUTDOWN);
    Application::DispatchEvent(event);
}

 void Application::LoadAssets(std::string Path, AssetType type)
 {
    Application* app = GetApplication();
     app->m_AssetManager.LoadAllAssets(Path, type);
 }

bool Application::RunCollision(Float2& fPos,Float2& fSize,Float2& sPos,Float2& sSize){
    Application* app= Application::GetApplication();
   return  app->m_CollisionSystem.DefaultCollisionFunction(fPos,fSize,sPos,sSize);
}
void Application::RunCollisionAsync(void* objData,uint32_t posOffset,uint32_t sizeOffset,uint64_t objCount,uint64_t stride,int32_t isCollidedOffset){
    Application* app= Application::GetApplication();
    app->m_CollisionSystem.RunCollisionsAsync((char*)objData,posOffset,sizeOffset,objCount,stride,isCollidedOffset);
}
void Application::RunAStar(){

}
void Application::UpdateContent(uint32_t index){

    Buffer* buffer = Application::GetRenderer()->GetPickingBuffer(index);
    Application* app = Application::GetApplication();
  
    buffer->LoadFromBufferToVar(Application::GetApplication()->m_PickBuffer,Application::GetApplication()->m_PickBufferSize);

}
void Application::SetGlobalTimer(GUUID id,float time,void(*CallbackFn)(void*),void* arg ){
    Application* app = Application::GetApplication();
    app->m_GlobalTimers[id] = {time,CallbackFn,arg};
}
void Application::EndGlobalTimer(GUUID id){
    Application* app = Application::GetApplication();
    auto index = app->m_GlobalTimers.find(id);
    if(index != app->m_GlobalTimers.end()){
        app->m_GlobalTimers.erase(index);
    }
}
std::string Application::GetThreadName(std::thread::id threadID){
    Application* app = GetApplication();
    auto index = app->m_ThreadNames.find(threadID);
    if(index == app->m_ThreadNames.end())
        return "";
    return index->second;
}
void Application::UpdateRendererStatistics(){
        RendererStatistics& statistics = Application::GetApplication()->m_RendererStatistics;    
        const float updatePeriod{SEC(0.15f)};
        m_RendererStatisticsUpdate -= m_DeltaTime;
       if(m_RendererStatisticsUpdate <=0.0f){
            statistics.RendererThreadFrameTime = Application::GetRendererThreadFrameTime();
            statistics.ApplicationThreadFrameTime = Application::GetDeltaTime();
            statistics.VertexCount = Application::GetRenderer()->GetVertexCount();
            statistics.InstanceCount = Application::GetRenderer()->GetInstanceCount();
            statistics.DrawCallCount = Application::GetRenderer()->GetDrawCall();
            m_RendererStatisticsUpdate = updatePeriod;
        }
}
void Application::LoadEngineResources(){
    Application* app = Application::GetApplication();

    app->m_AssetManager.LoadAllAssets("EngineResources/",AssetType::NONE);
}
void Application::DispatchEvent(Event& event){
    Application* app = Application::GetApplication();

    if(event.GetEventType() == EventType::WINDOWRESIZE){
        delete[] app->m_PickBuffer;
        app->m_PickBufferSize = app->m_Renderer->GetViewPortExtent().width*app->m_Renderer->GetViewPortExtent().height*sizeof(Float2);
        app->m_PickBuffer = new Float2[app->m_PickBufferSize];
    }
    if(event.GetEventType() == EventType::APPSHUTDOWN){
        app->m_Running = false;
    }


    app->m_GUIRenderer->OnEvent(event);
    app->m_FontSystem->OnEvent(event);
    app->m_Renderer->OnEvent(event);
    app->m_LayerController.OnEvent(event);
 }
float Application::GetGlobalTimerTime(GUUID id){
    Application* app = Application::GetApplication();
    auto index = app->m_GlobalTimers.find(id);
    if(index != app->m_GlobalTimers.end())
        return index->second.TimerTime;
    return -1;
}
void Application::UpdateGlobalTimers(){
    Application* app = Application::GetApplication();

    float deltaTime = (float)app->m_DeltaTime;
    for(auto it = app->m_GlobalTimers.begin();it != app->m_GlobalTimers.end();){
        it->second.TimerTime-=deltaTime;
        if(it->second.TimerTime <= 0.0f){
            if(it->second.CallbackFn)
                it->second.CallbackFn(it->second.Arg);
            it = app->m_GlobalTimers.erase(it);
        }else{
            it++;
        }
    }
}
void Application::SetCursor(Core::Cursor cursor,Asset<Texture> customCursor){
    Application* app = Application::GetApplication();
    GLFWcursor* glfwCursor{};
    switch(cursor){
        case Core::Cursor::ARROW:{
            glfwCursor = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
            break;
        }
        case Core::Cursor::BEAM:{
            glfwCursor = glfwCreateStandardCursor(GLFW_IBEAM_CURSOR);
            break;
        }
        case Core::Cursor::HAND:{
            glfwCursor = glfwCreateStandardCursor(GLFW_HAND_CURSOR);
            break;
        }
        case Core::Cursor::CUSTOM:{
            //GLFWimage image{};
            //glfwCursor= glfwCreateCursor(&image,0,0);
            Core::Log("Not implemented");
            break;
        }

        default:{
            Core::Log("Not implemented");
            return;
        }
    }
    glfwSetCursor(app->m_Window->GetHandle(),glfwCursor);
}
void Application::Run(){
    std::atomic<bool> ThreadRunning(true);
    Application* app = GetApplication();
    GUIRenderer* gui = app->m_GUIRenderer;
    app->m_Running = true;

   // std::thread InputThread(RunCommandLineInputTemp,app,std::ref(ThreadRunning));
    app->m_RendererThread = new std::thread(RendererLoop,app->m_Renderer,app->m_GUIRenderer,app->m_Render);

    //Init thread names
    app->m_ThreadNames[app->m_RendererThread->get_id()] = "RendererThread";
   // app->m_ThreadNames[InputThread.get_id()] = "InputThread";
    app->m_ThreadNames[std::this_thread::get_id()] = "MainThread";

    //temp
    double updateInterval{1/60};

    app->m_LastFrameTime = Time::GetTimeMs();
    while(!glfwWindowShouldClose(app->m_Window->GetHandle())&& app->m_Running){

        //TEMP
        app->UpdateRendererStatistics();
      
        app->m_LayerController.RunQueue();
        app->m_InputSystem.ResetMouseChange();

        app->m_DeltaTime = Time::GetTimeMs() - app->m_LastFrameTime;
        app->m_LastFrameTime = Time::GetTimeMs();
        double start = Time::GetTimeNs();
   
        //UpdateGlobalTimers();
        app->m_Renderer->SetApplicationThreadFrameTime(app->m_DeltaTime);
        
       // if(app->m_Specs.AppDebugging)
           // app->m_PathFinderSystem->RenderGrid();

        if(app->m_Renderer->GetSwapChainState() == VK_SUCCESS){
            app->m_LayerController.UpdateLayers(app->m_DeltaTime);
        
     //   app->m_PathFinderSystem->ResetGrid();


        if(app->m_Render->GetReadyFrameCount() < MAX_FRAME_DRAWS){
            app->m_Render->StartQueue(*Application::GetCurrentCamera());
            
            app->m_LayerController.RenderLayers(app->m_DeltaTime);
            app->m_Render->StartGUIQueue();
           
            app->m_ParticleSystem.UpdateAndDraw(app->m_DeltaTime,true);
            app->m_LayerController.UpdateGUILayers();
              if(app->m_RendererDebugging){
                 DrawRendererStatistics();
            }
            gui->EndGUI();
            app->m_Render->FinishQueue();

     }else{
        app->m_ParticleSystem.UpdateAndDraw(app->m_DeltaTime,false);
     }


    }

      

        app->m_InputSystem.ResetInput();

        glfwSwapBuffers(app->m_Window->GetHandle());
        glfwPollEvents();
    
        double end = Time::GetTimeNs();
        using namespace std::chrono_literals;
        std::this_thread::sleep_for(10ms);


    }
    AppShutdownEvent event{};
    DispatchEvent(event);

    ThreadRunning.store(false);
    app->m_Running = false;
    //InputThread.join();
    
    tcsetattr(STDIN_FILENO,TCSANOW,&app->m_DefaultConsoleSett);
    Shutdown();

}
    Application::~Application(){

        m_ParticleSystem.Shutdown();
        delete m_Window;

        delete m_FontSystem;
        delete m_GUIRenderer;
        delete m_Render;
        m_AssetManager.Shutdown();
        delete m_Renderer;

        delete[] m_PickBuffer;
      //  delete m_PathFinderSystem;


        glfwTerminate();
    }
    void Application::OpenTerminalAndAttachToStream(){
        //linux
       Core::Log("Not yet implemented");
    }


 