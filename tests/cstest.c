// Runs one compute shader on the card and says whether it ends.
//   cstest FILE.spv SIMD GX GY GZ [REPEAT] [pc0 pc1 ...]
// set 0: binding 0 = storage buffer. set 1: 0 = sampled image array, 1 = storage image array, 2 = uniform buffer.
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#define CK(x) do { VkResult r_ = (x); if (r_) { printf("error %d in %s\n", r_, #x); _exit(3); } } while (0)
static VkPhysicalDevice pd; static VkDevice dev; static VkPhysicalDeviceMemoryProperties mp;
static uint32_t memtype(uint32_t bits, VkFlags want) {
  for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
  printf("no memory type\n"); _exit(3); }
static VkBuffer mkbuf(VkDeviceSize n, VkFlags usage, void **map) {
  VkBuffer b; VkDeviceMemory m; VkMemoryRequirements q;
  CK(vkCreateBuffer(dev, &(VkBufferCreateInfo){ .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = n, .usage = usage }, 0, &b));
  vkGetBufferMemoryRequirements(dev, b, &q);
  CK(vkAllocateMemory(dev, &(VkMemoryAllocateInfo){ .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = q.size,
     .memoryTypeIndex = memtype(q.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) }, 0, &m));
  CK(vkBindBufferMemory(dev, b, m, 0)); CK(vkMapMemory(dev, m, 0, VK_WHOLE_SIZE, 0, map)); memset(*map, 0, n); return b; }
static VkImageView mkimg(VkFormat f, uint32_t w, uint32_t h, VkFlags usage, VkImage *img) {
  VkDeviceMemory m; VkMemoryRequirements q; VkImageView v;
  CK(vkCreateImage(dev, &(VkImageCreateInfo){ .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = f, .extent = { w, h, 1 },
     .mipLevels = 1, .arrayLayers = 1, .samples = 1, .usage = usage | VK_IMAGE_USAGE_TRANSFER_DST_BIT }, 0, img));
  vkGetImageMemoryRequirements(dev, *img, &q);
  CK(vkAllocateMemory(dev, &(VkMemoryAllocateInfo){ .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = q.size,
     .memoryTypeIndex = memtype(q.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) }, 0, &m));
  CK(vkBindImageMemory(dev, *img, m, 0));
  CK(vkCreateImageView(dev, &(VkImageViewCreateInfo){ .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = *img, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = f,
     .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } }, 0, &v)); return v; }
