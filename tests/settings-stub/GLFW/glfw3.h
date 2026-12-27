#pragma once
#include <array>
#include <string>
#define GLFW_KEY_LAST 512
#define GLFW_KEY_0 48
#define GLFW_KEY_KP_0 320
#define GLFW_KEY_UP 265
#define GLFW_KEY_DOWN 264
#define GLFW_KEY_LEFT 263
#define GLFW_KEY_RIGHT 262
#define GLFW_KEY_TAB 258
#define GLFW_KEY_ESCAPE 256
#define GLFW_KEY_ENTER 257
#define GLFW_KEY_KP_ENTER 335
#define GLFW_KEY_BACKSPACE 259
#define GLFW_KEY_DELETE 261
#define GLFW_KEY_V 86
#define GLFW_KEY_LEFT_SHIFT 340
#define GLFW_KEY_RIGHT_SHIFT 344
#define GLFW_KEY_LEFT_CONTROL 341
#define GLFW_KEY_RIGHT_CONTROL 345
#define GLFW_CURSOR 0x33001
#define GLFW_CURSOR_NORMAL 0x34001
#define GLFW_FOCUSED 0x20001
#define GLFW_TRUE 1
#define GLFW_PRESS 1
#define GLFW_MOUSE_BUTTON_LEFT 0
struct GLFWwindow {int w=1920,h=1080,lw=1920,lh=1080;int focused=1,cursor=GLFW_CURSOR_NORMAL;std::array<int,GLFW_KEY_LAST+1> key{};int mouse=0;double x=0,y=0;std::string clip;};
inline void glfwGetFramebufferSize(GLFWwindow* p,int* w,int* h){*w=p->w;*h=p->h;}
inline void glfwGetWindowSize(GLFWwindow* p,int* w,int* h){*w=p->lw;*h=p->lh;}
inline int glfwGetKey(GLFWwindow* p,int k){return p->key[k];}
inline int glfwGetInputMode(GLFWwindow* p,int){return p->cursor;}
inline void glfwSetInputMode(GLFWwindow* p,int,int m){p->cursor=m;}
inline int glfwGetWindowAttrib(GLFWwindow* p,int){return p->focused;}
inline int glfwGetMouseButton(GLFWwindow* p,int){return p->mouse;}
inline void glfwGetCursorPos(GLFWwindow* p,double* x,double* y){*x=p->x;*y=p->y;}
inline const char* glfwGetClipboardString(GLFWwindow* p){return p->clip.c_str();}
