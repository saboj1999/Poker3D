#pragma once
struct GLFWwindow {int w=1920,h=1080;};
inline void glfwGetFramebufferSize(GLFWwindow* p,int* w,int* h){*w=p->w;*h=p->h;}
inline void glfwGetWindowSize(GLFWwindow* p,int* w,int* h){*w=p->w;*h=p->h;}
#ifndef GLFW_KEY_C
#define GLFW_KEY_C 67
#define GLFW_KEY_F 70
#define GLFW_KEY_R 82
#define GLFW_KEY_A 65
#define GLFW_KEY_N 78
#define GLFW_KEY_UP 265
#define GLFW_KEY_DOWN 264
#endif
