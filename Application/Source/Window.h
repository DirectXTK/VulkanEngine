#pragma once
#include "RendCore.h"
namespace Core{
    enum class Cursor{ARROW,BEAM,HAND,CUSTOM}; 

}
class Window{
public:
 Window(uint32_t Width,uint32_t Height,std::string name);
 GLFWwindow* GetHandle(){return m_Window;}
 ~Window();
private:
    GLFWwindow* m_Window{};
    VkSurfaceKHR m_Surface{};
};