#include <vulkan/vk_layer.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Entry { void *key; VkInstance instance; PFN_vkGetInstanceProcAddr gi; PFN_vkGetDeviceProcAddr gd; PFN_vkDestroyInstance destroy_i; PFN_vkDestroyDevice destroy_d; unsigned api; int props2, memcap, semcap; struct Entry *next; } Entry;
static Entry *entries;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static void *key(const void *h) { return h ? *(void * const *)h : NULL; }
static Entry lookup(const void *h) {
    Entry r = {0}; void *k = key(h);
    pthread_mutex_lock(&lock);
    for (Entry *e=entries;e;e=e->next) if(e->key==k){r=*e;break;}
    pthread_mutex_unlock(&lock); return r;
}
static void add(Entry *e, const void *h) { e->key=key(h); pthread_mutex_lock(&lock); e->next=entries; entries=e; pthread_mutex_unlock(&lock); }
static void drop(const void *h) { void *k=key(h); pthread_mutex_lock(&lock); for(Entry **p=&entries;*p;p=&(*p)->next) if((*p)->key==k){Entry *e=*p;*p=e->next;free(e);break;} pthread_mutex_unlock(&lock); }
static int has(const char *n, uint32_t c, const char *const *a) { for(uint32_t i=0;i<c;i++) if(!strcmp(n,a[i]))return 1; return 0; }
static int supported(const char *n,uint32_t c,const VkExtensionProperties *a){for(uint32_t i=0;i<c;i++)if(!strcmp(n,a[i].extensionName))return 1;return 0;}
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL gi(VkInstance,const char*);
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL gd(VkDevice,const char*);
static VKAPI_ATTR VkResult VKAPI_CALL create_instance(const VkInstanceCreateInfo *ci,const VkAllocationCallbacks *ac,VkInstance *out){
    VkLayerInstanceCreateInfo *link=(void*)ci->pNext;
    while(link && (link->sType!=VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO || link->function!=VK_LAYER_LINK_INFO))link=(void*)link->pNext;
    if(!link || !link->u.pLayerInfo)return VK_ERROR_INITIALIZATION_FAILED;
    PFN_vkGetInstanceProcAddr next=link->u.pLayerInfo->pfnNextGetInstanceProcAddr;
    PFN_vkCreateInstance fn=(PFN_vkCreateInstance)next(NULL,"vkCreateInstance");
    if(!fn)return VK_ERROR_INITIALIZATION_FAILED;
    Entry *e=calloc(1,sizeof *e); if(!e)return VK_ERROR_OUT_OF_HOST_MEMORY;
    const char *wanted[]={"VK_KHR_get_physical_device_properties2","VK_KHR_external_memory_capabilities","VK_KHR_external_semaphore_capabilities"};
    VkInstanceCreateInfo copy=*ci;
    const char **names=calloc((size_t)ci->enabledExtensionCount+3,sizeof *names);
    if(!names){free(e);return VK_ERROR_OUT_OF_HOST_MEMORY;}
    for(uint32_t i=0;i<ci->enabledExtensionCount;i++)names[i]=ci->ppEnabledExtensionNames[i];
    uint32_t n=ci->enabledExtensionCount;
    for(size_t i=0;i<3;i++)if(!has(wanted[i],n,names)){
        names[n++]=wanted[i];fprintf(stderr,"[roomfix] instance +%s\n",wanted[i]);
    }
    copy.enabledExtensionCount=n;copy.ppEnabledExtensionNames=names;
    e->api=ci->pApplicationInfo ? ci->pApplicationInfo->apiVersion : VK_API_VERSION_1_0;
    e->props2=has(wanted[0],n,names);e->memcap=has(wanted[1],n,names);e->semcap=has(wanted[2],n,names);
    link->u.pLayerInfo=link->u.pLayerInfo->pNext;
    VkResult r=fn(&copy,ac,out);free(names);
    if(r==VK_SUCCESS){e->gi=next;e->instance=*out;e->destroy_i=(PFN_vkDestroyInstance)next(*out,"vkDestroyInstance");add(e,*out);}else free(e);
    return r;
}
static VKAPI_ATTR void VKAPI_CALL destroy_instance(VkInstance h,const VkAllocationCallbacks *ac){Entry e=lookup(h);PFN_vkDestroyInstance fn=e.destroy_i;if(!fn){fprintf(stderr,"[roomfix] Invalid destruction dispatch\n");abort();}drop(h);fn(h,ac);}
static VKAPI_ATTR VkResult VKAPI_CALL create_device(VkPhysicalDevice h,const VkDeviceCreateInfo *ci,const VkAllocationCallbacks *ac,VkDevice *out){
    Entry parent=lookup(h); if(!parent.gi)return VK_ERROR_INITIALIZATION_FAILED;
    VkLayerDeviceCreateInfo *link=(void*)ci->pNext;
    while(link && (link->sType!=VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO || link->function!=VK_LAYER_LINK_INFO))link=(void*)link->pNext;
    if(!link || !link->u.pLayerInfo)return VK_ERROR_INITIALIZATION_FAILED;
    PFN_vkGetInstanceProcAddr next=link->u.pLayerInfo->pfnNextGetInstanceProcAddr;
    PFN_vkGetDeviceProcAddr nextd=link->u.pLayerInfo->pfnNextGetDeviceProcAddr;
    PFN_vkCreateDevice fn=(PFN_vkCreateDevice)next(parent.instance,"vkCreateDevice");
    PFN_vkEnumerateDeviceExtensionProperties en=(PFN_vkEnumerateDeviceExtensionProperties)parent.gi(parent.instance,"vkEnumerateDeviceExtensionProperties");
    if(!fn||!nextd||!en)return VK_ERROR_INITIALIZATION_FAILED;
    Entry *e=calloc(1,sizeof *e);if(!e)return VK_ERROR_OUT_OF_HOST_MEMORY;
    const char *wanted[]={"VK_KHR_external_memory","VK_KHR_external_memory_fd","VK_KHR_external_semaphore","VK_KHR_external_semaphore_fd","VK_KHR_timeline_semaphore","VK_KHR_get_memory_requirements2"};
    const char **names=calloc((size_t)ci->enabledExtensionCount+6,sizeof *names);
    if(!names){free(e);return VK_ERROR_OUT_OF_HOST_MEMORY;}
    uint32_t n=ci->enabledExtensionCount,c=0;
    for(uint32_t i=0;i<n;i++)names[i]=ci->ppEnabledExtensionNames[i];
    VkDeviceCreateInfo copy=*ci;
    VkPhysicalDeviceTimelineSemaphoreFeatures timeline={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES};
    int existing=0;
    for(const VkBaseInStructure *p=ci->pNext;p;p=p->pNext)if(p->sType==VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES||p->sType==VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES)existing=1;
    if(en(h,NULL,&c,NULL)==VK_SUCCESS && c){
        VkExtensionProperties *p=calloc(c,sizeof *p);
        if(p && en(h,NULL,&c,p)==VK_SUCCESS){
            for(size_t i=0;i<6;i++){
                if(!supported(wanted[i],c,p))continue;
                if(parent.api < VK_API_VERSION_1_1 && ((i<2 && !parent.memcap)||(i>=2 && i<4 && !parent.semcap)||(i==4 && !parent.props2)))continue;
                if(i==1 && !has(wanted[0],n,names) && parent.api<VK_API_VERSION_1_1)continue;
                if(i==3 && !has(wanted[2],n,names) && parent.api<VK_API_VERSION_1_1)continue;
                if(i==4){
                    if(existing)continue;
                    PFN_vkGetPhysicalDeviceFeatures2KHR query=(PFN_vkGetPhysicalDeviceFeatures2KHR)parent.gi(parent.instance,"vkGetPhysicalDeviceFeatures2KHR");
                    if(!query && parent.api>=VK_API_VERSION_1_1)query=(PFN_vkGetPhysicalDeviceFeatures2KHR)parent.gi(parent.instance,"vkGetPhysicalDeviceFeatures2");
                    if(!query)continue;
                    VkPhysicalDeviceFeatures2 features={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,.pNext=&timeline};
                    query(h,&features);if(!timeline.timelineSemaphore)continue;
                    timeline.pNext=(void*)copy.pNext;copy.pNext=&timeline;
                }
                if(!has(wanted[i],n,names)){names[n++]=wanted[i];fprintf(stderr,"[roomfix] device +%s\n",wanted[i]);}
            }
        }free(p);
    }
    copy.enabledExtensionCount=n;copy.ppEnabledExtensionNames=names;
    link->u.pLayerInfo=link->u.pLayerInfo->pNext;
    VkResult r=fn(h,&copy,ac,out);free(names);fprintf(stderr,"[roomfix] vkCreateDevice returned %d\n",r);
    if(r==VK_SUCCESS){e->gi=next;e->gd=nextd;e->instance=parent.instance;e->destroy_d=(PFN_vkDestroyDevice)nextd(*out,"vkDestroyDevice");add(e,*out);}else free(e);
    return r;
}
static VKAPI_ATTR void VKAPI_CALL destroy_device(VkDevice h,const VkAllocationCallbacks *ac){Entry e=lookup(h);PFN_vkDestroyDevice fn=e.destroy_d;if(!fn){fprintf(stderr,"[roomfix] Invalid destruction dispatch\n");abort();}drop(h);fn(h,ac);}
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL gi(VkInstance h,const char *n){
#define MATCH(s,f) if(!strcmp(n,s))return (PFN_vkVoidFunction)f
    MATCH("vkGetInstanceProcAddr",gi);MATCH("vkGetDeviceProcAddr",gd);MATCH("vkCreateInstance",create_instance);MATCH("vkDestroyInstance",destroy_instance);MATCH("vkCreateDevice",create_device);MATCH("vkDestroyDevice",destroy_device);
    Entry e=lookup(h);return e.gi?e.gi(h,n):NULL;
}
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL gd(VkDevice h,const char *n){MATCH("vkGetDeviceProcAddr",gd);MATCH("vkDestroyDevice",destroy_device);Entry e=lookup(h);PFN_vkVoidFunction result=e.gd?e.gd(h,n):NULL;
    if(strstr(n,"Semaphore")||strstr(n,"MemoryFd")||strstr(n,"MemoryProperties")||strstr(n,"MemoryRequirements"))fprintf(stderr,"[roomfix] lookup %s = %s\n",n,result?"OK":"NULL");
    return result;}
__attribute__((visibility("default"))) VKAPI_ATTR VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface *v){if(!v||v->sType!=LAYER_NEGOTIATE_INTERFACE_STRUCT||v->loaderLayerInterfaceVersion<2)return VK_ERROR_INITIALIZATION_FAILED;v->loaderLayerInterfaceVersion=2;v->pfnGetInstanceProcAddr=gi;v->pfnGetDeviceProcAddr=gd;v->pfnGetPhysicalDeviceProcAddr=NULL;return VK_SUCCESS;}
