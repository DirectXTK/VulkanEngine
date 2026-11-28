#pragma once
#include "AppCore.h"
namespace Core{
//draws or converts the profilling.txt to more readable text
class ProfillerGUI{
    public:
        ProfillerGUI(const std::string& profillingtxtLoc);

        void ConvertToMoreReadale(const std::string& outputLoc);
        //draws simple window to display all profilling information.
        void DrawSeperateWindow();


    private:
        std::string m_ProfillingTxtLoc{};

};
}