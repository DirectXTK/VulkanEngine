#include "Buffer.h"

        Buffer::Buffer(BufferDesc desc){

            m_Device = desc.Device;
            m_Desc = desc;

            VkBufferCreateInfo createinfo{};
            createinfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
            createinfo.size = desc.SizeBytes;
            createinfo.sharingMode = desc.Sharingmode;
            createinfo.usage = desc.Usage;
            VkResult result = vkCreateBuffer(desc.Device,&createinfo,nullptr,&m_Buffer);
            if(result != VK_SUCCESS)
                Core::Log(ErrorType::Error,"Failed to create buffer.");
            m_BufferSize= desc.SizeBytes;
            VkMemoryRequirements memReq{};
            vkGetBufferMemoryRequirements(desc.Device,m_Buffer,&memReq);

            VkMemoryAllocateInfo allocinfo{};
            allocinfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            allocinfo.allocationSize =memReq.size;
            allocinfo.memoryTypeIndex =Core::FindMemoryTypeIndex(desc.Physdevice,memReq.memoryTypeBits, desc.Memoryflags);

            result = vkAllocateMemory(desc.Device,&allocinfo,nullptr,&m_Memory);
            if(result != VK_SUCCESS)
                Core::Log(ErrorType::Error,"Failed to allocate memory for vertex buffer. Error ",result," memReq size ",memReq.size);

            vkBindBufferMemory(desc.Device,m_Buffer,m_Memory,0);
        }
        void Buffer::UploadToBuffer(VkDevice device, void* data, uint64_t Size,uint64_t Offset)
        {
            #ifdef DEBUG
            if(!data)
                Core::Log(ErrorType::Error,"Buffer::UploadToBuffer data was nullptr");
            #endif
            
                void* map{};
               if(Size ==0)
                     Size = m_BufferSize;
            VULKANDEBUG(vkMapMemory(device, m_Memory, Offset, Size, 0, &map),"Failed to map memory(Buffer::UploadToBuffer)");
            memcpy(map, data, Size);
            vkUnmapMemory(device,m_Memory);
        }
    void Buffer::LoadFromBufferToVar(void* out_data,uint64_t size,uint64_t Offset){
         void* map{};
         if(size ==0)
            size = m_BufferSize;
        VULKANDEBUG(vkMapMemory(m_Device, m_Memory, 0, size, 0, &map),"Failed to map memory(Buffer::LoadFromBufferToVar)");
        memcpy(out_data, map, size);
        vkUnmapMemory(m_Device,m_Memory);

    }
        
        Float2 Buffer::ReadPixel(uint32_t x, uint32_t y,uint32_t Width,uint32_t Height){
             void* map{};
             Float2* imagedata{};
             Float2 Ret{};
      
             imagedata = new Float2[Width*Height];

             VkDeviceSize offset{0};
           
             VULKANDEBUG(vkMapMemory(m_Device,m_Memory,offset,m_BufferSize,0,&map),"Failed to map memory(Buffer::ReadPixel)");
             memcpy(imagedata,map,Width*Height*8);
             vkUnmapMemory(m_Device,m_Memory);

             if (x > Width || y > Height)
                 return { 0.0f,0.0f };
             Ret = imagedata[x + (y * Width)];
    

             delete[] imagedata;
             return Ret;
    }
    Buffer::~Buffer(){

        vkDestroyBuffer(m_Device,m_Buffer,nullptr);
        vkFreeMemory(m_Device,m_Memory,nullptr);
    }
