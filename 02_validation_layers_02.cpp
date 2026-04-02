#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <iostream>
#include <stdexcept>
#include <functional>
#include <cstdlib>

class validation2HelloTriagnleApplication {
public:
	void run() {
		initWindow();
		initVulkan();
		mainLoop();
		cleanup();
	}
private:
	const int WINDOW_WIDTH = 800;
	const int WINDOW_HEIGHT = 600;
	GLFWwindow* window;
	VkInstance instance;
	VkDebugUtilsMessengerEXT callback;

	const std::vector<const char*> validationLayers = {
		"VK_LAYER_KHRONOS_validation"
	};

#ifdef NDEBUG
	const bool enableValidationLayers = false;
#else
	const bool enableValidationLayers = true;
#endif

	void initVulkan() {
		createInstance();
		setupDebugCallback();
	}
	void initWindow() {

		glfwInit();

		if (!glfwVulkanSupported()) {
			std::cerr << "GLFW does not support Vulkan surface creation" << std::endl;
		}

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

		//这里要在vk实例销毁前销毁，正如我们01_instance_creation.cpp中所说的
		if (enableValidationLayers) {
			DestoryDebugUtilsMessengerEXT(instance, callback, nullptr);
		}

		vkDestroyInstance(instance, nullptr);

		glfwDestroyWindow(window);

		glfwTerminate();
	}



