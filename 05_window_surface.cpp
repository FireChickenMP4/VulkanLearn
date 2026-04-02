//#define VK_USE_PLATFORM_WIN32_KHR
//#define GLFW_EXPOSE_NATIVE_WIN32
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
//#include <GLFW/glfw3native.h>

#include <iostream>
#include <stdexcept>
#include <functional>
#include <cstdlib>
#include <set>

class windowSurfaceHelloTriagnleApplication {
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
	const std::vector<const char*> validationLayers = {
		"VK_LAYER_KHRONOS_validation"
	};
	VkDebugUtilsMessengerEXT callback;
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
	struct QueueFamilyIndices {
		//indices也是索引
		int graphicsFamily = -1;
		int presentFamily = -1;

		bool isComplete() {
			return graphicsFamily >= 0 && presentFamily >= 0;
		}
	};
	VkDevice device; //注意是device不是physicalDevice
	VkQueue graphicsQueue;
	VkSurfaceKHR surface;
	VkQueue presentQueue;

#ifdef NDEBUG
	const bool enableValidationLayers = false;
#else
	const bool enableValidationLayers = true;
#endif

	void initVulkan() {
		createInstance();
		setupDebugCallback();
		//win32CreateWindowSurface();
		createSurface();
		pickPhysicalDevice();
		createLogicalDevice();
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

		if (enableValidationLayers) {
			DestoryDebugUtilsMessengerEXT(instance, callback, nullptr);
		}

		vkDestroyDevice(device, nullptr);

		//add
		//surface和device销毁顺序好像随便，都可以
		//只要都在实例之前销毁就可以
		//而且说可能有什么依赖链，目前好像也没接触到
		//依赖链要先于其连接的被销毁
		vkDestroySurfaceKHR(instance, surface, nullptr);
		//最后依旧回调函数
		//需要注意，表面对象的清除需要在Vulkan实例被清除之前完成
		//然后如果是win32CreateWindowSurface，表面被清理了也就不报错了
		//证明我们写的是对的（大概？）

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

	static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
		VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
		VkDebugUtilsMessageTypeFlagsEXT messageType,
		const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
		void* pUserData) {

		if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
			// Message is important enough to show
		}

		std::cerr << "validation layer:" << pCallbackData->pMessage << std::endl;

