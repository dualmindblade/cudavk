/*
 * Check one fragment invocation writes distinct, correctly packed colours
 * to locations 0, 1 and 3. Location 2 is intentionally absent. Check the
 * load-op clears outside the triangle and a mid-pass clear of slot 1.
 * Device and pipeline scaffolding adapted from cpvk_tri.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>


#define CHECK(x) do { VkResult _r = (x); if (_r != VK_SUCCESS) { \
   fprintf(stderr, "%s failed: %d\n", #x, _r); return 1; } } while (0)

static VkShaderModule
load_spv(VkDevice dev, const char *path)
{
   FILE *f = fopen(path, "rb");
   if (!f) { fprintf(stderr, "cannot open %s\n", path); return VK_NULL_HANDLE; }
   fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
   uint32_t *code = malloc(n);
   if (fread(code, 1, n, f) != (size_t)n) { fclose(f); return VK_NULL_HANDLE; }
   fclose(f);
   VkShaderModuleCreateInfo ci = {
      .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
      .codeSize = n, .pCode = code,
   };
   VkShaderModule mod = VK_NULL_HANDLE;
   vkCreateShaderModule(dev, &ci, NULL, &mod);
   free(code);
   return mod;
}

int
main(int argc, char **argv)
{
   const char *mode = argc == 2 ? argv[1] : "";
   int split = !strcmp(mode, "split");
   int sparse = !strcmp(mode, "sparse");
   int deriv = !strcmp(mode, "derivatives");
   int shifts = !strcmp(mode, "shifts") || !strcmp(mode, "shifts_classic");
   int blend = !strcmp(mode, "constant");
   int dynamic = !strcmp(mode, "dynamic");
   int dense = !strcmp(mode, "dense") || !strcmp(mode, "dense_classic");
   int window = !strcmp(mode, "window") || !strcmp(mode, "window_classic");
   int ordered = !strcmp(mode, "order") || !strcmp(mode, "order_classic");
   if (strstr(mode, "_classic")) {
      setenv("CUDAVK_NO_INLINE_FS", "1", 1);
      setenv("CUDAVK_NO_FUSED_INTERP", "1", 1);
   }
   /* 513 * 257 screen quads cross the 131072-quad boundary at 1x. */
   const unsigned W = window ? 1025 : 64;
   const unsigned H = window ? 513 : 64;
   unsigned targets = split || deriv || shifts || blend || dynamic || dense || window || ordered ? 1 : 4;
   VkApplicationInfo app = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                             .apiVersion = VK_API_VERSION_1_3 };
   VkInstanceCreateInfo ici = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                                .pApplicationInfo = &app };
   VkInstance inst;
   CHECK(vkCreateInstance(&ici, NULL, &inst));

   uint32_t n = 1;
   VkPhysicalDevice pdev;
   CHECK(vkEnumeratePhysicalDevices(inst, &n, &pdev));

   float prio = 1.0f;
   VkDeviceQueueCreateInfo qi = {
      .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
      .queueCount = 1, .pQueuePriorities = &prio,
   };
   const char *dev_exts[] = { VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME };
   VkPhysicalDeviceDynamicRenderingFeatures dyn = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES,
      .dynamicRendering = VK_TRUE };
   VkDeviceCreateInfo dci = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                              .pNext = &dyn,
                              .queueCreateInfoCount = 1,
                              .pQueueCreateInfos = &qi,
                              .enabledExtensionCount = 1,
                              .ppEnabledExtensionNames = dev_exts };
   VkDevice dev;
   CHECK(vkCreateDevice(pdev, &dci, NULL, &dev));

   VkQueue queue;
   vkGetDeviceQueue(dev, 0, 0, &queue);

   VkPhysicalDeviceProperties props;
   vkGetPhysicalDeviceProperties(pdev, &props);
   if (props.limits.maxColorAttachments < 4 ||
       props.limits.maxFragmentOutputAttachments < 4)
      return 2;

   VkFormat formats[4] = { VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT,
                           VK_FORMAT_UNDEFINED, VK_FORMAT_B8G8R8A8_UNORM };
   if (sparse)
      formats[0] = VK_FORMAT_UNDEFINED;
   VkPhysicalDeviceMemoryProperties mp;
   vkGetPhysicalDeviceMemoryProperties(pdev, &mp);
   VkImage img[4] = {0};
   VkImageView view[4] = {0};
   VkDeviceMemory mem[4] = {0};
   VkRenderingAttachmentInfo at[4];
   VkImageSubresourceRange range = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
   for (unsigned i = 0; i < targets; ++i) {
      at[i] = (VkRenderingAttachmentInfo) {
         .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
         .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
         .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
         .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
         .clearValue.color.float32 = { i == 0, i == 1, i == 3, 1 },
      };
      if (formats[i] == VK_FORMAT_UNDEFINED)
         continue;
      VkImageCreateInfo ci = {
         .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
         .imageType = VK_IMAGE_TYPE_2D, .format = formats[i],
         .extent = { W, H, 1 }, .mipLevels = 1, .arrayLayers = 1,
         .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_LINEAR,
         .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
      };
      CHECK(vkCreateImage(dev, &ci, NULL, &img[i]));
      VkMemoryRequirements req;
      vkGetImageMemoryRequirements(dev, img[i], &req);
      uint32_t type;
      VkMemoryPropertyFlags flags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                    VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
      for (type = 0; type < mp.memoryTypeCount; ++type)
         if ((req.memoryTypeBits & (1u << type)) &&
             (mp.memoryTypes[type].propertyFlags & flags) == flags)
            break;
      if (type == mp.memoryTypeCount)
         return 3;
      VkMemoryAllocateInfo ai = {
         .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
         .allocationSize = req.size, .memoryTypeIndex = type,
      };
      CHECK(vkAllocateMemory(dev, &ai, NULL, &mem[i]));
      CHECK(vkBindImageMemory(dev, img[i], mem[i], 0));
      VkImageViewCreateInfo vci = {
         .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
         .image = img[i], .viewType = VK_IMAGE_VIEW_TYPE_2D,
         .format = formats[i], .subresourceRange = range,
      };
      CHECK(vkCreateImageView(dev, &vci, NULL, &view[i]));
      at[i].imageView = view[i];
   }

   VkShaderModule vs = load_spv(dev, ordered ? "ordered.vert.spv" :
                                    (dense || window || shifts) ? "coverage.vert.spv" :
                                    split ? "split.vert.spv" : "tri.vert.spv");
   VkShaderModule fs = load_spv(dev, (split || ordered) ? "split.frag.spv" :
                                    shifts ? "shifts.frag.spv" :
                                    deriv ? "derivatives.frag.spv" :
                                    window ? "window.frag.spv" :
                                    (blend || dynamic || dense) ? "constant.frag.spv" : "mrt.frag.spv");
   if (!vs || !fs) return 1;

   VkPipelineLayoutCreateInfo pli = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
   VkPipelineLayout layout;
   CHECK(vkCreatePipelineLayout(dev, &pli, NULL, &layout));

   VkPipelineShaderStageCreateInfo stages[2] = {
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = vs, .pName = "main" },
      { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = fs, .pName = "main" },
   };
   VkPipelineVertexInputStateCreateInfo vi = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
   VkPipelineInputAssemblyStateCreateInfo ia = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
      .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
   VkViewport vp = { 0, 0, W, H, 0.0f, 1.0f };
   VkRect2D sc = { { 0, 0 }, { W, H } };
   VkPipelineViewportStateCreateInfo vps = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
      .viewportCount = 1, .pViewports = &vp,
      .scissorCount = 1, .pScissors = &sc };
   VkPipelineRasterizationStateCreateInfo rs = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
      .polygonMode = VK_POLYGON_MODE_FILL,
      .cullMode = VK_CULL_MODE_NONE,
      .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
      .lineWidth = 1.0f };
   VkPipelineMultisampleStateCreateInfo ms = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
      .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT };
   VkPipelineColorBlendAttachmentState cba[4] = {0};
   for (unsigned i = 0; i < targets; ++i)
      cba[i].colorWriteMask = 0xf;
   if (blend || dynamic) {
      cba[0] = (VkPipelineColorBlendAttachmentState) {
         .colorWriteMask = 0xf, .blendEnable = VK_TRUE,
         .srcColorBlendFactor = VK_BLEND_FACTOR_CONSTANT_COLOR,
         .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR,
         .srcAlphaBlendFactor = VK_BLEND_FACTOR_CONSTANT_ALPHA,
         .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA,
      };
   }
   VkDynamicState blend_constant = VK_DYNAMIC_STATE_BLEND_CONSTANTS;
   VkPipelineDynamicStateCreateInfo dynamic_info = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
      .dynamicStateCount = 1, .pDynamicStates = &blend_constant,
   };
   VkPipelineColorBlendStateCreateInfo cb = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
      .attachmentCount = targets, .pAttachments = cba,
      .blendConstants = { .25f, .5f, .75f, .25f } };
   VkPipelineDepthStencilStateCreateInfo ds = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
   VkPipelineRenderingCreateInfo pri = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
      .colorAttachmentCount = targets, .pColorAttachmentFormats = formats };
   VkGraphicsPipelineCreateInfo gpi = {
      .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
      .pNext = &pri,
      .stageCount = 2, .pStages = stages,
      .pVertexInputState = &vi, .pInputAssemblyState = &ia,
      .pViewportState = &vps, .pRasterizationState = &rs,
      .pMultisampleState = &ms, .pDepthStencilState = &ds,
      .pDynamicState = dynamic ? &dynamic_info : NULL,
      .pColorBlendState = &cb, .layout = layout };
   VkPipeline pipe;
   CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gpi, NULL, &pipe));
   printf("  graphics pipeline created\n");

   VkCommandPoolCreateInfo cpi = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
   VkCommandPool pool;
   CHECK(vkCreateCommandPool(dev, &cpi, NULL, &pool));
   VkCommandBufferAllocateInfo cbai = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandPool = pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandBufferCount = 1 };
   VkCommandBuffer cmd;
   CHECK(vkAllocateCommandBuffers(dev, &cbai, &cmd));

   VkCommandBufferBeginInfo bi = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
   CHECK(vkBeginCommandBuffer(cmd, &bi));

   VkImageMemoryBarrier barriers[3];
   unsigned nbarriers = 0;
   for (unsigned i = 0; i < targets; ++i) {
      if (!img[i])
         continue;
      barriers[nbarriers++] = (VkImageMemoryBarrier) {
         .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
         .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
         .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
         .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
         .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
         .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
         .image = img[i], .subresourceRange = range,
      };
   }
   vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, NULL,
      0, NULL, nbarriers, barriers);
   VkRenderingInfo ri = {
      .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
      .renderArea = { { 0, 0 }, { W, H } },
      .layerCount = 1,
      .colorAttachmentCount = targets, .pColorAttachments = at };
   PFN_vkCmdBeginRenderingKHR beginRendering =
      (PFN_vkCmdBeginRenderingKHR)vkGetDeviceProcAddr(dev, "vkCmdBeginRenderingKHR");
   PFN_vkCmdEndRenderingKHR endRendering =
      (PFN_vkCmdEndRenderingKHR)vkGetDeviceProcAddr(dev, "vkCmdEndRenderingKHR");
   if (!beginRendering || !endRendering) {
      fprintf(stderr, "dynamic rendering entrypoints missing\n");
      return 1;
   }
   beginRendering(cmd, &ri);
   vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
   if (ordered) {
      vkCmdDraw(cmd, 3, 256 * H, 0, 0);
   } else if (dense || window || shifts) {
      vkCmdDraw(cmd, 3, dense ? W * H : 1, (window || shifts) ? 3 : 0, 0);
   } else if (split) {
      vkCmdDraw(cmd, 3, 262145, 3, 7);
      vkCmdDraw(cmd, 262145 * 3, 1, 3, 9);
   } else if (dynamic) {
      const float c1[] = { .75f, .25f, .5f, .75f };
      const float c2[] = { 0., 0., 0., 0. };
      vkCmdSetBlendConstants(cmd, c1);
      vkCmdDraw(cmd, 3, 1, 0, 0);
      vkCmdSetBlendConstants(cmd, c2);
      vkCmdDraw(cmd, 3, 1, 0, 0);
   } else {
      vkCmdDraw(cmd, 3, 1, 0, 0);
   }
   VkClearAttachment clear = {
      .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .colorAttachment = 1,
      .clearValue.color.float32 = { 1, 0, 1, 1 },
   };
   VkClearRect rect = { .rect = { { 1, 1 }, { 2, 2 } }, .layerCount = 1 };
   if (sparse) {
      VkClearAttachment unused = clear;
      unused.colorAttachment = 0;
      vkCmdClearAttachments(cmd, 1, &unused, 1, &rect);
   }
   if (targets > 1)
      vkCmdClearAttachments(cmd, 1, &clear, 1, &rect);
   endRendering(cmd);
   for (unsigned i = 0; i < nbarriers; ++i) {
      barriers[i].oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
      barriers[i].newLayout = VK_IMAGE_LAYOUT_GENERAL;
      barriers[i].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
      barriers[i].dstAccessMask = VK_ACCESS_HOST_READ_BIT;
   }
   vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
      VK_PIPELINE_STAGE_HOST_BIT, 0, 0, NULL, 0, NULL, nbarriers, barriers);
   CHECK(vkEndCommandBuffer(cmd));

   VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                       .commandBufferCount = 1, .pCommandBuffers = &cmd };
   CHECK(vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE));
   CHECK(vkQueueWaitIdle(queue));
   printf("  draw submitted and complete\n");

   unsigned errors = 0;
   for (unsigned i = 0; i < targets; ++i) {
      if (!img[i])
         continue;
      void *map = NULL;
      CHECK(vkMapMemory(dev, mem[i], 0, VK_WHOLE_SIZE, 0, &map));
      VkImageSubresource sub = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0 };
      VkSubresourceLayout l;
      vkGetImageSubresourceLayout(dev, img[i], &sub, &l);
      if (dense || window || ordered || shifts) {
         const uint8_t cyan[] = { 0, 255, 255, ordered ? 255 : 0 };
         const uint8_t red[] = { 255, 0, 0, 255 };
         for (unsigned y = 0; y < H; ++y) {
            for (unsigned x = 0; x < W; ++x) {
               const uint8_t *px = (const uint8_t *)map + l.offset + y * l.rowPitch + 4 * x;
               const uint8_t *want = window && y < 31 ? red : cyan;
               uint8_t lanes[4];
               if (shifts) {
                  const uint32_t word = 0xe38d4711u;
                  const unsigned k = y * W + x;
                  const unsigned bits = (k / 4u) & 31u;
                  lanes[0] = (uint8_t)(word >> ((k & 3u) * 8u));
                  lanes[1] = (uint8_t)(word >> bits);
                  lanes[2] = (uint8_t)((word << bits) >> 24);
                  /* The high bit is set. Complement to sign-extend portably. */
                  lanes[3] = (uint8_t)~((~word) >> bits);
                  want = lanes;
               }
               if (memcmp(px, want, 4) && ++errors < 5)
                  fprintf(stderr, "%s (%u,%u): %u %u %u %u\n",
                          mode, x, y, px[0], px[1], px[2], px[3]);
            }
         }
         fprintf(stderr, "%s: %u wrong pixels of %u\n", mode, errors, W * H);
      } else if (targets == 1) {
         for (unsigned k = 0; k < 4; ++k) {
            unsigned x = split ? (k & 1 ? 48 : 16) : 32 + (k & 1);
            unsigned y = 32 + (k >> 1);
            const uint8_t *px = (const uint8_t *)map + l.offset + y * l.rowPitch + 4 * x;
            const uint8_t left[] = { 255, 0, 255, 255 }, right[] = { 0, 255, 255, 255 };
            const uint8_t constant[] = { 191, 128, 191, 191 };
            const uint8_t change[] = { 64, 64, 128, 64 };
            const uint8_t green[] = { 0, 255, 0, 255 };
            const uint8_t *want = split ? (x == 16 ? left : right)
                                  : deriv ? green : dynamic ? change : constant;
            if (memcmp(px, want, 4)) {
               fprintf(stderr, "%s (%u,%u): %u %u %u %u\n",
                       mode, x, y, px[0], px[1], px[2], px[3]);
               errors++;
            }
         }
      } else for (unsigned k = 0; k < 3; ++k) {
         const unsigned xy[] = { 0, 1, 32 };
         unsigned x = xy[k], y = xy[k];
         unsigned bpp = i == 1 ? 8 : 4;
         const uint8_t *px = (const uint8_t *)map + l.offset +
                             y * l.rowPitch + x * bpp;
         static const uint16_t hdr[3][4] = {
            { 0, 0x3c00, 0, 0x3c00 }, { 0x3c00, 0, 0x3c00, 0x3c00 },
            { 0x5010, 0x5010, 0x3800, 0x3c00 },
         };
         static const uint8_t rgba[3][4] = {
            { 255, 0, 0, 255 }, { 255, 0, 0, 255 }, { 32, 49, 113, 160 },
         };
         static const uint8_t bgra[3][4] = {
            { 255, 0, 0, 255 }, { 255, 0, 0, 255 }, { 170, 169, 168, 171 },
         };
         const void *expected = i == 1 ? (const void *)hdr[k] :
                                i == 3 ? bgra[k] : rgba[k];
         if (memcmp(px, expected, bpp)) {
            fprintf(stderr, "slot %u at (%u,%u) got", i, x, y);
            for (unsigned b = 0; b < bpp; ++b)
               fprintf(stderr, " %02x", px[b]);
            fprintf(stderr, "\n");
            errors++;
         }
      }
      vkUnmapMemory(dev, mem[i]);
      vkDestroyImageView(dev, view[i], NULL);
      vkDestroyImage(dev, img[i], NULL);
      vkFreeMemory(dev, mem[i], NULL);
   }
   vkDestroyCommandPool(dev, pool, NULL);
   vkDestroyPipeline(dev, pipe, NULL);
   vkDestroyPipelineLayout(dev, layout, NULL);
   vkDestroyShaderModule(dev, fs, NULL);
   vkDestroyShaderModule(dev, vs, NULL);
   vkDestroyDevice(dev, NULL);
   vkDestroyInstance(inst, NULL);
   return errors ? 4 : 0;
}
