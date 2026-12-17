# FSR4 /w FRAMEGEN without CLIENT MENU or Dx/PROTON/STEAM

The 6600XT on Linux has zero official frame generation. No driver path. No AMD library that works. ⁠ Your vk-fsr4 is the only universal (any Vulkan app, no per-app integration) FFG solution for RDNA2 on Linux. NX2Saria's is app-specific. The fefw-recomp workaround stutters. ⁠

**If you're on RDNA2, frame generation does not exist in any game menu.
This is the only path to AMD FrameGen in that case on Linux without a game update.**

it has come to my attention that the PS5Pro is a hybrid... if you are doing jailbreak stuff and or driver stuff for a PS5pro... this is "likely" to be very very beneficial in some way or another.

THIS WILL SHIM NON WINDOWS RDNA2 TO FSR4 AND POSSIBLY FSR 2.1/3/4 FrameGen or at least AFMF.  It will shim RDNA2 to 3 bidirectional with a slightoffset so all "newer titles" are one way but do benefit from FSR4 FRAME gen with RDNA2 as an ENGINE card.  RDNA2 can render while NEWER card COMPOSITE overlay features  Theoretically this will work on true FSR4 hardware.. but i havnt tested RDNA4.

FSR 4 Spatial&Temporal layer that is compiled with users hardware config.  Turn on and off with 2 created ENV VAR (layers non invasive). ML 4.0+ likely wont need this, yet. RDNA2-4 can use this or VERY SPECIFICALLY if you have dual vulkan device group that you have "honed properly."  Your Rig/BUILD will find your GPU capabilites and create those two environment variables for them.  (if you have new GPU your probably not reading this anyway)

```#1 a SPATIAL FSR4 that will work on PRE RX 6600 ( or at least "some" older cards not sure beyond RDNA2)```

```#2 a TEMPORAL FSR4 that IS based on GENERIC TSR with FRAME GEN "ie" AFMF 1/2+ and REDSTONE but with caveats.```

(i built the REPO to hopefully work for FSR4 REDSTONE cards at least but if you have it native you arent looking for this anyway)

FOR TWO CARDS I RECOMMEND the FOLLOWING (rdna2 engine  rdna3/4+ for OVERLAY i.e. adrenaline in Dx proton)
```
# --- RADV perf flags ---
RADV_PERFTEST=sam,pswave32,rtwave64,cswave32,gewave32,localbos,lowlatencyenc
# --- RADV experimental (FSR4 path) ---
RADV_EXPERIMENTAL=rtcps,bfloat16

also elf and some others are applicable for VULKAN NATIVE LINUX titles...
```

THE CAVEAT IS if YOU have 1 CARD it will WORK BUT YOU HAVE TO UNDERSTAND WHAT IS OCCURING

U may have 2 cards.

RNDA(2) lowest must be card 1 to spoof windows. (proton type stuff)
YOUR COMPOSITOR CARD MUST BE YOUR BEST WMMA 'i.e. redstone AMD or DLSS latest NVIDIA'

FSR WILL NOW REPLACE ALL NATIVE INSTRUCTION SETS IF YOU SET THE FLAG........

THIS IS INTENDED FOR VULKAN GAMES WITHOUT dx12 EAC or dx12 VULKAN and DLSS options

THE REAL COOL PART IS:
```VULKAN with 2 cards is INTRISICALLY FASTER THAN DLSS```
IT DOESNT MATTER IF THEY ARE ANGRY.... BECAUSE THEY DOUBLE TEAMED US WITH INTEL...... THEY ARE F'd.

THIS is NOT INTENDED TO BORK YOUR EAC or ANTICHEAT BUT THE OPPOSITE....
IF IT DOESNT WORK........ IT WILL NOT EFFECT EAC OR ANTICHEAT!!!!!!!

Game will fail to LAUNCH as its a LAYER and will not affect anticheat.

*EDIT* 

