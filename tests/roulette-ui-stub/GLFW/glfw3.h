#pragma once
struct GLFWwindow {int w=1920,h=1080;};
inline void glfwGetFramebufferSize(GLFWwindow* win,int* w,int* h){*w=win->w;*h=win->h;}
inline void glfwGetWindowSize(GLFWwindow* win,int* w,int* h){*w=win->w;*h=win->h;}
