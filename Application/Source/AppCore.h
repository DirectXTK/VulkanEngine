#pragma once
//Defines

#ifdef __linux__

#elif __win32__
#include "dxgi1_4.h"
#pragma comment(lib,"dxgi.lib")
#endif

#ifdef _MSC_VER
    #include <intrin.h>
#else
    #include <cpuid.h>
#endif

//Includes
#include <string>
#include <fstream>
#include <iostream>
#include <ostream>
#include <cstdlib>
#include <stdlib.h>
#include <wchar.h>
#include "LogSystem.h"
#include <algorithm>
#include <filesystem>
#include <vector>
#include <chrono>
#include <random>
#include <map>
#include <unordered_map>
#include <thread>
#include <queue>
#include <limits>
#include <chrono>
#include <cmath>
#include <set>
#include <stack>
#include <cfloat>
#include <cstring>
#include <atomic>
#include <mutex>
#include <type_traits>
#include <string_view>
#include <utility>
#include <array>

#include "RandomGenerator.h"
#include "AppTime.h"

//Debug stuff
#include <x86intrin.h>

#include "LinuxSpecificCode.h"

//the current depth of function call stack the first one should be 0
#define CORE_PROFILE_FILE(x) Core::ScopedTimerToFile PreProcessorScopedTimerCoreProfileFILE(__func__,x);
#ifdef DEBUG
    #define WORKINGDIR ../../../../../
#endif
#ifdef RELEASE
    #define WORKINGDIR ../../../../../
#endif
#ifdef DISTRIB
    #define WORKINGDIR
#endif

#ifdef max
#undef max
#endif

template<typename T, size_t N>
constexpr size_t ARRAYSIZE(T (&)[N]) noexcept {
    return N;
}
//
//FORMAT means any format
enum class Format{NULLFORMAT,INT16,INT32,INT64,UINT16,UINT32,UINT64,FLOAT,DOUBLE,CHAR,STRING,FORMAT};
#define SEC(x) 1000*x

#ifdef WINDOWS
#define DLLEXPORT __declspec(dllexport)
#else
#define DLLEXPORT
#endif

struct GUUID {
    uint64_t ID{};

     constexpr GUUID(uint64_t v)
        : ID(v) {}

    GUUID() {
        ID = Core::RandomUInt64(1, std::numeric_limits<uint64_t>().max());
    }
    GUUID(int a) {
        ID = a;
    }
   
    GUUID(int64_t a) {
        ID = a;
    }
    GUUID(const std::string& str) {
        ID = (uint64_t)std::hash<std::string>{}(str);
    }
 
    bool operator!=(const GUUID& other) {
        if (other.ID != ID)
            return true;
        return false;
    }
    bool operator==(const GUUID& other) {
        if (other.ID == ID)
            return true;
        return false;
    }
    bool operator==(const uint64_t& other) {
        if (other== ID)
            return true;
        return false;
    }
    bool operator==(const int& other) {
        if ((uint32_t)other == ID)
            return true;
        return false;
    }
    GUUID& operator=(uint32_t b) {
        ID = b;
        return *this;
    }
    GUUID& operator=(uint64_t b) {
        ID = b;
        return *this;
    } 
    GUUID& operator=(int b) {
        ID = (uint32_t)b;
        return *this;
    }


};
namespace Core {
    class ScopedTimer{
        public:
        ScopedTimer();
        ~ScopedTimer();

        private:
        uint64_t m_Start{};
    };
    class ScopedTimerToFile{
        public:
        ScopedTimerToFile(const std::string& str = "",uint16_t functionDepth=0);
        ~ScopedTimerToFile();

        private:
            std::chrono::_V2::system_clock::time_point m_Start{};
            std::string m_FunctionName{};
            uint16_t m_FunctionDepth{};
    };
    class Timer{
        public:
            void Start();
            uint64_t End();
        private:
        uint64_t m_Start{};
    };
    constexpr std::string_view GetCurrentPlatformExtension(std::string_view extension){
        #ifdef LINUX
            return extension;
        #else
        constexpr std::array<std::pair<std::string_view,std::string_view>,1> map{{
            {"so","lib"},

        }};
        for(uint32_t i=0 ;i < map.size();i++){
            if(map[i].first == extension)
                return map[i].second;
        }

        #endif
        return extension; 
    }
    //returns path with corrected extensions according to which plaftorm is defined
    template <std::size_t N>
     constexpr auto GetCurrentPlaformPathChange( const char (&path)[N]){
            std::array<char, N + 30> result{};
            uint32_t dotLocation{};

            for (std::size_t i = 0; i < N - 1; ++i) {
                if (path[i] == '.')
                    dotLocation = i;
            }
        
            std::string_view suffix = GetCurrentPlatformExtension(std::string_view(path+dotLocation+1,N-dotLocation-2));
            for(uint32_t i=0 ;i < N-(N-dotLocation-2)-1;i++){
                result[i] = path[i];
            }
            for(uint32_t i=0 ;i < suffix.size();i++){
                    result[N-(N-dotLocation-2)+i-1] = suffix[i];
            }
        
            return result;
    }