!!!If you want to DUALGPU TWO CARDS... this SHOULD SERIALIZE RENDER card and REDSTONE (WMMA MATRIX [rdna 3/4+] BEYOND 16^3 [3+]) in ADhoc Vulkan open compositors.!!!
``` FOR EXAMPLE if your trying to SPOOF LINEAR ADHOC FOR PROTON```

## Why this exists

FSR 4 is opt-in per game. If the developer didn't integrate it, it's not in the binary. Your card can do FSR 4, but the game menu doesn't offer it.

This layer makes that choice irrelevant. It grabs the motion vectors the game is *already* producing for its own upscaler (TSR, etc.), normalizes them into FSR 4's input format, and dispatches FSR 4 temporal reconstruction directly. The game doesn't know it's happening.

## What you actually get

On Windows, AMD's Adrenalin driver ships FSR 4 (temporal upscaling +
ML frame generation). Mesa's RADV doesn't. Same card, same game,
different quality.

AFMF frame generation already exists on Linux as a separate open-source
layer. But it's basic AFMF — not 2.0, and it doesn't use INT8-2.

This layer:

- FSR 4 temporal upscaling (INT8/INT8-2) on any Vulkan game with TSR
- AFMF 2.0 with INT8-2 on both sides of the pipeline
- Dual GPU / hybrid support (i8-2 dispatched to both devices)
- Supports RDNA2 through RDNA4 (RDNA4 untested by author)

If you're on RDNA2, frame generation is not available in any game
menu. This is the only path to AMD FrameGen on Linux without a game update.   

## Two modes

| Flag | What it does | When to use |
|---|---|---|
| `F4_LAYER=1` | Spatial FSR 4 on the final image | Any Vulkan game |
| `F4_MV=1` | Extracts + normalizes MVs → FSR 4 temporal | Games using TSR (most Unreal Engine titles) |

`F4_MV=1` is the sharper option. `F4_LAYER=1` is the fallback that works everywhere.

## Requirements

- AMD RDNA 2+ (6600 XT, 7600, 7800 XT, 7900 XTX, etc.)
- Mesa RADV, Vulkan 1.3, `shaderInt8`, `shaderIntegerDotProduct`
- C++ compiler (GCC 14+ or Clang 16+), CMake 3.22+

## Build

```bash
git clone --recurse-submodules https://github.com/han39835/vk-fsr4
cd vk-fsr4
cmake -B build
cmake --build build -j$(nproc)   
```

Install

Per-user (no sudo)
```
mkdir -p ~/.local/share/f4-layer
mkdir -p ~/.local/share/vulkan/implicit_layer.d
cp build/amd_fidelityfx_upscaler_vk.so ~/.local/share/f4-layer/
cp VkLayer_fsr4.json ~/.local/share/vulkan/implicit_layer.d/
```

Edit ~/.local/share/vulkan/implicit_layer.d/VkLayer_fsr4.json:

"library_path": "/home/<user>/.local/share/f4-layer/amd_fidelityfx_upscaler_vk.so"

System-wide
```
sudo cp build/amd_fidelityfx_upscaler_vk.so /usr/local/lib/
sudo cp VkLayer_fsr4.json /usr/local/share/vulkan/implicit_layer.d/
```
Edit /usr/local/share/vulkan/implicit_layer.d/VkLayer_fsr4.json:

"library_path": "/usr/local/lib/amd_fidelityfx_upscaler_vk.so"

Use
```F4_LAYER=1 ./your-game```

Or for the MV extraction build:

```F4_MV=1 ./your-game```


How it works
Implicit Vulkan layer. Sits between the game and the driver.

Intercepts the render pipeline
Reads descriptor sets, finds motion vectors
Normalizes them into FSR 4's expected input contract
Dispatches FSR 4 INT8/INT8-2 SPIR-V on your GPU
Passes everything else through untouched
The engine auto-selects INT8+WMMA (RDNA 3) or INT8-2+ALU (RDNA 2) based on GPU capabilities. No manual selection.

