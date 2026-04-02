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
#include <fstream>

static std::vector<char> readFile(const std::string& filename) {
	std::ifstream file(filename, std::ios::ate | std::ios::binary);

	if (!file.is_open()) {
		throw std::runtime_error("failed to open file!");
	}

	size_t fileSize = (size_t)file.tellg();
	std::vector<char> buffer(fileSize);

	file.seekg(0);
	file.read(buffer.data(), fileSize);

	file.close();

	return buffer;
}

class helloTriangleHelloTriagnleApplication {
public:
	void run() {
		initWindow();
		initVulkan();
		mainLoop();
		cleanup();
	}
private:
	uint32_t MAX_FRAMES_IN_FLIGHT;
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
	std::vector<VkFramebuffer> swapChainFramebuffers;

	VkRenderPass renderPass;
	VkPipelineLayout pipelineLayout;
	VkPipeline graphicsPipeline;
	VkCommandPool commandPool;
	std::vector<VkCommandBuffer> commandBuffers;

	std::vector<VkSemaphore> imageAvailableSemaphores;
	std::vector<VkSemaphore> renderFinishedSemaphores;
	std::vector<VkFence> inFlightFences;
	size_t currentFrame = 0;

	void initVulkan() {
		createInstance();
		setupDebugCallback();
		createSurface();
		pickPhysicalDevice();
		createLogicalDevice();
		createSwapChain();
		createImageViews();
		createRenderPass();
		createGraphicsPipeline();
		createFramebuffers();
		createCommandPool();
		createCommandBuffers();
		createSyncObjects();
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
			drawFrame();
		}

