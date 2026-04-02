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
#include<fstream>

static std::vector<char> readFile(const std::string& filename) {
	std::ifstream file(filename, std::ios::ate | std::ios::binary);
	//readFile函数会读取指定文件的所有字节
	//然后将数据保存在std::vector数组返回给调用者
	//上面代码中我们使用了下面两个模式打开文件：
	//1.ate: 从文件尾部开始读取
	//2.binary: 以二进制的形式读取文件（避免进行诸如行末格式是\n还是\r\n的转换）

	if (!file.is_open()) {
		throw std::runtime_error("failed to open file!");
	}

	//使用ate模式，从文件尾部开始读取的原因是，我们可以根据读取位置确定文件的大小
	//然后分配足够的数组空间来容纳数据
	size_t fileSize = (size_t)file.tellg();
	std::vector<char> buffer(fileSize);

	//分配好足够的数组空间后，我们可以跳到文件头部，读取整个文件
	file.seekg(0);
	file.read(buffer.data(), fileSize);

	//最后关闭文件返回数据数组
	file.close();

	return buffer;
	//jmp back
}

class shaderModulesHelloTriagnleApplication {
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
	std::vector<VkImageView> swapChainImageViews;

	void initVulkan() {
		createInstance();
		setupDebugCallback();
		createSurface();
		pickPhysicalDevice();
		createLogicalDevice();
		createSwapChain();
		createImageViews();
		createGraphicsPipeline();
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
			WINDOW_HEIGHT,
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

		for (auto imageView : swapChainImageViews) {
			vkDestroyImageView(device, imageView, nullptr);
		}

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

		VkSwapchainCreateInfoKHR createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		createInfo.surface = surface;

		createInfo.minImageCount = imageCount;
		createInfo.imageFormat = surfaceFormat.format;
		createInfo.imageColorSpace = surfaceFormat.colorSpace;
		createInfo.imageExtent = extent;
		createInfo.imageArrayLayers = 1;
		createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

		createInfo.preTransform = swapChainSupport.capabilities.currentTransform;

		createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;

		createInfo.presentMode = presentMode;
		createInfo.clipped = VK_TRUE;

		createInfo.oldSwapchain = VK_NULL_HANDLE;

		if (vkCreateSwapchainKHR(device, &createInfo, nullptr, &swapChain) != VK_SUCCESS) {
			throw std::runtime_error("failed to create swap chain!");
		}

		vkGetSwapchainImagesKHR(device, swapChain, &imageCount, nullptr);
		swapChainImages.resize(imageCount);
		vkGetSwapchainImagesKHR(device, swapChain, &imageCount, swapChainImages.data());

		swapChainImageFormat = surfaceFormat.format;
		swapChainExtent = extent;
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
		if (availableFormats.size() == 1 && availableFormats[0].format == VK_FORMAT_UNDEFINED) {
			return { VK_FORMAT_B8G8R8A8_UNORM,VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };
		}

		for (const auto& availableFormat : availableFormats) {
			if (availableFormat.format == VK_FORMAT_B8G8R8A8_UNORM
				&& availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
				return availableFormat;
			}
		}

		return availableFormats[0];
	}

	VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR> availablePresentModes) {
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
	}

	VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities) {
		if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
			return capabilities.currentExtent;
		}
		else {
			VkExtent2D actualExtent = { WINDOW_WIDTH,WINDOW_HEIGHT };

			actualExtent.width = std::max(capabilities.minImageExtent.width
				, std::min(capabilities.maxImageExtent.width, actualExtent.width));
			actualExtent.height = std::max(capabilities.minImageExtent.height
				, std::min(capabilities.maxImageExtent.height, actualExtent.height));

			return actualExtent;
		}
	}


	void createImageViews() {
		swapChainImageViews.resize(swapChainImages.size());

		for (size_t i = 0; i < swapChainImages.size(); ++i) {
			VkImageViewCreateInfo createInfo = {};
			createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			createInfo.image = swapChainImages[i];

			createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
			createInfo.format = swapChainImageFormat;

			createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
			createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
			createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
			createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

			createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			createInfo.subresourceRange.baseMipLevel = 0;
			createInfo.subresourceRange.levelCount = 1;
			createInfo.subresourceRange.baseArrayLayer = 0;
			createInfo.subresourceRange.layerCount = 1;

			if (vkCreateImageView(device, &createInfo, nullptr, &swapChainImageViews[i]) != VK_SUCCESS) {
				throw std::runtime_error("failed to create image views!");
			}
		}
	}


	void createGraphicsPipeline() {
		//现在我们可以在createGraphicsPipeline函数中调用readFile函数
		//来完成着色器字节码的读取
		auto vertShaderCode = readFile("shaders/vert.spv");
		auto fragShaderCode = readFile("shaders/frag.spv");
		//注意这里是实际文件夹关系，而不是VS的项目结构关系

		//我们可以通过比较打印出的数组大小和实际的文件大小，确保着色器字节码被正确载入

		//创建着色器模块
		//要将着色器字节码在管线上使用，还需要使用VkShaderModule对象
		//让我们添加一个叫做createShaderModule的函数来完成VkShaderModule对象的创建
		//add: VkShaderModule createShaderModule(...) {...}
		//jmp: ~

		//着色器模块对象只在管线创建时需要，所以不需要将它定义为一个成员变量
		//我们直接将它作为一个局部变量定义在createGraphicsPipeline函数中就可以了
		VkShaderModule vertShaderModule;
		VkShaderModule fragShaderModule;
		//调用辅助函数创建着色器模块对象
		vertShaderModule = createShaderModule(vertShaderCode);
		fragShaderModule = createShaderModule(fragShaderCode);
		//我们需要在createGraphicsPipeline函数返回前，也就是createGraphicsPipelien函数尾部
		//清除创建的着色器模块对象

		//创建着色器阶段
		//VkShaderModule对象只是一个对着色器字节码的包装
		//我们还需要指定它们在管线处理的哪一阶段被使用
		//指定着色器阶段需要使用VkPipelineShaderStageCreateInfo结构体
		//我们首先在createGraphicsPipeline函数中
		//为顶点着色器填写VkPipelineShaderStageCreateInfo结构体信息
		VkPipelineShaderStageCreateInfo vertShaderStageInfo = {};
		vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
		//上面代码我们首先填写了sType成员变量
		//然后指定了着色器在管线的哪一阶段被使用
		//每个可编程阶段都有一个对应这一阶段的枚举值
		//我们使用这一枚举值指定着色器被使用的阶段
		vertShaderStageInfo.module = vertShaderModule;
		vertShaderStageInfo.pName = "main";
		//module成员变量用于指定阶段使用的着色器模块对象
		//pName成员变量用于指定阶段调用的着色器函数
		//我们可以通过使用不同pName在同一份着色器代码中实现所有需要的着色器
		//比如在同一份代码中实现多个片段着色器，然后通过不同的pName调用它们
		//但在本教程，我们使用main作为它的值

		//VkPipelineShaderStageCreateInfo还有一个可选的成员变量pSpecializationInfo
		//在这里，我们没有使用它，但这一成员变量非常值得我们在这里对它进行说明
		//我们可以通过这一成员变量指定着色器用到的常量
		//我们可以对同一个着色器模块对象指定不同的着色器常量用于管线创建
		//这使得编译器可以根据指定的着色器常量来消除一些条件分支
		//这比在渲染时，使用变量配置着色器带来的效率要高得多
		//如果不使用着色器常量，可以将pSpecializationInfo成员变量设置为nullptr

		//接下来写片段着色器的
		VkPipelineShaderStageCreateInfo fragShaderStageInfo = {};
		fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		fragShaderStageInfo.module = fragShaderModule;
		fragShaderStageInfo.pName = "main";

		//最后，我们定义包含上面定义的两个结构体的VkPipeShaderStageCreateInfo数组
		//我们会在之后使用这一数组在管线创建时引用这两个结构体

		VkPipelineShaderStageCreateInfo shaderStages[] = {
			vertShaderStageInfo,
			fragShaderStageInfo };
		//我们已经完成了管线的可编程阶段的设置接下来的章节，我们开始配置管线的固定功能阶段
		//end

		vkDestroyShaderModule(device, fragShaderModule, nullptr);
		vkDestroyShaderModule(device, vertShaderModule, nullptr);
	}

	VkShaderModule createShaderModule(const std::vector<char>& code) {
		//使用我们读取的着色器字节码数组作为参数来创建VkShaderModule对象
		//创建着色器模块非常简单
		//只需要通过VkShaderModuleCreateInfo结构体指定存储字节码的数组和数组长度即可
		//但需要注意一点，我们需要先将存储字节码的数组指针转换为const uint32_t*类型
		//来匹配结构体中的字节码指针变量类型
		//这里，我们使用C++的reinterpret_cast完成变量类型转换
		//此外，我们指定的指针指向的地址应该符合uint32_t变量类型的内存对齐方式
		//我们这里使用的std::vector，它的默认分配器分配的内存地址符合这一要求
		VkShaderModuleCreateInfo createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		createInfo.codeSize = code.size();
		createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());
		//接着我们调用vkCreateShaderModule函数来创建VkShaderModule对象
		VkShaderModule shaderModule;
		if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS) {
			throw std::runtime_error("failed to create shader module!");
		}
		//和之前调用其它创建Vulkan对象的函数相同
		//调用vkCreateShaderModule函数需要逻辑设备对象，指向要创建对象信息的结构体
		//可选的自定义分配器以及用于存储返回的创建的对象句柄的内存地址
		//调用vkCreateShaderModule函数后，我们就可以立即释放掉存储着色器字节码的数组内存

		//最后，不要忘记返回创建的着色器模块对象:
		return shaderModule;
		//jmp back to createGraphicsPipeline
	}
};

