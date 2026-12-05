#pragma once

#include <raylib.h>
#include <rlgl.h>

inline RenderTexture2D LoadShadowmapRenderTexture(int width, int height) {
  RenderTexture2D target = {};

  target.id             = rlLoadFramebuffer();  // Load an empty framebuffer
  target.texture.width  = width;
  target.texture.height = height;

  if (target.id > 0) {
    rlEnableFramebuffer(target.id);

    // Create depth texture
    // NOTE: No need a color texture attachment for the shadowmap
    target.depth.id      = rlLoadTextureDepth(width, height, false);
    target.depth.width   = width;
    target.depth.height  = height;
    target.depth.mipmaps = 1;

    // Attach depth texture to FBO
    rlFramebufferAttach(target.id, target.depth.id, RL_ATTACHMENT_DEPTH,
                        RL_ATTACHMENT_TEXTURE2D, 0);

    // Without depth textures (no WEBGL_depth_texture) rlLoadTextureDepth makes
    // a renderbuffer instead, which can't be sampled: the map would read as all
    // shadow. Return no target, so the renderer skips shadows altogether.
    // TraceLog, not TRACELOG: outside raylib, rlgl.h makes TRACELOG a no-op.
    bool complete = rlFramebufferComplete(target.id);
    rlDisableFramebuffer();
    if (!complete) {
      TraceLog(LOG_WARNING, "SHADOW: no depth texture support, shadows off");
      // The fallback renderbuffer never attached as a texture, so attach it as
      // what it is; rlUnloadFramebuffer only frees what is attached.
      rlFramebufferAttach(target.id, target.depth.id, RL_ATTACHMENT_DEPTH,
                          RL_ATTACHMENT_RENDERBUFFER, 0);
      rlUnloadFramebuffer(target.id);
      return RenderTexture2D{};
    }
  } else
    TraceLog(LOG_WARNING, "SHADOW: depth framebuffer can not be created");

  return target;
}

// Unload shadowmap render texture from GPU memory (VRAM)
inline void UnloadShadowmapRenderTexture(RenderTexture2D target) {
  if (target.id > 0) {
    // NOTE: Depth texture/renderbuffer is automatically
    // queried and deleted before deleting framebuffer
    rlUnloadFramebuffer(target.id);
  }
}