	bool checkValidationLayerSupport() {
		uint32_t layerCount;
		vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

		std::vector<VkLayerProperties> availableLayers(layerCount);
		vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

		for (const char* layerName : validationLayers) {
			bool layerFound = false;

			for (const auto& layerProperties : availableLayers) {
				if (strcmp(layerName, layerProperties.layerName) == 0) {
					layerFound = true;
					break;
				}
			}

			if (!layerFound) {
				return false;
			}
		}
		return true;
	}
	//add:
	static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
		VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
		VkDebugUtilsMessageTypeFlagsEXT messageType,
		const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
		void* pUserData) {
		//messageSeverity指定了消息的级别
		//可以是以下值：
		//VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT：诊断信息
		//VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT：资源创建之类的信息
		//VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT：警告信息
		//VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT：不合法和可能造成崩溃的操作信息
		//这些值经过一定设计，可以使用比较运算符来过滤处理一定级别以上的调试信息

		if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
			// Message is important enough to show
		}

		//messageType参数可以是下面这些值：
		//VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT：发生了一些与规范和性能无关的事件
		//VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT：出现了违反规范的情况或发生了一个可能的错误
		//VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT：进行了可能影响Vulkan性能的行为

		//pCallbackData参数是一个指向VkDebugUtilsMessengerCallbackDataEXT结构体的指针
		//这一结构体包含了下面非常重要的成员：
		//pMessage：一个以null结尾的包含调试信息的字符串
		//pObjects：存储有和消息相关的Vulkan对象句柄的数组
		//objectCount：数组中的对象个数

		//最后一个参数pUserData是一个指向了我们设置回调函数时，传递数据的指针

		//回调函数函数返回了一个布尔值，用来表示引发校验层处理的Vulkan API调用是否被终端
		//如果返回值为true，对应Vulkan API调用就会返回VK_ERROR_VALIDATION_FAILED_EXT错误代码
		//通常只在测试校验层本身会返回true，其余情况下，回调函数应该返回VK_FALSE

		//定义完回调函数，接下来要做的就是设置Vulkan使用这一回调函数信息
		//我们需要一个VkDebugUtilsMessengerExt对象来存储回调函数的信息
		//然后将他提交给Vulkan完成回调函数的设置

		//add: private VkDebugUtilsMessengerEXT callback;

		//现在我们在initVulkan函数中
		//在createInstance函数调用之后添加一个setupDebugCallback函数调用
		//add: void setupDebugCallback();
		//add: initVulkan() {...setupDebugCallback();}
		//jmp: void setupDebugCallback();

		std::cerr << "validation layer:" << pCallbackData->pMessage << std::endl;

		return VK_FALSE;
	}

	void setupDebugCallback() {
		//接着我们需要填写VkDebugUtilsMessengerCreateInfoEXT结构体所需的信息
		if (!enableValidationLayers) return;
		VkDebugUtilsMessengerCreateInfoEXT createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
		//messageSeverity域可以用来指定回调函数处理的消息级别
		//我们设置回调函数处理除了
		//VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT外的所有级别的消息
		//这使得我们的回调函数可以接收到可能的问题信息，同时忽略掉冗长的一般调试信息
		createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
		//messageType域用来指定回调函数处理的消息类型
		//在这里，我们设置处理所有类型的消息
		//读者可以根据自己的需要开启和禁用处理的消息类型
		createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
		//pfnUserCallback域是一个指向回调函数的指针
		//pUserData是一个指向用户自定义数据的指针
		//它是可选的，这个指针所指的地址会被作为回调函数的参数
		//用来向回调函数传递用户数据
		createInfo.pfnUserCallback = debugCallback;
		//ds:pUserData 是给回调函数用的输入参数
		//它让你在回调函数执行时，能够拿到当初注册回调时设定的那份数据
		//从而实现“携带上下文”的功能，避免使用全局变量
		//但是说我还是不知道有啥用，先这样吧
		createInfo.pUserData = nullptr; // Optional

		//有许多方式配置校验层消息和回调，更多信息可以参考扩展的规范文档

		//填写完结构体信息后
		//我们将它作为一个参数调用vkCreateDebugUtilsMessengerEXT函数
		//来创建VkDebugUtilsMessengerEXT对象
		//由于vkCreateDebugUtilsMessengerEXT函数是一个扩展函数
		//不会被Vulkan库自动加载，所以需要我们自己使用vkGetInstanceProcAddr函数来加载它
		//在这里我们创建了一个代理函数，来载入vkCreateDebugUtilsMessengerEXT函数
		//add: VkResult CreateDebugUtilsMessengerEXT(...) {...}
		//vkGetInstanceProcAddr如果不能被加载，那么我们的代理函数就会发挥nullptr

		//现在我们可以使用这个代理函数来创建扩展对象
		if (CreateDebugUtilsMessengerEXT(instance, &createInfo, nullptr,
			&callback) != VK_SUCCESS) {
			throw std::runtime_error("failed to set up debug callback!");
		}
		//函数的第二个参数是可选的分配器回调函数，我们没有自定义的分配器，所以将其设置为nullptr
		//由于我们的调试回调是针对特定Vulkan实例和它的校验层
		//所以需要在第一个参数指定调试回调作用的Vulkan实例
		//现在编译运行，如果一切顺利，我们可以看到一个空白窗口，关掉空白窗口
		//可以在控制台窗口看到下面的消息：
		//validation layer : vkDestroyInstance() : Object Tracking - For VkInstance 0x220509e2c00, VkDebugUtilsMessengerEXT 0x10000000001 has not been destroyed.
		//The Vulkan spec states : All child objects that were created with instance or with a VkPhysicalDevice retrieved from it, and that can be destroyed or freed, must have been destroyed or freed prior to destroying instance(https ://docs.vulkan.org/spec/latest/chapters/initialization.html#VUID-vkDestroyInstance-instance-00629)
		//虽然我和原文看到的不一样
		//但是大概意思好像差不多
		//我们现在程序还有问题

		//VkDebugUtilsMessengerEXT对象在程序结束前通过调用
		//vkDestroyDebugUtilsMessenger函数来清除掉
		//和vkCreateDebugUtilsMessengerEXT函数一样
		//Vulkan库没有自动加载这个函数，需要我们自己加载它
		//控制台出现多次相同的错误信息是正常的
		//这是因为有多个校验层检查发现了这个问题
		//现在让我们创建CreateDebugUtilsMessengerEXT函数的代理函数
		//add: static void DestoryDebugUtilsMessengerEXT(...) {...}
		//这个代理函数需要被定义为类的静态成员函数或者被定义在类之外
		//我们在cleanup函数中调用这个函数
		//add: cleanup() {...DestoryDebugUtilsMessengerEXT(instance, callback, nullptr);}
		//现在再次编译运行程序，如果一切顺利，错误信息这次就不会出现
		//确实没出现了
		//如果读者想要了解到底是哪个函数调用引发了错误信息
		//可以在处理消息的回调函数设置断点，然后运行程序
		//观察程序在断点位置时的调用栈，就可以确定引发错误消息的函数调用

		//配置
		//校验层除了VkDebugUtilsMessengerCreateInfoEXT结构体指定的标志外
		//还有大量可以决定校验层行为的配置
		//读者可以浏览Vulkan SDK的Config目录，里面有一个vk_layer_settings.txt
		//解释了如何配置校验层

		//读者可以将vk_layer_settings.txt复制到自己的项目的Debug和Release目录来使用它
		//并按照说明根据需要修改设置
		//但我们只使用vk_layer_settings.txt的默认设置

		//在之后的章节，我们会故意造成一些错误，来演示如何使用校验层来发现这些错误
		//帮助读者理解校验层的重要性
		//现在，是时候来看一看系统中的Vulkan设备了。
	}

	VkResult CreateDebugUtilsMessengerEXT(
		VkInstance instance,
		const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
		const VkAllocationCallbacks* pAllocator,
		VkDebugUtilsMessengerEXT* pCallback
	) {
		auto func = (PFN_vkCreateDebugUtilsMessengerEXT)
			vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
		if (func != nullptr) {
			return func(instance, pCreateInfo, pAllocator, pCallback);
		}
		else {
			return VK_ERROR_EXTENSION_NOT_PRESENT;
		}
	}

	static void DestoryDebugUtilsMessengerEXT(
		VkInstance instance,
		VkDebugUtilsMessengerEXT callback,
		const VkAllocationCallbacks* pAllocator) {
		auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)
			vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
		if (func != nullptr) {
			func(instance, callback, pAllocator);
		}
		else {
			//不知道要抛什么错误
		}
	}


	std::vector<const char*> getRequiredExtensions() {
		uint32_t glfwExtensionCount = 0;
		const char** glfwExtensions;
		glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

		std::vector<const char*> extensions(
			glfwExtensions,
			glfwExtensions + glfwExtensionCount);

		if (enableValidationLayers) {
			extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
		}

		return extensions;
	}
	void createInstance() {
		if (enableValidationLayers && !checkValidationLayerSupport()) {
			throw std::runtime_error("validation layers requested, but not available!");
		}

		VkApplicationInfo appInfo = {};
		appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		appInfo.pApplicationName = "Hello Triangle";
		appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.pEngineName = "No Engine";
		appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.apiVersion = VK_API_VERSION_1_0;

		VkInstanceCreateInfo createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		createInfo.pApplicationInfo = &appInfo;

		uint32_t availableExtensionCount = 0;
		vkEnumerateInstanceExtensionProperties(
			nullptr,
			&availableExtensionCount,
			nullptr);
		std::vector<VkExtensionProperties> availableExtensions(availableExtensionCount);
		vkEnumerateInstanceExtensionProperties(
			nullptr,
			&availableExtensionCount,
			availableExtensions.data());

		std::cout << "available extensions:" << availableExtensions.size() << std::endl;

		for (const auto& extension : availableExtensions) {
			std::cout << "\t" << extension.extensionName << std::endl;
		}

		auto requiredExtensions = getRequiredExtensions();
		createInfo.enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size());
		createInfo.ppEnabledExtensionNames = requiredExtensions.data();

		std::cout << "enable extensions:" << requiredExtensions.size() << std::endl;

		for (const auto& extension : requiredExtensions) {
			std::cout << "\t" << extension << std::endl;
		}
		std::cout << std::endl;

		if (enableValidationLayers) {
			createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
			createInfo.ppEnabledLayerNames = validationLayers.data();
		}
		else {
			createInfo.enabledLayerCount = 0;
		}

		if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
			throw std::runtime_error("failed to create instance!");
		}
	}

};

int validation2main() {
	//start: 校验层2
	//开02是01有点混乱了
	//然后说说稍微干了点啥调整
	//把checkValidationLayerSupport和getRequiredExtensions放后面了一些
	//其他没啥变化
	//把所有注释删掉了
	//然后继续

	//现在让我们来看接受调试信息的回调函数
	//我们在程序中以VkDebugUtilsMessengerCallbackDataEXT为原型
	//添加一个叫做debugCallback的静态函数
	//这一函数使用VKAPI_ATTR和VKAPI_CALL定义
	//确保它可以被Vulkan库调用
	//jmp: static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback

	validation2HelloTriagnleApplication app;

	try {
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}