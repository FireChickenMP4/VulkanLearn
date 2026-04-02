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

class validation1HelloTriagnleApplication {
public:
	void run() {
		//这里换了一下顺序
		//应该先初始化窗口再初始化vulkan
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

	//from: main
	const std::vector<const char*> validationLayers = {
		"VK_LAYER_KHRONOS_validation"
	};

#ifdef NDEBUG //这里确实切换到Release上面亮下面灰，Debug相反
	const bool enableValidationLayers = false;
#else
	const bool enableValidationLayers = true;
#endif
	//接着我们添加了一个叫做checkValidationLayerSupport的函数来请求所有可用的校验层
	bool checkValidationLayerSupport() {
		uint32_t layerCount;
		//与前面创建Vulkan实例的vkEnumerateInstanceExtensionProperties一致
		//vkEnumerateInstanceLayerProperties函数获取所有可用的校验层列表
		vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

		std::vector<VkLayerProperties> availableLayers(layerCount);
		vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

		//然后检查是否validationLayers列表中的校验层都可以在availableLayers列表中找到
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
		//现在我们在createInstance中调用它
		//jmp: createInstance()
	}

	std::vector<const char*> getRequiredExtensions() {
		uint32_t glfwExtensionCount = 0;
		const char** glfwExtensions;
		glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

		//std::cout << glfwExtensionCount << std::endl;
		//打印出来是2
		//说明是正常的
		//这里一开始是0，是因为我initWindow放initVulkan下面了
		//调了一下顺序

		std::vector<const char*> extensions(
			glfwExtensions,
			glfwExtensions + glfwExtensionCount);
		//这直接用迭代器了
		//或者说指针

		if (enableValidationLayers) {
			extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
		}

		return extensions;
		//这里其实相当于是把当初glfw的拓展过程提出来并且加入可以加入其他拓展的地方
		//GLFW指定的拓展是必需的，调试报告相关的拓展根据校验层是否启用添加
		//VK_EXT_DEBUG_UTILS_EXTENSION_NAME 等价与VK_EXT_debug_utils
		//使用它是为了避免打字时的手误
		//然后我们在createInstance函数中调用这一函数
		//jmp: auto requiredExtensions = getRequiredExtensions();
	}



	void initVulkan() {
		createInstance();
	}
	void initWindow() {

		glfwInit();

		//add: 这是一个是否有效的校验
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

		vkDestroyInstance(instance, nullptr);

		glfwDestroyWindow(window);

		glfwTerminate();
	}
	void createInstance() {
		//from: checkValidationLayerSupport()
		if (enableValidationLayers && !checkValidationLayerSupport()) {
			throw std::runtime_error("validation layers requested, but not available!");
		}

		//然后调试模式下编译运行，确保没有错误出现
		//运行时错误，请确保正确安装Vulkan SDK
		//如果程序报告缺少可用的校验层，可以查阅LunarG的Vulan SDK官方文档寻求解决方法

		//最后修改我们之前填写的VkInstanceCreateInfo结构体信息，在校验层启用时使用校验层
		//jmp: createInfo.enabledLayerCount = 0;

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

		//uint32_t glfwExtensionCount = 0;
		//const char** glfwExtensions;

		//glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

		//createInfo.enabledExtensionCount = glfwExtensionCount;
		//createInfo.ppEnabledExtensionNames = glfwExtensions;

		//moved from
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
		//这里不能用extensions，下面打印可用拓展有用这个名字
		//我顺便把下面那个名字改了

		//然后我们打印
		std::cout << "enable extensions:" << requiredExtensions.size() << std::endl;

		for (const auto& extension : requiredExtensions) {
			std::cout << "\t" << extension << std::endl;
		}
		std::cout << std::endl;
		//接着运行，确保没有VK_ERROR_EXTENSION_NOT_PRESENT错误
		//debug下三个，release下两个，正常了
		//校验层的可用已经隐含说明对应的扩展存在，所以我们不需要额外去做扩展是否存在的检查

		//end to new



		//from
		//createInfo.enabledLayerCount = 0;
		if (enableValidationLayers) {
			createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
			createInfo.ppEnabledLayerNames = validationLayers.data();
		}
		else {
			createInfo.enabledLayerCount = 0;
		}
		//如果校验层检查成功，vkCreateInstance函数调用就不会返回VK_ERROR_LAYER_NOT_PRESENT这一错误代码
		//但为了保险起见，读者应该运行程序来确保没有问题出现
		//然后我，一运行就报错了
		//我以为校验层有问题，实际上是校验层干活了，爆了一个之前被自动补全坑的地方
		//Validation Error : [VUID - VkInstanceCreateInfo - sType - sType] | MessageID = 0x68cd5cb6
		//vkCreateInstance() : pCreateInfo->sType must be VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO.
		//The Vulkan spec states : sType must be VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO(https ://docs.vulkan.org/spec/latest/chapters/initialization.html#VUID-VkInstanceCreateInfo-sType-sType)
		//意思就是你instance的create_info的sType写错了
		//欸还真写错了
		//已严肃修改
		//change: VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO
		//to: VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO

		//消息回调
		//仅仅启用校验层并没有任何用处，我们不能得到任何有用的调试信息
		//为了获得调试信息，我们需要使用VK_EXT_debug_utils扩展
		//设置回调函数来接受调试信息
		//我们添加了一个getRequiredExtensions的函数，这一函数根据是否启用校验层
		//返回所需的扩展列表
		//jmp: getRequiredExtensions()



		//change: extension -> availableExtension
		//uint32_t availableExtensionCount = 0;
		//vkEnumerateInstanceExtensionProperties(
		//	nullptr,
		//	&availableExtensionCount,
		//	nullptr);
		//std::vector<VkExtensionProperties> availableExtensions(availableExtensionCount);
		//vkEnumerateInstanceExtensionProperties(
		//	nullptr,
		//	&availableExtensionCount,
		//	availableExtensions.data());

		//std::cout << "available extensions:" << availableExtensions.size() << std::endl;

		//for (const auto& extension : availableExtensions) {
		//	std::cout << "\t" << extension.extensionName << std::endl;
		//}

		if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
			throw std::runtime_error("failed to create instance!");
		}
	}
};

