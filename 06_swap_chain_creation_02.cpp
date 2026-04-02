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
#include <algorithm>

class swapchain2HelloTriagnleApplication {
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
#ifdef NDEBUG
	const bool enableValidationLayers = false;
#else
	const bool enableValidationLayers = true;
#endif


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
	const std::vector<const char*> deviceExtensions = {
		VK_KHR_SWAPCHAIN_EXTENSION_NAME
	};


	struct SwapChainSupportDetails {
		VkSurfaceCapabilitiesKHR capabilities;
		std::vector<VkSurfaceFormatKHR> formats;
		std::vector<VkPresentModeKHR> presentModes;
	};
	VkSwapchainKHR swapChain;
	std::vector<VkImage> swapChainImages;
	VkFormat swapChainImageFormat;
	VkExtent2D swapChainExtent;


	void initVulkan() {
		createInstance();
		setupDebugCallback();
		createSurface();
		pickPhysicalDevice();
		createLogicalDevice();
		createSwapChain();
	}
	void initWindow() {

		glfwInit();

		if (!glfwVulkanSupported()) {
			std::cerr << "GLFW does not support Vulkan surface creation" << std::endl;
		}

		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

		window = glfwCreateWindow(
			WINDOW_WIDTH,
			WINDOW_HEIGHT, //这里宽高我之前一直都写反了 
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

		//add
		vkDestroySwapchainKHR(device, swapChain, nullptr);

		vkDestroyDevice(device, nullptr);

		vkDestroySurfaceKHR(instance, surface, nullptr);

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

		bool extensionsSupported = checkDeviceExtensionSupport(device);

		bool swapChainAdequate = false;
		if (extensionsSupported) {
			SwapChainSupportDetails swapChainSupport = querySwapChainSupport(device);
			swapChainAdequate = !swapChainSupport.formats.empty() && !swapChainSupport.presentModes.empty();
		}

		return indices.isComplete() && extensionsSupported && swapChainAdequate;
	}

	bool checkDeviceExtensionSupport(VkPhysicalDevice device) {
		uint32_t extensionCount;
		vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

		std::vector<VkExtensionProperties> availableExtensions(extensionCount);
		vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

		std::set<std::string> requiredExtensions(deviceExtensions.begin(), deviceExtensions.end());

		for (const auto& extension : availableExtensions) {
			requiredExtensions.erase(extension.extensionName);
		}
		return requiredExtensions.empty();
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

		VkPhysicalDeviceFeatures deviceFeatures = {};

		VkDeviceCreateInfo createinfo = {};
		createinfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;

		createinfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
		createinfo.pQueueCreateInfos = queueCreateInfos.data();

		createinfo.pEnabledFeatures = &deviceFeatures;

		createinfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
		createinfo.ppEnabledExtensionNames = deviceExtensions.data();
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

		vkGetDeviceQueue(device, indices.graphicsFamily, 0, &graphicsQueue);
		vkGetDeviceQueue(device, indices.presentFamily, 0, &presentQueue);
	}


	void createSurface() {
		if (glfwCreateWindowSurface(instance, window, nullptr, &surface) != VK_SUCCESS) {
			throw std::runtime_error("failed to create window surface!");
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

		if (enableValidationLayers) {
			std::cout << "instance available extensions:" << availableExtensions.size() << std::endl;

			for (const auto& extension : availableExtensions) {
				std::cout << "\t" << extension.extensionName << std::endl;
			}
		}

		auto requiredExtensions = getRequiredExtensions();
		createInfo.enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size());
		createInfo.ppEnabledExtensionNames = requiredExtensions.data();

		if (enableValidationLayers) {

			std::cout << "instance enable extensions:" << requiredExtensions.size() << std::endl;

			for (const auto& extension : requiredExtensions) {
				std::cout << "\t" << extension << std::endl;
			}
			std::cout << std::endl;
		}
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


	void createSwapChain() {
		SwapChainSupportDetails swapChainSupport = querySwapChainSupport(physicalDevice);

		VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);
		VkPresentModeKHR presentMode = chooseSwapPresentMode(swapChainSupport.presentModes);
		VkExtent2D extent = chooseSwapExtent(swapChainSupport.capabilities);

		//除了上面这些，还有一些地方需要我们进行设置，但这些设置都很简单
		//没必要单独写独立的设置函数
		//这些设置包括交换链中的图像个数，也就是 交换链的队列可以容纳的图像个数
		//我们使用交换链支持的最小图像个数+1数量的图像来实现三倍缓冲
		uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;
		if (swapChainSupport.capabilities.maxImageCount > 0
			&& imageCount > swapChainSupport.capabilities.maxImageCount) {
			imageCount = swapChainSupport.capabilities.maxImageCount;
		}
		//maxImageCount的值为0表明，只要内存可以满足，我们可以使用任意数量的图像

		//和其它Vulkan对象相同，创建交换链对象需要填写一个包含大量信息的结构体
		//这一结构体的一些成员我们已经非常熟悉：
		VkSwapchainCreateInfoKHR createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		createInfo.surface = surface;

		createInfo.minImageCount = imageCount;
		createInfo.imageFormat = surfaceFormat.format;
		createInfo.imageColorSpace = surfaceFormat.colorSpace;
		createInfo.imageExtent = extent;
		createInfo.imageArrayLayers = 1;
		createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		//imageArrayLayers成员变量用于指定每个图像所包含的层次
		//通常来说它值为1
		//但对于VR相关应用程序来说，会使用更多的层次
		//imageUsage成员变量用于指定我们将在图像上进行怎样的操作
		//在本教程中，我们在图像上进行绘制操作，也就是将图像作为一个颜色附着来使用
		//如果读者需要对图像进行后期处理之类的操作
		//可以使用VK_IMAGE_USAGE_TRANSFER_DST_BIT作为其值
		//让交换链图像可以作为传输目的的图像

		//接着，我们需要指定在对各队列族使用交换链图像的方式
		//这一设置对于图形队列和呈现队列不是同一个队列的情况有着很大的影响
		//我们通过图像队列在交换链图像上进行绘制操作
		//然后将图像提交给呈现队列来显示
		//有两种控制在多个队列访问图像的方式：
		//1.VK_SHARING_MODE_EXCLUSIVE:
		//一张图像同一时间智能被一个队列族所拥有
		//另一队列族使用它之前必须显式地改变图像所有权
		//这一模式下性能表现最佳
		//2.VK_SHARING_MODE_CONCURRENT:
		//图像可以在多个队列族间使用，不需要显式地改变图像所有权

		//如果图形和呈现不是同一个队列族，我们使用协同模式来避免处理图像所有权问题
		//协同模式需要我们使用queueFamilyIndexCount和pQueueFamilyIndices来指定
		//共享所有权的队列族
		//如果图形和呈现是同一个队列族（大部分情况下都是这样）
		//我们就不能使用协同模式
		//协同模式需要我们指定至少两个不同的队列族
		createInfo.preTransform = swapChainSupport.capabilities.currentTransform;
		//我们可以为交换链中的图像指定一个固定的变换操作
		//（需要交换链具有supportTransform特性）
		//if (swapChainSupport.capabilities.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR) {
		//}
		//比如顺时针旋转90度或是水平反转
		//如果读者不需要进行任何变换操作，指定使用currentTransform变换即可
		createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		//compositeAlpha成员变量用于
		//指定alpha通道是否被用来和窗口系统中的其他窗口进行混合操作
		//通常我们将其设置为VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR来忽略掉alpha通道
		createInfo.presentMode = presentMode;
		createInfo.clipped = VK_TRUE;
		//presentMode成员变量用于设置呈现模式
		//clipped成员变量被设置为VK_TRUE表示
		//我们不关心被窗口系统中其他窗口遮挡的颜色
		//这允许Vulkan采取一定的优化措施
		//但如果我们回读窗口的像素值就可能出现问题
		createInfo.oldSwapchain = VK_NULL_HANDLE;
		//最后是oldSwapchain成员变量，需要指定它
		//是因为应用程序在运行过程中交换链可能会失效
		//比如，改变窗口大小后，交换链需要重建
		//重建时需要之前的交换链，具体细节，我们会在之后的章节详细介绍
		//现在，我们还没有创建任何一个交换链，将它设置为VK_NULL_HANDLE即可
		//添加一个VkSwapchainKHR成员变量来存储交换链
		//add: VkSwapchainKHR swapChain;

		//调用vkCreateSwapchainKHR函数创建交换链
		if (vkCreateSwapchainKHR(device, &createInfo, nullptr, &swapChain) != VK_SUCCESS) {
			throw std::runtime_error("failed to create swap chain!");
		}

		//vkCreateSwapchainKHR的参数依次是逻辑设备对象，交换链创建信息
		//可选的自定义内存分配器和用于存储返回的交换链对象的内存地址
		//接着，我们需要在cleanup函数中在逻辑设备被清除前
		//调用vkDestroySwapchainKHR函数来清除交换链对象
		//add: cleanup(...) {...vkDestroySwapchainKHR(device, swapChain, nullptr);}

		//现在可以编译运行程序，确保我们成功地创建了交换链
		//如果vkCreateSwapchainKHR函数调用出现错误
		//就移除createInfo.imageExtent=extent;这行代码
		//然后，启用校验层，编译运行程序，就可以捕获错误，得到一些有用的信息
		//ps: 我们没报错
		//原文这里是extent不知道怎么找extent没初始化完成

		//获取交换链图像
		//我们已经创建了交换链，接下来需要做的就是获取交换链图像的图像句柄
		//我们会在之后使用这些图像句柄进行渲染操作
		//现在添加成员变量用于存储这些图像句柄
		//add: std::vector<VkImage> swapChainImages;
		//交换链图像由交换链自己负责创建，并在交换链清除时自动呗清除
		//不需要我们自己进行创建和清除操作

		//我们在createSwapChain函数的尾部，vkCreateSwapchainKHR函数调用后
		//添加代码来获取交换链图像句柄
		//获取它们的方法和获取其他Vulkan对象一致
		//数量，分配空间，获取句柄
		vkGetSwapchainImagesKHR(device, swapChain, &imageCount, nullptr);
		swapChainImages.resize(imageCount);
		vkGetSwapchainImagesKHR(device, swapChain, &imageCount, swapChainImages.data());
		//我们在创建交换链时指定了一个minImagecount成员变量来请求最小需要的交换链数量
		//createInfo.minImageCount = capabilitiesImageCount;
		//Vulkan的具体实现可能会创建比这个最小交换链图像数量更多的交换链图像
		//我们在这里仍然需要显式地查询交换链图像数量，确保不会出错

		//最后在成员变量中储存我们设置的交换链图像格式和范围，我们会在之后的章节使用它们
		//add: VkFormat swapChainImageFormat;
		//add: VkExtent2D swapChainExtent;
		swapChainImageFormat = surfaceFormat.format;
		swapChainExtent = extent;
		//现在，我们已经拥有了可以进行绘制操作的交换链图像，以及可以呈现图像的窗口表面
		//从下一章节开始，我们开始真正的图形管线部分
		//end
	}

	SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device) {
		SwapChainSupportDetails details;

		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities);

