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

class InstanceHelloTriagnleApplication {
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
	VkInstance instance; //顺便添加了一个存储实例句柄的私有成员
	void initVulkan() {
		//from: main
		createInstance();
		//顺便添加了一个存储实例句柄的私有成员
		//jmp: createInstance()
	}
	void initWindow() {
		glfwInit();

		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

		window = glfwCreateWindow(
			WINDOW_HEIGHT,
			WINDOW_WIDTH,
			"qwqawa",
			nullptr, nullptr);
	}
	void mainLoop() {
		while (!glfwWindowShouldClose(window)) {
			glfwPollEvents();
		}
	}
	void cleanup() {
		//from: createInstance

		vkDestroyInstance(instance, nullptr); //后面依旧回调
		//参数很直白
		//然后可选的分配器回调参数，依旧nullptr
		//除了Vulkan实例，其余我们使用Vulkan API创建的对象也需要被清除
		//并且应该要在Vulkan实例清除之前被清除

		glfwDestroyWindow(window);

		glfwTerminate();
	}
	void createInstance() {
		//from: initVulkan

		//然后填写应用程序信息，虽然不是必须的
		//但是填写的信息可能会作为驱动程序优化的依据
		//让驱动程序进行一些特殊的优化
		//例如应用程序使用了某个引擎
		//驱动程序对这个引擎有一些特殊处理，这时就可能有很大的优化提升
		VkApplicationInfo appInfo = {};
		appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		appInfo.pApplicationName = "Hello Triangle";
		appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.pEngineName = "No Engine";
		appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.apiVersion = VK_API_VERSION_1_0;

		//之前提到Vulkan很多结构体需要我们显式地在sType成员变量中指定结构体类型
		//此外许多结构体还有一个pNext成员变量
		//用于指向未来可能扩展的参数信息
		//现在我们并没有使用，设置为nullptr

		//Vulkan倾向于通过结构体传输信息
		//我们需要填写一个或多个结构体来提供足够的信息来创建Vulkan实例
		//下面这个结构体是 **必须** 的
		//它告诉Vulkan驱动程序需要使用的全局拓展和校验层
		//全局拓展对于整个应用程序都有效，而不只是对一个设备
		//之后会有更清晰认识
		VkInstanceCreateInfo createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		createInfo.pApplicationInfo = &appInfo;
		//直白

		//接下来要指定需要的全局拓展
		//Vulkan是 平台无关的API ，所以需要一个窗口系统交互的拓展
		//GLFW库包含一个可以返回这个拓展的函数
		uint32_t glfwExtensionCount = 0;
		const char** glfwExtensions;

		glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
		//这个就是之前校验程序的时候用到的，返回0是错误了，如果返回一个数字说明是数量

		createInfo.enabledExtensionCount = glfwExtensionCount;
		createInfo.ppEnabledExtensionNames = glfwExtensions;

		//结构体最后两个成员变量用来指定全局校验层
		//我们将在之后的章节更深入地探讨
		//在这里设置为0，不适用它
		createInfo.enabledLayerCount = 0;

		//填完所有必要的信息，我们就可以调用vkCreateInstance来创建Vulkan实例
		//VkResult result = vkCreateInstance(&createInfo, nullptr, &instance);
		//中间参数好像是callback回调

		//如你所见，创建Vulkan对象的函数参数一般形式就是：
		//一个包含创建信息的结构体指针
		//一个自定义的分配器回调函数，我们没有，该教程总是设置为nullptr
		//一个指向新对象句柄存储位置的指针

		//如果一切顺利，我们创建的实例的句柄就被储存在了VkInstance成员变量里
		//几乎所有Vulkan API函数调用都会返回 一个VkResult来反应函数调用结果
		//它的值可以是VK_SUCESS表示成功，或是一个错误代码
		//为了检测实例是否创建成功，我么可以直接将创建函数在条件语句中使用
		//不需要储存它的返回值
		//if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
		//	throw std::runtime_error("failed to create instance!");
		//} //这里要转移到函数末尾

		//检测扩展支持
		//如果读者看过vkCreateInstance函数的官方文档
		//可能会知道它返回的之中一个错误代码
		//VK_ERROR_EXTENSION_NOT_PRESENT
		//我们可以利用这个错误代码在扩展不能满足时直接结束我们的程序
		//这对于像窗口系统这种必要的扩展来说非常适合
		//但有时，我们请求的扩展可能是非必须的，有了很好
		//没有的话，程序仍然可以运行，这时，我们该怎么做呢？

		//实际上Vulkan提供了一个vkEnumerateInstanceExtensionProperties
		//可以在Vulkan实例创建之前返回支持的扩展列表
		//通过它我们可以获取拓展的个数，以及扩展的详细信息
		//此外它还允许我们指定校验层来对扩展进行过滤
		//但我们在这里不用，设置为nullptr
		//我们首先需要知道扩展的数量，以便分配合适数组大小来储存信息
		//下面代码可以获取数量
		uint32_t extensionCount = 0;
		vkEnumerateInstanceExtensionProperties(
			nullptr,//这是校验层
			&extensionCount,
			nullptr);
		//知道拓展数量后，我们就可以分配数组来存储拓展信息
		std::vector<VkExtensionProperties> extensions(extensionCount);
		//然后获取所有拓展信息
		vkEnumerateInstanceExtensionProperties(
			nullptr,
			&extensionCount,
			extensions.data());
		//每个VkExtensionProperties结构体包含了拓展的名字和版本信息
		//我们可以用下面代码将这些信息打印在控制带窗口中
		//\t是制表符
		std::cout << "available extensions:" << extensionCount << std::endl;

		for (const auto& extension : extensions) {
			std::cout << "\t" << extension.extensionName << std::endl;
		}
		//读者可以将上面的代码加入createInstance函数，获取扩展支持信息
		//此外，我们可以编写一个函数
		//来检测调用glfwGetRequiredInstanceExtensions返回的扩展
		//是否全部包含在了扩展支持列表中

		if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
			throw std::runtime_error("failed to create instance!");
		}

		//清理
		//VkInstance应该在应用程序结束前进行清理操作
		//我们可以在cleanup中调用vkDestroyInstance来完成清理工作
		//jmp: cleanup()
	}
};

int instance_main() {
	//start: 实例
	//我们首先创建一个实例来初始化Vulkan库
	//这个实例指定了一些驱动程序需要使用的应用程序信息
	//添加一个createInstance在initVulkan函数中
	//jmp: initVulkan()


	InstanceHelloTriagnleApplication app;

	try {
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}