// Draws triangles with known corner values and checks barycentrics and per-corner reads in every pixel.
//   barytest list|strip|fan|mesh TRIANGLES SIZE [SEED]     SIZE: triangle size in pixels
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#define CK(x) do { VkResult r_ = (x); if (r_) { printf("error %d in %.70s\n", r_, #x); _exit(3); } } while (0)
#define N 512
static VkPhysicalDevice pd; static VkDevice dev; static VkPhysicalDeviceMemoryProperties mp;
static uint32_t mt(uint32_t bits, VkFlags want) { for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & want) == want) return i; printf("no memory type\n"); _exit(3); }
static VkBuffer mkbuf(VkDeviceSize n, VkFlags usage, void **map) { VkBuffer b; VkDeviceMemory m; VkMemoryRequirements q;
  CK(vkCreateBuffer(dev, &(VkBufferCreateInfo){ .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = n, .usage = usage }, 0, &b)); vkGetBufferMemoryRequirements(dev, b, &q);
  CK(vkAllocateMemory(dev, &(VkMemoryAllocateInfo){ .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = q.size, .memoryTypeIndex = mt(q.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) }, 0, &m));
  CK(vkBindBufferMemory(dev, b, m, 0)); CK(vkMapMemory(dev, m, 0, VK_WHOLE_SIZE, 0, map)); memset(*map, 0, n); return b; }
static VkShaderModule mod(const char *p) { FILE *f = fopen(p, "rb"); if (!f) { printf("no %s\n", p); _exit(2); } fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); uint32_t *c = malloc(n); if (fread(c, 1, n, f) != (size_t)n) _exit(2); fclose(f);
  VkShaderModule m; CK(vkCreateShaderModule(dev, &(VkShaderModuleCreateInfo){ .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = n, .pCode = c }, 0, &m)); return m; }
