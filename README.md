# 🌆 Chaotic Dhaka: Urban Challenges Visualization

![OpenGL](https://img.shields.io/badge/OpenGL-4.0+-blue.svg)
![C++](https://img.shields.io/badge/C++-17-red.svg)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20macOS-lightgrey.svg)

A comprehensive **2D visualization project** that simulates the major urban challenges faced by **Dhaka, Bangladesh**.  
Developed using **C++** and **OpenGL**, this project merges technical computer graphics with social awareness to create an immersive educational experience.

---

## 📖 Project Overview

**"Chaotic Dhaka"** is an interactive visualization that brings to life four critical urban issues through computer graphics:

- 🚗 **Traffic Congestion** – Realistic traffic simulation with jam mechanics  
- 🌫️ **Environmental Pollution** – Air and water pollution visualization  
- 🌳 **Green Space Scarcity** – Contrast between concrete and limited greenery  
- 🏙️ **Infrastructure Overload** – Building density and safety hazards  

This project serves as both a technical demonstration of graphics concepts and a communication tool for urban planning awareness.

---

## ✨ Key Features

### 🧭 Scene Navigation
- **6 Interactive Scenes**: Introduction, Traffic, Pollution, Green Space, Infrastructure Overload, Conclusion  
- **Smooth Transitions** with arrow key navigation  
- **Fullscreen Adaptive Experience**  

### ⚙️ Technical Implementation
- **136 Distinct Features** across all scenes  
- **Real-Time Animations** – vehicles, particles, environmental effects  
- **Audio Integration** – ambient city and traffic sounds  
- **Cross-Platform Compatibility** – Windows & macOS  

### 🎨 Visual Elements
- **Textured Environments** – PNG-based assets for realism  
- **Particle Systems** – smoke, fire, dust  
- **Dynamic Lighting** – day/night transitions and illumination  
- **Perspective Effects** – realistic 2D projection depth  

---

## 🧰 Technical Stack

| Component | Technology |
|------------|-------------|
| **Language** | C++17 |
| **Graphics API** | OpenGL with GLUT / FreeGLUT |
| **Libraries** | `stb_image`, `miniaudio` |
| **Build System** | CMake |
| **Development Environments** | Visual Studio, Code::Blocks, CLion |


---

## 🚀 Getting Started

### 🧩 Prerequisites
- C++ Compiler (GCC / Clang / MSVC)  
- OpenGL development libraries  
- GLUT / FreeGLUT  

```bash
# Clone the repository
git clone https://github.com/zephyrhasib/Chaotic-Dhaka.git
cd Chaotic-Dhaka

# Create build directory
mkdir build && cd build

# Configure with CMake
cmake ..

# Build the project
make  # or use your IDE's build system

###Running the Application
./ChaoticDhaka  # Or the equivalent executable
```
### Controls
| Key     | Action                                              |
| -------- | --------------------------------------------------- |
| →       | Next scene                                          |
| ←       | Previous scene                                      |
| Q / ESC | Exit application                                    |
| E       | Toggle earthquake simulation (Infrastructure scene) |
| T       | Toggle day/night cycle                              |
| F       | Trigger building fire                               |



## 🌇 Scene Details

### 1️⃣ Introduction Scene
- Displays the project title and overview  
- Semi-transparent background featuring the Dhaka cityscape  
- Professional typography with OpenGL stroke fonts  
- Smooth fade-in transition and ambient background color  

### 2️⃣ Traffic Simulation
- Dual-lane traffic system with **6 different vehicle types**  
- Intelligent **traffic jam simulation** with congestion propagation  
- **Animated clouds and birds** for environmental realism  
- Ambient **traffic and city sounds** for immersion  

### 3️⃣ Pollution Visualization
- Dynamic **camera zoom** over polluted city areas  
- **Animated smoke particles** and pollution cloud layers  
- **Contaminated water bodies** with floating debris and garbage  
- Subtle haze overlay to represent air quality degradation  

### 4️⃣ Green Space Scene
- Sparse and uneven **tree distribution** to emphasize scarcity  
- Contrast between **dense concrete structures** and limited vegetation  
- **Animated trees and clouds** for environmental liveliness  
- Highlights the imbalance between nature and urbanization  

### 5️⃣ Infrastructure Overload
- Over **50 procedurally generated buildings** with random heights and designs  
- **Earthquake simulation** with shaking and building damage effects  
- Realistic **cable network system** with sagging and tangling mechanics  
- **Dynamic day/night cycle** featuring illumination changes  
- Optional **fire simulation** triggered by user input  

### 6️⃣ Conclusion Scene
- Displays a **reflective message and call to action**  
- Fade-in outro with summarized visuals of previous scenes  
- Clean typography and professional layout for closure  

---

## 🎓 Educational Value

This project demonstrates both **technical and societal learning outcomes** through computer graphics:

### 🧠 Computer Graphics Fundamentals
- 2D rendering, coordinate transformations, and texture mapping  
- Layered scene composition and efficient rendering pipelines  

### 🎞️ Animation Techniques
- Particle systems (smoke, fire, dust)  
- Frame-based and interpolated animations  
- Event-driven real-time effects  

### 🧩 Software Architecture
- Modular **scene management system** for scalable development  
- Resource loading, texture caching, and audio handling  
- Cross-platform compatibility using **CMake** and **OpenGL**

### 🌍 Real-World Application
- Demonstrates how **technology can visualize social issues**  
- Raises awareness about **urban planning challenges** in Dhaka  
- Encourages **interactive learning** through simulation-based storytelling  

---

> *“Technology and art come together in Chaotic Dhaka — visualizing challenges to inspire change.”*

