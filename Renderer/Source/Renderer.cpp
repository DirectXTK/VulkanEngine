#include "Renderer.h"
#include "SwapChain.h"
#include "Pipeline.h"
#include "Device.h"
#include "InputSystem.h"
#include "Texture.h"
#include "Context.h"
#include "AssetManager.h"
#include "FontSystem.h"
#include "GUI.h"
#include "CommandBuffer.h"


#include "Debug.h"


#include "glslang/Public/ShaderLang.h"


Renderer::Renderer(RendererDesc desc, GLFWwindow* window, InputSystem* inputsystem,AssetManager* assetManager) {
    

    m_RendererDesc = desc;
    m_RendererDesc.Viewport.minDepth = 1.0f;
    m_RendererDesc.Viewport.maxDepth = 0.0f;

    m_Window = window;
    m_ClearColor = desc.ClearColor;
    m_AssetManager = assetManager;
    //m_VertexBufferSize = 3*100;
   //Create vulkan instance

    InstanceDesc instancedesc{};
    instancedesc.ApiVersion = VK_API_VERSION_1_4;
    instancedesc.ValidationLayersEnabled = true;
    m_Instance = VulkanInstance::CreateInstance(instancedesc, &m_Messenger);

    CreateSurface(window, &m_Surface);

    VulkanInstance::GetPhysicalDevice(m_Instance, m_Surface,&m_PhysicalDevice);

    m_SwapChainDetails = SwapChain::GetSwapChainCapabilities(m_PhysicalDevice, m_Surface);

    m_QueueFamilies = VulkanInstance::GetQueueFamilies(m_PhysicalDevice, m_Surface);

   m_Device = LogicalDevice::CreateLogicalDevice(m_PhysicalDevice, m_QueueFamilies);

    LogicalDevice::GetQueues(m_Device, m_QueueFamilies, &m_GraphicsQ, &m_PresentationQ);

       Context context = new ContextData();
    context->PDevice = m_PhysicalDevice;
    context->Device = m_Device;
    context->GraphicsQueue = m_GraphicsQ;
    context->QueueFamil = m_QueueFamilies;
    context->TempBuffer = &m_TempBuffers[0];
    context->mRenderer = this;
    
    m_Context = context;
    m_SwapChain = new SwapChain(m_Window,m_Instance,m_Context, m_Surface);
    m_SwapChainDetails = m_SwapChain->GetSwapChainCapabilities();
    m_SwapChain->CreateSwapChain(MAX_FRAME_DRAWS);

    //Allocation 
    m_ParticleVertexData = new VertexParticleData[m_MaxInstanceVertexCount];
    m_ParticleInstanceData = new InstanceParticleData[m_MaxInstanceCount];
   
    BufferDesc UniformBufferDesc{};
    UniformBufferDesc.Device = m_Device;
    UniformBufferDesc.Memoryflags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    UniformBufferDesc.Physdevice = m_PhysicalDevice;
    UniformBufferDesc.Sharingmode = VK_SHARING_MODE_EXCLUSIVE;
    UniformBufferDesc.Usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    UniformBufferDesc.SizeBytes = sizeof(UniformCameraBufferData);  
    for(uint32_t i =0;i < m_UniformBuffer.size();i++)
         m_UniformBuffer[i] = new Buffer(UniformBufferDesc);
  
    CreateCommandBuffers();
    context->CommandPool =m_GraphicsPool.GetCommandPool();
    m_Context->CommandPool = m_GraphicsPool.GetCommandPool();
    m_Context->TransferCommandBuffer =CommandBuffer::StartSingleUseCommandBuffer(m_Context,m_ThreadCommandPool.GetCommandPool());

    BufferDesc stgBuffDesc{};
    stgBuffDesc.Device = m_Device;
    stgBuffDesc.Memoryflags = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT|VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    stgBuffDesc.Physdevice = m_PhysicalDevice;
    stgBuffDesc.Sharingmode = VK_SHARING_MODE_EXCLUSIVE;
    stgBuffDesc.SizeBytes = TEXTURESTAGGINGBUFFERSIZE;
    stgBuffDesc.Usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    for(uint32_t i=0 ;i < MAX_FRAME_DRAWS;i++){
        m_TextureTransferBuffer[i] = new Buffer(stgBuffDesc);

    }

    uint32_t* Pixels = new uint32_t[1];

    Pixels[0] = 0xFFFFFFFF;
    TextureCreateInfo whiteTextureCreateInfo{};
    whiteTextureCreateInfo.Width =1;
    whiteTextureCreateInfo.Height=1;
    whiteTextureCreateInfo.Pixels = Pixels;
    whiteTextureCreateInfo.Format = VK_FORMAT_R8G8B8A8_UNORM;
    whiteTextureCreateInfo.ImageUsageFlags = VK_IMAGE_USAGE_SAMPLED_BIT;
    
    m_BlankWhiteTexture = new Texture(context, whiteTextureCreateInfo,TextureType::Texture);
    m_TextureEntries[0].at(0).id =0;
    delete[] Pixels;
    
    CreateDescriptorSets();
    m_RenderPass = Pipeline::CreateRenderPass(m_Device, m_SwapChain->GetFormat());

 

    VkFormat format = Core::ChooseBestFormat(m_PhysicalDevice, { VK_FORMAT_R32G32_UINT }, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT);
    VkFormat DepthStencilFormat = Core::ChooseBestFormat(m_PhysicalDevice, { VK_FORMAT_D32_SFLOAT_S8_UINT }, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);

    TextureCreateInfo colorAttachTextureInfo{};
    colorAttachTextureInfo.Format =format;
    colorAttachTextureInfo.Width = m_SwapChain->GetExtent().width;
    colorAttachTextureInfo.Height = m_SwapChain->GetExtent().height;
    colorAttachTextureInfo.ImageTilling =  VK_IMAGE_TILING_OPTIMAL;
    colorAttachTextureInfo.ImageUsageFlags = VkImageUsageFlagBits(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    colorAttachTextureInfo.MemoryPropertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    colorAttachTextureInfo.SharingMode = VK_SHARING_MODE_EXCLUSIVE;
    colorAttachTextureInfo.Format = VK_FORMAT_R32G32_UINT;

    m_ColorAttachments.resize(MAX_FRAME_DRAWS);
    m_DepthStencilAttachments.resize(MAX_FRAME_DRAWS);

    
            for(uint32_t i =0;i < m_ColorAttachments.size();i++){
                delete m_ColorAttachments[i];
                m_ColorAttachments[i] = new Texture(m_Context,colorAttachTextureInfo,TextureType::Custom);
                m_ColorAttachments[i]->TrasitionFormat(true,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,m_Context->TransferCommandBuffer);
            }

    //change creat info for depth buffer
    colorAttachTextureInfo.ImageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    colorAttachTextureInfo.ImageUsageFlags = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    colorAttachTextureInfo.Format = DepthStencilFormat;

    for(uint32_t i=0;i < m_DepthStencilAttachments.size();i++)
        m_DepthStencilAttachments[i] =new Texture(m_Context,colorAttachTextureInfo,TextureType::DepthStencilAttachment);

    CreateFrameBuffers();


    CreateSamaphore();


    m_VertexCount = desc.VertexCountPerDrawCall;
    m_VertexMaxCountGUI = desc.VertexCountPerDrawCall;

    BufferDesc VertexBufferDesc{};
    VertexBufferDesc.SizeBytes = desc.VertexCountPerDrawCall * sizeof(Vertex);
    VertexBufferDesc.Usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VertexBufferDesc.Sharingmode = VK_SHARING_MODE_EXCLUSIVE;
    VertexBufferDesc.Physdevice = m_PhysicalDevice;
    VertexBufferDesc.Device = m_Device;
    VertexBufferDesc.Memoryflags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;


    m_VertexBufferGeometry.push_back(new Buffer(VertexBufferDesc));
    VertexBufferDesc.SizeBytes = m_VertexMaxCountGUI * sizeof(Vertex);
    m_VertexBufferGUI.push_back( new Buffer(VertexBufferDesc));

    m_VertexBufferOutlines.push_back(new Buffer(VertexBufferDesc));



    // VertexBufferDesc.SizeBytes = desc.VertexCountPerDrawCall * sizeof(Vertex)*20000;

    m_VerticesGUI = new Vertex[m_VertexMaxCountGUI];
    m_VerticesQuad = new Vertex[m_VertexCount];
    m_Vertices = new Vertex[m_VertexCount];

    BufferDesc StaggingBufferDesc{};
    StaggingBufferDesc.SizeBytes = desc.VertexCountPerDrawCall * sizeof(Vertex);
    StaggingBufferDesc.Usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    StaggingBufferDesc.Sharingmode = VK_SHARING_MODE_EXCLUSIVE;
    StaggingBufferDesc.Physdevice = m_PhysicalDevice;
    StaggingBufferDesc.Device = m_Device;
    StaggingBufferDesc.Memoryflags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    m_StaggingBufferGeometry.push_back(new Buffer(StaggingBufferDesc));
    StaggingBufferDesc.SizeBytes = m_VertexMaxCountGUI * sizeof(Vertex);
    m_StaggingBufferGUI.push_back( new Buffer(StaggingBufferDesc));

    m_StaggingBufferOutlines.push_back( new Buffer(StaggingBufferDesc));


    //temp

    m_Indices = new uint32_t[(uint32_t)(m_VertexCount * 1.5)];
    uint32_t offset{};
    for (int i = 0; i < m_VertexCount * 1.5; i += 6) {

        m_Indices[i] = offset+1;
        m_Indices[i + 1] = offset +2;
        m_Indices[i + 2] = offset + 3;

        m_Indices[i + 3] = offset +3;
        m_Indices[i + 4] = offset ;
        m_Indices[i + 5] = offset+1 ;
        offset += 4;
    }


    BufferDesc IndexBufferDesc{};
    IndexBufferDesc.SizeBytes = uint64_t(desc.VertexCountPerDrawCall * sizeof(uint32_t) * 1.5f);
    IndexBufferDesc.Usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    IndexBufferDesc.Sharingmode = VK_SHARING_MODE_EXCLUSIVE;
    IndexBufferDesc.Physdevice = m_PhysicalDevice;
    IndexBufferDesc.Device = m_Device;
    IndexBufferDesc.Memoryflags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;




    m_IndexBuffersQuad = new Buffer(IndexBufferDesc);
    m_IndexBufferVertices =new Buffer(IndexBufferDesc);

    m_IndexBuffersQuad->UploadToBuffer(m_Device, m_Indices, 0);
    for (int i = 0; i < m_VertexCount * 1.5; i++) {
        m_Indices[i] = i;
     }
    m_IndexBufferVertices->UploadToBuffer(m_Device,m_Indices,0);
    delete[] m_Indices;

    //VkFormat format2 = Core::ChooseBestFormat(m_PhysicalDevice,{ VK_FORMAT_R32G32_UINT },VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT);

// m_FrameImageIndexed = new Image(m_PhysicalDevice,m_Device,format2,VK_SHARING_MODE_EXCLUSIVE,VK_IMAGE_USAGE_STORAGE_BIT,  VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT           ,VK_IMAGE_TILING_OPTIMAL,m_SwapChain->GetExtent().width,m_SwapChain->GetExtent().height);

    CreatePickingImage();
 

   

    //Init CameraUniformBuffer and descriptors.
    m_UniformCameraData.GeometryCamera = glm::identity<glm::mat4>();
    m_UniformCameraData.GUICamera = glm::identity<glm::mat4>();

    for(uint32_t i=0;i < m_UniformBuffer.size();i++){
        m_UniformBuffer[i]->UploadToBuffer(m_Device,&m_UniformCameraData,sizeof(UniformCameraBufferData));
        m_DescriptorSetCamera[i].WriteTo(0,1,*m_UniformBuffer[i]->GetBuffer(),sizeof(UniformCameraBufferData));

    }

    //Make swapchain image layout present
   // VkCommandBuffer commandBuffer =CommandBuffer::StartSingleUseCommandBuffer(m_Context,m_Context->CommandPool);
    for(uint32_t i=0;i < m_SwapChain->GetSwapChainImageCount();i++){
        m_SwapChain->GetSwapChainImage(i)->TrasitionFormat(false,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,m_Context->TransferCommandBuffer);
    }
    //CommandBuffer::EndSingleUseCommandBuffer(m_Context,m_Context->CommandPool,commandBuffer);


    CommandBuffer::EndSingleUseCommandBuffer(m_Context,m_ThreadCommandPool.GetCommandPool(),m_Context->TransferCommandBuffer);
    
    
    auto cmdBuffer = CommandBuffer::StartSingleUseCommandBuffer(m_Context,m_Context->CommandPool);
    m_CurrentCommandBuffer = cmdBuffer;
    RunBufferCopyCommands();
    CommandBuffer::EndSingleUseCommandBuffer(m_Context,m_Context->CommandPool,cmdBuffer);

    for(uint32_t i=0 ;i < m_TempBuffers[m_CurrentFrame].size();i++){
        delete m_TempBuffers[m_CurrentFrame].at(i);
    }
    m_TempBuffers[m_CurrentFrame].clear();

    m_Context->TransferCommandBuffer = m_TransferCommandBuffers[m_CurrentFrame];
    VkCommandBufferBeginInfo bufferBeginInfo{};
    bufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkResetCommandBuffer(m_Context->TransferCommandBuffer, VK_COMMAND_BUFFER_RESET_RELEASE_RESOURCES_BIT);
    vkBeginCommandBuffer(m_Context->TransferCommandBuffer,&bufferBeginInfo);

}
    void Renderer::OnWindowResize(uint32_t width,uint32_t height){
        m_ResizeWindow=true;
        m_NewWindowSize ={(float)width,(float)height};
    }
void Renderer::DrawInstance(const Float2& pos,const Float4 color,const Float2 size,GUUID ID,Animator animation){
    if(!m_GUIRendering&&Core::IsFrustomCullable(m_CameraPos,m_CameraSize,GetViewPortExtent().width/GetViewPortExtent().height,pos,size))
        return; 
    if(m_InstanceOffset+1 >= m_MaxInstanceCount||m_CurrentInstanceVertexIndex+4 >= m_MaxInstanceVertexCount){
        #ifdef DEBUG
        Core::Log(ErrorType::Warning,"Instance limit reached DrawParticle()", "C",m_CurrentInstanceVertexIndex,"MaxInst ",m_InstanceOffset);
        #endif
        return;
    }

    #ifdef DEBUG
    if(!animation)
        Core::Log("Animation isn't loaded properly or loaded at all DrawInstance()");
    #endif

    Asset<Texture> texture = animation.GetCurrentTexture();
    GUUID textureID = animation.GetCurrentTexture().GetID();
    uint32_t textureIndex = animation.GetTextureIndex();
    if(m_InstanceOffset ==0){
            m_LastInstanceObjectSize = size;
            m_LastInstanceObjectColor = color;
    }
    if(m_LastInstanceObjectColor == color||m_LastInstanceObjectSize == size|| (m_LastInstanceObjectTextureUUID == 0&& m_LastInstanceObjectTextureUUID == textureID) ){
        m_ParticleInstanceData[m_InstanceOffset].Position = {pos.x,pos.y,0.0f};
        m_ParticleInstanceData[m_InstanceOffset].ID = ID;  
        m_InstanceOffset++;
        m_InstanceCount++;
    }
    if(textureID ==0){
         m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = { 0.0f,1.0f };
        m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = { 0.0f,0.0f };
        m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = { 1.0f,0.0f };
        m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = { 1.0f,1.0f };
    }



    if(textureID != m_LastInstanceObjectTextureUUID){
    auto texture = m_AssetManager->GetAsset<Texture>(textureID);
    auto it = m_TextureStorageBufferLoadedTextures[m_CurrentFrame].find(textureID);
    if(it != m_TextureStorageBufferLoadedTextures[m_CurrentFrame].end()){
        

        if(m_TextureStorageBuffer[m_CurrentFrame][it->second.TextureIndex].GetData()->IsAtlas()){
            m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[0];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[1];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[2];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[3];
        }else{
            m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = { 0.0f,1.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = { 0.0f,0.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = { 1.0f,0.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = { 1.0f,1.0f };
        }
        m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureID =it->second.TextureIndex;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+1].TextureID =it->second.TextureIndex;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+2].TextureID =it->second.TextureIndex;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+3].TextureID =it->second.TextureIndex;

        m_LastInstanceObjectTextureUUID = textureID;
    }
    else if(texture){
        
        if(texture.GetData()->IsAtlas()){
            m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[0];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[1];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[2];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[3];
        }else{
            m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = { 0.0f,1.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = { 0.0f,0.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = { 1.0f,0.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = { 1.0f,1.0f };
        }
        m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureID =m_ParticleDescriptorOffset;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+1].TextureID =m_ParticleDescriptorOffset;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+2].TextureID =m_ParticleDescriptorOffset;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+3].TextureID =m_ParticleDescriptorOffset;

        m_LastInstanceObjectTextureUUID = textureID;

        m_TextureStorageBuffer[m_CurrentFrame][m_ParticleDescriptorOffset] = texture;
        m_TextureStorageBufferLoadedTextures[m_CurrentFrame][textureID] = {m_CurrentInstanceVertexIndex,m_ParticleDescriptorOffset};

        m_ParticleDescriptorOffset++;
    }   

    }
     m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[0];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[1];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[2];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[3];

    m_ParticleVertexData[m_CurrentInstanceVertexIndex].Color= color;
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+1].Color= color;
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+2].Color= color;
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+3].Color= color;

    
    
    m_ParticleVertexData[m_CurrentInstanceVertexIndex].BasePosition= {-1.0f*size.x,-1.0f*size.y,0.0f};
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+1].BasePosition= {-1.0f*size.x,+size.y,0.0f};
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+2].BasePosition= {+size.x,+size.y,0.0f};
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+3].BasePosition= {+size.x,-1.0f*size.y,0.0f};

        m_ParticleInstanceData[m_InstanceOffset].Position = {pos.x,pos.y,0.0f};
        m_ParticleInstanceData[m_InstanceOffset].ID = ID;  

    m_InstanceOffset++;
    m_InstanceCount++;
}
void Renderer::DrawInstance(const Float2& pos,const Float4 color,const Float2 size,GUUID ID,GUUID textureID,int textureIndex){
    if(!m_GUIRendering&&Core::IsFrustomCullable(m_CameraPos,m_CameraSize,GetViewPortExtent().width/GetViewPortExtent().height,pos,size))
            return;
    if(m_InstanceOffset+1 >= m_MaxInstanceCount||m_CurrentInstanceVertexIndex+4 >= m_MaxInstanceVertexCount){
        #ifdef DEBUG
        Core::Log(ErrorType::Warning,"Instance limit reached DrawParticle()", "C",m_CurrentInstanceVertexIndex,"MaxInst",m_InstanceOffset);
        #endif
        return;
    }

    if(m_InstanceOffset ==0){
            m_LastInstanceObjectSize = size;
            m_LastInstanceObjectColor = color;
    }

    if(m_LastInstanceObjectColor != color||m_LastInstanceObjectSize != size|| ( m_LastInstanceObjectTextureUUID != textureID) ){
  
            m_LastInstanceObjectSize = size;
            m_LastInstanceObjectColor = color;
            FlushInstance();
          
    }
    //fix here
    if(textureID ==0){
            m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = { 0.0f,1.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = { 0.0f,0.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = { 1.0f,0.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = { 1.0f,1.0f };

        m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureID =0;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+1].TextureID =0;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+2].TextureID =0;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+3].TextureID =0;
        m_LastInstanceObjectTextureUUID=0;

    }else{
    //Load texture
    if(textureID != m_LastInstanceObjectTextureUUID){
    auto texture = m_AssetManager->GetAsset<Texture>(textureID);
    auto it = m_TextureStorageBufferLoadedTextures[m_CurrentFrame].find(textureID);
    if(it != m_TextureStorageBufferLoadedTextures[m_CurrentFrame].end()){
        

        if(m_TextureStorageBuffer[m_CurrentFrame][it->second.TextureIndex].GetData()->IsAtlas()){
            m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[0];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[1];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[2];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[3];
        }else{
            m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = { 0.0f,1.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = { 0.0f,0.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = { 1.0f,0.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = { 1.0f,1.0f };
        }
        m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureID =it->second.TextureIndex;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+1].TextureID =it->second.TextureIndex;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+2].TextureID =it->second.TextureIndex;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+3].TextureID =it->second.TextureIndex;

        m_LastInstanceObjectTextureUUID = textureID;
    }
    else if(texture){
      
        if(texture.GetData()->IsAtlas()){

            m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[0];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[1];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[2];
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = texture.GetData()->GetTextureCoords(textureIndex)->Coords[3];
        }else{
            m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureCords = { 0.0f,1.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 1].TextureCords = { 0.0f,0.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 2].TextureCords = { 1.0f,0.0f };
            m_ParticleVertexData[m_CurrentInstanceVertexIndex + 3].TextureCords = { 1.0f,1.0f };
        }
        m_ParticleVertexData[m_CurrentInstanceVertexIndex].TextureID =m_ParticleDescriptorOffset;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+1].TextureID =m_ParticleDescriptorOffset;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+2].TextureID =m_ParticleDescriptorOffset;
        m_ParticleVertexData[m_CurrentInstanceVertexIndex+3].TextureID =m_ParticleDescriptorOffset;

        m_LastInstanceObjectTextureUUID = textureID;

        m_TextureStorageBuffer[m_CurrentFrame][m_ParticleDescriptorOffset] = texture;
        m_TextureStorageBufferLoadedTextures[m_CurrentFrame][textureID] = {m_CurrentInstanceVertexIndex,m_ParticleDescriptorOffset};

        m_ParticleDescriptorOffset++;
    }   

    }
}

    m_ParticleVertexData[m_CurrentInstanceVertexIndex].Color= color;
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+1].Color= color;
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+2].Color= color;
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+3].Color= color;

    
    
    m_ParticleVertexData[m_CurrentInstanceVertexIndex].BasePosition= {-1.0f*size.x,-1.0f*size.y,0.0f};
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+1].BasePosition= {-1.0f*size.x,+size.y,0.0f};
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+2].BasePosition= {+size.x,+size.y,0.0f};
    m_ParticleVertexData[m_CurrentInstanceVertexIndex+3].BasePosition= {+size.x,-1.0f*size.y,0.0f};

        m_ParticleInstanceData[m_InstanceOffset].Position = {pos.x,pos.y,0.0f};
        m_ParticleInstanceData[m_InstanceOffset].ID = ID;  

    m_InstanceOffset++;
    m_InstanceCount++;
}
void Renderer::DrawVertices(Vertex* vertices,uint32_t vertexCount,GUUID textureID){
    if(!vertices)
        return;
    if (m_VertexPointerQuad + vertexCount > m_VertexCount )
        FlushGeometry();
    if(textureID != 0){
    auto textures = m_TextureStorageBuffer[m_CurrentFrame];
    auto index = m_TextureStorageBufferLoadedTextures[m_CurrentFrame].find(textureID);
    if(index == m_TextureStorageBufferLoadedTextures[m_CurrentFrame].end()){
          if(m_CurrentTextureDescriptorSetOffset >= m_QuadTextureDescriptorSetRange)
                FlushGeometry();    
            textures[m_CurrentTextureDescriptorSetOffset] = m_AssetManager->GetAsset<Texture>(textureID);
            m_TextureStorageBufferLoadedTextures[m_CurrentFrame][textureID] = {0,m_CurrentTextureDescriptorSetOffset};
            m_CurrentTextureDescriptorSetOffset++;
    }
    }
    
    memcpy(&m_Vertices[m_VertexPointerQuad],vertices,sizeof(Vertex)*vertexCount);   

    m_VertexPointerQuad+=vertexCount;
}
 void Renderer::InitializePipeline(uint64_t MaxTextureCount)
 {
    //reserve size for queued shaders
    m_QueuedShaders.reserve(20);

    std::array<VkDescriptorSetLayout,2> descriptorLayout;
    descriptorLayout[0]= m_DescriptorSetCamera[0].GetDescriptorLayout();
    descriptorLayout[1]= m_DescriptorSetTextures[0].GetDescriptorLayout();


     m_PipelineLayout = Pipeline::CreatePipelineLayout(m_Device, descriptorLayout.data(),descriptorLayout.size());
     
     m_PipelineDesc.RenderPass = m_RenderPass;
     m_PipelineDesc.PipelineLayout = m_PipelineLayout;
     m_PipelineDesc.VertexStageInputCount = 5;
     m_PipelineDesc.VertexInputStride = sizeof(Vertex);
     m_PipelineDesc.VertexStageInput = new VertexStageInputAttrib[m_PipelineDesc.VertexStageInputCount];
     m_PipelineDesc.VertexStageInput[0] = { VK_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,Position),0,0 };
     m_PipelineDesc.VertexStageInput[1] = { VK_FORMAT_R32G32B32A32_SFLOAT,offsetof(Vertex,Color),1,0 };
     m_PipelineDesc.VertexStageInput[2] = { VK_FORMAT_R32G32_UINT,offsetof(Vertex,ID),2,0 };
     m_PipelineDesc.VertexStageInput[3] = { VK_FORMAT_R32G32_SFLOAT,offsetof(Vertex,TexCoords),3,0 };
     m_PipelineDesc.VertexStageInput[4] = { VK_FORMAT_R32_UINT,offsetof(Vertex,TextureID),4,0 };


     m_PipelineDesc.Viewport.x =0;
     m_PipelineDesc.Viewport.y =0;

     m_PipelineDesc.Viewport.width =m_SwapChain->GetExtent().width;
     m_PipelineDesc.Viewport.height =m_SwapChain->GetExtent().height;
    
    

     
     m_PipelineDesc.Viewport.minDepth =0.0f;
     m_PipelineDesc.Viewport.maxDepth =0.0f;

    std::string defaultShaderPaths[] = { {"Shaders/DefaultPixel"},{"Shaders/DefaultVertex"}};


    for(uint32_t i=0;i < ARRAYSIZE(defaultShaderPaths);i++){
        auto shaderAsset = m_AssetManager->GetAsset<Shader>(defaultShaderPaths[i]);
        if(!shaderAsset){

            Core::Log(ErrorType::FatalError,"Default shader are non existent or provided with bad path");
            //TODO dispatch event to shutdown application can't continue forwards.
        }
        m_CurrentlyLoadedShaders.push_back(shaderAsset);

    }

    m_PipelineDesc.ShaderCount =m_CurrentlyLoadedShaders.size();
    m_PipelineDesc.ShaderModules = new VkShaderModule[m_CurrentlyLoadedShaders.size()];
    m_PipelineDesc.ShaderStages = new VkShaderStageFlagBits[m_CurrentlyLoadedShaders.size()];
    for(uint32_t i=0;i < m_CurrentlyLoadedShaders.size();i++){
        m_PipelineDesc.ShaderModules[i] = m_CurrentlyLoadedShaders[i].GetData()->GetShaderModule();
        m_PipelineDesc.ShaderStages[i] = m_CurrentlyLoadedShaders[i].GetData()->GetShaderStage();
    }


    ReCreatePipeline(m_PipelineDesc);
    CreateParticlePipeline();

    m_LoadedShaderPaths.clear();
    delete[] m_PipelineDesc.ShaderStages;
    delete[] m_PipelineDesc.ShaderModules;
 }
    void Renderer::ResizeWindow(){
             vkDeviceWaitIdle(m_Device);
            vkWaitForFences(m_Device,1,&m_DrawFences[m_CurrentFrame],false,1000*1000*1000);
                for(uint32_t i=0;i < m_SwapChain->GetSwapChainImageCount();i++){
            }


                m_FrameBuffers.clear();

            m_SwapChain->DestroyImageViews();
            vkDestroySwapchainKHR(m_Device,m_SwapChain->GetSwapChain(),nullptr);
            m_SwapChain->CreateSwapChain(MAX_FRAME_DRAWS);


            ReCreateFrameBuffers();
            m_RendererDesc.Viewport.width = m_SwapChain->GetExtent().width;
            m_RendererDesc.Viewport.height = m_SwapChain->GetExtent().height;
            
            
           
            InitRenderDesc(m_RendererDesc);

            for(uint32_t i=0 ;i < ARRAYSIZE(m_PickingImageBuffer);i++)
                delete m_PickingImageBuffer[i];
            CreatePickingImage();

            
            for(uint32_t i=0 ;i < m_ImageAvailS.size();i++){

                vkDestroySemaphore(m_Device,m_ImageAvailS[i],nullptr);
                vkDestroySemaphore(m_Device,m_RenderFinishedS[i],nullptr);
                vkDestroyFence(m_Device,m_DrawFences[i],nullptr);
            }
        
            CreateSamaphore();
           


            vkResetCommandPool(m_Device,m_ThreadCommandPool.GetCommandPool(),VK_COMMAND_POOL_RESET_RELEASE_RESOURCES_BIT);
           VkCommandBuffer singleCommandBuffer= CommandBuffer::StartSingleUseCommandBuffer(m_Context,m_ThreadCommandPool.GetCommandPool());
            for(uint32_t i=0;i < m_SwapChain->GetSwapChainImageCount();i++){
                m_SwapChain->TransitionLayout(m_SwapChain->GetSwapChainImage(i)->GetImage(),VK_IMAGE_LAYOUT_UNDEFINED,singleCommandBuffer);
                m_SwapChain->TransitionLayout(m_SwapChain->GetSwapChainImage(i)->GetImage(),VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,singleCommandBuffer);
            }
            

            CommandBuffer::EndSingleUseCommandBuffer(m_Context,m_ThreadCommandPool.GetCommandPool(),singleCommandBuffer);

    }
    void Renderer::SetApplicationThreadFrameTime(float deltaTime){
     if(m_StatisticsCurrentTime <=.0f){
            m_DeltaTime = deltaTime;
            m_StatisticsCurrentTime = m_StatisticsUpdateInterval;
        }
        m_StatisticsCurrentTime-= deltaTime;
    }
    void Renderer::SetScissor(uint32_t offset[2],uint32_t extent[2]){
        if(m_CurrentScissor.extent.width != extent[0] || m_CurrentScissor.extent.height != extent[1])
            FlushGUI();
        else if(m_CurrentScissor.offset.x != extent[0] || m_CurrentScissor.offset.y != offset[1])
            FlushGUI();
        else 
            return;
        m_CurrentScissor.offset.x = offset[0];
        m_CurrentScissor.offset.y = offset[1];
        m_CurrentScissor.extent.width = extent[0];
        m_CurrentScissor.extent.height = extent[1];

    }
    void Renderer::ResetFrameData(){
            m_DrawCallCountGUI = 0;
            m_DrawCallCountGeometry =0;
            m_DrawCallCountOutlines = 0;
            m_VertexCountRemaining = m_VertexCount;
            m_CurrentVertexBufferQuadIndex = 0;
            m_VertexBufferOffset = 0;
            m_VertexCountPerDrawCall = 0;
            m_VertexBufferOffsetGUI =0;
            m_VertexGUIRemaining = m_VertexMaxCountGUI;
            m_CurrentVertexBufferIndexGUI =0;

            m_CurrentVertexBufferIndex = 1;

            //Descriptors
            //+1 because 0 is reserved for white/blank texture.
            m_CurrentCameraDescriptorSetOffset =1;
            m_QuadTextureDescriptorSetRange = m_CurrentCameraDescriptorSetOffset+m_TextureSlotCount;
            
            m_ParticleDescriptorOffset = m_QuadTextureDescriptorSetRange;
            m_InstanceDescriptorRange = m_ParticleDescriptorOffset+m_TextureSlotCount;
            m_LastInstanceObjectTextureUUID =0;

            m_VertexCount = m_RendererDesc.VertexCountPerDrawCall;

            //Swap back to normal
            Vertex* temp = m_VerticesQuad;
            m_VerticesQuad = m_VerticesGUI;
            m_VerticesGUI = temp;

            //set the scissor to the current size.
            m_MainScissor.extent = m_SwapChain->GetExtent();
            m_CurrentScissor.extent = m_SwapChain->GetExtent();


    }
    void Renderer::BeginFrame(const Float2& cameraPos,const Float2& cameraSize,glm::mat4 viewproj){    
    
        ResetFrameData();
       
        
        m_CurrentCommandBuffer = m_CommandBuffers[m_CurrentFrame];
        m_Context->TransferCommandBuffer = m_TransferCommandBuffers[m_CurrentFrame];
        m_Context->CurrentCommandBuffer = m_CurrentCommandBuffer;
        m_Context->TempBuffer = &m_TempBuffers[m_CurrentFrame];
        
        if(m_ResizeWindow){
            ResizeWindow();
            m_ResizeWindow=false;
        }
        //recreate pipeline if needed
        if(m_RendererDesc.Rendermode != m_RendererDescNext.Rendermode){
            InitRenderDesc(m_RendererDescNext);
        }



            m_CameraPos = cameraPos;
            m_CameraSize = cameraSize;
            m_UniformCameraData.GeometryCamera = viewproj;
            m_UniformCameraData.GUICamera = glm::identity<glm::mat4>();
            m_UniformBuffer[m_CurrentFrame]->UploadToBuffer(m_Device, &m_UniformCameraData, sizeof(UniformCameraBufferData));

            VkSwapchainKHR swapchain = m_SwapChain->GetSwapChain();
        

             vkWaitForFences(m_Device,1,&m_DrawFences[m_CurrentFrame],true,std::numeric_limits<uint64_t>::max());
             vkResetFences(m_Device,1,&m_DrawFences[m_CurrentFrame]);

             //vkResetFences(m_Device,1,&m_ImageFreeF[m_CurrentFrame]);
      //  m_TextureStorageBuffer[m_CurrentFrame].(0);
        m_TextureStorageBufferLoadedTextures[m_CurrentFrame].rehash(0);

       m_AcquireImageResult =  vkAcquireNextImageKHR(m_Device,m_SwapChain->GetSwapChain(),1000000000,m_ImageAvailS[m_CurrentFrame],nullptr,&m_ImageIndex);
       if(m_AcquireImageResult == VK_ERROR_OUT_OF_DATE_KHR){
            ResizeWindow();
            return;
       }
       else if(m_AcquireImageResult != VK_SUCCESS){
           Core::Log(ErrorType::Error,"Failed to acquire image ",(int)m_AcquireImageResult);
            return;
       }
       //FIX ERROS IN THE END.

        m_DescriptorSetCamera[m_CurrentFrame].WriteTo(0,1,*m_UniformBuffer[m_CurrentFrame]->GetBuffer(),sizeof(UniformCameraBufferData));

       
      



           
            //vkWaitForFences(m_Device,1,&m_DrawFences[m_CurrentFrame],true,std::numeric_limits<uint64_t>::max());

            StartRecordingCommands();
            RunBufferCopyCommands();
           
            VkBufferImageCopy  copyregion{};
            copyregion.bufferImageHeight = m_ColorAttachments[0]->GetHeight();
            copyregion.bufferRowLength = m_ColorAttachments[0]->GetWidth();
            copyregion.bufferOffset = 0;

            copyregion.imageExtent = { m_ColorAttachments[0]->GetWidth(),m_ColorAttachments[0]->GetHeight(),1 };
            copyregion.imageOffset = { 0,0,0 };
            copyregion.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            copyregion.imageSubresource.mipLevel = 0;
            copyregion.imageSubresource.baseArrayLayer = 0;
            copyregion.imageSubresource.layerCount = 1;

            vkCmdCopyImageToBuffer(m_CurrentCommandBuffer, m_ColorAttachments[0]->GetImage(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, *m_PickingImageBuffer[m_CurrentFrame]->GetBuffer(), 1, &copyregion);

    }
    void Renderer::CreatePickingImage(){
        BufferDesc PickingImageBufferDesc{};
        PickingImageBufferDesc.SizeBytes = m_ColorAttachments[0]->GetByteSize();
        PickingImageBufferDesc.Usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        PickingImageBufferDesc.Sharingmode = VK_SHARING_MODE_EXCLUSIVE;
        PickingImageBufferDesc.Physdevice = m_PhysicalDevice;
        PickingImageBufferDesc.Device = m_Device;
        PickingImageBufferDesc.Memoryflags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT|VK_MEMORY_PROPERTY_HOST_CACHED_BIT;

        for(uint32_t i =0;i < ARRAYSIZE(m_PickingImageBuffer);i++)
            m_PickingImageBuffer[i] = new Buffer(PickingImageBufferDesc);
    }
    void Renderer::BeginGUIFrame()
    {

        FlushGeometry();
        m_StaggingBufferGeometry[m_CurrentVertexBufferQuadIndex]->UploadToBuffer(m_Device, m_VerticesQuad, sizeof(Vertex) * m_VertexPointerQuad);
          
     
       m_GUIRendering = true;
         
        
        m_VertexPointerQuad =0;
        m_VertexCount = m_VertexMaxCountGUI;

        //Swap the buffers to allow normal rendering;
        Vertex* temp = m_VerticesQuad;
        m_VerticesQuad = m_VerticesGUI;
        m_VerticesGUI = temp;
    }


   
   
    void Renderer::CreateNewBufferForBatch(std::vector<Buffer*>& VertexBuffers, std::vector<Buffer*>& Stagging)
    {
        

        VertexBuffers.push_back( new Buffer(VertexBuffers[0]->GetBufferDesc()));
        Stagging.push_back( new Buffer(Stagging[0]->GetBufferDesc()));
      
        
    }   
    void Renderer::FlushGUI()
    {
    
        auto& textures = m_TextureStorageBuffer[m_CurrentFrame];
      //  m_DescriptorSetTextures[m_CurrentFrame].WriteToTexture(0,1 ,m_BlankWhiteTexture->GetImageView(), m_BlankWhiteTexture->GetSampler());
       // m_DescriptorSetTextures[m_CurrentFrame].WriteToTexture(0,1 ,&m_BlankWhiteTexture->GetImageView(), &m_BlankWhiteTexture->GetSampler());
        /*
        for (uint32_t i = 0; i < textures.size(); i++) {
            Asset<Texture> textureAsset = textures[i];
            
          if (textureAsset){

                if(textureAsset.GetData()->GetImageLayout() == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL){
                    //  m_DescriptorSetTextures[m_CurrentFrame].WriteToTexture(textureData.Index,1 ,texture->GetImageView(), texture->GetSampler());

                }
                   
                   else
                   Core::Log("Image image layout is not valid");
                if(texture->GetFormat() != VK_FORMAT_R8G8B8A8_UNORM)
                    Core::Log("FOrmat",(uint32_t)texture->GetFormat());
            }
            else{
                if(m_AssetManager->HasAsset(textureIds[i])){
                    Core::Log(ErrorType::Warning,"Manager has the asset but isn't loaded in renderer");
                }else
                    Core::Log(ErrorType::Error,"Texture rendered count ",textureIds.size());
                    Core::Log(ErrorType::Error,"Texture isn't loaded at all.{",textureIds[i].ID,"}");
            }
        }
        */

        m_DrawCommandsGUI.push_back({ m_VertexPointerQuad-m_VertexBufferOffsetGUI,m_CurrentVertexBufferIndexGUI,m_VertexBufferOffsetGUI,m_DrawCallCountGUI + m_DrawCallCountGeometry,m_CurrentScissor });

        m_VertexCountPerDrawCall += m_VertexPointerQuad;
        if (m_VertexPointerQuad >= m_VertexGUIRemaining) {
           m_StaggingBufferGUI[m_CurrentVertexBufferIndexGUI]->UploadToBuffer(m_Device, m_VerticesQuad, sizeof(Vertex) * m_VertexMaxCountGUI);
            if(m_VertexCountPerDrawCall >=m_VertexBufferGUI.size()*m_VertexMaxCountGUI )
                 CreateNewBufferForBatch(m_VertexBufferGUI, m_StaggingBufferGUI);
            m_CurrentVertexBufferIndexGUI++;
            m_VertexGUIRemaining = m_VertexMaxCountGUI;
            m_VertexBufferOffsetGUI = 0;
            m_VertexPointerQuad=0;
        }
        else {
            m_VertexGUIRemaining -= (m_VertexPointerQuad-m_VertexBufferOffsetGUI);
        }
       

        m_VertexBufferOffsetGUI+=(m_VertexPointerQuad-m_VertexBufferOffsetGUI);
        m_VertexCount = m_VertexGUIRemaining;

        m_DrawCallCountGUI++;

    }
    
    void Renderer::FlushGeometry()
    {
        if(m_CurrentTextureDescriptorSetOffset >= m_QuadTextureDescriptorSetRange){
            m_CurrentTextureDescriptorSetOffset = GetDescriptorNextOffset();
            m_QuadTextureDescriptorSetRange = m_CurrentTextureDescriptorSetOffset+m_TextureSlotCount;
        }
        if (m_GUIRendering) {
            
            FlushGUI();
            return;
        }   
        auto& textures = m_TextureStorageBuffer[m_CurrentFrame];
    
        //set the first descriptor to white texture for drawing without textures
      //  m_DescriptorSetTextures[m_CurrentFrame].WriteToTexture(0,1 ,m_BlankWhiteTexture->GetImageView(), m_BlankWhiteTexture->GetSampler());


        /*
        for (uint32_t i = 0; i < textureIds.size(); i++) {
            TextureRenderingData textureData = textures[textureIds[i]];
            
            if (textureData.texture){
                Texture* texture = (Texture*)textureData.texture.GetData();
             //   m_DescriptorSetTextures[m_CurrentFrame].WriteToTexture(textureData.Index,1 ,texture->GetImageView(), texture->GetSampler());
            }
            else{
                if(m_AssetManager->HasAsset(textureIds[i])){
                    Core::Log(ErrorType::Warning,"Manager has the asset but isn't loaded in renderer");
                }else
                    Core::Log(ErrorType::Error,"Texture rendered count ",textureIds.size());
                    Core::Log(ErrorType::Error,"Texture isn't loaded at all.{",textureIds[i].ID,"}");
            }
        }
            */

        m_DrawCommandsGeometry.push_back({ m_VertexPointerQuad-m_VertexBufferOffset,m_CurrentVertexBufferQuadIndex,m_VertexBufferOffset,m_DrawCallCountGUI + m_DrawCallCountGeometry ,m_MainScissor});
        m_VertexCountPerDrawCall += m_VertexPointerQuad;
        if (m_VertexPointerQuad >= m_VertexCountRemaining) {
            m_StaggingBufferGeometry[m_CurrentVertexBufferQuadIndex]->UploadToBuffer(m_Device, m_VerticesQuad, sizeof(Vertex) * m_VertexCount);
         
            if(m_VertexCountPerDrawCall >=m_VertexBufferGeometry.size()*m_VertexCount ){
                 CreateNewBufferForBatch(m_VertexBufferGeometry, m_StaggingBufferGeometry);
            }
            m_CurrentVertexBufferQuadIndex++;
            m_VertexCountRemaining = m_VertexCount;
            m_VertexBufferOffset = 0;
            m_VertexPointerQuad = 0;

            
        }
        else {
            m_VertexCountRemaining -= (m_VertexPointerQuad-m_VertexBufferOffset);

        }

            m_VertexBufferOffset += (m_VertexPointerQuad-m_VertexBufferOffset);


            m_DrawCallCountGeometry++;
        }
    

void Renderer::FlushInstance(){

    if(m_ParticleDescriptorOffset >= m_InstanceDescriptorRange){
        m_ParticleDescriptorOffset = GetDescriptorNextOffset();
        m_InstanceDescriptorRange = m_ParticleDescriptorOffset+m_TextureSlotCount;
    }
    if(m_InstanceCount !=0 )
    m_InstanceDrawCommands.push_back({4,0,m_CurrentInstanceVertexIndex*sizeof(VertexParticleData),0,m_MainScissor,m_InstanceCount});



    m_CurrentInstanceVertexIndex+=4;
    m_InstanceCount=0;


}
uint32_t Renderer::GetDescriptorNextOffset(){
    //fix here
    uint32_t max = std::max(m_InstanceDescriptorRange,m_QuadTextureDescriptorSetRange); 
    #ifdef DEBUG
    if(m_InstanceDescriptorRange < m_ParticleDescriptorOffset && m_QuadTextureDescriptorSetRange < m_CurrentTextureDescriptorSetOffset)
        Core::Log(ErrorType::Warning,"GetDescriptorNextOffset was called to early the texture slots isn't filled fully.");
    #endif
    return max+m_TextureSlotCount;
}
void Renderer::SubmitDrawParticleCommands(){
    VkDeviceSize offset[2] = {0,m_MaxInstanceVertexCount*sizeof(VertexParticleData)};
    VkBuffer vertexBuffers[2] = {*m_ParticleInstanceBuffer->GetBuffer(),*m_ParticleInstanceBuffer->GetBuffer()};
    uint32_t instanceOffset{0};
    VkDescriptorSet descriptors[2] = {m_DescriptorSetCamera[m_CurrentFrame].GetDescriptorSet(),m_DescriptorSetTextures[m_CurrentFrame].GetDescriptorSet()};

    m_ParticleDrawCallCount = m_InstanceDrawCommands.size();

    for(uint32_t i=0;i < m_InstanceDrawCommands.size();i++){
    DrawCommand& draw = m_InstanceDrawCommands[i];
    vkCmdBindPipeline(m_CurrentCommandBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_ParticlePipeline);


    vkCmdBindDescriptorSets(m_CurrentCommandBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_ParticlePipelineDesc.PipelineLayout,0,2,descriptors,0,nullptr);
    offset[0] = draw.VertexBufferOffset;
    

    vkCmdBindIndexBuffer(m_CurrentCommandBuffer,*m_IndexBuffersQuad->GetBuffer(),0,VK_INDEX_TYPE_UINT32);
    vkCmdBindVertexBuffers(m_CurrentCommandBuffer,0,2,vertexBuffers,offset);
    if(draw.VertexCount != 0)
        vkCmdDrawIndexed(m_CurrentCommandBuffer,draw.VertexCount*1.5f,draw.InstanceCount,0,0,instanceOffset);
    instanceOffset+=draw.InstanceCount;

    m_VertexCountWhole+=draw.VertexCount;
}

    m_InstanceCountWhole =instanceOffset;
    m_InstanceDrawCommands.resize(0);
}

        void Renderer::EndFrame()
        {
            //update statistics
            m_DrawCallWhole = m_DrawCommandsGeometry.size()+m_DrawCommandsGUI.size()+m_InstanceDrawCommands.size();
             
            VkBufferCopy region{};
            region.size = m_ParticleStaggingBuffer->GetBufferDesc().SizeBytes;
            region.dstOffset = 0;
            region.srcOffset = 0;
            
            //upload all the texture
            /*
            uint32_t descriptorCount = m_TextureStorageBuffer[m_CurrentFrame].size();
            VkImageView* imageViews{};
            VkSampler* samplers{};
            imageViews = new VkImageView[descriptorCount];
            samplers = new VkSampler[descriptorCount];
            for(uint32_t i=0;i < descriptorCount;i++){
                  auto asset = m_TextureStorageBuffer[m_CurrentFrame].at(i);
                     if(asset){
                        auto texture = asset.GetData();
                        imageViews[i] = texture->GetImageView();
                        samplers[i] = texture->GetSampler();
                    }else{
                        imageViews[i] = m_BlankWhiteTexture->GetImageView();
                        samplers[i] = m_BlankWhiteTexture->GetSampler();
                    }
                    
                }
                    */
            //m_DescriptorSetTextures[m_CurrentFrame].WriteToTexture(0,descriptorCount ,imageViews, samplers);
                
          //  delete[] imageViews;
           // delete[] samplers;
         
            FlushInstance();


            m_ParticleStaggingBuffer->UploadToBuffer(m_Device,m_ParticleVertexData,m_MaxInstanceVertexCount*sizeof(VertexParticleData),0);
            m_ParticleStaggingBuffer->UploadToBuffer(m_Device,m_ParticleInstanceData,m_MaxInstanceCount*sizeof(InstanceParticleData),m_MaxInstanceVertexCount*sizeof(VertexParticleData));

                     
            vkCmdCopyBuffer(m_CurrentCommandBuffer, *m_ParticleStaggingBuffer->GetBuffer(), *m_ParticleInstanceBuffer->GetBuffer(), 1, &region);
            region.size = sizeof(Vertex) * m_VertexCount;
                      for(uint32_t i =0;i < m_VertexBufferGeometry.size();i++)
                        vkCmdCopyBuffer(m_CurrentCommandBuffer, *m_StaggingBufferGeometry[i]->GetBuffer(), *m_VertexBufferGeometry[i]->GetBuffer(), 1, &region);



                        
                        
                        m_StaggingBufferGUI[m_CurrentVertexBufferIndexGUI]->UploadToBuffer(m_Device, m_VerticesQuad, sizeof(Vertex) * m_VertexMaxCountGUI);
                        region.size = sizeof(Vertex)*m_VertexMaxCountGUI;
                        
            FlushGUI();
            for(uint32_t i=0 ;i < m_StaggingBufferGUI.size();i++)
              vkCmdCopyBuffer(m_CurrentCommandBuffer, *m_StaggingBufferGUI[i]->GetBuffer(), *m_VertexBufferGUI[i]->GetBuffer(), 1, &region);

            
            VkClearValue ClearColor[] = { {m_ClearColor.r,m_ClearColor.g,m_ClearColor.b,m_ClearColor.a},{0.0f,0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f,0.0f} };

            VkRenderPassBeginInfo RenderPassBeginInfo{};
            RenderPassBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            RenderPassBeginInfo.renderPass = m_RenderPass;
            RenderPassBeginInfo.renderArea.offset = { 0,0 };
            RenderPassBeginInfo.renderArea.extent = m_SwapChain->GetExtent();
            RenderPassBeginInfo.pClearValues = ClearColor;          
            RenderPassBeginInfo.clearValueCount = 3;
            RenderPassBeginInfo.framebuffer = m_FrameBuffers[m_CurrentFrame].GetFrameBuffer(0);


            vkCmdBeginRenderPass(m_CurrentCommandBuffer, &RenderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
        
         
            DrawBatch();

            vkCmdEndRenderPass(m_CurrentCommandBuffer);

            StopRecordingCommands();
           



            
            

            VkSwapchainKHR swapchain = m_SwapChain->GetSwapChain();

            VkPipelineStageFlags waitstages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };

            VkCommandBuffer commandsbuffers[] = { m_CommandBuffers[m_CurrentFrame] };


            VkSubmitInfo submitinfo{};
            submitinfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
            submitinfo.waitSemaphoreCount = 1;
            submitinfo.pWaitSemaphores = &m_ImageAvailS[m_CurrentFrame];
            submitinfo.pWaitDstStageMask = waitstages;
            submitinfo.commandBufferCount = 1;
            submitinfo.pCommandBuffers = commandsbuffers;
            submitinfo.signalSemaphoreCount = 1;
            submitinfo.pSignalSemaphores = &m_RenderFinishedS[m_ImageIndex];
            vkResetFences(m_Device,1,&m_DrawFences[m_CurrentFrame]);
            VkResult result = vkQueueSubmit(m_GraphicsQ, 1, &submitinfo, m_DrawFences[m_CurrentFrame]);
            

            
            if (result != VK_SUCCESS)
                Core::Log(ErrorType::Error, "Failed to submit queue ",(int)result);




            
            VkPresentInfoKHR presentinfo{};
            presentinfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
            presentinfo.waitSemaphoreCount = 1;
            presentinfo.pWaitSemaphores = &m_RenderFinishedS[m_ImageIndex];
            presentinfo.swapchainCount = 1;
            presentinfo.pSwapchains = &swapchain;
            presentinfo.pImageIndices = &m_ImageIndex;

            result = vkQueuePresentKHR(m_PresentationQ, &presentinfo);

            if (result == VK_ERROR_OUT_OF_DATE_KHR|| result == VK_SUBOPTIMAL_KHR){
                 ResizeWindow();
            }else if(result !=VK_SUCCESS ){
                 Core::Log(ErrorType::Error, "Failed to queue present ",(int)result);
            }

              m_VertexPointerQuad =0;


        
            m_CurrentFrame = (m_CurrentFrame + 1) % MAX_FRAME_DRAWS;


    
    



            m_GUIRendering = false;

            m_CurrentCameraDescriptorSetOffset =0;
            m_CurrentTextureDescriptorSetOffset= 1;

            m_TextureStorageBufferLoadedTextures[m_CurrentFrame].clear();

            memset(m_VerticesQuad,0,sizeof(Vertex)*m_VertexCount);
            memset(m_ParticleInstanceData,0,sizeof(InstanceParticleData)*m_MaxInstanceCount);
            memset(m_ParticleVertexData,0,sizeof(VertexParticleData)*m_MaxInstanceVertexCount);

            m_VertexBufferOffsetGUI =0;
            m_VertexBufferOffset =0;
            m_VertexPointerQuad = 0;
            m_CurrentVertexBufferIndexGUI=0;;
            m_VertexGUIRemaining=m_VertexMaxCountGUI;

            m_InstanceCount =0;
            m_InstanceOffset=0;
            m_CurrentInstanceVertexIndex = 0;

            
            
             m_FrameInFlight--;
        }
    
    void Renderer::MarkSubmitAsReady(){
        m_FrameInFlight++;
    }
    void Renderer::DrawQuad(Float3 Position, Float4 Color, Float2 Size, uint32_t textureSlot, uint64_t ID,int TextureIndex)
    {
        if(!m_GUIRendering&&Core::IsFrustomCullable(m_CameraPos,m_CameraSize,GetViewPortExtent().width/GetViewPortExtent().height,{Position.x,Position.y},Size)){
           
            return;
        }
        GUUID CurrentTextureHandle{};
        Asset<Texture> TexutreAsset{};
        uint32_t TextureID{};
        //texture map gets current container
        auto& textures = m_TextureStorageBuffer[m_CurrentFrame];
        if (m_VertexPointerQuad + 4 > m_VertexCount )
            FlushGeometry();
        /*
        if (TextureHandle != 0) {
            TexutreAsset = m_AssetManager->GetAsset<Texture>(TextureHandle);
            if(!TexutreAsset){
                return;
                Core::Log(ErrorType::Error,"TextureID is invalid");
            }


                switch (TexutreAsset.GetType()) {
                case AssetType::TEXTURE: {
                    CurrentTextureHandle = TextureHandle;

                    m_VerticesQuad[m_VertexPointerQuad].TexCoords = { 0.0f,1.0f };
                    m_VerticesQuad[m_VertexPointerQuad + 1].TexCoords = { 0.0f,0.0f };
                    m_VerticesQuad[m_VertexPointerQuad + 2].TexCoords = { 1.0f,0.0f };
                    m_VerticesQuad[m_VertexPointerQuad + 3].TexCoords = { 1.0f,1.0f };
                    break;
                }
                case AssetType::TEXTUREATLAS:{
                    Texture* texture = (Texture*)TexutreAsset.GetData();

                    CurrentTextureHandle = TextureHandle;
                    if(TextureIndex < texture->GetTextureCount()){

                         m_VerticesQuad[m_VertexPointerQuad].TexCoords = texture->GetTextureCoords(TextureIndex)->Coords[0];
                         m_VerticesQuad[m_VertexPointerQuad + 1].TexCoords = texture->GetTextureCoords(TextureIndex)->Coords[1];
                         m_VerticesQuad[m_VertexPointerQuad + 2].TexCoords = texture->GetTextureCoords(TextureIndex)->Coords[2];
                         m_VerticesQuad[m_VertexPointerQuad + 3].TexCoords = texture->GetTextureCoords(TextureIndex)->Coords[3];
                    }else{
                          m_VerticesQuad[m_VertexPointerQuad].TexCoords = { 0.0f,1.0f };
                          m_VerticesQuad[m_VertexPointerQuad + 1].TexCoords = { 0.0f,0.0f };
                          m_VerticesQuad[m_VertexPointerQuad + 2].TexCoords = { 1.0f,0.0f };
                          m_VerticesQuad[m_VertexPointerQuad + 3].TexCoords = { 1.0f,1.0f };
                    }
                     break;
                }
                case AssetType::ANIMATION: {
                    Core::Log(ErrorType::Error, "Not implemented yet");
                }
                default: {
                    Core::Log(ErrorType::Error, "Invalid asset type");
                }
                }
        
                auto index = m_TextureStorageBufferLoadedTextures[m_CurrentFrame].find(CurrentTextureHandle);
                if (index== m_TextureStorageBufferLoadedTextures[m_CurrentFrame].end()) {
                    if (m_CurrentTextureDescriptorSetOffset >=m_QuadTextureDescriptorSetRange){
                        FlushGeometry();
                    }
                        TexutreAsset= m_AssetManager->GetAsset<Texture>(CurrentTextureHandle);
                        textures[m_CurrentTextureDescriptorSetOffset] = TexutreAsset;
                        m_TextureStorageBufferLoadedTextures[m_CurrentFrame][CurrentTextureHandle] = {0,m_CurrentTextureDescriptorSetOffset};
                        
                        TextureID= m_CurrentTextureDescriptorSetOffset;
                        m_CurrentTextureDescriptorSetOffset++;


                }else{

                    TextureID = index->second.TextureIndex;
                }
                m_VerticesQuad[m_VertexPointerQuad].TextureID = TextureID;
                m_VerticesQuad[m_VertexPointerQuad + 1].TextureID = TextureID;
                m_VerticesQuad[m_VertexPointerQuad + 2].TextureID = TextureID;
                m_VerticesQuad[m_VertexPointerQuad + 3].TextureID = TextureID;  
        }else{
                m_VerticesQuad[m_VertexPointerQuad].TextureID = TextureID;
                m_VerticesQuad[m_VertexPointerQuad + 1].TextureID = TextureID;
                m_VerticesQuad[m_VertexPointerQuad + 2].TextureID = TextureID;
                m_VerticesQuad[m_VertexPointerQuad + 3].TextureID = TextureID;
        }   
        */

       //  if(TextureHandle != 0&&m_CurrentTextureDescriptorSetOffset ==0)
         //   Core::Log("NOt zero ",m_CurrentTextureDescriptorSetOffset);

                      m_VerticesQuad[m_VertexPointerQuad].TexCoords = { 0.0f,1.0f };
                          m_VerticesQuad[m_VertexPointerQuad + 1].TexCoords = { 0.0f,0.0f };
                          m_VerticesQuad[m_VertexPointerQuad + 2].TexCoords = { 1.0f,0.0f };
                          m_VerticesQuad[m_VertexPointerQuad + 3].TexCoords = { 1.0f,1.0f };
        m_VerticesQuad[m_VertexPointerQuad].TextureID = textureSlot;
        m_VerticesQuad[m_VertexPointerQuad+1].TextureID = textureSlot;
        m_VerticesQuad[m_VertexPointerQuad+2].TextureID = textureSlot;
        m_VerticesQuad[m_VertexPointerQuad+3].TextureID = textureSlot;

        m_VerticesQuad[m_VertexPointerQuad].Position = { Position.x - Size.x,Position.y - Size.y };
        m_VerticesQuad[m_VertexPointerQuad + 1].Position = { Position.x - Size.x,Position.y + Size.y };
        m_VerticesQuad[m_VertexPointerQuad + 2].Position = { Position.x + Size.x,Position.y + Size.y };
        m_VerticesQuad[m_VertexPointerQuad + 3].Position = { Position.x + Size.x,Position.y - Size.y };

        m_VerticesQuad[m_VertexPointerQuad].Color = Color;
        m_VerticesQuad[m_VertexPointerQuad + 1].Color = Color;
        m_VerticesQuad[m_VertexPointerQuad + 2].Color = Color;
        m_VerticesQuad[m_VertexPointerQuad + 3].Color = Color;



        m_VerticesQuad[m_VertexPointerQuad].ID = ID;
        m_VerticesQuad[m_VertexPointerQuad + 1].ID = ID;
        m_VerticesQuad[m_VertexPointerQuad + 2].ID = ID;
        m_VerticesQuad[m_VertexPointerQuad + 3].ID = ID;

           
   

        m_VertexPointerQuad += 4;


    }

  

    void Renderer::DrawQuad(Float3 Position, Float4 Color, Float2 Size, Animator Animation, uint64_t ID)
    {
         if(!m_GUIRendering&&Core::IsFrustomCullable(m_CameraPos,m_CameraSize,GetViewPortExtent().width/GetViewPortExtent().height,{Position.x,Position.y},Size))
            return;
        //texture map gets current container
        auto& textures = m_TextureStorageBuffer[m_CurrentFrame];
        Asset<Texture> textureAsset = Animation.GetCurrentTexture();

            #ifdef DEBUG
                if(!textureAsset){
                   Core::Log(ErrorType::Error,"Animation texture is invalid{DrawQuad} AnimationID:",Animation.GetAnimationID().ID);
                   return;
                 }
            #endif

        GUUID textureID = textureAsset.GetID();

        if (m_VertexPointerQuad + 4 > m_VertexCount)
            FlushGeometry();
            auto it = m_TextureStorageBufferLoadedTextures[m_CurrentFrame].find(textureID);
            if (it == m_TextureStorageBufferLoadedTextures[m_CurrentFrame].end()) {
                if (m_CurrentTextureDescriptorSetOffset >= m_QuadTextureDescriptorSetRange)
                    FlushGeometry();

                    textures[m_CurrentTextureDescriptorSetOffset] = m_AssetManager->GetAsset<Texture>(textureID);
                    m_TextureStorageBufferLoadedTextures[m_CurrentFrame][textureID] = {0,m_CurrentTextureDescriptorSetOffset};
                    m_CurrentTextureDescriptorSetOffset++;

            }
            uint32_t textureIndex = m_TextureStorageBufferLoadedTextures[m_CurrentFrame][textureID].TextureIndex;
            Texture* texture = (Texture*)textureAsset.GetData();
            if (!texture)
                return;
            m_VerticesQuad[m_VertexPointerQuad].TextureID =textureIndex;
            m_VerticesQuad[m_VertexPointerQuad + 1].TextureID = textureIndex;
            m_VerticesQuad[m_VertexPointerQuad + 2].TextureID = textureIndex;
            m_VerticesQuad[m_VertexPointerQuad + 3].TextureID = textureIndex;


            m_VerticesQuad[m_VertexPointerQuad].TexCoords = texture->GetTextureCoords(Animation.GetTextureIndex())->Coords[0];
            m_VerticesQuad[m_VertexPointerQuad + 1].TexCoords = texture->GetTextureCoords(Animation.GetTextureIndex())->Coords[1];
            m_VerticesQuad[m_VertexPointerQuad + 2].TexCoords = texture->GetTextureCoords(Animation.GetTextureIndex())->Coords[2];
            m_VerticesQuad[m_VertexPointerQuad + 3].TexCoords = texture->GetTextureCoords(Animation.GetTextureIndex())->Coords[3];


      
  
        m_VerticesQuad[m_VertexPointerQuad].Position = { Position.x - Size.x,Position.y - Size.y };
        m_VerticesQuad[m_VertexPointerQuad + 1].Position = { Position.x - Size.x,Position.y + Size.y };
        m_VerticesQuad[m_VertexPointerQuad + 2].Position = { Position.x + Size.x,Position.y + Size.y };
        m_VerticesQuad[m_VertexPointerQuad + 3].Position = { Position.x + Size.x,Position.y - Size.y };




        m_VerticesQuad[m_VertexPointerQuad].Color = Color;
        m_VerticesQuad[m_VertexPointerQuad + 1].Color = Color;
        m_VerticesQuad[m_VertexPointerQuad + 2].Color = Color;
        m_VerticesQuad[m_VertexPointerQuad + 3].Color = Color;



        m_VerticesQuad[m_VertexPointerQuad].ID = ID;
        m_VerticesQuad[m_VertexPointerQuad + 1].ID = ID;
        m_VerticesQuad[m_VertexPointerQuad + 2].ID = ID;
        m_VerticesQuad[m_VertexPointerQuad + 3].ID = ID;




        m_VertexPointerQuad += 4;

    }

  

    void Renderer::DrawQuad(Float3 Position, Float4 Color, Float2 Size, uint64_t ID)
    {
        if(!m_GUIRendering&& Core::IsFrustomCullable(m_CameraPos,m_CameraSize,GetViewPortExtent().width/GetViewPortExtent().height,{Position.x,Position.y},Size))
            return;
        if (m_VertexPointerQuad + 4 > m_VertexCount)
            FlushGeometry();

        m_VerticesQuad[m_VertexPointerQuad].Position = { Position.x - Size.x,Position.y - Size.y };
        m_VerticesQuad[m_VertexPointerQuad + 1].Position = { Position.x - Size.x,Position.y + Size.y };
        m_VerticesQuad[m_VertexPointerQuad + 2].Position = { Position.x + Size.x,Position.y + Size.y };
        m_VerticesQuad[m_VertexPointerQuad + 3].Position = { Position.x + Size.x,Position.y - Size.y };

        m_VerticesQuad[m_VertexPointerQuad].TextureID = 0;
        m_VerticesQuad[m_VertexPointerQuad + 1].TextureID = 0;
        m_VerticesQuad[m_VertexPointerQuad + 2].TextureID = 0;
        m_VerticesQuad[m_VertexPointerQuad + 3].TextureID = 0;


        m_VerticesQuad[m_VertexPointerQuad].Color = Color;
        m_VerticesQuad[m_VertexPointerQuad + 1].Color = Color;
        m_VerticesQuad[m_VertexPointerQuad + 2].Color = Color;
        m_VerticesQuad[m_VertexPointerQuad + 3].Color = Color;



        m_VerticesQuad[m_VertexPointerQuad].ID = ID;
        m_VerticesQuad[m_VertexPointerQuad + 1].ID = ID;
        m_VerticesQuad[m_VertexPointerQuad + 2].ID = ID;
        m_VerticesQuad[m_VertexPointerQuad + 3].ID = ID;

            m_VerticesQuad[m_VertexPointerQuad].TexCoords = { 0.0f,1.0f };
            m_VerticesQuad[m_VertexPointerQuad + 1].TexCoords = { 0.0f,0.0f };
            m_VerticesQuad[m_VertexPointerQuad + 2].TexCoords = { 1.0f,0.0f };
            m_VerticesQuad[m_VertexPointerQuad + 3].TexCoords = { 1.0f,1.0f };
     


        m_VertexPointerQuad += 4;
    }

    void Renderer::SetCurrentFont(Asset<Font> FontAsset)
    {
        
        m_CurrentFont = FontAsset;
       

   
    }
    float Renderer::GetFONTDPI(){
        return 72;
    }
    
    void Renderer::RenderText(const char* Message,uint64_t bufferSize,const Float4& color, Float2 Position, Float2 BoundingBox[4], float FixedPadding,float CharSizePixels,GUUID id,int64_t PointerIndex)
    {
        //TEMP 
        CharSizePixels = m_CurrentFont.GetData()->FontSize;

        //Char being edited index
        if (m_CurrentFont.GetType() != AssetType::FONT)
        {
            Core::Log(ErrorType::Error, "Invalid type must be font{",(uint32_t)m_CurrentFont.GetType(),"}");
            return;
        }
        auto& textures = m_TextureStorageBuffer[m_CurrentFrame];
        Font* font = (Font*)m_CurrentFont.GetData();
        Texture* FontAtlasTexture{};
        uint64_t stringLen{bufferSize};

        float CharSizeNorm{};

        float SpaceBetweenLines{ };

        float OffsetX{ FixedPadding  };
        float OffsetY{ };
        Float2 MinCord{}, MaxCord{};
        GUUID TextureHandle = font->TextureID;
        float Space{ 0.06f };
        Float2 advance{};
        float penPosX = (Position.x * 0.5f + 0.5f) * GetViewPortExtent().width;
        float penPosY = (0.5f - Position.y * 0.5f) * GetViewPortExtent().height+(CharSizePixels*1.25f);
        if(font->TextureAsset.GetType() != AssetType::TEXTURE){
            Core::Log(ErrorType::Error, "Invalid type must be texture{",(uint32_t)font->TextureAsset.GetType(),"}");
            return;
        }
        FontAtlasTexture = (Texture*)font->TextureAsset.GetData();

         CharSizeNorm = CharSizePixels / FontAtlasTexture->GetWidth();
         SpaceBetweenLines={ (CharSizePixels / FontAtlasTexture->GetHeight()) * .25f };
         OffsetY={ SpaceBetweenLines+ CharSizeNorm };


     
        if (m_CurrentTextureDescriptorSetOffset >=m_QuadTextureDescriptorSetRange|| m_VertexPointerQuad>= m_VertexMaxCountGUI)
            FlushGeometry();
        auto it = m_TextureStorageBufferLoadedTextures[m_CurrentFrame].find(TextureHandle);
        if (it == m_TextureStorageBufferLoadedTextures[m_CurrentFrame].end()) {
            textures[m_CurrentTextureDescriptorSetOffset] = font->TextureAsset;
            m_TextureStorageBufferLoadedTextures[m_CurrentFrame][TextureHandle]= {0,m_CurrentTextureDescriptorSetOffset};
            m_CurrentTextureDescriptorSetOffset++;
        }
        //Draw pointer
        if(stringLen == 0 && PointerIndex != -1){
                   Float2 ndcPenPos = Core::ToNDC({penPosX,penPosY-(CharSizePixels*0.25f)});
                Float2 sizeNDC = {(float)m_CurrentFont.GetData()->FontSize/(float)GetViewPortExtent().width*0.15f,(float)m_CurrentFont.GetData()->FontSize/GetViewPortExtent().height*1.25f};
                DrawQuad({ndcPenPos.x,ndcPenPos.y,0.0f}, m_ArrowColor, sizeNDC, 0);
        }
        //Do this for every letter
        float Max{};
        float Min{};
        for (uint32_t i = 0; i <= stringLen; i++) {
            Float2 SubTextureSize{};
            Float2 Size{};
            int32_t LetterIndex = Message[i];
    
               //draw pointer
            if(PointerIndex ==i  ){
                Float2 ndcPenPos = Core::ToNDC({penPosX,penPosY-(CharSizePixels*0.25f)});
                Float2 sizeNDC = {(float)m_CurrentFont.GetData()->FontSize/(float)GetViewPortExtent().width*0.15f,(float)m_CurrentFont.GetData()->FontSize/GetViewPortExtent().height*1.25f};
                //if out of bounds
                if(ndcPenPos.y > BoundingBox[0].y)
                    DrawQuad({ndcPenPos.x,ndcPenPos.y,0.0f}, m_ArrowColor, sizeNDC, 0);
            }
            if(LetterIndex >= font->GlyphCount)
                continue;
            //edge cases
            //Special cases
            switch (Message[i]) {
            case ' ': {
                //skip this letter
                penPosX += font->Advance[LetterIndex].x;
                continue;
            }
            case '\n': {
                penPosY += 1.25f*+m_CurrentFont.GetData()->FontSize;
                penPosX = (Position.x * 0.5f + 0.5f) * GetViewPortExtent().width;
                continue;
            }
            case '\0':{
                return;
            }
            }
            //space letter index ==-1

            if (m_VertexPointerQuad>= m_VertexMaxCountGUI)
                FlushGeometry();
          
            uint32_t textureIndex = m_TextureStorageBufferLoadedTextures[m_CurrentFrame][TextureHandle].TextureIndex;
                //its the size of the bitmap not the character itself.

            m_VerticesQuad[m_VertexPointerQuad].TextureID = textureIndex;
            m_VerticesQuad[m_VertexPointerQuad + 1].TextureID = textureIndex;
            m_VerticesQuad[m_VertexPointerQuad + 2].TextureID = textureIndex;
            m_VerticesQuad[m_VertexPointerQuad + 3].TextureID = textureIndex;
            if (LetterIndex != -1) {
                m_VerticesQuad[m_VertexPointerQuad].TexCoords = font->Coords[LetterIndex].Coords[0];
                m_VerticesQuad[m_VertexPointerQuad + 1].TexCoords = font->Coords[LetterIndex].Coords[1];
                m_VerticesQuad[m_VertexPointerQuad + 2].TexCoords = font->Coords[LetterIndex].Coords[2];
                m_VerticesQuad[m_VertexPointerQuad + 3].TexCoords = font->Coords[LetterIndex].Coords[3];

            }
            else {
                m_VerticesQuad[m_VertexPointerQuad].TexCoords = {0.0f,0.0f };
                m_VerticesQuad[m_VertexPointerQuad + 1].TexCoords = { 1.0f,0.0f };
                m_VerticesQuad[m_VertexPointerQuad + 2].TexCoords = { 1.0f,1.0f };
                m_VerticesQuad[m_VertexPointerQuad + 3].TexCoords = { 0.0f,1.0f };
            }
 

   
            MaxCord = font->MaxCord[LetterIndex];
            MinCord = font->MinCord[LetterIndex];
            advance = font->Advance[LetterIndex];

          

            float baselineY = penPosY; // in pixels

            baselineY -= MinCord.y;
            baselineY -= MaxCord.y;
            MinCord.y = baselineY+MinCord.y;
            MaxCord.y = baselineY+MaxCord.y;

            MinCord.x += penPosX;
            MaxCord.x += penPosX;

            //Here here Somehow if using character which advance is bigger then the input text selecting is disturbed even more .

            Float2 glyphPosPixelMin = Core::ToNDC(MinCord);
            Float2 glyphPosPixelMax =Core::ToNDC(MaxCord);

            //stop Rendering if it hits bottom boundry
           
            if(glyphPosPixelMin.y < BoundingBox[0].y){
                return;
            }
            //put on new line if exeeceds boundries
            if(glyphPosPixelMax.x > BoundingBox[3].x){
                MaxCord = font->MaxCord[LetterIndex];
                MinCord = font->MinCord[LetterIndex];


                penPosX = (Position.x * 0.5f + 0.5f) * GetViewPortExtent().width;
                penPosY += 1.25f*+m_CurrentFont.GetData()->FontSize;

                baselineY = penPosY;

                baselineY -= MinCord.y;
                baselineY -= MaxCord.y;
                MinCord.y = baselineY+MinCord.y;
                MaxCord.y = baselineY+MaxCord.y;

                MinCord.x += penPosX;
                MaxCord.x += penPosX;

                glyphPosPixelMin = Core::ToNDC(MinCord);
                glyphPosPixelMax =Core::ToNDC(MaxCord);
                if(glyphPosPixelMin.y < BoundingBox[0].y){
                         return;
                 }
            }
             if(glyphPosPixelMin.y > BoundingBox[1].y){
                penPosX += advance.x;
                continue;
             }
             
            


          m_VerticesQuad[m_VertexPointerQuad + 0].Position = {  glyphPosPixelMin.x,  glyphPosPixelMin.y, 0.0f }; // bottom-left
          m_VerticesQuad[m_VertexPointerQuad + 1].Position = {  glyphPosPixelMin.x,  glyphPosPixelMax.y, 0.0f }; // top-left
          m_VerticesQuad[m_VertexPointerQuad + 2].Position = {  glyphPosPixelMax.x,  glyphPosPixelMax.y, 0.0f }; // top-right
          m_VerticesQuad[m_VertexPointerQuad + 3].Position = {  glyphPosPixelMax.x,  glyphPosPixelMin.y, 0.0f }; // bottom-right

          penPosX += advance.x;
          //penPosY -= advance.y;

         
     

          

            m_VerticesQuad[m_VertexPointerQuad].Color = color;
            m_VerticesQuad[m_VertexPointerQuad + 1].Color = color;
            m_VerticesQuad[m_VertexPointerQuad + 2].Color = color;
            m_VerticesQuad[m_VertexPointerQuad + 3].Color = color;



            m_VerticesQuad[m_VertexPointerQuad].ID = id.ID;
            m_VerticesQuad[m_VertexPointerQuad + 1].ID = id.ID;
            m_VerticesQuad[m_VertexPointerQuad + 2].ID = id.ID;
            m_VerticesQuad[m_VertexPointerQuad + 3].ID = id.ID;





            m_VertexPointerQuad += 4;
          
           
        }
    }


    void Renderer::CreateSamaphore(){
          VkSemaphoreCreateInfo semaphoreinfo{};
          semaphoreinfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
            m_ImageAvailS.resize(MAX_FRAME_DRAWS);
            m_RenderFinishedS.resize(MAX_FRAME_DRAWS);
            m_DrawFences.resize(MAX_FRAME_DRAWS);
        
        VkFenceCreateInfo fenceinfo{};
        fenceinfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceinfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for(int i =0;i < MAX_FRAME_DRAWS;i++){
          VkResult result = vkCreateSemaphore(m_Device,&semaphoreinfo,nullptr,&m_ImageAvailS[i]);
          if(result != VK_SUCCESS)
            Core::Log(ErrorType::Error,"Failed to create semaphore.");

           result = vkCreateSemaphore(m_Device,&semaphoreinfo,nullptr,&m_RenderFinishedS[i]);
          if(result != VK_SUCCESS)
            Core::Log(ErrorType::Error,"Failed to create semaphore.");

            result =vkCreateFence(m_Device,&fenceinfo,nullptr,&m_DrawFences[i]);
            if(result != VK_SUCCESS)
                Core::Log(ErrorType::Error,"Failed to create fence.");
            
    }
    
    }
    void Renderer::ReCreateFrameBuffers(){
        VkFormat format = Core::ChooseBestFormat(m_PhysicalDevice, { VK_FORMAT_R32G32_UINT }, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT);
        VkFormat DepthStencilFormat = Core::ChooseBestFormat(m_PhysicalDevice, { VK_FORMAT_D32_SFLOAT_S8_UINT }, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
        TextureCreateInfo colorAttachTextureInfo{};
        colorAttachTextureInfo.Format =format;
        colorAttachTextureInfo.Width = m_SwapChain->GetExtent().width;
        colorAttachTextureInfo.Height = m_SwapChain->GetExtent().height;
        colorAttachTextureInfo.ImageTilling =  VK_IMAGE_TILING_OPTIMAL;
        colorAttachTextureInfo.ImageUsageFlags = VkImageUsageFlagBits(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        colorAttachTextureInfo.MemoryPropertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        colorAttachTextureInfo.SharingMode = VK_SHARING_MODE_EXCLUSIVE;


            VkCommandBuffer singleCommandBuffer = CommandBuffer::StartSingleUseCommandBuffer(m_Context,m_GraphicsPool.GetCommandPool());
            for(uint32_t i =0;i < m_ColorAttachments.size();i++){
                delete m_ColorAttachments[i];

                m_ColorAttachments[i] = new Texture(m_Context,colorAttachTextureInfo,TextureType::ColorAttachment);
                m_ColorAttachments[i]->TrasitionFormat(true,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,singleCommandBuffer);
            }
            CommandBuffer::EndSingleUseCommandBuffer(m_Context,m_GraphicsPool.GetCommandPool(),singleCommandBuffer);



             //change creat info for depth buffer
                colorAttachTextureInfo.ImageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
                colorAttachTextureInfo.ImageUsageFlags = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
                colorAttachTextureInfo.Format = DepthStencilFormat;
                for(uint32_t i =0;i < m_DepthStencilAttachments.size();i++){
                delete m_DepthStencilAttachments[i];
                m_DepthStencilAttachments[i] = new Texture(m_Context,colorAttachTextureInfo,TextureType::DepthStencilAttachment);
                }


            CreateFrameBuffers();
    }
    void Renderer::CreateFrameBuffers(){

        m_FrameBuffers.resize(MAX_FRAME_DRAWS);
        for(int i =0;i < MAX_FRAME_DRAWS;i++){
        Texture* images[3]= {m_SwapChain->GetSwapChainImage(i),m_ColorAttachments[i],m_DepthStencilAttachments[i]};
                m_FrameBuffers[i].Init(m_Device,m_SwapChain,m_RenderPass,images,3);
        }


    }
    void Renderer::CreateColorAttachments(uint32_t Count,std::vector<Texture*>& colorAttachments,const TextureCreateInfo& createInfo){
        
        colorAttachments.resize(Count);
        for(uint32_t i =0;i  < colorAttachments.size();i++){
            colorAttachments[i] = new Texture(m_Context,createInfo,TextureType::ColorAttachment);
        }

    }


    void Renderer::CreateCommandBuffers(){

        m_GraphicsPool.Init(m_Device,m_QueueFamilies.Graphics);
        m_ThreadCommandPool.Init(m_Device,m_QueueFamilies.Graphics);


        m_CommandBuffers.resize(MAX_FRAME_DRAWS);
        m_TransferCommandBuffers.resize(MAX_FRAME_DRAWS);
        

        VkCommandBufferAllocateInfo allocinfo{};
        allocinfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocinfo.commandPool = m_GraphicsPool.GetCommandPool();
        allocinfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocinfo.commandBufferCount = MAX_FRAME_DRAWS;

        VkResult result = vkAllocateCommandBuffers(m_Device,&allocinfo,m_CommandBuffers.data());
        if(result != VK_SUCCESS)
            Core::Log(ErrorType::Error,"Failed to create command buffers.");



               VkCommandBufferAllocateInfo allocinfo2{};
        allocinfo2.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocinfo2.commandPool = m_ThreadCommandPool.GetCommandPool();
        allocinfo2.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocinfo2.commandBufferCount =MAX_FRAME_DRAWS;
         result = vkAllocateCommandBuffers(m_Device,&allocinfo2,m_TransferCommandBuffers.data());
        if(result != VK_SUCCESS)
            Core::Log(ErrorType::Error,"Failed to create command buffers.");

    }
   
  
  
    bool Renderer::IsExtensionsSupported(std::vector<const char*> extensions){
        uint32_t SupportedExCount{};
        std::vector<VkExtensionProperties> Props{};

        vkEnumerateInstanceExtensionProperties(nullptr,&SupportedExCount,nullptr);
        Props.resize(SupportedExCount);
        vkEnumerateInstanceExtensionProperties(nullptr,&SupportedExCount,Props.data());


        for(int i =0; i <extensions.size();i++){
            bool HasExt{false};

            for(int j =0;j < Props.size();j++){

                if(strcmp(extensions[i],Props[j].extensionName)==0)
                    {
                        HasExt = true;
                        break;
                    }

            }
            if(!HasExt)
            return false;
        }
        
        return true;



    }
   
    void  Renderer::CreateSurface(GLFWwindow* window,VkSurfaceKHR* surface){
             VkResult result= glfwCreateWindowSurface(m_Instance,window,nullptr,surface);
            if(result != VK_SUCCESS)
            Core::Log(ErrorType::Error,"Failed to create surface.{Renderer::CreateSurface} ",(int)result);
    }
 
    void Renderer::Statistics(bool renderGui,void* guiRenderer){
     
    }

    Texture* Renderer::LoadTexture(std::string Path,TextureType type)
    {
        TextureCreateInfo createInfo{};
        createInfo.Format = VK_FORMAT_R8G8B8A8_UNORM;
        createInfo.ImageUsageFlags = VK_IMAGE_USAGE_SAMPLED_BIT;
        createInfo.ImageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        Texture*texture = new Texture(m_Context,createInfo, Path,type);
        return texture;
    }
    void Renderer::SetRenderDesc(const RendererDesc& desc){
        m_RendererDescNext = desc;
    }
    void Renderer::InitRenderDesc(const RendererDesc& Desc){
        vkDeviceWaitIdle(m_Device);
        m_RendererDesc = Desc;
        Core::Log("ReCreated");
        m_PipelineDesc.RenderPass = m_RenderPass;
        m_PipelineDesc.Viewport.width = (float)m_SwapChain->GetExtent().width;
        m_PipelineDesc.Viewport.height = (float)m_SwapChain->GetExtent().height;
        switch(m_RendererDesc.Rendermode){
            case RenderMode::SOLID:{
                m_PipelineDesc.RenderType = VK_POLYGON_MODE_FILL;
                m_PipelineDesc.Topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
                m_PipelineDesc.Blending = true;

                
                uint32_t* Indices = new uint32_t[m_VertexCount*1.5];
                uint32_t Offset{};
                for(uint32_t i =0;i < m_VertexCount*1.5;i+=6)
                {
                    Indices[i] = Offset;
                    Indices[i+1]=Offset+1;
                    Indices[i+2] = Offset+2;
                    Indices[i+3]=Offset+2;
                    Indices[i+4] = Offset+3;    
                    Indices[i+5]=Offset;
                    Offset+=4;
                }
                BufferDesc desc{};
                desc = m_IndexBuffersQuad->GetBufferDesc();
                delete m_IndexBuffersQuad;
                desc.SizeBytes = sizeof(uint32_t)*m_VertexCount*1.5f;
                m_IndexBuffersQuad = new Buffer(desc);
                m_IndexBuffersQuad->UploadToBuffer(m_Device,Indices,m_IndexBuffersQuad->GetBufferDesc().SizeBytes);
                delete[] Indices;
                break;
            }
            case RenderMode::WIREFRAME:{
                m_PipelineDesc.RenderType = VK_POLYGON_MODE_LINE;
                m_PipelineDesc.Topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
                m_PipelineDesc.Blending = false;

                uint32_t* Indices = new uint32_t[m_VertexCount*2];
                uint32_t Offset{};
                for(uint32_t i =0;i < m_VertexCount*2;i+=8)
                {
                    Indices[i] = Offset;
                    Indices[i+1]=Offset+1;
                    Indices[i+2] = Offset+1;
                    Indices[i+3]=Offset+2;
                    Indices[i+4] = Offset+2;
                    Indices[i+5]=Offset+3;
                    Indices[i+6] = Offset+3;
                    Indices[i+7]=Offset;
                    Offset+=4;
                }
                BufferDesc desc{};
                desc = m_IndexBuffersQuad->GetBufferDesc();
                delete m_IndexBuffersQuad;
                desc.SizeBytes = sizeof(uint32_t)*m_VertexCount*2;
                m_IndexBuffersQuad = new Buffer(desc);
                m_IndexBuffersQuad->UploadToBuffer(m_Device,Indices,m_IndexBuffersQuad->GetBufferDesc().SizeBytes);
                delete[] Indices;
                break;
            }
            default: {
                Core::Log(ErrorType::Error,"Invalid rendermode falling back to solid");
                m_RendererDesc.Rendermode = RenderMode::SOLID;
                m_PipelineDesc.RenderType = VK_POLYGON_MODE_FILL;
                m_PipelineDesc.Topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
                m_PipelineDesc.Blending = true;
                break;
            }
        }


        m_PipelineDesc.ShaderCount = m_CurrentlyLoadedShaders.size();
        m_PipelineDesc.ShaderModules= new VkShaderModule[m_CurrentlyLoadedShaders.size()];
        m_PipelineDesc.ShaderStages= new VkShaderStageFlagBits[m_CurrentlyLoadedShaders.size()];
        for(uint32_t i=0 ;i < m_CurrentlyLoadedShaders.size();i++){

            m_PipelineDesc.ShaderModules[i] = m_CurrentlyLoadedShaders[i].GetData()->GetShaderModule();
            m_PipelineDesc.ShaderStages[i] = m_CurrentlyLoadedShaders[i].GetData()->GetShaderStage();
        }

        ReCreatePipeline(m_PipelineDesc);
        delete[] m_PipelineDesc.ShaderStages;
        delete[] m_PipelineDesc.ShaderModules;
    }
   void Renderer::ReCreatePipeline(const PipelineDesc& desc){

        vkDestroyPipeline(m_Device,m_Pipeline,nullptr);
        m_Pipeline = Pipeline::CreatePipeline(desc,m_Device);
   }


void Renderer::WaitForIdle(){
    vkDeviceWaitIdle(m_Device);
}
Renderer::~Renderer(){
    Shutdown();
}
void Renderer::OnEvent(Event& event){
    if(event.GetEventType() == EventType::APPSHUTDOWN)
        OnAppShutDown((AppShutdownEvent&)event);
}
void Renderer::OnAppShutDown(AppShutdownEvent& event){
    m_IsShuttingDown = true;
}


void Renderer::StartRecordingCommands()
{
 
    VkCommandBufferBeginInfo bufferbegininfo{};
    bufferbegininfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;


    vkResetCommandBuffer(m_CurrentCommandBuffer, VK_COMMAND_BUFFER_RESET_RELEASE_RESOURCES_BIT);
    vkBeginCommandBuffer(m_CurrentCommandBuffer, &bufferbegininfo);
    vkCmdBindPipeline(m_CurrentCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);


}

void Renderer::StopRecordingCommands()
{
    VkCommandBuffer prevBuffer = m_Context->TransferCommandBuffer;
    VkCommandBufferBeginInfo bufferBeginInfo{};
    bufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    while(vkGetFenceStatus(m_Device,m_DrawFences[(m_CurrentFrame + 1) % MAX_FRAME_DRAWS]) == VK_TRUE){


    }
    for(uint32_t i=0 ;i < m_TempBuffers[ (m_CurrentFrame + 1) % MAX_FRAME_DRAWS].size();i++){       
        delete m_TempBuffers[ (m_CurrentFrame + 1) % MAX_FRAME_DRAWS].at(i);
    }
    m_TempBuffers[(m_CurrentFrame + 1) % MAX_FRAME_DRAWS].clear();
    vkBeginCommandBuffer(m_TransferCommandBuffers[(m_CurrentFrame + 1) % MAX_FRAME_DRAWS],&bufferBeginInfo);
    m_Context->TempBuffer = &m_TempBuffers[(m_CurrentFrame + 1) % MAX_FRAME_DRAWS];
    m_Context->TransferCommandBuffer = m_TransferCommandBuffers[(m_CurrentFrame + 1) % MAX_FRAME_DRAWS];

    vkEndCommandBuffer(prevBuffer);
    
    vkEndCommandBuffer(m_CurrentCommandBuffer);
    m_DrawCommandsGeometry.resize(0);
    m_DrawCommandsOutlines.resize(0);
    m_DrawCommandsGUI.resize(0);
}

void Renderer::DrawBatch()
{
    //Debugging 
        m_VertexCountWhole =m_VertexCountPerDrawCall; 

        m_VertexCountPerDrawCall = 0;

 
    VkDeviceSize Offset{ 0 };

    for (int i = 0; i < m_DrawCommandsGeometry.size(); i++) {

        DrawCommand DrawCall = m_DrawCommandsGeometry[i];
        VkDeviceSize VertexBufferOffset{ DrawCall.VertexBufferOffset*sizeof(Vertex)};
        vkCmdSetScissor(m_CurrentCommandBuffer,0,1,&m_MainScissor);

        vkCmdBindVertexBuffers(m_CurrentCommandBuffer, 0, 1, m_VertexBufferGeometry[DrawCall.VertexBufferIndex]->GetBuffer(), &VertexBufferOffset);

        vkCmdBindIndexBuffer(m_CurrentCommandBuffer, *m_IndexBuffersQuad->GetBuffer(), Offset, VK_INDEX_TYPE_UINT32);


        VkDescriptorSet DescriptorSets[2];
        DescriptorSets[0] = m_DescriptorSetCamera[m_CurrentFrame].GetDescriptorSet();
        DescriptorSets[1] = m_DescriptorSetTextures[m_CurrentFrame].GetDescriptorSet();
 

       
        static uint32_t uniformBufferIndex{0};
        vkCmdPushConstants(m_CurrentCommandBuffer,m_PipelineLayout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(uint32_t),&uniformBufferIndex);
        vkCmdBindDescriptorSets(m_CurrentCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_PipelineLayout, 0, 2, DescriptorSets, 0, nullptr);

        if(DrawCall.VertexCount !=0)
          vkCmdDrawIndexed(m_CurrentCommandBuffer, uint32_t(DrawCall.VertexCount * 1.5f), 1, 0,0, 0);
        m_VertexCountPerFrame+= DrawCall.VertexCount;


    }
            SubmitDrawParticleCommands();
            vkCmdBindPipeline(m_CurrentCommandBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_Pipeline);


   
    for (uint32_t i = 0; i < m_DrawCommandsGUI.size(); i++) {
        DrawCommand DrawCall = m_DrawCommandsGUI[i];
        uint64_t VertexBufferOffset = {m_DrawCommandsGUI[i].VertexBufferOffset*sizeof(Vertex)};

        vkCmdSetScissor(m_CurrentCommandBuffer,0,1,&DrawCall.Scissor);
        vkCmdBindVertexBuffers(m_CurrentCommandBuffer, 0, 1, m_VertexBufferGUI[m_DrawCommandsGUI[i].VertexBufferIndex]->GetBuffer(), &VertexBufferOffset);

        vkCmdBindIndexBuffer(m_CurrentCommandBuffer, *m_IndexBuffersQuad->GetBuffer(), Offset, VK_INDEX_TYPE_UINT32);

        VkDescriptorSet DescriptorSets[2];
        DescriptorSets[0] = m_DescriptorSetCamera[m_CurrentFrame].GetDescriptorSet();
        DescriptorSets[1] = m_DescriptorSetTextures[m_CurrentFrame].GetDescriptorSet();




       static  uint32_t uniformBufferIndex{1};
        vkCmdPushConstants(m_CurrentCommandBuffer,m_PipelineLayout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(uint32_t),&uniformBufferIndex);
        vkCmdBindDescriptorSets(m_CurrentCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_PipelineLayout, 0, 2, DescriptorSets, 0, nullptr);
        m_VertexCountPerFrame+= m_DrawCommandsGUI[i].VertexCount ;
        if(m_DrawCommandsGUI[i].VertexCount !=0)
            vkCmdDrawIndexed(m_CurrentCommandBuffer, uint32_t(m_DrawCommandsGUI[i].VertexCount * 1.5f), 1, 0,0, 0);


    }
    m_VertexCountPerFrame= 0;

}

void Renderer::CreateDescriptorSets(){
    uint32_t descriptorTextureCountPerSet = MAXTEXTUREUPLOADPENDING;
   for(uint32_t i=0;i < MAX_FRAME_DRAWS;i++){
       m_DescriptorPool.AddDescriptorType(1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
       m_DescriptorPool.AddDescriptorType(descriptorTextureCountPerSet*m_DescriptorSetTextures.size(), VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
   }


    m_DescriptorPool.CreatePool(m_Context);

    DescriptorSetDescription CameraDescriptordesc{ m_Context };
    CameraDescriptordesc.DescriptorCount = 1;
    CameraDescriptordesc.DescriptorPool = m_DescriptorPool.GetPool();
    CameraDescriptordesc.StageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    CameraDescriptordesc.Type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

    for(uint32_t i =0;i < m_DescriptorSetCamera.size();i++)
        m_DescriptorSetCamera[i].Init(CameraDescriptordesc);


    DescriptorSetDescription TextureDescriptordesc{ m_Context };
    TextureDescriptordesc.DescriptorCount = descriptorTextureCountPerSet;
    TextureDescriptordesc.DescriptorPool = m_DescriptorPool.GetPool();
    TextureDescriptordesc.StageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    TextureDescriptordesc.Type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;


    
    
    VkImageView imageView = m_BlankWhiteTexture->GetImageView();
    VkSampler sampler = m_BlankWhiteTexture->GetSampler();
    for(uint32_t i =0;i < m_DescriptorSetTextures.size();i++){
    m_DescriptorSetTextures[i].Init(TextureDescriptordesc);
    //overwriting all descriptor to blank white .
    for(uint32_t j=0;j < MAXTEXTUREUPLOADPENDING;j++)
        m_DescriptorSetTextures[i].WriteToTexture(j,1, &imageView, &sampler);
    }

    }

void Renderer::QueueShaderChange(const std::string& path){
    if(m_QueuedShaders.capacity() == m_QueuedShaders.size())
    {
        Core::Log(ErrorType::Warning,"Reached maximum queued shader.{QueueShader::Change}",m_QueuedShaders.capacity(),m_QueuedShaders.size());
        return;
    }
    Core::Log(ErrorType::Error,"Currently not implemented");
}
void Renderer::QueueShaderChange(Asset<Shader> shaderAsset){
    if(m_QueuedShaders.capacity() == m_QueuedShaders.size())
    {
        Core::Log(ErrorType::Warning,"Reached maximum queued shader.{QueueShader::Change}",m_QueuedShaders.capacity(),m_QueuedShaders.size());
        return;
    }
    m_QueuedShaderPaths.push_back("None provided");
    m_QueuedShaders.push_back(shaderAsset);
}
void Renderer::CreateParticlePipeline(){
    VkShaderModule shaders[2];
    VkShaderStageFlagBits shaderStages[2];

    //allocate buffer
    BufferDesc bufferDesc{};
    bufferDesc.Device = m_Device;
    bufferDesc.Memoryflags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    bufferDesc.Physdevice = m_PhysicalDevice;
    bufferDesc.Usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    bufferDesc.SizeBytes = m_MaxInstanceCount*sizeof(InstanceParticleData)+(m_MaxInstanceVertexCount*sizeof(VertexParticleData));
    m_ParticleInstanceBuffer = new Buffer(bufferDesc);

    bufferDesc.Memoryflags = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT| VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    bufferDesc.Usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_SRC_BIT;

    m_ParticleStaggingBuffer = new Buffer(bufferDesc);

    auto frag =m_AssetManager->GetAsset<Shader>("Shaders/ParticleF");
    auto vert =m_AssetManager->GetAsset<Shader>("Shaders/ParticleV");

    shaders[0] = vert.GetData()->GetShaderModule();
    shaderStages[0] = vert.GetData()->GetShaderStage();
    
    shaders[1] = frag.GetData()->GetShaderModule();
    shaderStages[1] = frag.GetData()->GetShaderStage();


    VkDescriptorSetLayout descriptorLayouts[2] = {m_DescriptorSetCamera[0].GetDescriptorLayout(),m_DescriptorSetTextures[0].GetDescriptorLayout()};

        
    m_ParticlePipelineDesc.RenderPass = m_RenderPass;
    m_ParticlePipelineDesc.PipelineLayout = Pipeline::CreatePipelineLayout(m_Device,descriptorLayouts,ARRAYSIZE(descriptorLayouts));
    
    m_ParticlePipelineDesc.ShaderCount = 2;
    m_ParticlePipelineDesc.ShaderModules =shaders;
    m_ParticlePipelineDesc.ShaderStages =shaderStages;

    m_ParticlePipelineDesc.VertexInputStride = sizeof(InstanceParticleData);
    m_ParticlePipelineDesc.VertexStageInputCount = 6;
    m_ParticlePipelineDesc.VertexStageInput = new VertexStageInputAttrib[ m_ParticlePipelineDesc.VertexStageInputCount];
    m_ParticlePipelineDesc.VertexStageInput[0] = {VK_FORMAT_R32G32B32_SFLOAT,offsetof(InstanceParticleData,Position),0,1};
    m_ParticlePipelineDesc.VertexStageInput[1] = {VK_FORMAT_R32G32_UINT,offsetof(InstanceParticleData,ID),1,1};

    m_ParticlePipelineDesc.VertexStageInput[2] = {VK_FORMAT_R32G32B32_SFLOAT,offsetof(VertexParticleData,BasePosition),2,0};
    m_ParticlePipelineDesc.VertexStageInput[3] = {VK_FORMAT_R32G32B32A32_SFLOAT,offsetof(VertexParticleData,Color),3,0};
    m_ParticlePipelineDesc.VertexStageInput[4] = {VK_FORMAT_R32G32_SFLOAT,offsetof(VertexParticleData,TextureCords),4,0};
    m_ParticlePipelineDesc.VertexStageInput[5] = {VK_FORMAT_R32_UINT,offsetof(VertexParticleData,TextureID),5,0};

    VkVertexInputBindingDescription inputBindings[2];

    inputBindings[0].stride = sizeof(VertexParticleData);
    inputBindings[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    inputBindings[0].binding = 0;


    
    inputBindings[1].stride = sizeof(InstanceParticleData);
    inputBindings[1].inputRate = VK_VERTEX_INPUT_RATE_INSTANCE;
    inputBindings[1].binding = 1;



    m_ParticlePipelineDesc.InputBindingCount = ARRAYSIZE(inputBindings);
    m_ParticlePipelineDesc.InputBindings = inputBindings;

    //For now you same viewport.
    m_ParticlePipelineDesc.Viewport = m_PipelineDesc.Viewport;




     m_ParticlePipeline= Pipeline::CreatePipeline(m_ParticlePipelineDesc,m_Device);

     delete[] m_ParticlePipelineDesc.VertexStageInput;
}
void Renderer::RemoveShader(const ShaderType& shaderType){
    if(m_RemovedShaders.size() > 20)
    {
        Core::Log(ErrorType::Warning,"Reached maximum queued shader.{Renderer::RemoveShader}",m_RemovedShaders.capacity(),m_RemovedShaders.size());
        return;
    }
    m_RemovedShaders.push_back(shaderType);
}
void Renderer::RunRendererChangeQueue(){
    if(m_QueuedShaders.size() == 0&& m_RemovedShaders.size()==0)
        return;
    vkDeviceWaitIdle(m_Device);

    for(uint32_t i=0 ;i < m_QueuedShaders.size();i++){
        for(uint32_t j=0;j < m_CurrentlyLoadedShaders.size();j++){

            if(!m_QueuedShaders[i])
                continue;

            if(m_CurrentlyLoadedShaders[j].GetData()->GetType() == m_QueuedShaders[i].GetData()->GetType()){
                m_CurrentlyLoadedShaders[j] = m_QueuedShaders[i];

                m_QueuedShaders[i] =Asset<Shader>();

            }
            
        }

    }

    for(uint32_t i=0 ;i < m_QueuedShaders.size();i++){
        if(!m_QueuedShaders[i])
            continue;
        if(m_QueuedShaders[i].GetData()->GetType() != ShaderType::None){
            m_CurrentlyLoadedShaders.push_back(m_QueuedShaders[i]);
        }
    }
    for(uint32_t i=0 ;i < m_RemovedShaders.size();i++){
        for(int32_t j=0;j < m_CurrentlyLoadedShaders.size();j++){
            if(m_RemovedShaders[i] == m_CurrentlyLoadedShaders[j].GetData()->GetType()){
                m_CurrentlyLoadedShaders.erase(m_CurrentlyLoadedShaders.begin()+j);
                j--;
            }

        }
    }
  

    m_PipelineDesc.ShaderCount =m_CurrentlyLoadedShaders.size();
    m_PipelineDesc.ShaderModules = new VkShaderModule[m_CurrentlyLoadedShaders.size()];
    m_PipelineDesc.ShaderStages = new VkShaderStageFlagBits[m_CurrentlyLoadedShaders.size()];


    for(uint32_t i=0;i < m_CurrentlyLoadedShaders.size();i++){
        m_PipelineDesc.ShaderModules[i] =m_CurrentlyLoadedShaders[i].GetData()->GetShaderModule();
        m_PipelineDesc.ShaderStages[i] = m_CurrentlyLoadedShaders[i].GetData()->GetShaderStage();
    }

    ReCreatePipeline(m_PipelineDesc);



    m_QueuedShaders.clear();
    m_RemovedShaders.clear();
    m_QueuedShaderPaths.clear();
    m_QueuedShaders.reserve(20);
   delete[] m_PipelineDesc.ShaderModules;
   delete[] m_PipelineDesc.ShaderStages;
}

void Renderer::Shutdown(){
    if(m_ShutDown){
        #ifdef DEBUG
        Core::Log("It is already shutdown(Renderer::Shutdown).");
        #endif
        return; 
    }
    m_ShutDown = true;
    vkDeviceWaitIdle(m_Device);

    for(uint32_t d=0 ; d < MAX_FRAME_DRAWS;d++){
        for(uint32_t i=0 ;i < m_TempBuffers[d].size();i++){
            delete m_TempBuffers[d].at(i);
            m_TempBuffers[d].clear();
        }
    }
    for(uint32_t i=0 ;i < MAX_FRAME_DRAWS;i++){
        delete m_TextureTransferBuffer[i];
    }

    for(uint32_t d=0 ;d < MAX_FRAME_DRAWS;d++)
    for(uint32_t i=0 ; i < m_TextureStorageBuffer[d].size();i++){
        if(m_TextureStorageBuffer[d].at(i))
             m_TextureStorageBuffer[d].at(i).GetData()->~Texture();
    }

    //deleting all buffers.
    for(uint32_t i =0;i < m_VertexBufferGeometry.size();i++)
        delete m_VertexBufferGeometry[i];
    
        delete m_IndexBuffersQuad;
        delete m_IndexBufferVertices;
    
    for(uint32_t i=0;i < m_StaggingBufferGeometry.size();i++)
        delete m_StaggingBufferGeometry[i];

    for(uint32_t i=0;i < m_VertexBufferGUI.size();i++)
        delete m_VertexBufferGUI[i];
    for(uint32_t i=0;i < m_StaggingBufferGUI.size();i++)
        delete m_StaggingBufferGUI[i];

    for(uint32_t i=0;i < m_VertexBufferOutlines.size();i++)
        delete m_VertexBufferOutlines[i];
    for(uint32_t i=0;i < m_StaggingBufferOutlines.size();i++)
        delete m_StaggingBufferOutlines[i];
    delete m_BlankWhiteTexture;

    for(uint32_t i =0;i < m_UniformBuffer.size();i++)
        delete m_UniformBuffer[i];

    for(uint32_t i=0 ;i < ARRAYSIZE(m_PickingImageBuffer);i++)
        delete m_PickingImageBuffer[i];

    delete m_ParticleInstanceBuffer;
    delete m_ParticleStaggingBuffer;

    
  
    m_FrameBuffers.clear();
    for(uint32_t i=0;i < m_DepthStencilAttachments.size();i++){

        delete m_DepthStencilAttachments[i];
    }
    m_DepthStencilAttachments.clear();
    for(uint32_t i=0;i < m_ColorAttachments.size();i++){

          delete m_ColorAttachments[i];
    }
    m_ColorAttachments.clear();
    for(uint32_t i=0;i < m_RenderFinishedS.size();i++)
        vkDestroySemaphore(m_Device,m_RenderFinishedS[i],nullptr);
    for(uint32_t i=0;i < m_ImageAvailS.size();i++)
        vkDestroySemaphore(m_Device,m_ImageAvailS[i],nullptr);
    for(uint32_t i=0;i < m_DrawFences.size();i++)
        vkDestroyFence(m_Device,m_DrawFences[i],nullptr);

    
    for(uint32_t i=0; i < m_DescriptorSetCamera.size();i++)
        vkDestroyDescriptorSetLayout(m_Device,m_DescriptorSetCamera[i].GetDescriptorLayout(),nullptr);

    for(uint32_t i=0;i < m_DescriptorSetTextures.size();i++)
        vkDestroyDescriptorSetLayout(m_Device,m_DescriptorSetTextures[i].GetDescriptorLayout(),nullptr);
    m_DescriptorPool.Destroy();
    
    vkDestroyRenderPass(m_Device,m_RenderPass,nullptr);

    vkDestroyPipelineLayout(m_Device,m_ParticlePipelineDesc.PipelineLayout,nullptr);
    vkDestroyPipelineLayout(m_Device,m_PipelineLayout,nullptr);
    vkDestroyPipeline(m_Device,m_Pipeline,nullptr);
    vkDestroyPipeline(m_Device,m_ParticlePipeline,nullptr);

    vkFreeCommandBuffers(m_Device,m_GraphicsPool.GetCommandPool(),m_CommandBuffers.size(),m_CommandBuffers.data());
    vkDestroyCommandPool(m_Device,m_GraphicsPool.GetCommandPool(),nullptr);
    
    delete m_SwapChain;
    delete m_Context;
    vkDestroySurfaceKHR(m_Instance,m_Surface,nullptr);
    vkDestroyDevice(m_Device,nullptr);

    auto destroyDebugMessenger = (PFN_vkDestroyDebugUtilsMessengerEXT) vkGetInstanceProcAddr(m_Instance,"vkDestroyDebugUtilsMessengerEXT");
    destroyDebugMessenger(m_Instance,m_Messenger,nullptr);
    
    vkDestroyInstance(m_Instance,nullptr);

    delete[] m_PipelineDesc.VertexStageInput;


    delete[] m_VerticesQuad;
    delete[] m_Vertices;
    delete[] m_VerticesGUI;  
    delete[] m_ParticleInstanceData;
    delete[] m_ParticleVertexData;

}
void Renderer::RunBufferCopyCommands(){

    if(m_PendingTextureEntryCount[m_CurrentFrame] == 0){
        return;
    }
    VkBufferImageCopy region{};
    region.imageExtent.depth = 1;
    region.imageSubresource.mipLevel =0;
    region.imageSubresource.layerCount =1;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    
    uint32_t TextureUploadCount{m_PendingTextureEntryCount[m_CurrentFrame]};
    
    for(uint32_t i=0 ;i< m_PendingTextureEntryCount[m_CurrentFrame];i++){
        if(!m_PendingTextureEntries[m_CurrentFrame].at(i)){
            m_UploadedImageView[i] =m_BlankWhiteTexture->GetImageView();
            m_UploadedSampler[i] =m_BlankWhiteTexture->GetSampler();
            Core::Log("dwada");
            
            continue;
        }
        Texture* texture =m_PendingTextureEntries[m_CurrentFrame].at(i); 
        if(texture->GetWidth() == 2){
            Core::Log("HERE");
        }
        if( region.bufferOffset + (texture->GetWidth()*texture->GetHeight()*Core::CalculateBytesPerPixel(texture->GetFormat()))> m_TextureTransferBuffer[m_CurrentFrame]->GetBufferDesc().SizeBytes){
            TextureUploadCount = i;
            Core::Log("edwada");
            break;
        }
        m_TextureTransferBuffer[m_CurrentFrame]->UploadToBuffer(m_Device,texture->GetPixelData(),texture->GetWidth()*texture->GetHeight()*Core::CalculateBytesPerPixel(texture->GetFormat()), 0);
        VkImage image = texture->GetImage();
        VkImageLayout layout = texture->GetImageLayout();
        region.imageExtent.width = texture->GetWidth();
        region.imageExtent.height = texture->GetHeight();
 
	    texture->TrasitionFormat(true,VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, m_CurrentCommandBuffer);
        vkCmdCopyBufferToImage(m_CurrentCommandBuffer,*m_TextureTransferBuffer[m_CurrentFrame]->GetBuffer(),image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&region);
	   texture->TrasitionFormat(false,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, layout, m_CurrentCommandBuffer);

        m_UploadedImageView[i] = texture->GetImageView();
        m_UploadedSampler[i] = texture->GetSampler();
        
       // region.bufferOffset += texture->GetWidth()*texture->GetHeight()*Core::CalculateBytesPerPixel(texture->GetFormat());
    }
    //Offset is 1 because the first one is blank texture the default one.
    VkImageView view = m_BlankWhiteTexture->GetImageView();
    VkSampler sampler = m_BlankWhiteTexture->GetSampler();
   // m_DescriptorSetTextures[m_CurrentFrame].WriteToTexture(0,1,&view,&sampler);
    m_DescriptorSetTextures[m_CurrentFrame].WriteToTexture(1,TextureUploadCount,m_UploadedImageView,m_UploadedSampler);
    m_PendingTextureEntryCount[m_CurrentFrame]=0;
}
void Renderer::SubmitBufferToTextureCopy(Texture* texture){
    TextureEntries& entry =m_TextureEntries[0].at(texture->GetTextureSlot());
    //This means the texture is already uploaded

    if(entry.id == texture->GetTextureID())
    {
        return;
    }
 
    m_PendingTextureEntries[0].at(m_PendingTextureEntryCount[0]) = texture;
    texture->SetTextureSlot(m_UsedTextureSlotCount);
    m_TextureEntries[0].at(m_UsedTextureSlotCount).descSlot = m_UsedTextureSlotCount;
    m_TextureEntries[0].at(m_UsedTextureSlotCount).id = texture->GetTextureID();

    m_PendingTextureEntryCount[0]++;
    m_UsedTextureSlotCount++;

}
void Renderer::SubmitBufferToTextureCopy(Asset<Texture> texture){    
    //TODO make list of used textures to then destroy if not used.    
    SubmitBufferToTextureCopy(texture.GetData());
}
void Renderer::FinishExecution(){
    vkDeviceWaitIdle(m_Device);
    //release assets
    m_CurrentFont.~Asset();
    m_CurrentFont= Asset<Font>();
    for(uint32_t i=0 ; i < MAX_FRAME_DRAWS;i++){
        for(uint32_t j=0;j < m_TextureStorageBuffer[i].size();j++){
            m_TextureStorageBuffer[i].at(j) = Asset<Texture>();

        }

    }
    m_CurrentlyLoadedShaders.clear();
    
}

