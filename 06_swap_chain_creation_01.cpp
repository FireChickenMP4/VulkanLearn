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

class swapchain1HelloTriagnleApplication {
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


	void initVulkan() {
		createInstance();
		setupDebugCallback();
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
		//add
		bool extensionsSupported = checkDeviceExtensionSupport(device);

		//我们只能在验证交换链扩展可用后查询交换链的细节信息
		bool swapChainAdequate = false;
		if (extensionsSupported) {
			SwapChainSupportDetails swapChainSupport = querySwapChainSupport(device);
			swapChainAdequate = !swapChainSupport.formats.empty() && !swapChainSupport.presentModes.empty();
		}

		//change
		//return indices.isComplete() && extensionsSupported;
		//change 2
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
		//这回这么检查了...强强
		//因为有set了吧
		//而且校验层好像比较少，循环嵌套无所谓
		//但是设备扩展可能很多，集合删除也比较好
		//后续也好拓展？
		//而校验层没有这个需要
		return requiredExtensions.empty();
		//jmp back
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

		//这里改了一小下，之前还是改错了
		//这里是Extension，下面是LayerCount的事
		//change:
		//createinfo.enabledExtensionCount = 0;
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
			//这里直接用这个来检测debug状态了
			//小小重构了一下，然后改成打印实例可用情况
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


	SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device) {
		SwapChainSupportDetails details;
		//在本节，我们先介绍如何如何查询上面的结构体所包含的信息，在下一节再对它们的具体意义进行说明
		//我们先查询基础表面特性，这一属性查询非常简单，调用下面的函数即可
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities);
		//这一函数以VkPhysicalDevice对象和VkSurfaceKHR作为参数来查询表面特性
		//与交换链信息查询有关的函数都需要这两个参数，它们是交换链的核心组件

		//下一步，我们查询表面支持的格式
		//这一查询结构是一个结构体列表，所以它的查询于之前设备特性查询类似，首先查询数量
		//然后分配数组空间查询具体信息
		uint32_t formatCount;
		vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);
		if (formatCount != 0) {
			//这里要resize，不要reverse，reverse是预分配，直接写入会越界（大概）
			//reverse只有push_back这种vector内部方法可以用
			details.formats.resize(formatCount);
			vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, details.formats.data());
		}
		//确保向量的空间足以容纳所有格式结构体
		//最后一样的方式调用vkGetPhysicalDeviceSurfacePresentModesKHR
		//查询支持的呈现模式
		uint32_t presentModeCount;
		vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);
		if (presentModeCount != 0) {
			details.presentModes.resize(presentModeCount);
			vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, details.presentModes.data());
		}

		//现在所有查询得到的信息已经存储在了结构体中
		//我们可以再次扩展isDeviceSuitable函数检测交换链能力是否满足要求
		//对于我们的教程而言，我们只需要交换链至少支持一种图像格式和一种支持我们窗口表面的呈现模式即可
		//我们只能在验证交换链扩展可用后查询交换链的细节信息
		//isDeviceSuitable函数的最后一行需要修改为三个条件
		//add: bool isDeviceSuitable(...) {
		//	...
		//	bool swapChainAdequate = false;
		//	if (extensionsSupported) {
		//		SwapChainSupportDetails swapChainSupport = querySwapChainSupport(device);
		//		swapChainAdequate = !swapChainSupport.formats.empty() && !swapChainSupport.presentModes.empty();
		//	}
		//	...
		//}
		//change bool isDeviceSuitable(...) {...return indices.isComplete() && extensionsSupported && swapChainAdequate;}

		//为交换链选择合适的设置
		//swapChainAdequate为真，说明交换链的能力满足我们的需要
		//但仍有许多不同的优化模式需要设置
		//接下来，我们会编写一组函数来查找合适的设置，设置的内容如下：
		//1.表面格式（颜色，深度）
		//2.呈现模式（显式图像到屏幕的条件）
		//3.交换范围（交换链中的图像分辨率）
		//对于上面的设置，每一个我们都有一个理想的值，如果这个理想的值不能满足
		//我们会使用编写的逻辑查找到一个尽可能好的替代值
		//end to 02

		return details;
	}

};

