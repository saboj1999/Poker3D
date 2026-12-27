#pragma once
struct GLFWwindow {int w=1920,h=1080;};
inline void glfwGetFramebufferSize(GLFWwindow* p,int* w,int* h){*w=p->w;*h=p->h;}
inline void glfwGetWindowSize(GLFWwindow* p,int* w,int* h){*w=p->w;*h=p->h;}