int validation1main() {
	//start: 校验层
	//创建Vulkan实例后，在进行更复杂的操作之前
	//我们先熟悉一下校验层来帮助我们进行应用程序的调试

	//VulKan API的设计是紧紧围绕最小化驱动程序开销进行的
	//所以默认情况下，其提供的错误检查功能非常有限
	//很多很基本的错误都没有被Vulkan显式处理
	//遇到错误程序会直接崩溃或发生未定义行为
	//Vulkan需要我们显式地定义每个操作，所以很容易在使用过程中产生一些小错误
	//比如使用一个新GPU特性而忘了在逻辑设备创建时请求这一特性

	//然而，这不意味着我们不能将错误检查加入API调用
	//Vulkan API通过引入校验层优雅解决这个问题
	//校验层是一个可选的可用在Vulkan API函数调用上进行附加操作的组件
	//校验层常被用于做下面的工作
	//1.检测参数值是否合法
	//2.追踪对象的创建和清除操作，发现资源泄露问题
	//3.追踪调用来自的线程，检测是否线程安全
	//4.将API调用和调用的参数写入日志
	//5.追踪API调用进行分析和回放

	//下面的代码演示了Vulkan的校验层是如何工作的：
	//	VkResult vkCreateInstance(
	//	const VkInstanceCreateInfo * pCreateInfo,
	//	const VkAllocationCallbacks * pAllocator,
	//	VkInstance * instance) {

	//	if (pCreateInfo == nullptr || instance == nullptr) {
	//		log("Null pointer passed to required parameter!");
	//		return VK_ERROR_INITIALIZATION_FAILED;
	//	}

	//	return real_vkCreateInstance(pCreateInfo, pAllocator, instance);
	//	}
	//校验层可以被自由堆叠包含任何读者感兴趣的调试功能
	//我们可以在开发时使用校验层，然后在发布应用程序时，禁用校验层来提高程序的运行表现
	//Vulkan库本身并没有提供任何内建的校验层
	//但LunarG的Vulkan SDK提供了一个非常不错的校验层实现
	//我们可以使用这个校验层实现来保证自己的应用程序在不同的驱动程序下能够尽可能得表现一致
	//而不是依赖于某个驱动程序的未定义行为
	//校验层只能用于安装了它们的系统
	//比如，LunarG的校验层只可以在安装了Vulkan SDK的PC上使用
	//Vulkan可以使用两种不同类型的校验层：实例校验层和设备校验层
	//实例校验层只检查和全局Vulkan对象相关的调用，比如Vulkan实例
	//设备校验层只检查和特定GPU相关的调用
	//设备校验层现在已经不推荐使用，也就是说，应该使用实例校验层来检测所有的Vulkan调用
	//Vulkan规范文档为了兼容性仍推荐启用设备校验层
	//在本教程，为了简便，我们为实例和设备指定相同的校验层

	//使用校验层
	//本章将使用LunarG的Vulkan SDK提供的校验层
	//和使用拓展一样，需要指定校验层的名称
	//LunarG的Vulkan SDK允许我们通过
	//VK_LAYER_KHRONOS_validation来隐式地开启所有可用的检验层

	//首先我们需要添加两个变量到程序中来控制是否启动指定的校验层
	//这里通过条件编译来设定是否启用校验层
	//代码中的NDEBUG宏是C++标准的一部分，表示是否处于非调试模式下：
	//jmp: const std::vector<const char*> validationLayers

	validation1HelloTriagnleApplication app;

	try {
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}