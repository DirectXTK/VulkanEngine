#include "RendCore.h"
#include "Application.h"
namespace Core{
        uint32_t FindMemoryTypeIndex(VkPhysicalDevice physicaldevice,uint32_t Allowedtypes,VkMemoryPropertyFlags flags){
            VkPhysicalDeviceMemoryProperties memprops{};
            vkGetPhysicalDeviceMemoryProperties(physicaldevice,&memprops);
           // Core::Log(ErrorType::Error,"Allowed types ",Allowedtypes);
             //Core::Log(ErrorType::Error,"Req",flags);
           // Core::Log(ErrorType::Error, "Allowed types", (Allowedtypes & (1 << 0)));
            for(uint32_t i =0;i < memprops.memoryTypeCount;i++){

                uint32_t MemoryTypeBits = (1 << i);
                bool IsReq = Allowedtypes & MemoryTypeBits;

                VkMemoryPropertyFlags properties = memprops.memoryTypes[i].propertyFlags;
                bool HasReq = (properties & flags) == flags;
                if (IsReq && HasReq)
                    return i;
            }
            Core::Log(ErrorType::Error,"Couldn't find memory type index.");
            return 0;
        }
        bool ReadPixel(Float2* pixelData,int32_t width,int32_t height,int32_t posx,int32_t posy,Float2* outReadPixel){

            if(posx < 0  || posy < 0)
                return false;
            if(posx > width || posy > height)
                return false;
            *outReadPixel = pixelData[(posy*width)+posx];



            return true;
        }
        uint32_t GetTextureSlotCount(VkPhysicalDevice pDevice){
            VkPhysicalDeviceProperties props{};
            vkGetPhysicalDeviceProperties(pDevice,&props);
            return props.limits.maxPerStageDescriptorSampledImages;
        }
        Float2 ToScreenPixels(const Float2& pos){
           return{((pos.x * 0.5f )+ 0.5f) * Application::GetRenderer()->GetViewPortExtent().width,
            (0.5f - (pos.y * 0.5f)) * Application::GetRenderer()->GetViewPortExtent().height};
        }
        Float2 ToNDC(const Float2& pos){
            return {
                (pos.x/Application::GetRenderer()->GetViewPortExtent().width)*2.0f -1.0f,
                -(pos.y/Application::GetRenderer()->GetViewPortExtent().height)*2.0f +1.0f
            };
        }
        bool IsFrustomCullable(const Float2& cameraPos,const Float2& cameraSize,float aspectRatio,const Float2& pos,const Float2& size){

            float cameraLeft = cameraPos.x - (1/cameraSize.x);
            float cameraRight = cameraPos.x +(1/cameraSize.x);
            float cameraBottom = cameraPos.y - (1/cameraSize.y*aspectRatio);
            float cameraTop = cameraPos.y + (1/cameraSize.y*aspectRatio);



             return (pos.x + (size.x*1.0f)  < cameraLeft   ||
             pos.x  -size.x               > cameraRight  ||
             pos.y + (size.y*1.0f) < cameraBottom ||
             pos.y  -size.y               > cameraTop);
        }
        VkFormat ChooseBestFormat(VkPhysicalDevice pdevice,const std::vector<VkFormat>& formats,VkImageTiling tilling,VkFormatFeatureFlags flags){

                for(int i =0;i < formats.size();i++){

                    VkFormatProperties properties{};
                    vkGetPhysicalDeviceFormatProperties(pdevice,formats[i],&properties);
                    if(tilling ==VK_IMAGE_TILING_OPTIMAL &&(properties.optimalTilingFeatures&flags)==flags){
                        return formats[i];

                    } else if(tilling ==VK_IMAGE_TILING_LINEAR &&(properties.linearTilingFeatures&flags)==flags){
                        return formats[i];
                        
                    }



                }
            Core::Log(ErrorType::Error,"Failed to find supported format.");
            return VK_FORMAT_UNDEFINED;
        }
        bool IsShaderExtension(const std::string& extension){
            if(extension == "fragS")
                return true;
            else if(extension == "vertS")
                return true;
            else if(extension == "geomS")
                return true;
            return false;
        }
        uint32_t CalculateBytesPerPixel(VkFormat format){
		switch(format){
			case VK_FORMAT_R8G8B8A8_UNORM:
				return 4;
			case VK_FORMAT_R8G8B8A8_UINT:
				return 4;
			case VK_FORMAT_R8G8B8_UINT:
				return 3;
			case VK_FORMAT_R8G8_UNORM:
				return 2;
			case VK_FORMAT_R8G8_UINT:
				return 2;
			case VK_FORMAT_R8_UNORM:
				return 1;
			case VK_FORMAT_R8_UINT:
				return 1;
			case VK_FORMAT_R32G32_UINT:
				return 8;
			case VK_FORMAT_D24_UNORM_S8_UINT: 
				return 4;
			case VK_FORMAT_D32_SFLOAT_S8_UINT:
				return 8;
			case VK_FORMAT_B8G8R8A8_UNORM:
				return 4;
			default :{
				Core::Log(ErrorType::Error,"CalculateBytesPerPixel invalid type.Type = ",(uint32_t)format);
			}
		}
		return 0;
}

}