int swapchain1main() {
	//start: 交换链01
	//介绍
	//Vulkan没有默认帧缓冲的概念，它需要一个能够缓冲渲染操作的组件
	//在Vulkan中，这一组件就是交换链
	//Vulkan的交换链必须显式地创建，不存在默认的交换链
	//ps: 这里一直说没有默认，其实因为OpenGL有
	//交换链本质上是一个包含了若干等待呈现的图像的队列
	//我们应用程序从交换链获取一张图像，然后在图像上进行渲染操作
	//完成后，将图像返回到交换链的队列中
	//交换列的工作方式和它呈现图像到表面的条件依赖于交换链的设置
	//但通常来说，交换链被用来同步图像呈现和屏幕刷新

	//检测交换链支持
	//并不是所有的显卡设备都具有可以直接将图像呈现到屏幕的能力
	//比如，被设计用于服务器的显卡是没有任何显示输出设备的
	//此外，由于图像呈现非常依赖窗口系统，以及和窗口系统有关的窗口表面
	//这些并非Vulkan核心的一部分
	//使用交换链，我们必须保证VK_KHR_swapchain设备扩展被启用

	//为了确保VK_KHR_swapchain设备扩展被设备支持
	//我们需要拓展VK_KHR_swapchain函数检测该拓展是否被支持
	//之前，我们已经介绍列出VkPhysicalDevice对象支持的扩展列表的方法
	////？没有介绍怎么获取设备拓展啊
	////光说了如何获取instance拓展？
	////哦对我改了一下逻辑设备校验层那一块
	////有一个地方应该是extensioncount，错误写成了layercount
	////这里大概是类比的意思吧。。。类比获取实例拓展
	////我翻了半天并没有发现直接写道获取设备拓展的
	//现在只需要在这跟类别中检测是否存在VK_KHR_swapchain扩展计科
	//Vulkan头文件提供了一个叫做VK_KHR_SWAPCHAIN_EXTENSION_NAME的宏
	//它等价于VK_KHR_swapchain
	//我们用这个宏来做，而不是直接使用VK_KHR_swapchain，可以保证代码具有更好的兼容性

	//首先，我们定义所需的设备扩展列表，这类似于我们之前定义的要启用的校验层列表
	//add: const std::vector<const char*> deviceExtensions = {
	//	VK_KHR_SWAPCHAIN_EXTENSION_NAME
	//};

	//接着添加一个叫做checkDeviceExtensionSupport函数，然后在isDeviceSuitable中调用它
	//add: bool checkDeviceExtensionSupport(...) {...}
	//add: bool isDeviceSuitable(...) {...bool extensionsSupported = checkDeviceExtensionSupport(device);}
	//change bool isDeviceSuitable(...) {...return indices.isComplete() && extensionsSupported;}

	//然后修改checkDeviceExtensionSupport函数的函数体，枚举设备扩展列表
	//检测所需的拓展是否存在
	//jmp:checkDeviceExtensionSupport() 

	//在这里，我们将需要的拓展保存在一个集合中，然后枚举所有有用的拓展
	//将集合中的拓展剔除，最后如果这跟集合中的元素为0，说明我们需要的拓展全部被满足
	//实际上，如果设备支持呈现队列，那么它就一定支持交换链
	//但我们最好还是显式地进行交换链拓展的检测，然后显式地启用交换链拓展
	//启用交换链拓展，只需要对逻辑设备的创建过程做很小的修改
	//ps: 就是我说的我写错的那个地方，改一下count和name
	//change: void createLogicalDevice(...) {
	//		...
	//	createinfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
	//	createinfo.ppEnabledExtensionNames = deviceExtensions.data();
	//}
	//然后说设备扩展如果想打印参考实例拓展，但是这里就不整了
	//然后我把实例拓展改成校验层存在的时候才有了
	//小改了一下名字
	//change: void createInstance(...) {
	//	...
	//	if (enableValidationLayer) {
	//	std::cout << "instance ava..."...
	//	...
	//}

	//查询交换链支持细节
	//只检查是否可用还不够，交换链可能与我们的窗口表面不兼容
	//创建交换链所要进行的设置要比Vulkan实例和设备创建多得多
	//在进行交换链创建之前需要我们查询更多的信息
	//有三种最基本的属性需要我们检查：
	//1.基础表面特性（交换链的最小/最大图像数量，最小/最大图像宽度、高度）
	//2.表面格式（像素格式，颜色空间）
	//3. 可用的呈现模式
	//和findQueueFamilies函数类似，我们使用结构体来存储我们查询得到的交换链细节信息
	//add: struct SwapChainSupportDetails {...};
	//现在我们添加一个叫做querySwapChainSupport的函数用于填写上面的结构体
	//add: SwapChainSupportDetails querySwapChainSupport(...) {...}
	//jmp: querySwapChainSupport()

	swapchain1HelloTriagnleApplication app;

	try {
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}