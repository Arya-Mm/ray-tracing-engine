# 🚀 Ray Tracing Engine (C++ | CPU + GPU)

A ray tracing engine built from scratch in C++ with both CPU and GPU (CUDA) implementations, simulating realistic light behavior including reflections, soft shadows, and multi-light interactions.

---

## 🔧 Features

### CPU Renderer
- Multi-object rendering (spheres + plane)
- Phong lighting model (diffuse + specular)
- Multiple light sources
- Soft shadows via stochastic sampling
- Recursive reflections
- BVH (Bounding Volume Hierarchy) acceleration

### GPU Renderer (CUDA)
- Parallel ray tracing (1 thread per pixel)
- Massive speed improvement over CPU
- Basic shading + multi-object support

---

## ⚙️ Tech Stack

- C++
- CUDA (GPU acceleration)
- Custom math engine (vectors, rays)
- Recursive rendering pipeline

---

## 🧠 Core Concepts Implemented

- Ray-object intersection
- Light transport simulation
- Reflection (recursive ray tracing)
- Shadow ray casting
- Acceleration structures (BVH)
- GPU parallelization

---

## 📂 Project Structure


ray-tracing-engine/
│
├── cpu/
│ └── raytracer.cpp
│
├── gpu/
│ └── raytracer.cu
│
├── output/
│ └── output.png
│
├── README.md
├── .gitignore
├── LICENSE


---

## 📸 Output

![output](output/output.png)

---

## 🚀 How to Run

### CPU Version

```bash
g++ cpu/raytracer.cpp -o ray
./ray
GPU Version (CUDA)
nvcc gpu/raytracer.cu -o ray_gpu
./ray_gpu
📌 Future Improvements
Real-time OpenGL rendering
Advanced BVH (SAH optimization)
Path tracing (global illumination)
RTX-style rendering pipeline
💡 Key Learning

Rendering is not just graphics — it's physics + optimization + parallel computation.

📬 Author

Arya Mishra