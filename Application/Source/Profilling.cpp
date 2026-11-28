#include "Profilling.h"
namespace Core{
ProfillerGUI::ProfillerGUI(const std::string& profillingtxtLoc): m_ProfillingTxtLoc(profillingtxtLoc){

}
void ProfillerGUI::ConvertToMoreReadale(const std::string& outputLoc){
    std::string inputData{};
    uint64_t size{};

    if(!std::filesystem::exists(m_ProfillingTxtLoc))
        return;
    std::ifstream input(m_ProfillingTxtLoc);
    std::ofstream output(outputLoc);
    input.seekg(0,input.end);
    size = input.tellg();
    inputData.resize(size);
    input.seekg(0,input.beg);
    input.read(inputData.data(),size);
    uint64_t endLineIndex{};
    uint64_t startLineIndex{};
    for(uint64_t i=0 ; i <size;i++){

        endLineIndex = inputData.find('\n',endLineIndex);
        if(endLineIndex == inputData.npos)
            break;
        endLineIndex++;
        std::string line{inputData.substr(startLineIndex,endLineIndex-startLineIndex)};
        startLineIndex = endLineIndex;
        uint64_t subLineOffset{line.size()};
        uint32_t depth{};
        for(int32_t j=line.size();j >= 0;j--){
            uint64_t arrowPos{line.find_last_of("<-",subLineOffset)};
            for(uint32_t i=0 ;i < depth;i++)
                output<< "  ";
            if(arrowPos == line.npos){
                //work here because if single function is used then it add another new line.
                output <<line.substr(0,subLineOffset)<<"\n";
                
                break;
            }
            arrowPos++;
            std::string subLine{line.substr(arrowPos,line.find_last_of(" ",subLineOffset)-arrowPos)};
            subLineOffset=arrowPos-3;
            output << subLine<<"\n";
            depth++;
        }

    }

}
    //draws simple window to display all profilling information.
void ProfillerGUI::DrawSeperateWindow(){    

}
}