int shaderModulesmain() {
	//start: 着色器模块
	//和之前的一些图形API不同，Vulkan使用的着色器代码格式是一种叫做SPIR-V的字节码
	//这一字节码格式可以在Vulkan和OpenCL上使用
	//可以用它来编写图形和计算着色器
	//在本教程，我们将它用于编写图形管线的着色器

	//GPU厂商的编译器将字节码转换为原生代码的工作复杂度远远低于直接编译较高级的类C代码
	//过去的经验告诉我们使用类C代码，比如GLSL作为着色器代码
	//会因为不同GPU厂商对于代码的不同解释而造成大量问题
	//并且类C代码的编译器实现要比字节码编译器复杂的多，GPU厂商实现的编译器也极有可能存在错误
	//不同GPU厂商的实现差异巨大
	//而是用字节码格式，上述这些问题可以在很大程度上减少

	//虽然Vulkan使用字节码格式作为着色器代码
	//但这并不意味着我们要直接书写字节码来编写着色器
	//Khronos发布了一个独立于厂商的可以将GLSL代码转换为SPIR-V的字节码
	//我们可以在应用程序运行时调用这个编译器，动态生成SPIR-V字节码
	//但在本教程，我们没有这么做
	//这一百年一起已经被包含在了LunarG的Vulkan SDK中
	//编译器可执行文件名为glslangValidator.exe，不需要另外下载

	//GLSL是一个类C的着色器语言
	//使用GLSL编写的程序包含了一个main函数，这一函数完成具体的运算操作
	//GLSL使用全局变量进行输入输出，它包含了许多用于图形编程的特性
	//比如向量和矩阵支持，用于计算叉积的函数
	//用于矩阵与向量相乘的函数，用于计算反射向量的函数等等
	//GLSL中的向量类型叫做vec，后跟一个表示向量元素数的数字
	//比如，用于表示一个三维空间位置的向量的类型为vec3
	//GLSL允许我们访问向量的分量比如.x，也允许我们使用表达式来创建新的向量值
	//比如vec3(1.0, 2.0, 3.0).xy会返回一个vec2类型的值
	//向量构造器也可以被组合使用
	//比如可以使用vec3(vec2(1.0, 2.0), 3.0)生成一个vec3类型的值

	//之前的章节提到，我们需要编写顶点着色器和片段着色器才能完成在屏幕上绘制三角形的工作
	//接下来的两节的内容就是使用GLSL编写顶点着色器和片段着色器代码
	//然后使用编译器将它们转换为SPIR-V字节码

	//ps:要转到另外一个文件里面了
	//jmp: shader/main.shader

	//载入着色器
	//我们已经得到了SPIR-V格式的着色器字节码文件，现在需要，在应用程序中载入字节码文件
	//为了完成这项工作，我们首先编写一个用于载入二进制文件的辅助函数
	//add: #include<fstream>
	//add static std::vector<char> readFile(...) {...}
	//jmp: ~

	//jmp: createGraphicsPipeline()

	shaderModulesHelloTriagnleApplication app;

	try {
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}