IF CRASH Notes
```
This layer is implicit — it loads into every Vulkan app when the enable env var is set.
IF MESA_VK_DEVICE_SELECT and experience a crash at launch, try disabling it for that game:
(or enumerate BOTH cards at OS or use !after a single GPU device select)

If the game crashes and clearing the env doesn't help, try:
rm -rf ~/.cache/mesa_shader_cache
```

What this is NOT
```
NOT quite the same as optiscaler for FSR4 as this DOES NO INJECTION and IT will use TSR MV for FSR4.  
Not a GPU driver (uses Mesa RADV)
Not a Proton/Wine workaround
Not a PE/DLL loader
Not a single-game mod
Not the FSR4 engine itself (that's the FFX SDK, vendored as a submodule)
*** Could be Frame Generation in rdna2+***
** or rdna 2+(3/4) multi setups.***
RENDER on 6600xt WILL WMMA on a 7600xt;however, YOU MUST setup as "Dx" might "linearly" or have x2 of 30 server TICK rate (60fps at BASE CARD) to achieve parity.  This means that DLSS in the SAME LOAD to OUTPUT is /2.  SERVER tick RATE will NEVER EVER EVER EVER depend on DLSS without a PROPRIETARY GATE.
THIS MEANS AMD on AMD even at rx 6600 is MULTITHREADED till otherwise discerned because
i8-2 is now IMPLICIT to SMP.

PAY ATTENTION
FSR Frame Generation 4.0.2 (ML) requires RDNA4. The build auto-disables frame generation asset embedding when the plan file is absent (i.e. you dont have RedStone irl metal WMMA). FSR 4 temporal
upscaling (both modes above) is unaffected.
```
Status

```Tested:```
RDNA 2 (6600 XT), RDNA 3 (7800 XT) on Linux native Vulkan, VM windows 11 PRO, and Windows 11 pro w adrenaline AMD overlay roughly 25.xxx.   WORKS but "IN WINE, PROTON, VM (windows), etc YOU MUST BE SERIALIZED IN RDNA ORDER OR YOU WILL BORK Dx 9-12 API before GAME LAUNCH.  i.e. "SERIALIZED CROSSFIRE REQUIRES Dx "linear pipe" for EAC" for example. (not even considering the windows driver siging type stuff)

```Untested:```
NVIDIA, Intel, other AMD architectures
MV fingerprinting tuned to TSR (Unreal Engine 4/5) descriptor set layouts. Other upscalers may or may not match.
License
GPL-3.0. See LICENSE and THIRD_PARTY_NOTICES.md.
```


JooQQer with BRAVE AI help MAKE this.
also starcitizen testing and if necessary VM to OS vulkan bridge or something?
just if anyone is paying attention down here.
```
Validated multi-GPU Vulkan frame pipeline architecture
Yes — the architecture is real and the asymmetry with DLSS is genuine.

What Vulkan gives you that DLSS doesn't:                       

Thread A (core 0)          Thread B (core 1, or HT sibling)       
     │                          │                              
     ▼                          ▼                          
VkDevice A (GPU 0)      VkDevice B (GPU 1)                  
  command queue 0         command queue 0                      
  renders frame N         renders frame N+1                       
     │                          │                                
     └──────────┬───────────────┘                                              
                ▼                                                             
        FSR4 Frame Gen (interpolates N → N+1 → N+2)                             
                │
                ▼                        
            Present (3 frames per tick)                                   

Vulkan's VK_KHR_device_group (core since 1.1) explicitly supports this. ⁠ Each physical device has its own command queues, its own memory, its own present. The CPU side is just two vkQueueSubmit calls from two threads. The GPU work is fully parallel — no NVLink, no peer-to-peer copy, no synchronization between the two render passes. They're rendering different frames, not different parts of the same frame. ⁠

EVEN if all you can get or find is "AFMF" and some kind of weird thing (like Playstation hardware or something or strange MSI upgrade gpus or something)  thats still x3 AFMF with linux layers and FSR4 clarity.... so HOPEFULLY you can get real FSR4 frame gen from your TITLE... but EVEN TSR Mvectors WILL be USED to "create" FSR4 in Dx11 clients like warthunder for example.