		uint32_t formatCount;
		vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);
		if (formatCount != 0) {
			//这里要resize，不要reverse，reverse是预分配，直接写入会越界（大概）
			//reverse只有push_back这种vector内部方法可以用
			details.formats.resize(formatCount);
			vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, details.formats.data());
		}

		uint32_t presentModeCount;
		vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);
		if (presentModeCount != 0) {
			details.presentModes.resize(presentModeCount);
			vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, details.presentModes.data());
		}

		return details;
	}

	VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats) {
		//Vulkan通过返回一个format成员变量值为VK_FORMAT_UNDEFINED的
		//VkSurfaceFormatKHR表示表面没有自己的首选格式
		//这时，我们直接返回我们设定的格式
		if (availableFormats.size() == 1 && availableFormats[0].format == VK_FORMAT_UNDEFINED) {
			return { VK_FORMAT_B8G8R8A8_UNORM,VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };
		}
		//如果Vulkan返回了一个格式列表，那么我们检查这跟列表
		//看下我们想要设定的格式是否存在于这跟列表中
		for (const auto& availableFormat : availableFormats) {
			if (availableFormat.format == VK_FORMAT_B8G8R8A8_UNORM
				&& availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
				return availableFormat;
			}
		}
		//如果不能在列表中找到我们想要的格式，我们可以对列表中存在的格式打分
		//选择分数最高的那个作为我们的格式
		//当然，大多数情况下，直接使用列表中第一个格式也是非常不错的选择
		return availableFormats[0];
		//jmp back
	}

	VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR> availablePresentModes) {
		//作者（我也这么认为）三倍缓冲综合来说表现最佳，无撕裂且低延迟
		//所以我们检擦哈用于实现三倍缓冲的VK_PRESENT_MODE_MAILBOX_KHR是否可用
		//可用就启用

		//不幸的是，目前而言，还有许多驱动程序对于VK_PRESENT_MODE_FIFO_KHR呈现模式
		//支持的不够好，所以如果VK_PRESENT_MODE_MAILBOX_KHR呈现模式不可用
		//我们应该使用VK_PRESENT_MODE_IMMEDIATE_KHR
		VkPresentModeKHR bestMode = VK_PRESENT_MODE_FIFO_KHR;

		for (const auto& availablePresentMode : availablePresentModes) {
			if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR) {
				return availablePresentMode;
			}
			else if (availablePresentMode == VK_PRESENT_MODE_IMMEDIATE_KHR) {
				bestMode = availablePresentMode;
			}
		}

		return bestMode;
		//jmp back
	}

	VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities) {
		//交换范围是交换链中图像的分辨率，它几乎总是和我们要显示图像的窗口的分辨率相同
		//VkSurfaceCapabilitiesKHR结构体定义了可用的分辨率范围
		//Vulkan通过currentExtent成员变量来告知适合我们窗口的交换范围
		//一些窗口系统会使用一个特殊值，uint32_t变量类型的最大值
		//表示允许我们自己选择对于窗口最合适的交换范围
		//但我们选择的交换范围需要在minImageExtent与maxImageExtent的范围内
		if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
			return capabilities.currentExtent;
		}
		else {
			VkExtent2D actualExtent = { WINDOW_WIDTH,WINDOW_HEIGHT };

			//max和min用于在允许的范围内选择交换 范围的高度值和宽度值
			//需要源文件中包含algorithm头文件才能使用它们
			//add: #include <algorithm>
			actualExtent.width = std::max(capabilities.minImageExtent.width
				, std::min(capabilities.maxImageExtent.width, actualExtent.width));
			actualExtent.height = std::max(capabilities.minImageExtent.height
				, std::min(capabilities.maxImageExtent.height, actualExtent.height));

			return actualExtent;
		}
		//jmp back
	}
};

