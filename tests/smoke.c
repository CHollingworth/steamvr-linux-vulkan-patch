#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
int main(void){
 VkApplicationInfo app={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.apiVersion=VK_API_VERSION_1_0};
 VkInstanceCreateInfo ic={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app};
 VkInstance instance; VkResult r=vkCreateInstance(&ic,NULL,&instance); if(r){fprintf(stderr,"instance: %d\n",r);return 1;}
 uint32_t n=1; VkPhysicalDevice physical; r=vkEnumeratePhysicalDevices(instance,&n,&physical); if((r!=VK_SUCCESS&&r!=VK_INCOMPLETE)||!n){vkDestroyInstance(instance,NULL);return 2;}
 uint32_t qn=0;vkGetPhysicalDeviceQueueFamilyProperties(physical,&qn,NULL);VkQueueFamilyProperties *q=calloc(qn,sizeof *q);if(!q){vkDestroyInstance(instance,NULL);return 3;}vkGetPhysicalDeviceQueueFamilyProperties(physical,&qn,q);uint32_t i=0;while(i<qn&&!(q[i].queueFlags&VK_QUEUE_GRAPHICS_BIT))i++;free(q);if(i==qn){vkDestroyInstance(instance,NULL);return 3;}
 float priority=1;VkDeviceQueueCreateInfo qi={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=i,.queueCount=1,.pQueuePriorities=&priority};VkDeviceCreateInfo di={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi};VkDevice device;r=vkCreateDevice(physical,&di,NULL,&device);if(r){fprintf(stderr,"device: %d\n",r);vkDestroyInstance(instance,NULL);return 4;}
 const char *names[]={"vkGetMemoryFdKHR","vkImportSemaphoreFdKHR","vkWaitSemaphoresKHR","vkGetImageMemoryRequirements2KHR","vkGetBufferMemoryRequirements2KHR"};int ok=1;for(i=0;i<sizeof names/sizeof names[0];i++){int found=vkGetDeviceProcAddr(device,names[i])!=NULL;printf("%s: %s\n",names[i],found?"available":"NULL");if(!found)ok=0;}
 vkDestroyDevice(device,NULL);vkDestroyInstance(instance,NULL);return ok?0:5;
}