static float rnd(void) { return (float)rand() / RAND_MAX; }
int main(int c, char **v) {
  if (c < 4) { printf("usage\n"); return 2; }
  setvbuf(stdout, 0, _IONBF, 0);
  const char *kind = v[1]; int tris = atoi(v[2]); float size = atof(v[3]); srand(c > 4 ? atoi(v[4]) : 1); int mesh = !strcmp(kind, "mesh"), strip = !strcmp(kind, "strip"), fan = !strcmp(kind, "fan");
  int verts = strip || fan ? tris + 2 : tris * 3; VkInstance ins; VkPhysicalDevice all[8]; uint32_t k = 8; VkQueue q;
  CK(vkCreateInstance(&(VkInstanceCreateInfo){ .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &(VkApplicationInfo){ .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3 } }, 0, &ins));
  CK(vkEnumeratePhysicalDevices(ins, &k, all)); if (!k) { printf("no device\n"); return 3; } pd = all[0];
  VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  VkPhysicalDeviceMeshShaderFeaturesEXT fm = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT };
  VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR fb = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_BARYCENTRIC_FEATURES_KHR, .pNext = &fm };
  VkPhysicalDeviceVulkan13Features f13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, .pNext = &fb };
  VkPhysicalDeviceFeatures2 f2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f13 }; vkGetPhysicalDeviceFeatures2(pd, &f2);
  if (!fb.fragmentShaderBarycentric) { printf("%s: no barycentrics\n", pp.deviceName); return 4; }
  fm.multiviewMeshShader = fm.primitiveFragmentShadingRateMeshShader = fm.meshShaderQueries = 0; f2.features.robustBufferAccess = 0; const char *ext[] = { "VK_KHR_fragment_shader_barycentric", "VK_EXT_mesh_shader" };
  float prio = 1; CK(vkCreateDevice(pd, &(VkDeviceCreateInfo){ .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &f2, .queueCreateInfoCount = 1, .enabledExtensionCount = fm.meshShader ? 2 : 1, .ppEnabledExtensionNames = ext,
     .pQueueCreateInfos = &(VkDeviceQueueCreateInfo){ .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &prio } }, 0, &dev)); vkGetDeviceQueue(dev, 0, 0, &q);
  float (*d)[4], *rb; VkBuffer in = mkbuf(verts * 32 + 64, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, (void **)&d), out = mkbuf(N * N * 64, VK_BUFFER_USAGE_TRANSFER_DST_BIT, (void **)&rb);
  float cx = 0, cy = 0; for (int i = 0; i < verts; i++) {
    if (strip || fan) { if (strip) { cx = -0.95f + 1.9f * i / verts; cy = (i & 1 ? size : -size) / N + 0.1f * sinf(i); } else if (!i) { cx = cy = 0; } else { float t = 6.2f * i / verts; cx = 0.9f * cosf(t); cy = 0.9f * sinf(t); } }
    else { if (i % 3 == 0) { cx = rnd() * 2 - 1; cy = rnd() * 2 - 1; } }
    float x = cx, y = cy, w = 0.5f + 3 * rnd(); if (!strip && !fan) { x += (rnd() * 2 - 1) * size / N; y += (rnd() * 2 - 1) * size / N; }
    d[2*i][0] = x * w; d[2*i][1] = y * w; d[2*i][2] = 0.5f * w; d[2*i][3] = w; for (int j = 0; j < 4; j++) d[2*i+1][j] = (rnd() * 2 - 1) * powf(10, j); }
  VkImage img[4]; VkImageView iv[4]; VkFormat fmt[4]; for (int i = 0; i < 4; i++) { fmt[i] = VK_FORMAT_R32G32B32A32_SFLOAT; VkMemoryRequirements r; VkDeviceMemory m;
    CK(vkCreateImage(dev, &(VkImageCreateInfo){ .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = fmt[i], .extent = { N, N, 1 }, .mipLevels = 1, .arrayLayers = 1, .samples = 1, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT }, 0, &img[i]));
    vkGetImageMemoryRequirements(dev, img[i], &r); CK(vkAllocateMemory(dev, &(VkMemoryAllocateInfo){ .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = r.size, .memoryTypeIndex = mt(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) }, 0, &m)); CK(vkBindImageMemory(dev, img[i], m, 0));
    CK(vkCreateImageView(dev, &(VkImageViewCreateInfo){ .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = img[i], .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = fmt[i], .subresourceRange = { 1, 0, 1, 0, 1 } }, 0, &iv[i])); }
  VkDescriptorSetLayout dl; VkPipelineLayout pl; VkDescriptorPool dp; VkDescriptorSet ds;
  CK(vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &(VkDescriptorSetLayoutBinding){ 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_ALL } }, 0, &dl));
  CK(vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dl, .pushConstantRangeCount = 1, .pPushConstantRanges = &(VkPushConstantRange){ VK_SHADER_STAGE_ALL, 0, 4 } }, 0, &pl));
  CK(vkCreateDescriptorPool(dev, &(VkDescriptorPoolCreateInfo){ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &(VkDescriptorPoolSize){ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 } }, 0, &dp));
  CK(vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){ .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &dl }, &ds));
  vkUpdateDescriptorSets(dev, 1, &(VkWriteDescriptorSet){ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, 0, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &(VkDescriptorBufferInfo){ in, 0, VK_WHOLE_SIZE } }, 0, 0);
  VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, mesh ? VK_SHADER_STAGE_MESH_BIT_EXT : VK_SHADER_STAGE_VERTEX_BIT, mod(mesh ? "t.mesh.spv" : "t.vert.spv"), "main" }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_FRAGMENT_BIT, mod("t.frag.spv"), "main" } };
  VkPipelineColorBlendAttachmentState ba[4]; memset(ba, 0, sizeof ba); for (int i = 0; i < 4; i++) ba[i].colorWriteMask = 15; VkPipeline pipe;
  CK(vkCreateGraphicsPipelines(dev, 0, 1, &(VkGraphicsPipelineCreateInfo){ .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &(VkPipelineRenderingCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 4, .pColorAttachmentFormats = fmt }, .stageCount = 2, .pStages = st, .layout = pl,
     .pVertexInputState = &(VkPipelineVertexInputStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO },
     .pInputAssemblyState = &(VkPipelineInputAssemblyStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = strip ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP : fan ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST },
     .pViewportState = &(VkPipelineViewportStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &(VkViewport){ 0, 0, N, N, 0, 1 }, .scissorCount = 1, .pScissors = &(VkRect2D){ { 0, 0 }, { N, N } } },
     .pRasterizationState = &(VkPipelineRasterizationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1 },
     .pMultisampleState = &(VkPipelineMultisampleStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1 },
     .pColorBlendState = &(VkPipelineColorBlendStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 4, .pAttachments = ba } }, 0, &pipe));
  VkCommandPool cp; VkCommandBuffer cb; VkFence fe; CK(vkCreateCommandPool(dev, &(VkCommandPoolCreateInfo){ .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }, 0, &cp));
  CK(vkAllocateCommandBuffers(dev, &(VkCommandBufferAllocateInfo){ .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .commandBufferCount = 1 }, &cb)); CK(vkCreateFence(dev, &(VkFenceCreateInfo){ .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }, 0, &fe));
  CK(vkBeginCommandBuffer(cb, &(VkCommandBufferBeginInfo){ .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }));
  VkImageMemoryBarrier2 ib[4]; VkRenderingAttachmentInfo at[4]; VkClearValue cv; for (int i = 0; i < 4; i++) cv.color.float32[i] = -1;
  for (int i = 0; i < 4; i++) { ib[i] = (VkImageMemoryBarrier2){ .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .dstAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT, .newLayout = VK_IMAGE_LAYOUT_GENERAL, .image = img[i], .subresourceRange = { 1, 0, 1, 0, 1 } };
    at[i] = (VkRenderingAttachmentInfo){ .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = iv[i], .imageLayout = VK_IMAGE_LAYOUT_GENERAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .clearValue = cv }; }
  vkCmdPipelineBarrier2(cb, &(VkDependencyInfo){ .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 4, .pImageMemoryBarriers = ib });
  vkCmdBeginRendering(cb, &(VkRenderingInfo){ .sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = { { 0, 0 }, { N, N } }, .layerCount = 1, .colorAttachmentCount = 4, .pColorAttachments = at });
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, 0); vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_ALL, 0, 4, &tris);
  if (mesh) ((PFN_vkCmdDrawMeshTasksEXT)vkGetDeviceProcAddr(dev, "vkCmdDrawMeshTasksEXT"))(cb, (tris + 31) / 32, 1, 1); else vkCmdDraw(cb, verts, 1, 0, 0);
  vkCmdEndRendering(cb); VkMemoryBarrier2 mb = { .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT };
  vkCmdPipelineBarrier2(cb, &(VkDependencyInfo){ .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb });
  for (int i = 0; i < 4; i++) vkCmdCopyImageToBuffer(cb, img[i], VK_IMAGE_LAYOUT_GENERAL, out, 1, &(VkBufferImageCopy){ .bufferOffset = (VkDeviceSize)i * N * N * 16, .imageSubresource = { 1, 0, 0, 1 }, .imageExtent = { N, N, 1 } });
  CK(vkEndCommandBuffer(cb)); CK(vkQueueSubmit(q, 1, &(VkSubmitInfo){ .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb }, fe));
  VkResult wr = vkWaitForFences(dev, 1, &fe, 1, 5000000000ull); if (wr) { printf("HANG (%d)\n", wr); _exit(1); }
  float (*o)[N * N][4] = (void *)rb; int px = 0, order = 0, flat = 0, shown = 0; double eb = 0, ea = 0, es = 0, ei = 0; int perm[6] = { 0 };
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { int i = y * N + x; if (o[0][i][0] == -1 && o[0][i][1] == -1) continue; px++;
    int got[3] = { lroundf(o[0][i][0]), lroundf(o[0][i][1]), lroundf(o[0][i][2]) }, fl = lroundf(o[0][i][3]); int lo = got[0] < got[1] ? (got[0] < got[2] ? got[0] : got[2]) : (got[1] < got[2] ? got[1] : got[2]), want[3], p;
    if (strip) { p = lo; want[0] = p; want[1] = p + 1 + (p & 1); want[2] = p + 2 - (p & 1); } else if (fan) { int a = got[0] ? got[0] : got[1], b = got[2] ? got[2] : got[1]; if (!got[1]) { a = got[0]; b = got[2]; } p = (a < b ? a : b); want[0] = p; want[1] = p + 1; want[2] = 0; } else { p = lo / 3; want[0] = 3 * p; want[1] = 3 * p + 1; want[2] = 3 * p + 2; }
    int turn = 0; for (int r = 1; r < 3; r++) if (got[0] == want[r] && got[1] == want[(r+1)%3] && got[2] == want[(r+2)%3]) turn = r; perm[turn]++;
    if (!turn && memcmp(got, want, sizeof got)) { order++; if (shown++ < 3) printf("  order: corners %d %d %d, expected %d %d %d, flat %d\n", got[0], got[1], got[2], want[0], want[1], want[2], fl); } if (fl != want[0]) { flat++; if (shown++ < 3) printf("  flat: %d, expected %d\n", fl, want[0]); }
    int bad = 0; for (int j = 0; j < 3; j++) bad |= got[j] < 0 || got[j] >= verts; if (bad) { order++; continue; }
    double X = (x + 0.5) / N * 2 - 1, Y = (y + 0.5) / N * 2 - 1, e[3], s = 0; double P[3][2], W[3]; for (int j = 0; j < 3; j++) { float *q4 = d[2 * got[j]]; W[j] = q4[3]; P[j][0] = q4[0] / W[j]; P[j][1] = q4[1] / W[j]; }
    for (int j = 0; j < 3; j++) { int a = (j + 1) % 3, b = (j + 2) % 3; e[j] = ((P[b][0] - P[a][0]) * (Y - P[a][1]) - (P[b][1] - P[a][1]) * (X - P[a][0])) / W[j]; s += e[j]; }
    double area = fabs((P[1][0] - P[0][0]) * (P[2][1] - P[0][1]) - (P[1][1] - P[0][1]) * (P[2][0] - P[0][0])) * N * N / 8; if (area > 4) for (int j = 0; j < 3; j++) { double t = fabs(e[j] / s - o[1][i][j]); if (t > eb) eb = t; }
    for (int j = 0; j < 3; j++) { double t = fabs(o[3][i][j] - d[2 * got[j] + 1][0]); if (t > ei) ei = t; } double t = fabs(o[3][i][3] - d[2 * got[2] + 1][3]) / 1000; if (t > ea) ea = t;
    for (int j = 0; j < 4; j++) { double u = fabs(o[2][i][j]) / pow(10, j); if (u > es) es = u; } }
  printf("%-5s %5d triangles size %-4g %.12s: %d pixels, corners turned by 1: %d, by 2: %d, wrong %d, wrong flat value %d, largest errors: weights %.1e, corner values %.1e %.1e, sum %.1e\n", kind, tris, size, pp.deviceName, px, perm[1], perm[2], order, flat, eb, ei, ea, es);
  _exit(px == 0 || order || flat || eb > 5e-3 || ei > 1e-5 || ea > 1e-5 || es > 1e-4); }
