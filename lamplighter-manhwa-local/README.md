# Make your own AI manhwa with consistent characters, 100% local on 8 GB of VRAM

The workflow and the episode script from the Pi Percent Human video "How to Make Your Own AI Manhwa With Consistent Characters, 100% Free and Local". Episode 1 of *The Lamplighter Who Stole the Night*:
30 panels and two character sheets, drawn on one computer with an 8 GB graphics card, with
Qwen-Image-Edit-2511 (Apache 2.0, so the pictures are yours to use, including on a monetized channel).

- `episode-1-strip.png` - the finished episode as one vertical strip
- `EPISODE-SCRIPT.md` - the recap narration, both character-sheet prompts, and every panel's caption, size,
  references and prompt
- `workflow/lamplighter_panel14_api.json` - the ComfyUI graph that drew panel 14 (drag it onto the ComfyUI canvas)
- `sheets/` - the two character sheets the workflow loads (put them in `ComfyUI/input/`)

## Install

1. ComfyUI: https://github.com/Comfy-Org/ComfyUI
2. The ComfyUI-GGUF add-on (loads .gguf files; we used https://github.com/leejet/ComfyUI-GGUF), in
   `ComfyUI/custom_nodes/`
3. The model, 4-bit: `qwen-image-edit-2511-Q4_K_S.gguf` from
   https://huggingface.co/unsloth/Qwen-Image-Edit-2511-GGUF -> `ComfyUI/models/diffusion_models/`
4. The Lightning LoRA (4 steps instead of 40): `Qwen-Image-Edit-2511-Lightning-4steps-V1.0-bf16.safetensors` from
   https://huggingface.co/lightx2v/Qwen-Image-Edit-2511-Lightning -> `ComfyUI/models/loras/`
5. The text encoder and its vision file: `Qwen2.5-VL-7B-Instruct-Q4_K_M.gguf` and `mmproj-F16.gguf` from
   https://huggingface.co/unsloth/Qwen2.5-VL-7B-Instruct-GGUF -> `ComfyUI/models/text_encoders/` (we saved the
   vision file as `Qwen2.5-VL-7B-Instruct-mmproj-F16.gguf`, beside the encoder)
6. The VAE: `qwen_image_vae.safetensors` from https://huggingface.co/Comfy-Org/Qwen-Image/tree/main/split_files/vae
   -> `ComfyUI/models/vae/`

## Settings

KSampler: steps 4, CFG 1, euler, simple (what the Lightning LoRA was trained for). Size matches the panel's shape:
wide 1344x768 for a city or two people, tall 1024x1344 for a character standing, square 1024x1024 for a close-up
cropped into a strip later. Each character sheet goes in as a picture (Picture 1, Picture 2), and the prompt says who
is in which picture.

## Four tips, each tested on the same seed

1. At CFG 1 the negative prompt does nothing: with and without it, 0 of 917,504
   pixels differ. Put everything you want in the main prompt.
2. Describe shapes, not feelings: "a wall of twilight" drew a brick wall in the sky; "a vertical curtain of pale
   light" drew exactly that.
3. Put the light inside the scene sentence: a dark scene beats "bright" at the end of the prompt.
4. With two characters, say "exactly two people", where each one stands and which way they face.

## Our run

30 panels, all 30 kept on the first try; a typical panel took about
3 minutes; everything, sheets included, took 1.7 hours of drawing.