		return VK_FALSE;
	}

	void setupDebugCallback() {
		if (!enableValidationLayers) return;
		VkDebugUtilsMessengerCreateInfoEXT createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
		createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
		createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
		createInfo.pfnUserCallback = debugCallback;
		createInfo.pUserData = nullptr; // Optional

		if (CreateDebugUtilsMessengerEXT(instance, &createInfo, nullptr,
			&callback) != VK_SUCCESS) {
			throw std::runtime_error("failed to set up debug callback!");
		}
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


	void pickPhysicalDevice() {

		uint32_t deviceCount = 0;
		vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
		if (deviceCount == 0) {
			throw std::runtime_error("failed to find GPUs with Vulkan support!");
		}
		std::vector<VkPhysicalDevice> devices(deviceCount);
		vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

		for (const auto& device : devices) {
			if (isDeviceSuitable(device)) {
				physicalDevice = device;
				break;
			}
		}
		if (physicalDevice == VK_NULL_HANDLE) {
			throw std::runtime_error("failed to find a suitable GPU!");
		}
	}

	bool isDeviceSuitable(VkPhysicalDevice device) {

		VkPhysicalDeviceProperties deviceProperties;
		vkGetPhysicalDeviceProperties(device, &deviceProperties);

		VkPhysicalDeviceFeatures deviceFeatures;
		vkGetPhysicalDeviceFeatures(device, &deviceFeatures);

		QueueFamilyIndices indices = findQueueFamilies(device);

		return indices.isComplete();
	}

	QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device) {
		QueueFamilyIndices indices;

		uint32_t queueFamilyCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
		std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

		int i = 0;
		for (const auto& queueFamily : queueFamilies) {
			if (queueFamily.queueCount > 0 &&
				queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) { //wow，编码
				indices.graphicsFamily = i;
			}

			//add
			VkBool32 presentSupport = false;
			vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);

			if (queueFamily.queueCount > 0 && presentSupport) {
				indices.presentFamily = i;
			}

			if (indices.isComplete()) {
				break;
			}

			++i;
		}

		return indices;
	}


	void createLogicalDevice() {

		QueueFamilyIndices indices = findQueueFamilies(physicalDevice);

		//change
		//VkDeviceQueueCreateInfo queueCreateInfo = {};
		std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
		std::set<int> uniqueQueueFamilies = {
			indices.graphicsFamily,
			indices.presentFamily };

		float queuePriority = 1.0f;
		for (int queueFamily : uniqueQueueFamilies) {
			VkDeviceQueueCreateInfo queueCreateInfo = {};

			queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
			queueCreateInfo.queueFamilyIndex = indices.graphicsFamily;
			queueCreateInfo.queueCount = 1;
			queueCreateInfo.pQueuePriorities = &queuePriority;

			queueCreateInfos.push_back(queueCreateInfo);
		}

		//queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		//queueCreateInfo.queueFamilyIndex = indices.graphicsFamily;
		//queueCreateInfo.queueCount = 1;

		//float queuePriority = 1.0f;
		//queueCreateInfo.pQueuePriorities = &queuePriority;

		VkPhysicalDeviceFeatures deviceFeatures = {};
		//修改VkDeviceCreateInfo结构体的pQueueCreateInfos
		VkDeviceCreateInfo createinfo = {};
		createinfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;

		//createinfo.queueCreateInfoCount = 1;
		createinfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
		//createinfo.pQueueCreateInfos = &queueCreateInfo;
		createinfo.pQueueCreateInfos = queueCreateInfos.data();

		createinfo.pEnabledFeatures = &deviceFeatures;

		createinfo.enabledLayerCount = 0;
		if (enableValidationLayers) {
			createinfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
			createinfo.ppEnabledLayerNames = validationLayers.data();
		}
		else {
			createinfo.enabledLayerCount = 0;
		}

		if (vkCreateDevice(physicalDevice, &createinfo, nullptr, &device) != VK_SUCCESS) {
			throw std::runtime_error("failed to create logical device!");
		}
		//对于同一个队列族，我们著需要传递它的索引一次
		//最后调用vkGetDeviceQueue函数获取队列句柄
		vkGetDeviceQueue(device, indices.graphicsFamily, 0, &graphicsQueue);
		vkGetDeviceQueue(device, indices.presentFamily, 0, &presentQueue);
		//对于队列族相同的情况，我们获取的队列句柄也极有可能相同
		//下一章节，我们将介绍交换链，记忆如何使用它将图像显示在窗口表面上
		//end
	}

	//void win32CreateWindowSurface();
	/*
	//void win32CreateWindowSurface() {

	//	VkWin32SurfaceCreateInfoKHR createInfo = {};
	//	createInfo.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
	//	createInfo.hwnd = glfwGetWin32Window(window);
	//	//HWND是Windows窗口句柄
	//	createInfo.hinstance = GetModuleHandle(nullptr);
	//	//hinstance只有在16位和HMODULE不一样
	//	//32是一样的
	//	//而`HMODULE` 本质上是 Windows 中代表一个已加载模块
	//	//（.exe 或 .dll）内存基址的句柄
	//	//用于标识模块并获取其资源、函数或路径
	//	//glfwGetWin32Window函数可以获取GLFW窗口对象的Windows平台窗口句柄
	//	//GetModuleHandle函数可以获取当前进程的实例句柄

	//	//vkCreateWin32SurfaceKHR函数需要我们自己加载
	//	//加载后使用Vulkan实例，要创建的表面信息
	//	//自定义内存分配器和要存储表面对象的内存地址作为参数调用
	//	auto CreateWin32SurfaceKHR = (PFN_vkCreateWin32SurfaceKHR)
	//		vkGetInstanceProcAddr(instance, "vkCreateWin32SurfaceKHR");
	//	if (!CreateWin32SurfaceKHR || CreateWin32SurfaceKHR(
	//		instance, &createInfo, nullptr, &surface
	//	) != VK_SUCCESS) {
	//		throw std::runtime_error("failed to create window surface!");
	//	}
	//	//我们拟加入initVulkan中，编译运行
	//	//add: initVulkan(...) {...win32CreateWindowSurface();}
	//	//temp
	//	//没有问题，除了销毁我们没做以外

	//	//其它平台的处理方式与之类似
	//	//比如Linux平台,可以通过vkCreateXcbSurfaceKHR函数完成表面创建的工作
	//	//GLFW库的glfwCreateWindowSurface函数在不同平台的实现是不同的，可以跨平台使用
	//	//现在我们将其集成到我们的应用程序中
	//	//添加一个createSurface函数
	//	//然后在initVulkan函数中在实例创建和setupDebugCallback后调用它
	//	//add: void createSurface(...) {...}
	//	//add: initVulkan(...) {...createSurface(...);}
	//	//jmp: createSurface()

	//	//表面在应用程序退出需要被清理，GLFW并没有提供清除表面的函数
	//	//我们可以自己调用vkDestroySurfaceKHR函数完成这一工作
	//	//add: cleanup(...) {...}
	//
	//	//jmp back to main!!!!!!
	//}
	*/

	void createSurface() {
		//glfwCreateWindowSurface函数参数非常直白
		if (glfwCreateWindowSurface(instance, window, nullptr, &surface) != VK_SUCCESS) {
			//nullptr依然是自定义内存分配器
			throw std::runtime_error("failed to create window surface!");
		}
		//它的参数依次是VkInstance对象，GLFW窗口指针
		//自定义内存分配器，存储返回的VkSurfaceKHR对象的内存地址
		//调用后，它会返回VkResult来指示创建是否成功
		//jmp back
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

int windowSurfacemain() {
	//start: 窗口表面
	//Vulkan是一个平台无关的API，它不能直接和窗口系统交互
	//为了将Vulkan渲染的图像显示在窗口上，我们需要WSI(Window System Integration)拓展
	//在本章节，我们首先介绍VK_KHR_surface拓展
	//它通过VkSurfaceKHR对象抽象出可供Vulkan渲染的表面
	//在本教程，我们使用GLFW来获取VkSurfaceKHR对象

	//VK_KHR_surface是一个实例级别的扩展
	//它已经被包含在使用glfwGetRequiredInstanceExtensions函数获取的扩展列表中
	//其实还包含VK_KHR_win32_surface
	//所以，我们不需要自己请求这一扩展
	//WSI扩展同样也被包含在glfwGetRequiredInstanceExtensions函数获取的扩展列表中
	//也不需要我们自己请求
	//emm不知道喵，没明确显示

	//由于窗口表面对物理设备的选择有一定影响，它的创建只能在Vulkan实例创建之后进行

	//创建窗口表面
	//add: VkSurfaceKHR surface;
	//尽管VkSurfaceKHR对象是平台无关的，但是它的创建依赖窗口系统
	//比如Windows系统上，它创建需要HWND和HMODULE
	//存在一个叫VK_KHR_win32_surface的Windows平台特有拓展
	//用于处理与Windows系统窗口交互有关的问题
	//也被glfwGetRequiredInstanceExtensions自动包含

	//接下来我们将会演示如何使用这一Windows系统特有拓展来创建表面
	//但对于之后的章节，我们不会使用这一特定平台拓展
	//而是直接使用GLFW库完成相关操作
	//我们可以用glfwCreateWindowSurface函数来完成表面创建
	//这里演示如何使用这一平台特定拓展，是出于学习目的
	//让读者能明白我们使用的GLFW库在背后究竟做了什么

	//我们需要填写
	//但这里是需要:
	//#define VK_USE_PLATFORM_WIN32_KHR
	//#define GLFW_EXPOSE_NATIVE_WIN32
	//#include <GLFW/glfw3native.h>
	//才可以
	//所以我们直接先演示，然后后续注释掉
	//因为最后我们直接用GLFW库函数就可以了
	//add: win32CreateWindowSurface(...) {...}
	//jmp: ~
	//temp

	//temp end
	//查询呈现支持
	//尽管，具体的Vulkan实现可能对窗口系统进行了支持
	//但并不意味着所有平台的Vulkan实现都支持同样的特性
	//所有，我们需要拓展isDeviceSuitable函数来确保设备可以在我们创建的表面上显示图像

	//实际上，支持绘制指令的队列族和支持表现的队列族不一定重叠
	//ps: 因为图形能力是队列族的固有属性，而呈现能力是与特定表面相关的动态属性
	//ps: 这也是下面两者校验机制的不同(一个flags取按位与就可以，一个要用vkGet...函数)
	//ps: queueFamily.queueFlags 是队列族自身的能力标志
	//ps: （在 VkQueueFamilyProperties 中给出）
	//ps: 描述这个队列族“天生”能做什么（图形、计算、传输等）
	//ps: 这是静态信息，不需要任何外部对象就能判断
	//ps: 但是呈现不是，其取决于物理设备、队列族和具体窗口表面三者之间的关系
	//ps: 这是必须通过vkGetPhysicalDeviceSurfaceSupportKHR
	//ps: 传入具体的表面来动态查询该队列族是否能向这个表面呈现图像
	//ps: 这是运行时信息，无法仅凭queueFlags确定
	//所以我们需要修改QueueFamilyIndices结构体，添加成员变量存储表现队列族的索引
	//ps: 而且说来，QueueFamiliyIndices同时做了两件事
	//ps: 一个是存储找到的队列族，一个是队列族是否都有，对应isDeviceSuitable
	//ps: 这是所查即所用
	//add: struct QueueFamilyIndices {...int presentFamily = -1;}
	//change: struct QueueFamilyIndices {bool isComplete(...){...}}

	//接着我们还需要修改findQueueFamilies函数，查找带有呈现图像到窗口表面能力的队列族
	//我们可以在检查队列族是否具有VK_QUEUE_GRAPHICS_BIT的同级循环调用
	//vkGetPhysicalDeviceSurfaceSupportKHR函数来检查物理设备是否具有呈现能力
	//然后根据队列族中的的队列数量和是否支持表现确定使用的表现队列族的索引
	//add: QueueFamilyIndices findQueueFamilies(...) {
	//	...
	//	VkBool32 presentSupport = false;
	//	vkGetPhysical(device,i,surface,&presentSupport);
	// 
	//	if (queueFamily.queueCount > 0 && presentSupport) {
	//		indices.presentFamily = i;
	//	}
	// }

	//读者可能已经意识到，按照上面方法最后选择使用的绘制指令队列族和呈现队列族
	//很有可能是同一个队列族
	//但是为了统一操作，即使两者是同一个队列族，我们也按照它们是不同的对待
	//实际上，读者可以显式地指定绘制和呈现队列族是同一个的物理设备来提高性能表现

	//创建呈现队列
	//现在，我们可以修改逻辑设备的创建过程，创建呈现队列，并将队列句柄保存在成员变量中
	//add: VkQueue presentQueue;

	//我们需要多个VkDeviceQueueCreateInfo结构体来创建所有使用的队列族
	//一个优雅的处理方式是使用STL的set集合创建每一个不同的队列族
	//change: createLogicalDevice(...) {...}
	//jmp: ~


	windowSurfaceHelloTriagnleApplication app;

	try {
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}