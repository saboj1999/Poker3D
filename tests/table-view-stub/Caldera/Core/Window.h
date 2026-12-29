#pragma once
#include <string>
namespace Caldera::Core {
class Window {
public:
 std::string title;
 void setTitleFPSEnabled(bool){}
 void setTitle(const char* value){title=value;}
};
}
