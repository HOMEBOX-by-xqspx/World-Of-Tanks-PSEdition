#pragma once
#include <string>
#ifndef WOT_BLOCK316
#define WOT_BLOCK316 0
#endif
#include "MapSpace356.hpp"
inline const char* assetCategory316(const std::string& name){
 auto p=name.rfind('.');auto ext=p==std::string::npos?std::string{}:name.substr(p);
 if(ext==".hbtx"||ext==".hbar")return "Texture";
 if(ext==".hba")return "Sound";
 if(ext==".hbm"||ext==".hbe"||ext==".htr")return "Model";
 if(ext==".hbw")return "Map";
 if(ext==".vpo"||ext==".fpo")return "Shader";
 return "Data";
}
inline std::string assetFile316(const std::string& path){
#if WOT_BLOCK316
 auto p=path.rfind("/Runtime/");if(p==std::string::npos)return path;auto name=path.substr(p+9);
 if(name.find('/')!=std::string::npos||name.find("..")!=std::string::npos)return path;
 return path.substr(0,p)+"/"+assetCategory316(name)+"/"+(MapSpace356::active&&MapSpace356::local(name)?std::string(MapSpace356::current().id)+"/":"")+name;
#else
 return path;
#endif
}