		//add
		vkDeviceWaitIdle(device);
	}
	void cleanup() {

		if (enableValidationLayers) {
			DestroyDebugUtilsMessengerEXT(instance, callback, nullptr);
		}

		for (auto framebuffer : swapChainFramebuffers) {
			vkDestroyFramebuffer(device, framebuffer, nullptr);
		}

		for (auto imageView : swapChainImageViews) {
			vkDestroyImageView(device, imageView, nullptr);
		}

		vkDestroySwapchainKHR(device, swapChain, nullptr);

		vkDestroyPipeline(device, graphicsPipeline, nullptr);

		vkDestroyPipelineLayout(device, pipelineLayout, nullptr);

		vkDestroyRenderPass(device, renderPass, nullptr);

		vkDestroyCommandPool(device, commandPool, nullptr);
		//add
		//vkDestroySemaphore(device, imageAvailableSemaphore, nullptr);
		//vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
		for (size_t i = 0;i < MAX_FRAMES_IN_FLIGHT;++i) {
			vkDestroySemaphore(device, imageAvailableSemaphores[i], nullptr);
			vkDestroySemaphore(device, renderFinishedSemaphores[i], nullptr);
			vkDestroyFence(device, inFlightFences[i], nullptr);
		}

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

	static void DestroyDebugUtilsMessengerEXT(
		VkInstance instance,
		VkDebugUtilsMessengerEXT callback,
		const VkAllocationCallbacks* pAllocator) {
		auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)
			vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
		if (func != nullptr) {
			func(instance, callback, pAllocator);
		}
		else {
			throw std::runtime_error("failed to get function pointer for vkDestroyDebugUtilsMessengerEXT!");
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

		MAX_FRAMES_IN_FLIGHT = static_cast<uint32_t>(swapChainImages.size());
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
		auto vertShaderCode = readFile("shaders/vert.spv");
		auto fragShaderCode = readFile("shaders/frag.spv");
		//注意这里是实际文件夹关系，而不是VS的项目结构关系
		VkShaderModule vertShaderModule;
		VkShaderModule fragShaderModule;

		vertShaderModule = createShaderModule(vertShaderCode);
		fragShaderModule = createShaderModule(fragShaderCode);

		VkPipelineShaderStageCreateInfo vertShaderStageInfo = {};
		vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
		vertShaderStageInfo.module = vertShaderModule;
		vertShaderStageInfo.pName = "main";

		VkPipelineShaderStageCreateInfo fragShaderStageInfo = {};
		fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		fragShaderStageInfo.module = fragShaderModule;
		fragShaderStageInfo.pName = "main";

		VkPipelineShaderStageCreateInfo shaderStages[] = {
			vertShaderStageInfo,
			fragShaderStageInfo };

		VkPipelineVertexInputStateCreateInfo vertexInputInfo = {};
		vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		vertexInputInfo.vertexBindingDescriptionCount = 0;
		vertexInputInfo.pVertexBindingDescriptions = nullptr;
		vertexInputInfo.vertexAttributeDescriptionCount = 0;
		vertexInputInfo.pVertexAttributeDescriptions = nullptr;

		VkPipelineInputAssemblyStateCreateInfo inputAssembly = {};
		inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		inputAssembly.primitiveRestartEnable = VK_FALSE;

		VkViewport viewport = {};
		viewport.x = 0.0f;
		viewport.y = 0.0f;
		viewport.width = (float)swapChainExtent.width;
		viewport.height = (float)swapChainExtent.height;
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;

		VkRect2D scissor = {};
		scissor.offset = { 0,0 };
		scissor.extent = swapChainExtent;

		VkPipelineViewportStateCreateInfo viewportState = {};
		viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewportState.viewportCount = 1;
		viewportState.pViewports = &viewport;
		viewportState.scissorCount = 1;
		viewportState.pScissors = &scissor;

		VkPipelineRasterizationStateCreateInfo rasterizer = {};
		rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterizer.depthClampEnable = VK_FALSE;

		rasterizer.rasterizerDiscardEnable = VK_FALSE;

		rasterizer.polygonMode = VK_POLYGON_MODE_FILL;

		rasterizer.lineWidth = 1.0f;

		rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
		rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;

		rasterizer.depthBiasEnable = VK_FALSE;
		rasterizer.depthBiasConstantFactor = 0.0f; //Optional
		rasterizer.depthBiasClamp = 0.0f; //Optional
		rasterizer.depthBiasSlopeFactor = 0.0f; //Optional

		VkPipelineMultisampleStateCreateInfo multisampling = {};
		multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisampling.sampleShadingEnable = VK_FALSE;
		multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
		multisampling.minSampleShading = 1.0f; //Optional
		multisampling.pSampleMask = nullptr; //Optional
		multisampling.alphaToCoverageEnable = VK_FALSE; //Optional
		multisampling.alphaToOneEnable = VK_FALSE; //Optional

		VkPipelineColorBlendAttachmentState colorBlendAttachment = {};
		colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
		colorBlendAttachment.blendEnable = VK_FALSE;
		colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE; // Optional
		colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO; // Optional
		colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD; // Optional
		colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; // Optional
		colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; // Optional
		colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD; // Optional

		VkPipelineColorBlendStateCreateInfo colorBlending = {};
		colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		colorBlending.logicOpEnable = VK_FALSE;

		colorBlending.logicOp = VK_LOGIC_OP_COPY; // Optional
		colorBlending.attachmentCount = 1;
		colorBlending.pAttachments = &colorBlendAttachment;

		colorBlending.blendConstants[0] = 0.0f; // Optional
		colorBlending.blendConstants[1] = 0.0f; // Optional
		colorBlending.blendConstants[2] = 0.0f; // Optional
		colorBlending.blendConstants[3] = 0.0f; // Optional

		VkDynamicState dynamicStates[] = {
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_LINE_WIDTH };

		VkPipelineDynamicStateCreateInfo dynamicState = {};
		dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;

		dynamicState.dynamicStateCount = 0;
		dynamicState.pDynamicStates = nullptr;

		VkPipelineLayoutCreateInfo pipelineLayoutInfo = {};
		pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineLayoutInfo.setLayoutCount = 0; //Optional
		pipelineLayoutInfo.pSetLayouts = nullptr; //Optional
		pipelineLayoutInfo.pushConstantRangeCount = 0; //Optional
		pipelineLayoutInfo.pPushConstantRanges = nullptr; //Optional

		if (vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS) {
			throw std::runtime_error("failed to create pipeline layout!");
		}

		VkGraphicsPipelineCreateInfo pipelineInfo = {};
		pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		pipelineInfo.stageCount = 2;
		pipelineInfo.pStages = shaderStages;

		pipelineInfo.pVertexInputState = &vertexInputInfo;
		pipelineInfo.pInputAssemblyState = &inputAssembly;
		pipelineInfo.pViewportState = &viewportState;
		pipelineInfo.pRasterizationState = &rasterizer;
		pipelineInfo.pMultisampleState = &multisampling;
		pipelineInfo.pDepthStencilState = nullptr; //Optional
		pipelineInfo.pColorBlendState = &colorBlending;
		pipelineInfo.pDynamicState = nullptr; //Optional

		pipelineInfo.layout = pipelineLayout;

		pipelineInfo.renderPass = renderPass;
		pipelineInfo.subpass = 0;

		pipelineInfo.basePipelineHandle = VK_NULL_HANDLE; //Optional
		pipelineInfo.basePipelineIndex = -1; //Optional

		if (vkCreateGraphicsPipelines(
			device,
			VK_NULL_HANDLE,
			1,
			&pipelineInfo,
			nullptr,
			&graphicsPipeline) != VK_SUCCESS) {
			throw std::runtime_error("failed to create graphics pipeline!");
		}

		vkDestroyShaderModule(device, fragShaderModule, nullptr);
		vkDestroyShaderModule(device, vertShaderModule, nullptr);
	}

	VkShaderModule createShaderModule(const std::vector<char>& code) {
		VkShaderModuleCreateInfo createInfo = {};
		createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		createInfo.codeSize = code.size();
		createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

		VkShaderModule shaderModule;
		if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS) {
			throw std::runtime_error("failed to create shader module!");
		}

		return shaderModule;
	}

	void createRenderPass() {
		VkAttachmentDescription colorAttachment = {};
		colorAttachment.format = swapChainImageFormat;
		colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;

		colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

		colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;

		colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

		VkAttachmentReference colorAttachmentRef = {};
		colorAttachmentRef.attachment = 0;
		colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		VkSubpassDescription subpass = {};
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;

		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &colorAttachmentRef;

		VkRenderPassCreateInfo renderPassInfo = {};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		renderPassInfo.attachmentCount = 1;
		renderPassInfo.pAttachments = &colorAttachment;
		renderPassInfo.subpassCount = 1;
		renderPassInfo.pSubpasses = &subpass;

		//add
		VkSubpassDependency dependency = {};
		dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
		dependency.dstSubpass = 0;
		//srcSubpass和dstSubpass成员变量用于指定
		//源子流程即被依赖的索引和目标子流程即依赖源子流程的索引
		//VK_SUBPASS_EXTERNAL用来指定我们之前提到的隐含的子流程
		//对srcSubpass成员变量使用表示渲染流程开始前的子流程
		//对dstSubpass成员变量使用表示渲染流程结束后的子流程
		//这里使用的索引0是我们之前创建的子流程的索引
		//为了避免出现循环依赖，我们给dstSubpass设置的值必须始终大于srcSubpass
		dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dependency.srcAccessMask = 0;
		//srcStageMask和srcAccessMask成员变量用于指定
		//需要等待的管线阶段和子流程将进行的操作类型
		//我们需要等待交换链结束对图像的读取才能对图像进行访问操作
		//也就是等待颜色附着输出这一管线阶段
		dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT
			| VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
		//dstStageMask和dstAccessMask成员变量用于指定
		//需要等待的管线阶段和子流程将进行的操作类型
		//在这里，我们的设置为等待颜色附着的输出阶段，
		//子流程将会进行颜色附着的读写操作
		//这样设置后，图像布局变换直到必要时才会进行：也就是当我们开始写入颜色数据时

		//srcStageMask：定义源端在哪个管线阶段产生需要同步的结果。
		//srcAccessMask：定义源端具体哪些内存访问（读 / 写）需要完成。
		//dstStageMask：定义目标端在哪个管线阶段需要等待源端完成。
		//dstAccessMask：定义目标端具体哪些内存访问需要看到源端的结果。

		renderPassInfo.dependencyCount = 1;
		renderPassInfo.pDependencies = &dependency;
		//VkRenderPassCreateInfo结构体的
		//dependencyCount和pDependencies成员变量用于指定渲染流程使用的依赖信息
		//jmp back

		if (vkCreateRenderPass(device, &renderPassInfo, nullptr, &renderPass) != VK_SUCCESS) {
			throw std::runtime_error("failed to create render pass!");
		}
	}


	void createFramebuffers() {
		swapChainFramebuffers.resize(swapChainImageViews.size());

		for (size_t i = 0; i < swapChainImageViews.size(); ++i) {
			VkImageView attachments[] = {
				swapChainImageViews[i]
			};

			VkFramebufferCreateInfo framebufferInfo = {};
			framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			framebufferInfo.renderPass = renderPass;
			framebufferInfo.attachmentCount = 1;
			framebufferInfo.pAttachments = attachments;
			framebufferInfo.width = swapChainExtent.width;
			framebufferInfo.height = swapChainExtent.height;
			framebufferInfo.layers = 1;

			if (vkCreateFramebuffer(device, &framebufferInfo, nullptr, &swapChainFramebuffers[i]) != VK_SUCCESS) {
				throw std::runtime_error("failed to create framebuffer!");
			}
		}
	}


	void createCommandPool() {
		QueueFamilyIndices queueFamilyIndices = findQueueFamilies(physicalDevice);

		VkCommandPoolCreateInfo poolInfo = {};
		poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily;
		poolInfo.flags = 0; //Optional

		if (vkCreateCommandPool(device, &poolInfo, nullptr, &commandPool) != VK_SUCCESS) {
			throw std::runtime_error("failed to create command pool!");
		}
	}

	void createCommandBuffers() {
		commandBuffers.resize(swapChainFramebuffers.size());

		VkCommandBufferAllocateInfo allocInfo = {};
		allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.commandPool = commandPool;
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount = (uint32_t)commandBuffers.size();

		if (vkAllocateCommandBuffers(device, &allocInfo, commandBuffers.data()) != VK_SUCCESS) {
			throw std::runtime_error("failed to allocate command buffers!");
		}

		for (size_t i = 0; i < commandBuffers.size(); ++i) {
			VkCommandBufferBeginInfo beginInfo = {};
			beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
			beginInfo.flags = VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT;
			beginInfo.pInheritanceInfo = nullptr; // Optional

			if (vkBeginCommandBuffer(commandBuffers[i], &beginInfo) != VK_SUCCESS) {
				throw std::runtime_error("failed to begin recording command buffer!");
			}

			VkRenderPassBeginInfo renderPassInfo = {};
			renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
			renderPassInfo.renderPass = renderPass;
			renderPassInfo.framebuffer = swapChainFramebuffers[i];

			renderPassInfo.renderArea.offset = { 0,0 };
			renderPassInfo.renderArea.extent = swapChainExtent;

			VkClearValue clearColor = { 0.0f, 0.0f, 0.0f, 1.0f };
			renderPassInfo.clearValueCount = 1;
			renderPassInfo.pClearValues = &clearColor;

			vkCmdBeginRenderPass(commandBuffers[i], &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

			vkCmdBindPipeline(
				commandBuffers[i],
				VK_PIPELINE_BIND_POINT_GRAPHICS,
				graphicsPipeline);

			vkCmdDraw(commandBuffers[i], 3, 1, 0, 0);

			vkCmdEndRenderPass(commandBuffers[i]);

			if (vkEndCommandBuffer(commandBuffers[i]) != VK_SUCCESS) {
				throw std::runtime_error("failed to record command buffer!");
			}
		}
	}


	void drawFrame() {
		vkWaitForFences(device, 1, &inFlightFences[currentFrame], VK_TRUE,
			std::numeric_limits<uint64_t>::max());
		vkResetFences(device, 1, &inFlightFences[currentFrame]);
		//vkWaitForFences函数可以用来等待一组栅栏(fence)中的一个或全部栅栏(fence)发出信号
		//上面代码中我们对它使用的VK_TRUE参数用来指定它等待所有在数组中指定的栅栏(fence)
		//我们现在只有一个栅栏(fence)需要等待，所以不使用VK_TRUE也是可以的
		//和vkAcquireNextImageKHR函数一样
		//vkWaitForFences函数也有一个超时参数
		//和信号量不同，等待栅栏发出信号后
		//我们需要调用vkResetFences函数手动将栅栏(fence)重置为未发出信号的状态


		//我们编写的drawFrame函数用于执行下面的操作:
		//1.从交换链获取一张图像
		//2.对帧缓冲附着执行指令缓冲中的渲染指令
		//3.返回渲染后的图像到交换链进行呈现操作
		//上面的操作每一个都是通过一个函数调用设置的
		//但每个操作的实际执行却是异步进行的
		//函数调用会在操作实际结束前返回
		//并且操作的实际执行顺序也是不确定的
		//而我们需要操作的执行能按照一定的顺序
		//所以就需要进行同步操作
		//有两种用于同步交换链事件的方式: 栅栏(fence)和信号量(semaphore)
		//它们都可以完成同步操作

		//fence和semaphore的不同之处是
		//我们可以通过调用vkWaitForFences函数查询fence状态
		//但不能查询信号量的状态
		//通常我们使用fence来对应用程序本身和渲染操作进行同步
		//使用semaphore来对一个指令队列内的操作或多个不同指令队列的操作进行同步
		//这里我们想要同步指令队列中的绘制操作和呈现操作
		//显然semaphore更加合适

		//信号量
		//在这里，我们需要两个信号量，一个信号量发出图像已经被获取，可以开始渲染的信号
		//一个信号量发出渲染已经结束，可以开始呈现的信号
		//我们添加了两个信号量对象作为成员变量
		//add: VkSemaphore imageAvailableSemaphore;
		//add: VkSemaphore renderFinishedSemaphore;

		//添加createSemaphore函数用于创建上面这两个信号量对象
		//add: createSemaphores
		//jmp: ~

		//从交换链获取图像
		//之前提到，我们在drawFrame函数中进行的第一个操作是从交换链获取一张图像
		//这可以通过调用vkAcquireNextImageKHR函数完成
		//可以看到vkAcquireNextImageKHR函数的函数名带有一个KHR后缀
		//这是因为交换链是一个扩展特性，所以与它相关的操作都会有KHR这一扩展后缀
		uint32_t imageIndex;
		vkAcquireNextImageKHR(device, swapChain,
			std::numeric_limits<uint64_t>::max(),
			imageAvailableSemaphores[currentFrame], VK_NULL_HANDLE, &imageIndex);
		//vkAcquireNextImageKHR函数的第一个参数是使用的逻辑设备对象
		//第二个参数是我们要获取图像的交换链，第三个参数是图像获取的超时时间
		//我们可以通过使用无符号64位整型所能表示的最大整数来禁用图像获取超时
		//接下来的两个函数参数用于指定图像可用后通知的同步对象
		//可以指定一个信号量对象或栅栏对象，或是同时指定信号量和栅栏对象进行同步操作
		//在这里，我们指定了一个叫做imageAvailableSemaphore的信号量对象

		//vkAcquireNextImageKHR函数的最后一个参数用于输出可用的交换链图像的索引
		//我们使用这个索引来引用我们的swapChainImages数组中的VkImage对象
		//并使用这一索引来提交对应的指令缓冲

		//提交指令缓冲
		//我们通过VkSubmitInfo结构体来提交信息给指令队列
		VkSubmitInfo submitInfo = {};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

		VkSemaphore waitSemaphores[] = { imageAvailableSemaphores[currentFrame] };
		VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
		submitInfo.waitSemaphoreCount = 1;
		submitInfo.pWaitSemaphores = waitSemaphores;
		submitInfo.pWaitDstStageMask = waitStages;
		//VkSubmitInfo结构体的waitSemaphoreCount、pWaitSemaphores
		//和pWaitDstStageMask成员变量用于指定队列开始执行前需要等待的信号量
		//以及需要等待的管线阶段
		//这里，我们需要写入颜色数据到图像
		//所以我们指定等待图像管线到达可以写入颜色附着的管线阶段
		//waitStages数组中的条目和pWaitSemaphores中相同索引的信号量是相对应的
		//也就是waitStages在stage发生前等待对应索引的waitSemaphores
		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &commandBuffers[imageIndex];
		//commandBufferCount和pCommandBuffers成员变量用于指定实际被提交执行的指令缓冲对象
		//之前提到，我们应该提交和我们刚刚获取的交换链图像相对应的指令缓冲对象
		VkSemaphore signalSemaphores[] = { renderFinishedSemaphores[currentFrame] };
		submitInfo.signalSemaphoreCount = 1;
		submitInfo.pSignalSemaphores = signalSemaphores;
		//signalSemaphoreCount和pSignalSemaphores成员变量用于
		//指定在指令缓冲执行结束后发出信号的信号量对象
		//在这里，我们使用renderFinishedSemaphore信号量对象在指令缓冲执行结束后发出信号
		if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, inFlightFences[currentFrame]) != VK_SUCCESS) {
			throw std::runtime_error("failed to submit draw command buffer!");
		}
		//现在我们可以调用vkQueueSubmit函数提交指令缓冲给图形指令队列
		//vkQueueSubmit函数使用vkQueueSubmit结构体数组作为参数
		//可以同时大批量提交数据
		//vkQueueSubmit函数的最后一个参数是一个可选的栅栏对象
		//可以用它同步提交的指令缓冲执行结束后要进行的操作
		//在这里，我们使用信号量进行同步，没有使用它，将其设置为VK_NULL_HANDLE

		//子流程依赖
		//渲染流程的子流程会自动进行图像布局变换
		//这一变换过程由子流程的依赖所决定
		//子流程的依赖包括子流程之间的内存和执行的依赖关系
		//虽然我们现在只使用了一个子流程
		//但子流程执行之前和子流程执行之后的操作也被算作隐含的子流程

		//在渲染流程开始和结束时会自动进行图像布局变换
		//但在渲染流程开始时进行的自动变换的时机和我们的需求不符
		//变换发生在管线开始时，但那时我们可能还没有获取到交换链图像
		//有两种方式可以解决这个问题
		//一个是设置imageAvailableSemaphore信号量的waitStages为
		//VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT
		//确保渲染流程在我们获取交换链图像之前不会开始
		//一个是设置渲染流程等待VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT管线阶段
		//在这里，为了让读者能够了解子流程依赖如何控制图像布局变换，我们使用第二种方式

		//配置子流程依赖需要使用VkSubpassDependency结构体
		//让我们在createRenderPass函数添加代码
		//jmp: ~

		//呈现
		//渲染操作执行后，我们需要将渲染啊的图像返回给交换链进行呈现操作
		//我们在drawFrame函数的尾部通过VkPresentInfoKHR结构体来配置呈现信息
		VkPresentInfoKHR presentInfo = {};
		presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

		presentInfo.waitSemaphoreCount = 1;
		presentInfo.pWaitSemaphores = signalSemaphores;
		//waitSemaphoreCount和pWaitSemaphores成员变量用于指定开始呈现操作
		//所需要等待的信号量
		VkSwapchainKHR swapChains[] = { swapChain };
		presentInfo.swapchainCount = 1;
		presentInfo.pSwapchains = swapChains;
		presentInfo.pImageIndices = &imageIndex;
		//接着，我们指定了用于呈现图像的交换链，以及需要呈现的图像在交换链中的索引
		presentInfo.pResults = nullptr;
		//我们可以通过pResults成员变量获取每个交换链的呈现操作是否成功的信息
		//在这里，由于我们只使用了一个交换链
		//可以直接使用呈现函数的返回值来判断呈现操作是否成功，没有必要使用pResults
		vkQueuePresentKHR(presentQueue, &presentInfo);
		//调用vkQueuePresentKHR函数可以请求交换链进行图像呈现操作
		//在下一章节，我们会对vkAcquireNextImageKHR函数和
		//vkQueuePresentKHR函数添加错误处理的代码，应对调用它们失败后的情况

		//现在如果编译运行程序，当我们关闭应用程序窗口时，我们的程序直接就奔溃了
		//如果开启了校验层，我们可以从控制台窗口看到调试回调函数打印的错误信息
		//实际上我这里错误信息一堆
		//不仅是关闭的时候
		//而且还有内存泄露
		//但是没有崩溃就是了
		/*
		validation layer:vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html#VUID-vkAcquireNextImageKHR-semaphore-01779)
validation layer:vkQueueSubmit(): pSubmits[0].pSignalSemaphores[0] (VkSemaphore 0x140000000014) is being signaled by VkQueue 0x215fde0f0b0, but it may still be in use by VkSwapchainKHR 0x30000000003.
Most recently acquired image indices: [0], 1.
(Brackets mark the last use of VkSemaphore 0x140000000014 in a presentation operation.)
Swapchain image 0 was presented but was not re-acquired, so VkSemaphore 0x140000000014 may still be in use and cannot be safely reused with image index 1.
Vulkan insight: See https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html for details on swapchain semaphore reuse. Examples of possible approaches:
   a) Use a separate semaphore per swapchain image. Index these semaphores using the index of the acquired image.
   b) Consider the VK_KHR_swapchain_maintenance1 extension. It allows using a VkFence with the presentation operation.
The Vulkan spec states: Each binary semaphore element of the pSignalSemaphores member of any element of pSubmits must be unsignaled when the semaphore signal operation it defines is executed on the device (https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html#VUID-vkQueueSubmit-pSignalSemaphores-00067)
validation layer:vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html#VUID-vkAcquireNextImageKHR-semaphore-01779)
validation layer:vkQueueSubmit(): pSubmits[0].pSignalSemaphores[0] (VkSemaphore 0x140000000014) is being signaled by VkQueue 0x215fde0f0b0, but it may still be in use by VkSwapchainKHR 0x30000000003.
Most recently acquired image indices: 0, [1], 2.
(Brackets mark the last use of VkSemaphore 0x140000000014 in a presentation operation.)
Swapchain image 1 was presented but was not re-acquired, so VkSemaphore 0x140000000014 may still be in use and cannot be safely reused with image index 2.
Vulkan insight: See https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html for details on swapchain semaphore reuse. Examples of possible approaches:
   a) Use a separate semaphore per swapchain image. Index these semaphores using the index of the acquired image.
   b) Consider the VK_KHR_swapchain_maintenance1 extension. It allows using a VkFence with the presentation operation.
The Vulkan spec states: Each binary semaphore element of the pSignalSemaphores member of any element of pSubmits must be unsignaled when the semaphore signal operation it defines is executed on the device (https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html#VUID-vkQueueSubmit-pSignalSemaphores-00067)
validation layer:vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html#VUID-vkAcquireNextImageKHR-semaphore-01779)
validation layer:vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html#VUID-vkAcquireNextImageKHR-semaphore-01779)
validation layer:vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html#VUID-vkAcquireNextImageKHR-semaphore-01779)
validation layer:vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html#VUID-vkAcquireNextImageKHR-semaphore-01779)
validation layer:vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html#VUID-vkAcquireNextImageKHR-semaphore-01779)
validation layer:vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html#VUID-vkAcquireNextImageKHR-semaphore-01779)
validation layer:vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html#VUID-vkAcquireNextImageKHR-semaphore-01779)
validation layer:(Warning - This VUID has now been reported 10 times, which is the duplicate_message_limit value, this will be the last time reporting it).
vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html#VUID-vkAcquireNextImageKHR-semaphore-01779)
Validation Error: [ VUID-vkDestroyFramebuffer-framebuffer-00892 ] | MessageID = 0xdb308312
vkDestroyFramebuffer(): can't be called on VkFramebuffer 0xf000000000f that is currently in use by VkCommandBuffer 0x215fe2cb620.
The Vulkan spec states: All submitted commands that refer to framebuffer must have completed execution (https://docs.vulkan.org/spec/latest/chapters/renderpass.html#VUID-vkDestroyFramebuffer-framebuffer-00892)

Validation Error: [ VUID-vkDestroyFramebuffer-framebuffer-00892 ] | MessageID = 0xdb308312
vkDestroyFramebuffer(): can't be called on VkFramebuffer 0x100000000010 that is currently in use by VkCommandBuffer 0x215fe2ccfd0.
The Vulkan spec states: All submitted commands that refer to framebuffer must have completed execution (https://docs.vulkan.org/spec/latest/chapters/renderpass.html#VUID-vkDestroyFramebuffer-framebuffer-00892)

Validation Error: [ VUID-vkDestroyFramebuffer-framebuffer-00892 ] | MessageID = 0xdb308312
vkDestroyFramebuffer(): can't be called on VkFramebuffer 0x110000000011 that is currently in use by VkCommandBuffer 0x215fe2d0b30.
The Vulkan spec states: All submitted commands that refer to framebuffer must have completed execution (https://docs.vulkan.org/spec/latest/chapters/renderpass.html#VUID-vkDestroyFramebuffer-framebuffer-00892)

Validation Error: [ VUID-vkDestroyPipeline-pipeline-00765 ] | MessageID = 0x6bdce5fd
vkDestroyPipeline(): can't be called on VkPipeline 0xe000000000e that is currently in use by VkCommandBuffer 0x215fe2ccfd0.
The Vulkan spec states: All submitted commands that refer to pipeline must have completed execution (https://docs.vulkan.org/spec/latest/chapters/pipelines.html#VUID-vkDestroyPipeline-pipeline-00765)

Validation Error: [ VUID-vkDestroyRenderPass-renderPass-00873 ] | MessageID = 0x473619ad
vkDestroyRenderPass(): can't be called on VkRenderPass 0xa000000000a that is currently in use by VkCommandBuffer 0x215fe2ccfd0.
The Vulkan spec states: All submitted commands that refer to renderPass must have completed execution (https://docs.vulkan.org/spec/latest/chapters/renderpass.html#VUID-vkDestroyRenderPass-renderPass-00873)

Validation Error: [ VUID-vkDestroyCommandPool-commandPool-00041 ] | MessageID = 0xad474cda
vkDestroyCommandPool(): (VkCommandBuffer 0x215fe2ccfd0) is in use.
The Vulkan spec states: All VkCommandBuffer objects allocated from commandPool must not be in the pending state (https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html#VUID-vkDestroyCommandPool-commandPool-00041)
Objects: 2
	[0] VkCommandBuffer 0x215fe2ccfd0
	[1] VkCommandPool 0x120000000012

Validation Error: [ VUID-vkDestroyCommandPool-commandPool-00041 ] | MessageID = 0xad474cda
vkDestroyCommandPool(): (VkCommandBuffer 0x215fe2cb620) is in use.
The Vulkan spec states: All VkCommandBuffer objects allocated from commandPool must not be in the pending state (https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html#VUID-vkDestroyCommandPool-commandPool-00041)
Objects: 2
	[0] VkCommandBuffer 0x215fe2cb620
	[1] VkCommandPool 0x120000000012

Validation Error: [ VUID-vkDestroyCommandPool-commandPool-00041 ] | MessageID = 0xad474cda
vkDestroyCommandPool(): (VkCommandBuffer 0x215fe2d0b30) is in use.
The Vulkan spec states: All VkCommandBuffer objects allocated from commandPool must not be in the pending state (https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html#VUID-vkDestroyCommandPool-commandPool-00041)
Objects: 2
	[0] VkCommandBuffer 0x215fe2d0b30
	[1] VkCommandPool 0x120000000012

Validation Error: [ VUID-vkDestroySemaphore-semaphore-05149 ] | MessageID = 0x93e24db1
vkDestroySemaphore(): can't be called on VkSemaphore 0x130000000013 that is currently in use by VkQueue 0x215fde0f0b0.
The Vulkan spec states: All submitted batches that refer to semaphore must have completed execution (https://docs.vulkan.org/spec/latest/chapters/synchronization.html#VUID-vkDestroySemaphore-semaphore-05149)

Validation Error: [ VUID-vkDestroySemaphore-semaphore-05149 ] | MessageID = 0x93e24db1
vkDestroySemaphore(): can't be called on VkSemaphore 0x140000000014 that is currently in use by VkQueue 0x215fde0f0b0.
The Vulkan spec states: All submitted batches that refer to semaphore must have completed execution (https://docs.vulkan.org/spec/latest/chapters/synchronization.html#VUID-vkDestroySemaphore-semaphore-05149)
		*/

		//造成这一问题的原因是drawFrame函数中的操作是异步执行的
		//这意味着我们关闭应用程序窗口跳出主循环时
		//绘制操作和呈现操作可能仍在继续执行，这与我们紧接着进行的清除操作也是冲突的

		//我们应该等待逻辑设备的操作结束执行才能销毁窗口
		//add: mainLoop() ...
		//我们可以使用vkQueueWaitIdle函数等待一个特定指令队列结束执行
		//现在再次编译运行程序，关闭应用程序窗口就不会造成程序直接崩溃了

		//没有关闭的时候的报错了
		//但是运行时好像还有信息量被复用的事情，这个后面好像会解决
		//下一节了

		//多帧并行渲染
		//如果读者开启校验层后运行程序，观察应用程序的内存使用情况
		//可以发现我们的应用程序的内存使用量一直在慢慢增加
		//这是由于我们的drawFrame函数以很快地速度提交指令
		//但却没有在下一次指令提交时检查上一次提交的指令是否已经执行结束
		//也就是说CPU提交指令快过GPU对指令的处理速度
		//造成GPU需要处理的指令大量堆积
		//更糟糕的是这种情况下
		//我们实际上对多个帧同时使用了相同的imageAvailableSemaphore和
		//renderFinishedSemaphore信号量
		//最简单的解决上面这一问题的方法是使用vkQueueWaitIdle函数来
		//等待上一次提交的指令结束执行，再提交下一帧的指令：
		//void drawFrame() {
		//	...
		//
		//	vkQueuePresentKHR(presentQueue, &presentInfo);
		//
		//	vkQueueWaitIdle(presentQueue);
		//}
		//

		//但这样做，是对GPU计算资源的大大浪费
		//图形管线可能大部分时间都处于空闲状态
		//为了充分利用GPU的计算资源，现在我们扩展我们的应用程序
		//让它可以同时渲染多帧

		//首先，我们在源代码的头部添加一个常量来定义可以同时并行处理的帧数：
		//const int MAX_FRAMES_IN_FLIGHT = 2;
		//为了避免同步干扰，我们为每一帧创建属于它们自己的信号量：
		//change imageAvailableSemaphore to vector
		//renderFinishedSemaphore同理
		//然后重新修改逻辑
		//到createSemaphores里面
		//jpm: ~
		//然后到cleanup里
		//jpm: ~
		//我们添加一个叫做currentFrame的变量来追踪当前渲染的是哪一帧
		//之后，我们通过这一变量来选择当前帧应该使用的信号量：
		//size_t currentFrame = 0;
		//修改drawFrame，使用正确的信号量对象
		//就是改成currentFrame

		//最后不要忘记更新currentFrame变量
		currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
		//上面代码，我们使用模运算(%)来使currentFrame变量的值
		//在0到MAX_FRAMES_IN_FLIGHT-1之间进行循环

		//我们还需要使用栅栏(fence)来进行CPU和GPU之间的同步
		//来防止有超过MAX_FRAMES_IN_FLIGHT帧的指令同时被提交执行
		//栅栏(fence)和信号量(semaphore)类似
		//可以用来发出信号和等待信号
		//我们为每一帧创建一个VkFence对象：
		//std::vector<VkFence> inFlightFences;
		//然后改createSemaphores为createSyncObjects来在一个函数中创建所有同步对象
		//jmp: ~
		//然后是cleanup中清除VkFence
		//jmp: ~

		//修改drawFrame函数使用我们创建的栅栏(fence)对象进行同步
		//vkQueueSubmit函数有一个可选的参数可以用来
		//指定在指令缓冲执行结束后需要发起信号的栅栏(fence)对象
		//我们通过它来发起一帧结束执行的信号
		//vkQueueSubmit fence那里填上inFlightFences[currentFrame]

		//现在需要我们修改drawFrame函数来等待我们当前帧所使用的指令缓冲结束执行
		//放在开头

		//现在编译运行程序，读者可能会感到奇怪
		//应用程序没有呈现出我们渲染的三角形
		//启用校验层后运行程序，我们在控制台窗口看到下面这样的信息：
		//不是我直接窗口卡死了，校验层也没信息
		//信息是:
		//validation layer: Object: 0x14 (Type *或者- 7) |
		//vkWaitForFences called for fence 0x14 which
		//has not been submitted on a Queue....什么的
		//or during acquire next image.
		//出现这一问题的原因是
		//默认情况下，栅栏(fence)对象在创建后是未发出信号的状态
		//这就意味着如果我们没有在vkWaitForFences函数调用之前发出栅栏(fence)信号
		//vkWaitForFences函数调用将会一直处于等待状态
		//我们可以在创建栅栏(fence)对象时，设置它的初始状态为已发出信号来解决这一问题：
		//add createSyncObjects ...
		//fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		//现在可以重新编译运行程序，内存泄漏问题应该已经不见了！
		//我们已经通过同步机制确保不会有超过我们设定数量的帧会被异步执行
		//对于其它需要同步的地方，比如cleanup函数
		//使用vkDeviceWaitIdle函数的效果也足够好，不需要使用栅栏或信号量

		//但是说我还是报错了
		/*
		validation layer:vkQueueSubmit(): pSubmits[0].pSignalSemaphores[0] (VkSemaphore 0x140000000014) is being signaled by VkQueue 0x26ccc498f90, but it may still be in use by VkSwapchainKHR 0x30000000003.
Most recently acquired image indices: [0], 1, 2.
(Brackets mark the last use of VkSemaphore 0x140000000014 in a presentation operation.)
Swapchain image 0 was presented but was not re-acquired, so VkSemaphore 0x140000000014 may still be in use and cannot be safely reused with image index 2.
Vulkan insight: See https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html for details on swapchain semaphore reuse. Examples of possible approaches:
   a) Use a separate semaphore per swapchain image. Index these semaphores using the index of the acquired image.
   b) Consider the VK_KHR_swapchain_maintenance1 extension. It allows using a VkFence with the presentation operation.
The Vulkan spec states: Each binary semaphore element of the pSignalSemaphores member of any element of pSubmits must be unsignaled when the semaphore signal operation it defines is executed on the device (https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html#VUID-vkQueueSubmit-pSignalSemaphores-00067)
validation layer:vkQueueSubmit(): pSubmits[0].pSignalSemaphores[0] (VkSemaphore 0x170000000017) is being signaled by VkQueue 0x26ccc498f90, but it may still be in use by VkSwapchainKHR 0x30000000003.
Most recently acquired image indices: 0, [1], 2, 0.
(Brackets mark the last use of VkSemaphore 0x170000000017 in a presentation operation.)
Swapchain image 1 was presented but was not re-acquired, so VkSemaphore 0x170000000017 may still be in use and cannot be safely reused with image index 0.
Vulkan insight: See https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html for details on swapchain semaphore reuse. Examples of possible approaches:
   a) Use a separate semaphore per swapchain image. Index these semaphores using the index of the acquired image.
   b) Consider the VK_KHR_swapchain_maintenance1 extension. It allows using a VkFence with the presentation operation.
The Vulkan spec states: Each binary semaphore element of the pSignalSemaphores member of any element of pSubmits must be unsignaled when the semaphore signal operation it defines is executed on the device (https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html#VUID-vkQueueSubmit-pSignalSemaphores-00067)
		*/
		//好像还是多帧渲染的问题
		//教程代码直接都不是多帧渲染了
		//。。。
		//然后说我直接让MAX_FRAMES_IN_FLIGHT提成成员变量
		//在createSwapchain里
		//MAX_FRAMES_IN_FLIGHT = static_cast<uint32_t>(swapChainImages.size());
		//这样反正不报错了
		//之后再看吧

		//标准做法是为每张交换链图像创建独立的信号量
		//你需要将imageAvailableSemaphores和
		//renderFinishedSemaphores的大小改为swapChainImages.size()
		//并在 drawFrame 中使用返回的 imageIndex 来索引信号量
		//但这里我们需要信号量参数，但不知道返回的imageIndex
		//无法提前选择正确的信号量
		//正确做法是使用一个二外的临时信号量来获取图像
		//然后立即用返回的imageIndex获取出真正的信号量，再提交
		//什么的。。。ds说的，感觉也不一定对
		//应该去Vulkan官方示例中的swapchain同步部分学习

		//总结
		//到此为止，我们大概编写了900多行代码
		//终于可以在屏幕上看到自己用代码渲染的三角形
		//如此繁琐的设置跟Vulkan的一切都需要显式地指定有关
		//读者可以花点时间重新阅读自己编写的代码
		//对代码中我们设置的对象建立更加清晰的认知
		//在之后的章节，我们会在目前的基础上逐步扩展
		//让大家对Vulkan有更加深刻的认识
		//下一章节，我们将对目前的程序进行一些细节上的改进。
	}

	void createSyncObjects() {
		imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
		renderFinishedSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
		inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

		//创建信号量，需要填写VkSemaphoreCreateInfo结构体
		//但对于目前版本的Vulkan来说，这一结构体只有一个sType成员变量需要我们填写:
		VkSemaphoreCreateInfo semaphoreInfo = {};
		semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		//未来版本的Vulkan或扩展可能会添加新的功能设置到这一结构体的flags和pNext成员变量
		//emm，现在好像是有这个字段，但是flags必须为0，目前没有任何标志位定义
		//pNext好像是用于拓展功能
		//flags pNext在Vulkan结构体中还挺普遍的

		VkFenceCreateInfo fenceInfo = {};
		fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		for (size_t i = 0;i < MAX_FRAMES_IN_FLIGHT;++i) {
			if (
				vkCreateSemaphore(device, &semaphoreInfo, nullptr, &imageAvailableSemaphores[i]) != VK_SUCCESS
				|| vkCreateSemaphore(device, &semaphoreInfo, nullptr, &renderFinishedSemaphores[i]) != VK_SUCCESS
				|| vkCreateFence(device, &fenceInfo, nullptr, &inFlightFences[i]) != VK_SUCCESS
				) {
				throw std::runtime_error("failed to create synchronization objects for a frame!");
			}
		}
		//semaphore需要我们在应用程序结束前，所有它锁同步的指令执行结束后，对它进行清除
		//add cleanup ...

		//jmp back drawFrame
	}
};

int helloTrianglemain() {
	//start: 渲染和呈现
	//配置
	//这一张，我们开始编写在主循环中调用的drawFrame函数
	//这一函数会在屏幕上绘制一个三角形
	//add: void drawFrame() {}
	//add: mainLoop() {...}
	//jmp: drawFrame


	helloTriangleHelloTriagnleApplication app;

	try {
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}