int main(int c, char **v) {
  if (c < 6) { printf("usage\n"); return 2; }
  setvbuf(stdout, 0, _IONBF, 0);
  uint32_t simd = atoi(v[2]), gx = atoi(v[3]), gy = atoi(v[4]), gz = atoi(v[5]), rep = c > 6 ? atoi(v[6]) : 1, pc[16] = { 0 };
  for (int i = 7; i < c && i < 23; i++) pc[i - 7] = strtoul(v[i], 0, 0);
  FILE *f = fopen(v[1], "rb"); if (!f) { printf("no file\n"); return 2; }
  fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); uint32_t *code = malloc(n); if (fread(code, 1, n, f) != (size_t)n) return 2; fclose(f);
  VkInstance ins; uint32_t k = 1; VkQueue q;
  CK(vkCreateInstance(&(VkInstanceCreateInfo){ .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
     .pApplicationInfo = &(VkApplicationInfo){ .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3 } }, 0, &ins));
  VkResult er = vkEnumeratePhysicalDevices(ins, &k, &pd); if ((er && er != VK_INCOMPLETE) || !k) { printf("no device\n"); return 3; }
  VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  VkPhysicalDeviceVulkan13Features f13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
  VkPhysicalDeviceVulkan12Features f12 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, .pNext = &f13 };
  VkPhysicalDeviceVulkan11Features f11 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, .pNext = &f12 };
  VkPhysicalDeviceFeatures2 f2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f11 };
  vkGetPhysicalDeviceFeatures2(pd, &f2); f2.features.robustBufferAccess = 0; f12.bufferDeviceAddressCaptureReplay = 0; f12.bufferDeviceAddressMultiDevice = 0;
  float prio = 1;
  uint32_t qf = getenv("QF") ? atoi(getenv("QF")) : 0, nq = 8; VkQueueFamilyProperties qp[8]; vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qp); if (getenv("QF")) printf("queue family %u of %u: flags %x\n", qf, nq, qp[qf].queueFlags);
  CK(vkCreateDevice(pd, &(VkDeviceCreateInfo){ .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &f2, .queueCreateInfoCount = 1,
     .pQueueCreateInfos = &(VkDeviceQueueCreateInfo){ .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = qf, .queueCount = 1, .pQueuePriorities = &prio } }, 0, &dev));
  vkGetDeviceQueue(dev, qf, 0, &q);
  uint32_t *ssbo, *ubo, *seed; VkDeviceSize sn = 16u << 20;
  VkBuffer sb = mkbuf(sn, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, (void **)&ssbo), ub = mkbuf(256, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, (void **)&ubo);
  VkBuffer up = mkbuf(960 * 544 * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, (void **)&seed); for (int i = 0; i < 960 * 544; i++) ((float *)seed)[i] = (float)(i * 2654435761u % 1000) / 1000;
  ubo[0] = 0; VkImage tex, sto; VkImageView tv = mkimg(VK_FORMAT_R32_SFLOAT, 960, 544, VK_IMAGE_USAGE_SAMPLED_BIT, &tex);
  VkImageView sv = mkimg(VK_FORMAT_R32G32B32A32_SFLOAT, 960, 544, VK_IMAGE_USAGE_STORAGE_BIT, &sto);
  VkDescriptorSetLayout l0, l1; VkPipelineLayout pl; VkDescriptorPool dp; VkDescriptorSet ds[2];
  CK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1,
     .pBindings = &(VkDescriptorSetLayoutBinding){ 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT } }, 0, &l0));
  CK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 3,
     .pBindings = (VkDescriptorSetLayoutBinding[]){ { 0, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT },
       { 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT }, { 2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT } } }, 0, &l1));
  CK(vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 2, .pSetLayouts = (VkDescriptorSetLayout[]){ l0, l1 },
     .pushConstantRangeCount = 1, .pPushConstantRanges = &(VkPushConstantRange){ VK_SHADER_STAGE_COMPUTE_BIT, 0, 64 } }, 0, &pl));
  CK(vkCreateDescriptorPool(dev, &(VkDescriptorPoolCreateInfo){ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 2, .poolSizeCount = 4,
     .pPoolSizes = (VkDescriptorPoolSize[]){ { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 }, { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1 }, { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1 }, { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1 } } }, 0, &dp));
  CK(vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 2, .pSetLayouts = (VkDescriptorSetLayout[]){ l0, l1 } }, ds));
  VkWriteDescriptorSet w[4] = {
    { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, 0, ds[0], 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &(VkDescriptorBufferInfo){ sb, 0, VK_WHOLE_SIZE } },
    { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, 0, ds[1], 0, 0, 1, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .pImageInfo = &(VkDescriptorImageInfo){ 0, tv, VK_IMAGE_LAYOUT_GENERAL } },
    { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, 0, ds[1], 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &(VkDescriptorImageInfo){ 0, sv, VK_IMAGE_LAYOUT_GENERAL } },
    { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, 0, ds[1], 2, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &(VkDescriptorBufferInfo){ ub, 0, VK_WHOLE_SIZE } } };
  vkUpdateDescriptorSets(dev, 4, w, 0, 0);
  VkShaderModule sm; VkPipeline pipe;
  CK(vkCreateShaderModule(dev, &(VkShaderModuleCreateInfo){ .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = n, .pCode = code }, 0, &sm));
  VkPipelineShaderStageRequiredSubgroupSizeCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_REQUIRED_SUBGROUP_SIZE_CREATE_INFO, 0, simd };
  CK(vkCreateComputePipelines(dev, 0, 1, &(VkComputePipelineCreateInfo){ .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, .layout = pl,
     .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, simd ? &rs : 0, simd ? VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT : 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main" } }, 0, &pipe));
  VkPipeline pipe2 = 0; const char *alt = getenv("ALT"); if (alt) { VkShaderModule s2; f = fopen(alt, "rb"); fseek(f, 0, SEEK_END); n = ftell(f); rewind(f); code = malloc(n); if (fread(code, 1, n, f) != (size_t)n) return 2; fclose(f);
    CK(vkCreateShaderModule(dev, &(VkShaderModuleCreateInfo){ .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = n, .pCode = code }, 0, &s2));
    CK(vkCreateComputePipelines(dev, 0, 1, &(VkComputePipelineCreateInfo){ .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, .layout = pl,
       .stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, simd ? &rs : 0, simd ? VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT : 0, VK_SHADER_STAGE_COMPUTE_BIT, s2, "main" } }, 0, &pipe2)); }
  VkCommandPool cp; VkCommandBuffer cb; VkFence fe;
  CK(vkCreateCommandPool(dev, &(VkCommandPoolCreateInfo){ .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, .queueFamilyIndex = qf }, 0, &cp));
  CK(vkAllocateCommandBuffers(dev, &(VkCommandBufferAllocateInfo){ .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .commandBufferCount = 1 }, &cb));
  CK(vkCreateFence(dev, &(VkFenceCreateInfo){ .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }, 0, &fe));
  const char *wait = getenv("WAIT_MS"); uint64_t tmo = (wait ? strtoull(wait, 0, 0) : 4000) * 1000000ull;
  for (uint32_t i = 0; i < rep; i++) {
    CK(vkBeginCommandBuffer(cb, &(VkCommandBufferBeginInfo){ .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }));
    VkMemoryBarrier2 mb = { .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT };
    if (!i) {
      VkImageMemoryBarrier2 ib[2]; VkImage im[2] = { tex, sto };
      for (int j = 0; j < 2; j++) ib[j] = (VkImageMemoryBarrier2){ .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .dstAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
        .newLayout = VK_IMAGE_LAYOUT_GENERAL, .image = im[j], .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
      vkCmdPipelineBarrier2(cb, &(VkDependencyInfo){ .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 2, .pImageMemoryBarriers = ib });
      vkCmdCopyBufferToImage(cb, up, tex, VK_IMAGE_LAYOUT_GENERAL, 1, &(VkBufferImageCopy){ .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { 960, 544, 1 } });
    }
    vkCmdPipelineBarrier2(cb, &(VkDependencyInfo){ .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb });
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 2, ds, 0, 0);
    vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 64, pc); vkCmdDispatch(cb, gx, gy, gz);
    if (pipe2) for (int k = 0; k < (getenv("TIMES") ? atoi(getenv("TIMES")) : 20); k++) {
      vkCmdPipelineBarrier2(cb, &(VkDependencyInfo){ .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = getenv("NOBAR") ? 0 : 1, .pMemoryBarriers = &mb });
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, k & 1 ? pipe : pipe2); vkCmdDispatch(cb, gx, gy, gz); }
    CK(vkEndCommandBuffer(cb));
    CK(vkQueueSubmit(q, 1, &(VkSubmitInfo){ .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb }, fe));
    VkResult r = vkWaitForFences(dev, 1, &fe, 1, tmo);
    if (r) { printf("HANG in run %u of %u (result %d)\n", i + 1, rep, r); const char *o = getenv("OUT"); if (o) { FILE *g = fopen(o, "wb"); fwrite(ssbo, 1, 1 << 20, g); fclose(g); } _exit(1); }
    CK(vkResetFences(dev, 1, &fe));
  }
  const char *o = getenv("OUT"); if (o) { FILE *g = fopen(o, "wb"); fwrite(ssbo, 1, 1 << 20, g); fclose(g); }
  printf("ok, %u runs of %u x %u x %u groups on %s\n", rep, gx, gy, gz, pp.deviceName); _exit(0); }