int swapchain2main() {
	//start: 交换链02
	//为交换链选择合适的设置
	//swapChainAdequate为真，说明交换链的能力满足我们的需要
	//但仍有许多不同的优化模式需要设置
	//接下来，我们会编写一组函数来查找合适的设置，设置的内容如下：
	//1.表面格式（颜色，深度）
	//2.呈现模式（显式图像到屏幕的条件）
	//3.交换范围（交换链中的图像分辨率）
	//对于上面的设置，每一个我们都有一个理想的值，如果这个理想的值不能满足
	//我们会使用编写的逻辑查找到一个尽可能好的替代值

	//表面格式
	//我们添加了一个叫做chooseSwapSurfaceFormat的函数来选择合适的表面格式
	//add: VkSurfaceFormatKHR chooseSwapSurfaceFormat(...) {...}
	//每一个VkSurfaceFormatKHR条目包含了一个format和colorSpace成员变量
	//format成员变量用于指定颜色通道和存储类型
	//比如，如果format成员变量的值为VK_FORMAT_B8G8R8A8_UNORM表示
	//我们以B,G,R,A的顺序，每个颜色通道用8位无符号整型数表示，总共每像素用32位表示
	//colorSpace成员变量用来表示SRGB颜色空间是否被支持
	//是否使用VK_COLOR_SPACE_SRGB_NONLINEAR_KHR标志
	//需要注意VK_COLOR_SPACE_SRGB_NONLINEAR_KHR在之前的Vulkan规范中叫做
	//VK_COLORSPACE_SRGB_NONLINEAR_KHR

	//对于颜色空间，如果SRGB被支持，我们就使用SRGB，使用它可以得到更加准确的颜色表示
	//直接使用SRGB颜色有很大挑战，所以我们使用RGB作为颜色格式
	//这一格式可以用过VK_FORMAT_B8G8R8A8_UNORM宏指定

	//jmp: VkSurfaceFormatKHR chooseSwapSurfaceFormat()

	//呈现模式
	//呈现模式可以说是交换链中最重要的设置，它决定了什么条件下图像才会显式到屏幕
	//Vulkan提供了四种可用的呈现模式：
	//1.VK_PRESENT_MODE_IMMEDIATE_KHR:
	//应用程序提交的图像会被立即传输到屏幕上，可能会导致撕裂现象
	//2.VK_PRESENT_MODE_FIFO_KHR:
	//交换链变成一个先进先出的队列，每次从队列头取出一张图像进行显式
	//应用程序渲染的图像提交给交换链后，会被放在队列尾部
	//当队列为满时，应用程序需要进行等待
	//这一模式非常类似现在常用的垂直同步，刷新显示的时刻也被叫做垂直回扫
	//3.VK_PRESENT_MODE_FIFO_RELAXED_KHR:
	//这一模式和上一模式的唯一区别时
	//如果应用程序延迟，导致交换链的队列在上一次垂直回扫时为空
	//那么，如果应用程序在下一次垂直回扫前提交图像，图像会被立即显示
	//这一模式可能会导致撕裂现象
	//4.VK_PRESENT_MODE_MAILBOX_KHR:
	//这一模式是第二种模式的另一个变种
	//它不会再交换链的队列满时租着应用程序，队列中的图像会被直接替换为应用程序新提交的图像
	//这一模式可以用来实现三倍缓冲，避免撕裂的同时减小了延迟问题
	//覆盖位置时头部被丢掉，然后新图入尾部
	//三倍缓冲其实说的是正在显示、在交换链队列等待下次垂直同步被显示以及正在渲染
	//传统FIFO如果阻塞就是二倍了
	//由于仍然保持了垂直同步以及输入状态是在最新的图像中采样的
	//并且渲染好的帧不会被阻塞在队列里太久，总是用最新帧覆盖旧帧
	//所以无撕裂而且低延迟

	//上面四种呈现模式，只有VK_PRESENT_MODE_FIFO_KHR模式保证一定可用
	//所以我们还需要编写一个函数来查找最佳的可用呈现模式
	//add: VkPresentModeKHR chooseSwapPresentMode(...) {...}
	//jmp: ~

	//交换范围
	//现在只剩下一个属性需要设置了
	//依旧，我们添加一个chooseSwapExtent函数来设置它
	//add: VkExtent2D chooseSwapExtent(...) {...}
	//jmp: ~

	//创建交换链
	//现在我们已经编写了大量辅助函数帮助我们在应用程序运行时选择最合适的设置
	//可以开始进行交换链的创建了
	//我们创建一个createSwapChain()的函数，他会选择合适的交换链设置
	//然后我们在initVulkan函数中在逻辑设备创建之后调用它
	//add: void createSwapChain(...) {...}
	//jmp: ~


	swapchain2HelloTriagnleApplication app;

	try {
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}