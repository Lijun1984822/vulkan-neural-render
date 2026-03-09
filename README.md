# Vulkan Neural Render

Real-time neural radiance field rendering using Vulkan compute shaders.

## Overview

This demo renders an implicit 3D surface defined by a small MLP (Multi-Layer Perceptron) neural network, evaluated entirely on the GPU via Vulkan compute shaders. The scene uses:

- **Neural SDF**: A compact MLP maps 3D positions (with positional encoding) to signed distance values
- **Ray Marching**: Sphere-tracing through the neural distance field
- **Neural Shading**: Position-dependent color prediction
- **Real-time Animation**: Time-varying network weights create organic shape morphing

### Architecture

```
┌─────────────────────────────────────┐
│         Compute Shader              │
│  ┌───────────┐   ┌──────────────┐  │
│  │ Positional │──▶│  MLP Forward │  │
│  │  Encoding  │   │   12→16→8→1  │  │
│  └───────────┘   └──────┬───────┘  │
│                         ▼          │
│               ┌──────────────┐     │
│               │ Ray Marching │     │
│               │ (80 steps)   │     │
│               └──────┬───────┘     │
│                      ▼             │
│               ┌──────────────┐     │
│               │   Shading    │     │
│               │ + Shadows    │     │
│               └──────────────┘     │
└──────────────────┬──────────────────┘
                   ▼
          ┌────────────────┐
          │ Storage Image  │
          └───────┬────────┘
                  ▼
         ┌─────────────────┐
         │ Fullscreen Pass │
         │  (Blit to swap) │
         └─────────────────┘
```

## Requirements

- **Vulkan SDK 1.2+** (tested with 1.4.341.1)
- **CMake 3.20+**
- Bundled dependencies (included in Vulkan SDK):
  - SDL2 (windowing)
  - Volk (dynamic Vulkan loading)
  - VMA (memory allocation)

## Build

```bash
# Configure
cmake -B build -S .

# Build
cmake --build build --config Release

# Run
./build/Release/neural_render.exe
```

## Controls

- **ESC** — Quit

## License

MIT
