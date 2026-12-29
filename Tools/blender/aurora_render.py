"""Opt-in, per-process Cycles rendering for the Aurora portrait stage.

The Blender gate always uses --factory-startup. Device detection is scoped to this
headless job, never calls save_userpref and falls back to four CPU threads.
"""
import bpy
import os
import time
import subprocess

# The first successful Cycles render keeps its own OptiX context across scene
# resets. Around 1 GiB on the development card is already reserved at this
# point. Continue only when a further 1.125 GiB remains free on every card.
_warm=False

def room_for_gpu():
    # A simultaneous 1080p game capture can fill all available VRAM. Keep
    # rendering on the existing CPU path while another app owns the device.
    try:
        result=subprocess.check_output(["nvidia-smi","--query-gpu=memory.free","--format=csv,noheader,nounits"],
            encoding="ascii",timeout=5,creationflags=getattr(subprocess,"CREATE_NO_WINDOW",0))
        threshold=1152 if _warm else 1800
        return min(int(x.strip()) for x in result.splitlines() if x.strip())>=threshold
    except (ValueError,OSError,subprocess.SubprocessError): return False

def configure(optix):
    scene=bpy.context.scene
    scene.render.threads_mode='FIXED'
    scene.render.threads=4
    scene.cycles.device='CPU'
    scene.render.use_persistent_data=True
    if not optix: return
    if not room_for_gpu():
        print("GLOAM using CPU while VRAM is occupied.",flush=True)
        return
    plugin=bpy.context.preferences.addons.get("cycles")
    if not plugin: return
    try:
        settings=plugin.preferences
        settings.compute_device_type="OPTIX"
        settings.refresh_devices()
        found=[d for d in settings.devices if d.type=="OPTIX"]
        if not found: return
        for d in settings.devices: d.use=d.type=="OPTIX"
        scene.cycles.device="GPU"
        if hasattr(scene.cycles,"denoising_use_gpu"): scene.cycles.denoising_use_gpu=True
        if hasattr(scene.cycles,"denoiser"): scene.cycles.denoiser='OPTIX'
        print("GLOAM OptiX",", ".join(d.name for d in found),flush=True)
    except (AttributeError,RuntimeError,TypeError) as exc:
        print("GLOAM OptiX setup unavailable:",str(exc)[:160],flush=True)
        scene.cycles.device="CPU"

def shoot(kit,filename,*args,**kwargs):
    global _warm
    scene=bpy.context.scene
    start=time.perf_counter()
    try:
        kit.shoot(str(filename),*args,**kwargs)
    except RuntimeError:
        if scene.cycles.device!="GPU": raise
        print("GLOAM OptiX unavailable at render, retrying on CPU.",flush=True)
        scene.cycles.device="CPU"
        scene.cycles.denoiser='OPENIMAGEDENOISE'
        if hasattr(scene.cycles,"denoising_use_gpu"): scene.cycles.denoising_use_gpu=False
        start=time.perf_counter()
        kit.shoot(str(filename),*args,**kwargs)
    elapsed=time.perf_counter()-start
    if scene.cycles.device=="GPU": _warm=True
    print("GLOAM render",scene.cycles.device,os.path.basename(filename),f"{elapsed:.2f}s",flush=True)
