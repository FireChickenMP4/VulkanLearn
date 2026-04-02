//#include <vulkan/vulkan.h>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <iostream>
#include <stdexcept>
#include <functional>
#include <cstdlib>
// Vulkan头文件包含了Vulkan API的定义和函数声明
// iostream和stdexcept用来报错
// functional用于资源管理
// cstdlib用于使用EXIT_SUCCESS和EXIT_FAILURE宏

class BaseHelloTriagnleApplication { //为了项目不冲突就会修改main函数名字
public:
	void run() {
		initVulkan();
		initWindow();
		mainLoop();
		cleanup();
	}
private:
	const int WINDOW_WIDTH = 800;
	const int WINDOW_HEIGHT = 600;
	GLFWwindow* window;
	void initVulkan() {

	}
	void initWindow() {
		//from: main
		//initWindow首先调用glfwInit来初始化GLFM库
		glfwInit();
		//GLFW最初是为OPenGL设计的，所以需要显式设置GLFW阻止它自动创建OpenGL上下文
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		//窗口大小变化地处理需要注意很多地方，我们会在以后介绍它，暂时我们先禁止窗口大小改变：
		glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
		//接着我们添加一个GLFWwindow* window变量存储创建的窗口句柄
		window = glfwCreateWindow(
			WINDOW_HEIGHT,
			WINDOW_WIDTH,
			"qwqawa",
			nullptr, nullptr);
		//为了确保我们的程序在没有发生错误和窗口没有被关闭的情况下可以一直运行
		//我们要在mainLoop函数中添加事件循环
		//jmp: mainLoop()
	}
	void mainLoop() {
		//from: initWindow
		while (!glfwWindowShouldClose(window)) {
			glfwPollEvents();
		}
		//每次循环检测窗口关闭按钮有没有被按下
		//如果没有，就执行事件处理，否则结束循环
		//之后会在这一循环中调用渲染函数来渲染一帧画面
		//一旦窗口被关闭，我们就可以开始结束GLFW，并清除创建的资源
		//jmp: cleanup
	}
	void cleanup() {
		glfwDestroyWindow(window);

		glfwTerminate();
		//至此我们就完成了一个可以使用Vulkan API窗口程序框架
		//end
	}
};

int base_main() { //为了项目不冲突就会修改main函数名字
	//start: 基础代码
	//我们将程序本身包装成一个类
	//将Vulkan对象储存为类私有成员
	//用initVulkan初始化Vulkan对象
	//初始化后进入主循环mainLoop进行渲染操作
	//mainLoop包括一个循环
	//直到窗口被关闭，才会跳出循环
	//mainLoop函数返回后，我们用cleanup完成资源清理
	//程序执行中可能会抛出一个错误描述信息的std::runtime_error异常
	//我们在main捕获这个异常，并打印至控制台
	//为了处理多种异常，我们用更通用的std::exception来接收异常
	//比较常见的异常就是请求的扩展不被支持

	//和使用malloc函数分配的内存块相同
	//使用Vulkan API创建的Vulkan对象也需要在不需要它们时显式地被清除
	//现代C++可以通过<memory>头文件自动地进行资源管理，但在这里
	//为了让大家更加清晰地理解Vulkan对象地创建和清除，以及它们的生命周期
	//我们没有使用它，而是手动自己完成资源管理
	//除此之外，Vulkan的一个核心思想就是通过显式地定义每一个操作来避免出现不一致的现象
	//学完本教程后，读者可以通过重载std::shared_ptr来实现自动资源管理
	//将RAII应用到自己的程序中
	//但对于学习而言，最好是能清晰地理解每一个细节部分

	//Vulkan对象可以直接通过vkCreateXXX的函数
	//或者通过其他对象调用类似vkAllocateXXX的函数创建
	//当构建的对象不再使用时，使用对应的vkDestroyXXX或者vkFreeXXX函数进行清理
	//这些函数的参数对于不同类型的对象通常是不同的，但都具有一个pAllocator参数
	//我们可以通过这个参数来指定回调函数编写自己的内存分配器
	//但在本教程，我们没有使用它，将它设置为nullptr

	//Vulkan可以在完全没有窗口的情况下工作，通常离屏渲染时也会这样做
	//但一般而言，还是需要一个窗口来显示渲染结果给用户，接下来是窗口相关操作
	//首先替换vulkan/vulkan.h为
	//#define GLFW_INCLUDE_VULKAN
	//#include <GLFW/glfw3.h>
	//GLFW库定义包含进来，而其会自动包含Vulkan库的头文件
	//接着加一个initWindow()来初始化GLFW，并在run中调用
	//jmp: initWindow()

	BaseHelloTriagnleApplication app; //为了项目不冲突就会修改main函数名字

	try {
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}