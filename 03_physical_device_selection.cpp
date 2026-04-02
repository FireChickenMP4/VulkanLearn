#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <iostream>
#include <stdexcept>
#include <functional>
#include <cstdlib>

class physicalHelloTriagnleApplication {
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
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
	struct QueueFamilyIndices {
		//indices也是索引
		int graphicsFamily = -1;
		bool isComplete() {
			return graphicsFamily >= 0;
		}
	};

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
		pickPhysicalDevice();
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
		//from:main()
		//请求显卡列表和请求扩展裂变的操作类似
		uint32_t deviceCount = 0;
		vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
		if (deviceCount == 0) {
			throw std::runtime_error("failed to find GPUs with Vulkan support!");
		}
		std::vector<VkPhysicalDevice> devices(deviceCount);
		vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());
		//最后检查获取的设备是否满足我们的希求
		//add: bool isDeviceSuitable(...) {...}
		//暂时为空，下一节写具体
		//我们检查设备，并选择使用第一个满足需求的设备：
		for (const auto& device : devices) {
			if (isDeviceSuitable(device)) {
				physicalDevice = device;
				break;
			}
		}
		if (physicalDevice == VK_NULL_HANDLE) {
			throw std::runtime_error("failed to find a suitable GPU!");
		}
		//下一节，我们具体说明isDeviceSuitable函数进行的检查
		//并且随着我们使用的特性增多，这一函数包含的检查也会越来越多

		//jmp: bool isDeviceSuitable(VkPhysicalDevice device)

		//除了直接选择第一个满足需求的设备这种方法，一个更好的方法是给每个满足需求的设备
		//按照特性加权打分，选择最高分的设备使用
		//比如这样做：
		//#include <map>

		//	...

		//void pickPhysicalDevice() {
		//	...

		//		// Use an ordered map to automatically sort candidates by increasing score
		//		std::multimap<int, VkPhysicalDevice> candidates;

		//	for (const auto& device : devices) {
		//		int score = rateDeviceSuitability(device);
		//		candidates.insert(std::make_pair(score, device));
		//	}

		//	// Check if the best candidate is suitable at all
		//	if (candidates.rbegin()->first > 0) {
		//		physicalDevice = candidates.rbegin()->second;
		//	}
		//	else {
		//		throw std::runtime_error("failed to find a suitable GPU!");
		//	}
		//}

		//int rateDeviceSuitability(VkPhysicalDevice device) {
		//	...

		//	int score = 0;

		//	// Discrete GPUs have a significant performance advantage
		//	if (deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
		//		score += 1000;
		//	}

		//	// Maximum possible size of textures affects graphics quality
		//	score += deviceProperties.limits.maxImageDimension2D;

		//	// Application can't function without geometry shaders
		//	if (!deviceFeatures.geometryShader) {
		//		return 0;
		//	}

		//	return score;
		//}

		//此外也可以显示满足需求的设备列表，让用户自己选择使用的设备

		//由于我们的教程才刚刚开始，我们现在唯一的需求就是显卡设备需要支持Vulkan
		//显然它对于我们使用Vulkan API获取的设备列表中的所有设备都永远满足

		//队列族
		//之前提到，Vulkan的几乎所有操作，从绘制到加载纹理都需要将操作指令提交给一个队列
		//然后才能执行
		//Vulkan有多种不同类型的队列，它们属于不同的队列族
		//每个队列族的队列只允许执行特定的一部分指令
		//比如，可能存在只允许执行计算相关指令的队列族和只允许执行内存传输相关指令的队列族

		//我们需要检测设备支持的队列族，以及它们中哪些支持我们需要使用的指令
		//为了完成这一目的，我们添加了一个叫做findQueueFamilies的函数
		//这一函数会查找出满足我们需求的队列族
		//目前而言我们需要的队列族只需要支持图像指令计科
		//但之后章节我们可能会有更多需求

		//这一函数会返回满足需求的队列族的索引
		//这里我们使用了一个结构体来作为函数返回结果的类型
		//索引-1表示没有找到满足需求的队列族
		//add: struct QueueFamilyIndices {...};
		//add: QueueFamilyIndices findQueueFamilies(...) {...}
		//jmp: QueueFamilyIndices findQueueFamilies()

		//现在我们可以在isDeviceSuitable函数中调用findQueueFamilies来确保
		//我们选择的设备可以执行我们需要的指令：
		//jmp: bool isDeviceSuitable(VkPhysicalDevice device)

		//我们已经完成了查找我们需要的物理设备这一工作
		//接下来让我们创建逻辑设备来使用它
		//end
	}

	bool isDeviceSuitable(VkPhysicalDevice device) {
		//from: pickPhysicalDevice()
		//设备需求检测
		//为了选择合适的设备，我们需要获取更加详细的设备信息
		//对比基础的设备属性，比如名称类型和支持的Vulkan版本的查询
		//可以通过vkGetPhysicalDeviceProperties函数进行
		VkPhysicalDeviceProperties deviceProperties;
		vkGetPhysicalDeviceProperties(device, &deviceProperties);
		//纹理压缩，64位浮点和多视口渲染（常用于VR）等特性 的支持可以通过
		//vkGetPhysicalDeviceFeatures函数查询
		VkPhysicalDeviceFeatures deviceFeatures;
		vkGetPhysicalDeviceFeatures(device, &deviceFeatures);
		//有关设备内存和队列族信息的获取，我们会在下一节说明

		//现在，假设我们的应用程序只有再显卡支持几何着色器的情况下才能运行
		//那我们的isDeviceSuitable函数会看起来像这样：
		//bool isDeviceSuitable(VkPhysicalDevice device) {
		//	VkPhysicalDeviceProperties deviceProperties;
		//	VkPhysicalDeviceFeatures deviceFeatures;
		//	vkGetPhysicalDeviceProperties(device, &deviceProperties);
		//	vkGetPhysicalDeviceFeatures(device, &deviceFeatures);

		//	return deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU && deviceFeatures.geometryShader;
		//}

		//jmp back



		//from: pickPhysicalDevice()
		//return true;
		QueueFamilyIndices indices = findQueueFamilies(device);

		return indices.isComplete();
		//jmp back
	}

	QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device) {
		QueueFamilyIndices indices;

		//from:pickPhysicalDevice()
		//我们首先获取设备的队列族个数，然后分配数组存储队列族的VkQueueFamilyProperties对象
		uint32_t queueFamilyCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
		std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

		//VkQueueFamilyProperties结构体包含了队列族的很多信息
		//比如支持的操作类型，该队列族可以创建的队列个数
		//在这里，我们需要找到一个支持VK_QUEUE_GRAPHICS_BIT的队列族

		int i = 0;
		for (const auto& queueFamily : queueFamilies) {
			if (queueFamily.queueCount > 0 &&
				queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) { //wow，编码
				indices.graphicsFamily = i;
			}

			if (indices.isComplete()) {
				break;
			}

			++i;
		}

		return indices;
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

int physicalmain() {
	//start: 物理设备和队列族
	//选择一个物理设备
	//创建VkInstance后，我们需要查询系统中的显卡设备
	//选择一个支持我们需要的特性的设备使用
	//Vulkan允许我们选择任意数量的显卡设备，并能够同时使用它们
	//但在这里我们只是用第一个满足我们需求的显卡设备
	//我们首先太你家一个叫做pickPhysicalDevice的函数
	//然后在initVulkan函数中调用它
	//add: void pickPhysicalDevice(...) {...}
	//add: initVulkan(...) {...pickPhysicalDevice();}
	//我们使用VkPhysicalDevice对象来储存我们选择使用的显卡信息
	//这一对象可以在VkInstance进行清除操作时，自动清除自己
	//所以我们不需要再cleanup函数中对它进行清除
	//add: VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
	//jmp: pickPhysicalDevice()

	physicalHelloTriagnleApplication app;

	try {
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}