    #ifdef DEBUG
    const std::string& GetStringPathFromGUUID(GUUID id);
     GUUID GetStringHash(std::string_view Path);
    #else
        constexpr GUUID GetStringHash(std::string_view Path) {
        uint64_t hash = 14695981039346656037ull;

        for (char c : Path)
        {
          hash ^= static_cast<unsigned char>(c);
         hash *= 1099511628211ull;
        }

      
        return  GUUID(hash);
        }
    #endif

    const std::string GenerateFontFullName(uint32_t charSize,const std::string& name);

    std::string GetFileExtension(const std::string& File);

    enum class Operations{NONE,ADD,SUBTRACT,MULTI,DIVIDE};
}
inline bool operator==(const GUUID& l, const GUUID& r) {
    if (l.ID == r.ID)
        return true;
    return false;

}
inline bool operator==(const GUUID& l, int r) {
    if (l.ID == r)
        return true;
    return false;

}
namespace std {
    template<>
    struct hash<GUUID>
    {
        size_t operator()(const GUUID& key)const {
            return hash<uint64_t>()(key.ID);
        }
    };
}
struct Double2 {
    Double2() = default;
    union {
        struct {
            double x, y;
        };
        struct {
            double r, g;
        };
    };
};
struct Float2 {
    Float2()=default;
    Float2(float inx,float iny):x(inx),y(iny){ }
    Float2& operator+=(const Float2& rh) {
        x += rh.x;
        y += rh.y;
        return *this;
    }
    Float2& operator*=(const Float2& rh) {
        x *= rh.x;
        y *= rh.y;
        return *this;
    }
    bool operator!=(const Float2& rh) {
        if (this->x != rh.x || this->y != rh.y)
            return true;
        return false;
    }
    bool operator==(const Float2& rh) {
        if (this->x == rh.x && this->y == rh.y)
            return true;
        return false;
    }
    union{
        struct{
        float r,g;

        };
    struct{
        float x, y;

        };
    };
};
inline std::ostream& operator<<(std::ostream& os, const Float2& obj){
    os <<"{"<<obj.x<<","<<obj.y<<"}";
    return os;
}

inline bool operator==(const Float2& l, const Float2& r) {
    if (l.x == r.x&& l.y == r.y)
        return true;
    return false;

}
namespace std{
    template<>
    struct hash<Float2>
    {
        size_t operator()(const Float2& key)const {
            return hash<uint64_t>()(*(uint64_t*)&key);
        }
    };
}
struct Float3{
    union{
        struct{
        float r,g,b;

        };
    struct{ 
        float x,y,z;

        };
    };
};
struct Float4 {
  union{
        struct{
        float r,g,b,a;

        };
    struct{
        float x,y,z,w;

        };
    };

    Float4& operator-(const Float4& other){
        r -=other.r;
        g -=other.g;
        b -=other.b;
        a -=other.a;
        return *this;
    }
     bool operator!=(const Float4& rh) {
        if (this->x != rh.x || this->y != rh.y || this->z != rh.z || this->w != rh.w)
            return true;
        return false;
    }
    bool operator==(const Float4& rh) {
        if (this->x == rh.x && this->y == rh.y&& this->z == rh.z && this->w == rh.w)
            return true;
        return false;
    }
};
inline std::ostream& operator<<(std::ostream& os, const Float3& obj){
    os <<"{"<<obj.x<<","<<obj.y<<","<<obj.z<<"}";
    return os;
}
inline std::ostream& operator<<(std::ostream& os, const Float4& obj){
    os <<"{"<<obj.x<<","<<obj.y<<","<<obj.z<<","<<obj.x<<"}";
    return os;
}
namespace Core {
    //works if this is ractangle
    bool IsWithinRectRegion(const Float2& PointPos, const Float2& ObjPos, const Float2& ObjSize);
    //Index 0 - left bot 
    //1- left top
    //2- right top
    //3- right bot
    
    bool IsWithinRegionOrg(const Float2& PointPos, Float2 Region[4]);
    uint64_t Align(uint64_t Number,uint64_t Aligment);

    float CalculateDistanceFast(const Float2& pos1,const Float2& pos2);
    float CalculateDistance(const Float2& pos1,const Float2& pos2);

    std::string GetFileName(const std::string& path);
    bool IsStringNumber(const std::string& string);



//cross plaftoform stuff
#include <string>
#if defined(_WIN32)
#include <windows.h>
#elif defined(__linux__)
#include <unistd.h>
#include <limits.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif



struct CPUFeatures{
    bool SSE = false;
    bool SSE2 = false;
    bool SSE3 = false;
    bool SSSE3 = false;
    bool SSE41 = false;
    bool SSE42 = false;

    bool AVX = false;
    bool AVX2 = false;

    bool AVX512F = false;
    bool AVX512DQ = false;
    bool AVX512CD = false;
    bool AVX512BW = false;
    bool AVX512VL = false;
};
std::string GetCPUName();
uint32_t GetCPUCoreCount();
uint32_t GetCPUThreadCount();
std::string GetGPUName();
CPUFeatures GetCPUSupportedInscrutionSets();
//returns in bytes
uint64_t GetTotalAmountOfRam();
std::string GetBuildConfiguration();




 std::string GetCurrentExecutablePath();

}
