#pragma once
#include "RendCore.h"
#include "Buffer.h"
class Renderer;
struct ContextData
{
	VkDevice Device{};
	VkPhysicalDevice PDevice{};

	QueueFamilies QueueFamil{};
	VkQueue GraphicsQueue{};
	VkCommandPool CommandPool{};
	
	std::vector<Buffer*>* TempBuffer{};

	VkCommandBuffer CurrentCommandBuffer{};
	VkCommandBuffer TransferCommandBuffer{};
	Renderer* mRenderer{};

};
typedef ContextData* Context;

