# 动手学 OpenGL：从窗口到交互式贴图立方体

本手册与 `OpenGL_Cpp_Quickstart_Guide.md` 配套。`src/` 中保留按课程编号组织的练习框架，你需要把本手册对应课程的代码写入指定文件。每一课末尾都给出完整参考代码，卡住时可以整段对照，也可以只对照当前函数。

## 0. 项目路线

```text
00_window
  创建窗口、OpenGL Context、加载函数
       ↓
01_triangle
  顶点数据 -> VAO/VBO -> Shader -> Draw
       ↓
02_cube
  3D 顶点 -> MVP -> 深度测试 -> 立方体
       ↓
03_texture
  UV -> Texture -> PPM -> 纹理立方体
       ↓
04_interactive_cube
  Camera -> Mouse/Scroll -> Auto Rotate
       ↓
最终成果：可旋转、缩放、贴图的 3D 立方体
```

## 第 1 课：创建窗口与 OpenGL Context

**代码：** 本节的带注释窗口骨架
**目标：** 建立最小 OpenGL 程序。

关键步骤：

1. `glfwInit()` 初始化 GLFW。
2. `glfwWindowHint()` 请求 OpenGL 3.3 Core Profile。
3. `glfwCreateWindow()` 创建窗口。
4. `glfwMakeContextCurrent()` 将 Context 设为当前线程的 Context。
5. `gladLoadGL(glfwGetProcAddress)` 加载 OpenGL 函数。
6. `glClear()` 清屏，`glfwSwapBuffers()` 显示，`glfwPollEvents()` 处理事件。

最小窗口骨架如下，注释标出了初始化、创建 Context 和主循环的边界：

```cpp
#include <glad/gl.h>        // GLAD 声明和函数加载入口
#include <GLFW/glfw3.h>     // 窗口、Context 和输入事件

int main() {
    if (!glfwInit()) return 1; // 初始化 GLFW，失败时不要继续调用 GLFW API
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3); // 请求 OpenGL 3.x
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3); // 请求 OpenGL 3.3
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // 使用现代 Core Profile

    GLFWwindow* window = glfwCreateWindow(900, 600, "OpenGL", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; } // 创建失败时释放 GLFW
    glfwMakeContextCurrent(window);             // 后续 GL 调用依赖这个当前 Context
    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) return 1; // 加载函数指针

    while (!glfwWindowShouldClose(window)) {    // 每次循环渲染一帧
        glClearColor(0.08f, 0.10f, 0.14f, 1.0f); // 设置清屏颜色
        glClear(GL_COLOR_BUFFER_BIT);             // 清除颜色缓冲
        glfwSwapBuffers(window);                  // 显示后缓冲
        glfwPollEvents();                         // 处理窗口和输入事件
    }
    glfwDestroyWindow(window); // 销毁窗口资源
    glfwTerminate();            // 结束 GLFW
}
```

**观察：** 窗口标题和背景色；控制台输出的 OpenGL 版本。

**练习：** 修改窗口标题、尺寸和 `glClearColor()` 的颜色。

**验收：** 程序能够创建窗口，正常关闭，并打印 OpenGL 版本。

## 第 2 课：绘制第一个三角形

**代码：** 本节的带注释 VBO/VAO 与绘制片段
**目标：** 理解最小可编程渲染流程。

### 本课代码写在哪里

本课只修改：`src/01_triangle.cpp`。

请按下面顺序动手：

1. 打开 `src/01_triangle.cpp`，保留文件头注释和 `main()`。
2. 先把第 1 课的窗口初始化代码写入 `main()`，确认窗口可以创建。
3. 按“Shader 编译函数 → Shader Program 链接函数 → 顶点数组 → VAO/VBO → 主循环绘制”的顺序写代码。
4. 本课完整参考代码位于本文末尾的“附录 A”，复制时目标路径就是 `src/01_triangle.cpp`。
5. 写完后使用下面的命令编译和运行；如果 PowerShell 拦截脚本，保留 `ExecutionPolicy Bypass` 参数。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 01_triangle -Run
```

不要把三角形代码写回 `src/00_window.cpp`；第 1 课负责窗口，第 2 课从 `src/01_triangle.cpp` 开始形成第一个可绘制目标。

### 2.1 顶点数据

三个二维平面位置以三维向量形式提交：每个顶点包含 x、y、z。数据最初位于 CPU 内存，随后通过 `glBufferData()` 上传到 VBO。

### 2.2 顶点属性

`glVertexAttribPointer()` 告诉 OpenGL 如何解析缓冲区：

- 属性位置 0；
- 每个顶点 3 个 float；
- 不归一化；
- 每个顶点步长 3 个 float；
- 起始偏移为 0。

### 2.3 Shader

Vertex Shader 把位置写入 `gl_Position`；Fragment Shader 输出橙色。两个 Shader 编译并链接成 Program 后，通过 `glUseProgram()` 激活。

### 2.4 绘制

`glDrawArrays(GL_TRIANGLES, 0, 3)` 表示从第 0 个顶点开始，使用 3 个顶点绘制三角形。

**练习：** 修改三个顶点位置和片段颜色；尝试增加第四个顶点并绘制两个三角形。

下面展示顶点数据如何经过 VBO 上传、VAO 配置并发起绘制。Shader 需要先编译并链接为 `program`，这里用省略号表示该部分：

```cpp
const float vertices[] = { // 三个二维三角形顶点，每个位置用 xyz 表示
    -0.6f, -0.5f, 0.0f,
     0.6f, -0.5f, 0.0f,
     0.0f,  0.6f, 0.0f
};
GLuint vao = 0, vbo = 0;
glGenVertexArrays(1, &vao); // 创建顶点格式配置对象
glGenBuffers(1, &vbo);      // 创建顶点数据缓冲
glBindVertexArray(vao);      // 后续属性设置归这个 VAO 管理
glBindBuffer(GL_ARRAY_BUFFER, vbo); // 绑定要写入的顶点缓冲
glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW); // 上传顶点数据
glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr); // 属性 0 每顶点 3 个 float
glEnableVertexAttribArray(0); // 启用顶点位置属性

// 绘制前还需 glUseProgram(program)，激活已链接的 Shader Program
glDrawArrays(GL_TRIANGLES, 0, 3); // 从顶点 0 取 3 个顶点组成一个三角形
```

**验收：** 能解释 VAO、VBO、Shader Program 和 `glDrawArrays()` 的关系。

## 第 3 课：绘制 3D 立方体

**代码：** 本节的带注释 MVP 与深度测试片段
**目标：** 理解三维顶点、MVP 与深度缓冲。

### 本课代码写在哪里

本课只修改：`src/02_cube.cpp`。

`src/02_cube.cpp` 是本课唯一需要修改的文件。请按下面方向写：

1. 先把 `src/01_triangle.cpp` 中的窗口、Shader、VAO/VBO 结构复制到 `src/02_cube.cpp`。
2. 将三角形顶点数组替换为 36 个立方体顶点，加入 `glEnable(GL_DEPTH_TEST)`。
3. 在 Shader 中增加 `uniform mat4 uMVP`，在每帧用 GLM 构造 Model、View、Projection，并用 `glUniformMatrix4fv()` 上传。
4. 窗口大小回调写在 `src/02_cube.cpp`，每帧根据 framebuffer 宽高更新 viewport 和 Projection 的 aspect。
5. 本课完整参考代码位于本文末尾的“附录 B”，目标路径是 `src/02_cube.cpp`。

完成后使用目标 `02_cube` 验证本课：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 02_cube -Run
```

本课的 Shader 仍然可以写成 `src/02_cube.cpp` 中的字符串；如果后续想拆出 `.glsl` 文件，再统一放到 `assets/shaders/`，不要混入 `build/` 目录。

立方体有 6 个面，每个面由 2 个三角形组成，因此示例直接提交 36 个顶点。开启深度测试后，GPU 根据深度缓冲判断哪些片段应该被遮挡。

每帧构造三个矩阵：

- Model：示例中使用旋转矩阵。
- View：`glm::lookAt()` 构造观察矩阵。
- Projection：`glm::perspective()` 构造透视投影矩阵。

组合方式：`MVP = Projection * View * Model`。Vertex Shader 使用 MVP 将局部顶点变换到裁剪空间。

**练习：** 修改摄像机位置、投影视场角和旋转速度；注释 `glEnable(GL_DEPTH_TEST)` 观察遮挡异常。

下面展示每帧构造 MVP 并开启深度测试的核心代码。`program`、`vao` 和 `vertexCount` 由初始化阶段创建：

```cpp
glEnable(GL_DEPTH_TEST); // 启用深度比较，正确处理物体前后遮挡

const glm::mat4 model = glm::mat4(1.0f); // 模型矩阵：这里保持立方体在原点
const glm::mat4 view = glm::lookAt( // 观察矩阵：从摄像机位置看向目标点
    glm::vec3(2.0f, 2.0f, 3.0f), // 摄像机位置
    glm::vec3(0.0f),              // 观察目标
    glm::vec3(0.0f, 1.0f, 0.0f)  // 世界上方向
);
const glm::mat4 projection = glm::perspective( // 透视投影矩阵
    glm::radians(45.0f), aspect, 0.1f, 100.0f // 视场角、宽高比、近/远裁剪面
);
const glm::mat4 mvp = projection * view * model; // 列向量约定下从右向左变换

glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // 每帧同时清颜色与深度
// 将 mvp 上传给 Shader 的 uniform 后，绑定 VAO 并提交顶点绘制
```

**验收：** 能说明为什么 3D 场景需要深度测试，以及 MVP 三个矩阵的意义。

## 第 4 课：纹理映射

**代码：** 本节的带注释纹理与相机片段
**目标：** 理解顶点 UV、纹理对象和片段采样。

### 本课代码写在哪里

本课只修改：`src/03_texture.cpp`。

`src/03_texture.cpp` 是本课唯一需要修改的文件。请按下面方向写：

1. 从 `src/02_cube.cpp` 复制窗口、MVP、深度测试和立方体绘制结构。
2. 将每个顶点从 `xyz` 扩展为 `xyzuv`，在 VAO 中配置 location 0 和 location 1。
3. 在 `src/03_texture.cpp` 中实现 `loadPpmP3()`，读取 `assets/checker.ppm` 的 P3 像素。
4. 创建纹理对象，设置 Wrap、Filter、`glTexImage2D()` 和 `glGenerateMipmap()`。
5. 在 Fragment Shader 中使用 `sampler2D`，绘制前绑定纹理单元 0。
6. 本课完整参考代码位于本文末尾的“附录 C”，目标路径是 `src/03_texture.cpp`；程序必须从项目根目录启动。

使用目标 `03_texture` 编译和运行，确认静态纹理立方体显示正确，再进入下一课：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 03_texture -Run
```

不要把纹理代码直接修改到 `src/02_cube.cpp`；这样可以保留一个没有纹理的 MVP 对照版本。

每个顶点由 5 个 float 组成：3 个位置分量和 2 个纹理坐标分量。VAO 分别配置 location 0 和 location 1。Vertex Shader 将 UV 传给 Fragment Shader，Fragment Shader 使用 `texture(uTexture, TexCoord)` 取样。

纹理上传流程：

1. 从 `assets/checker.ppm` 读取 P3 格式像素。
2. 创建并绑定 `GL_TEXTURE_2D`。
3. 设置 Wrap 和 Filter 参数。
4. 使用 `glTexImage2D()` 上传 RGB 数据。
5. 使用 `glGenerateMipmap()` 生成 Mipmap。
6. 绘制时激活纹理单元 0 并绑定纹理。

**练习：** 修改 PPM 颜色；尝试 `GL_REPEAT` 与 `GL_CLAMP_TO_EDGE`；改变 UV 范围。

片段着色器从纹理采样的最小示例：

```glsl
#version 330 core                         // 与 OpenGL 3.3 Core 对应
in vec2 TexCoord;                         // 接收顶点着色器插值后的 UV
out vec4 FragColor;                       // 输出当前片段颜色
uniform sampler2D uTexture;                // 由 CPU 绑定的二维纹理
void main() {
    FragColor = texture(uTexture, TexCoord); // 按 UV 从纹理读取颜色
}
```

上传纹理时，顶点的属性布局也要与 Shader 输入一致：

```cpp
constexpr GLsizei stride = 5 * sizeof(float); // 每顶点 xyzuv，共 5 个 float
// 位置从每个顶点开头读取 3 个 float
glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
glEnableVertexAttribArray(0);
// UV 紧接在 xyz 之后，因此字节偏移是 3 个 float
glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                      reinterpret_cast<void*>(3 * sizeof(float)));
glEnableVertexAttribArray(1);
```

**验收：** 六个立方体面都能显示纹理，纹理不会因为顶点属性步长错误而错位。

## 第 5 课：鼠标旋转与滚轮缩放

**代码：** 本节的带注释纹理与相机片段
**目标：** 把用户输入转换为摄像机参数。

### 本课代码写在哪里

本课只修改：`src/04_interactive_cube.cpp`。

`src/04_interactive_cube.cpp` 是本课唯一需要修改的文件。请按下面方向写：

1. 从 `src/03_texture.cpp` 复制纹理立方体结构，先让静态纹理立方体正常显示。
2. 在文件顶部定义 `yaw`、`pitch`、`distance`、鼠标拖动状态和上一次光标位置。
3. 在 `main()` 前实现 `framebufferSizeCallback`、`mouseButtonCallback`、`cursorPositionCallback`、`scrollCallback` 和 `processInput`。
4. 注册 GLFW 回调，在主循环中计算 `deltaTime`，再根据 yaw、pitch、distance 计算轨道相机位置。
5. 把 F、R、ESC 的处理集中写入 `processInput()`。
6. 本课完整参考代码位于本文末尾的“附录 D”，目标路径是 `src/04_interactive_cube.cpp`。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 04_interactive_cube -Run
```

本课完成后，`src/04_interactive_cube.cpp` 才是最终综合程序；前面的 `00_window.cpp`、`01_triangle.cpp`、`02_cube.cpp` 和 `03_texture.cpp` 保留为独立的学习对照版本。

### 5.1 鼠标旋转

左键按下时记录光标位置；移动时计算 dx/dy，更新 yaw/pitch。pitch 被限制在 [-89°, 89°]，避免视线方向与世界上方向向量接近平行。

### 5.2 滚轮缩放

滚轮改变摄像机到观察目标的距离。距离被限制在 [2, 9]，避免相机过近或过远。

### 5.3 摄像机位置

根据 yaw、pitch、distance 计算摄像机在球面轨道上的位置，再通过 `glm::lookAt()` 生成 View 矩阵。

### 5.4 其他按键

- `F`：切换自动旋转。
- `R`：重置观察角度和距离。
- `ESC`：退出。

**练习：** 调整鼠标灵敏度、缩放速度和距离范围；让自动旋转速度与帧率无关。

相机轨道位置可由 yaw、pitch 和距离计算。下面展示鼠标回调更新角度的简化代码：

```cpp
// cursorX/cursorY 是当前光标位置；lastX/lastY 保存上一次位置
const float dx = static_cast<float>(cursorX - lastX); // 水平位移
const float dy = static_cast<float>(cursorY - lastY); // 垂直位移
lastX = cursorX; // 更新基准点，下一次只计算增量
lastY = cursorY;
yaw += dx * sensitivity; // 水平拖动改变方位角
pitch -= dy * sensitivity; // 垂直拖动改变俯仰角
pitch = std::clamp(pitch, -89.0f, 89.0f); // 避免视线接近竖直时相机上方向退化

// 滚轮回调中限制相机距离，防止穿进模型或离得太远
distance = std::clamp(distance - static_cast<float>(yOffset) * zoomSpeed,
                      minDistance, maxDistance);
```

**验收：** 鼠标拖动能连续旋转立方体，滚轮能缩放，窗口改变大小后画面比例正常。

## 第 6 课：综合验收

### 本课代码写在哪里

第 6 课不再新建源码文件，继续验收和完善完整程序：`src/04_interactive_cube.cpp`。

请在项目根目录执行下面的命令：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 04_interactive_cube -Run
```

如果某项验收失败，回到 `src/04_interactive_cube.cpp` 修改对应区域：窗口或 GLAD 问题看初始化部分，Shader 或纹理问题看资源创建部分，旋转和缩放问题看回调与相机计算部分，窗口变形问题看 framebuffer 回调和 Projection 更新部分。完成后再重复编译运行，不要修改 `build/Release/` 中生成的 `.exe`。

逐项检查：

- [ ] 窗口正常创建，控制台能打印 OpenGL 版本。
- [ ] 立方体六个面均可见，前后遮挡正确。
- [ ] 纹理在六个面上正确显示。
- [ ] 鼠标左键拖动可以改变观察方向。
- [ ] 鼠标滚轮可以拉近和拉远。
- [ ] `F` 可以切换自动旋转。
- [ ] `R` 可以重置视角。
- [ ] `ESC` 可以正常退出。
- [ ] 调整窗口大小后 viewport 和投影宽高比正确。

## 常见错误排查

| 现象 | 常见原因 | 检查方向 |
|---|---|---|
| 窗口创建失败 | 驱动不支持所请求的 OpenGL 版本 | 检查 OpenGL 3.3 Core 支持 |
| GL 函数崩溃或为空 | GLAD 未成功加载，或 Context 未设为当前 | 检查 `glfwMakeContextCurrent` 和 `gladLoadGL` |
| Shader 编译失败 | GLSL 语法或版本不匹配 | 输出 Shader Info Log |
| 物体全黑/遮挡错误 | 深度测试未启用或深度缓冲未清除 | 检查 `GL_DEPTH_TEST` 和 `glClear` |
| 纹理错位 | 顶点 stride/offset/UV 不匹配 | 检查 5-float 顶点布局 |
| 纹理文件找不到 | 工作目录不在项目根目录 | 从项目根目录运行 |
| 窗口拉伸后模型变形 | viewport 或 projection aspect 未更新 | 使用 framebuffer 宽高比 |

## 进一步拓展

完成基础项目后，再按以下顺序扩展：

1. 每个立方体面使用不同纹理。
2. 增加模型平移、旋转和缩放键位。
3. 添加法线、方向光和 Phong 光照。
4. 使用 EBO 组织索引数据。
5. 使用 stb_image 读取 PNG/JPG。
6. 使用 Assimp 加载外部 3D 模型。

---

## 7. 综合理解：从“能显示”到“知道为什么能显示”

前 6 课已经覆盖了一个最小的现代 OpenGL 项目，但如果只记住函数调用顺序，遇到黑屏、Shader 报错、纹理错位或窗口变形时仍然很难定位问题。本节把这些代码放进同一套模型中。建议每完成一课，都用自己的话回答本节对应的问题；回答不出来时，回到代码和附录，而不是继续堆功能。

### 7.1 先建立四个角色的边界

一个 OpenGL C++ 程序至少包含四个角色：

| 角色 | 负责什么 | 在本项目中的对象 |
|---|---|---|
| C++ 应用程序 | 组织流程、保存状态、读取文件、提交命令 | `main()`、纹理加载函数、输入状态 |
| GLFW | 创建窗口、创建 OpenGL Context、接收窗口和输入事件 | `GLFWwindow*`、回调、`glfwPollEvents()` |
| GLAD | 在 Context 创建后加载 OpenGL 函数入口 | `gladLoadGL()` |
| OpenGL 驱动/GPU | 执行 Shader、处理顶点和片段、写入 framebuffer | VAO、VBO、纹理、深度测试、Shader Program |

GLM 也需要单独理解：它只是 C++ 端的数学库，负责在 CPU 上构造向量和矩阵；`glm::mat4` 不会自动上传到 GPU，必须通过 `glUniformMatrix4fv()` 发送给当前 Program。

窗口和 Context 不是同一个概念。窗口是操作系统层面的可见对象，Context 保存 OpenGL 状态、资源和当前绘制目标。`glfwMakeContextCurrent(window)` 之后，当前线程的 OpenGL 调用才知道作用于哪个 Context；GLAD 也必须在 Context 创建之后加载。

### 7.2 OpenGL 是状态机：先绑定，再操作

OpenGL 的很多函数没有把对象作为普通 C++ 参数传入，而是操作某个“当前绑定对象”。例如：

```cpp
glBindBuffer(GL_ARRAY_BUFFER, vbo);
glBufferData(GL_ARRAY_BUFFER, size, data, GL_STATIC_DRAW);
```

第二行不是向任意 VBO 写数据，而是向当前绑定在 `GL_ARRAY_BUFFER` 目标上的 VBO 写数据。纹理、VAO、Program 也有类似规则。读代码时要养成一个习惯：每看到一次 `glBufferData()`、`glVertexAttribPointer()`、`glTexParameteri()` 或 `glUniform...()`，先向上寻找它依赖的当前状态。

本项目最需要记住的状态关系如下：

| 调用 | 依赖的当前状态 | 作用范围 |
|---|---|---|
| `glBufferData(GL_ARRAY_BUFFER, ...)` | 当前 `GL_ARRAY_BUFFER` | 修改当前 VBO 的存储 |
| `glVertexAttribPointer(...)` | 当前 VAO 和当前 VBO | 把属性位置映射到 VBO 的布局 |
| `glEnableVertexAttribArray(0)` | 当前 VAO | 启用 VAO 中的属性 0 |
| `glUseProgram(program)` | 当前 Program | 决定后续绘制使用的 Shader |
| `glUniformMatrix4fv(...)` | 当前 Program | 修改该 Program 的 uniform |
| `glTexParameteri(GL_TEXTURE_2D, ...)` | 当前 `GL_TEXTURE_2D` | 修改当前纹理的采样参数 |
| `glUniform1i(location, 0)` | 当前 Program | 告诉 sampler 使用纹理单元 0 |

因此，`VAO` 不是顶点数据本身，`VBO` 也不是 Shader 的输入变量。VBO 保存字节，VAO 保存“如何读取这些字节”的配置，Shader 的 `layout(location = 0)` 再把这套配置接到 `aPos` 上。三者缺一不可。

### 7.3 一次绘制到底经过哪些阶段

本项目的 `glDrawArrays(GL_TRIANGLES, 0, count)` 会启动一条固定顺序的 GPU 流程：

```text
VBO 中的顶点字节
  ↓  VAO 按 stride/offset 拆成顶点属性
Vertex Shader：逐顶点执行，写 gl_Position 和其他输出
  ↓
图元装配与裁剪：按 GL_TRIANGLES 组成三角形，去掉视锥体外部分
  ↓
光栅化：把三角形覆盖范围转换成片段，并插值 UV 等输出
  ↓
Fragment Shader：逐片段计算颜色
  ↓
深度、模板、混合等测试
  ↓
Framebuffer：写入颜色和深度
```

“片段”不一定等于最终屏幕上的一个像素。它是光栅化阶段为某个像素位置生成的候选结果，之后还要经过深度测试、裁剪、混合等操作，才可能写入 framebuffer。这样就能理解两个常见现象：Fragment Shader 输出了颜色但画面仍然看不到，可能是片段被深度测试丢弃；顶点 Shader 没有正确写 `gl_Position`，后续阶段则没有有效的可见三角形。

### 7.4 坐标变换要追踪到透视除法

在 `02_cube.cpp` 中，一个立方体顶点经历以下变化：

```text
局部坐标 Model
  -- model --> 世界坐标 World
  -- view --> 观察坐标 View/Eye
  -- projection --> 裁剪坐标 Clip
  -- 除以 w --> 标准化设备坐标 NDC
  -- glViewport --> 屏幕坐标
```

`MVP = Projection * View * Model` 的右侧 `Model` 最先作用于顶点。Vertex Shader 写入的 `gl_Position` 是裁剪坐标，不是最终屏幕像素坐标。OpenGL 随后会自动执行透视除法：

```text
NDC.x = Clip.x / Clip.w
NDC.y = Clip.y / Clip.w
NDC.z = Clip.z / Clip.w
```

透视投影会让远处顶点拥有不同的 `w`，除法后远处物体显得更小。`vec4(aPos, 1.0)` 中的 `w=1` 表示位置；方向向量通常使用 `w=0`，因为平移不应影响方向。这个区别会在后续光照课程中再次出现。

窗口变化时要同时考虑两个尺寸：窗口逻辑尺寸和 framebuffer 像素尺寸。高 DPI 屏幕上二者可能不同，所以 viewport 和投影宽高比应使用 `glfwGetFramebufferSize()` 返回的像素尺寸。若只更新 viewport 而不更新 `aspect`，画面可能拉伸；若只更新 `aspect` 而不更新 viewport，绘制区域可能不覆盖整个 framebuffer。

### 7.5 深度测试的三个必要条件

立方体正确遮挡依赖三个条件：

1. Context 有深度缓冲。GLFW 创建窗口时通常会提供默认深度缓冲。
2. 使用 `glEnable(GL_DEPTH_TEST)` 打开深度测试。
3. 每帧使用 `glClear(GL_DEPTH_BUFFER_BIT)` 清除上一帧深度。

默认深度函数通常是 `GL_LESS`：新片段的深度小于当前深度时才通过。深度值不是简单的世界坐标 z，而是经过投影、透视除法和深度范围映射后的值。近裁剪面设置得过小、远裁剪面设置得过大，会让深度精度更多地集中在近处，远处容易出现闪烁，这就是常说的 z-fighting 风险。

诊断深度问题时按这个顺序做实验：

```cpp
// 暂时关闭深度测试：如果画面变化，说明遮挡链路确实参与了结果。
glDisable(GL_DEPTH_TEST);

// 暂时只清颜色：如果出现上一帧残影，说明忘记清深度或颜色缓冲。
glClear(GL_COLOR_BUFFER_BIT);
```

实验完成后要恢复原状态。不要把“关闭深度测试”当成修复方案，它只适合帮助判断问题来自哪里。

### 7.6 Shader 错误要区分编译、链接和运行结果

Shader 问题至少分三层：

| 层次 | 检查内容 | 典型错误 |
|---|---|---|
| C++ 编译 | C++ 语法和类型 | `createProgram` 未声明、缺少 `<cmath>` |
| Shader 编译 | 单个 GLSL 阶段语法 | `#version` 错误、`mat` 应写成 `mat4` |
| Program 链接 | 阶段之间接口和类型 | Vertex Shader 输出与 Fragment Shader 输入不匹配 |
| 绘制结果 | 运行时状态和数据 | 黑屏、纹理错位、物体消失 |

OpenGL 3.3 Core 对应 GLSL 3.30，因此当前 Shader 应写：

```glsl
#version 330 core
```

编译 Vertex Shader 时必须传 `GL_VERTEX_SHADER`，编译 Fragment Shader 时必须传 `GL_FRAGMENT_SHADER`。编译成功后仍必须检查 `GL_LINK_STATUS`。如果 `glGetUniformLocation()` 返回 `-1`，先确认 uniform 名称拼写正确，并确认它没有被 Shader 优化掉；不要把 `-1` 当作有效位置上传。

排查 Shader 时，先缩小问题范围：让 Vertex Shader 只写固定位置，让 Fragment Shader 只输出固定颜色；确认三角形出现后，再逐步加入矩阵、纹理和输入。每次只恢复一个变量，才能知道是哪一层引入了问题。

### 7.7 纹理不是“图片文件”，而是采样状态加像素存储

`assets/checker.ppm` 是磁盘上的文件；`Image` 是 CPU 内存中的像素；`GLuint texture` 是 GPU 纹理对象句柄；`sampler2D` 是 Shader 中用于采样的接口。它们不是同一个东西，完整链路是：

```text
PPM 文件
  → loadPpmP3()
CPU RGB 字节
  → glTexImage2D()
GPU 纹理对象
  → 纹理单元 0
sampler2D uTexture
  → texture(uTexture, TexCoord)
片段颜色
```

纹理对象和纹理单元也要区分。`glActiveTexture(GL_TEXTURE0)` 选择槽位，`glBindTexture(GL_TEXTURE_2D, texture)` 把对象放进槽位，`glUniform1i(textureLocation, 0)` 告诉 Shader 去读取槽位 0。Sampler uniform 保存的是单元编号，不是纹理对象句柄。

纹理错位时依次检查：

1. `xyzuv` 是否确实每顶点 5 个 `float`。
2. position 的 stride 是否为 `5 * sizeof(float)`，offset 是否为 0。
3. UV 的 stride 是否同样为 5 个 `float`，offset 是否为 `3 * sizeof(float)`。
4. 顶点 Shader 的 location 是否与 VAO 一致。
5. Fragment Shader 是否声明了 `in vec2 TexCoord` 和 `uniform sampler2D`。
6. 纹理是否绑定到了 Shader 使用的纹理单元。
7. PPM 的宽度、高度、最大分量值和 RGB 数量是否匹配。

初学阶段使用 P3 PPM 是为了看清“读取数字并上传像素”的过程；实际项目应使用成熟图片库，并关注通道顺序、行方向、透明度和 `GL_UNPACK_ALIGNMENT` 等问题。

### 7.8 输入回调与主循环各自负责什么

回调适合接收离散事件和记录原始输入：左键按下、鼠标移动、滚轮滚动、窗口尺寸变化。主循环适合处理每帧状态：ESC 是否按下、自动旋转是否开启、根据 `deltaTime` 更新相机。

不要在鼠标回调中直接重建所有矩阵，也不要用“每帧加一个固定角度”实现动画。固定角度会让不同帧率的速度不同，正确方式是：

```cpp
const float deltaTime = currentTime - previousTime;
yaw += angularSpeed * deltaTime;
```

`F` 和 `R` 这种切换键需要做按键边沿检测：记录上一帧是否按下，只有从“未按下”变为“按下”时切换一次。ESC 这种退出键则可以在按下期间持续设置 `glfwSetWindowShouldClose()`。

### 7.9 资源生命周期和代码结构

当前附录把所有内容写在一个 `.cpp` 中，是为了让初学者看到完整链路。继续扩展时应按职责拆分：

```text
窗口/Context 初始化
  → Shader 编译器和 Program
  → 网格或 VAO/VBO
  → 图片加载和纹理
  → 相机与输入
  → 每帧更新
  → 每帧绘制
  → 逆序释放
```

GPU 对象通常由整数句柄表示，但句柄不是 C++ 的所有权对象。`glGen*()` 创建资源，`glDelete*()` 释放资源；Program 链接后可以删除临时 Shader，Context 销毁后其资源也会失效。后续写 RAII 封装时，应让每个封装类型明确“谁创建、谁释放、能否移动、是否允许复制”。

### 7.10 每课的综合练习

完成基本验收后，再做下面的实验。每次实验先记录预期现象，再修改一处，最后恢复或保留结果。

| 课程 | 实验 | 你应观察到什么 |
|---|---|---|
| 00 | 请求 3.3 改成 3.0，打印版本和 Renderer | Context 可能创建失败或版本不同，理解请求版本不是保证版本 |
| 01 | 把 `#version 330 core` 改错，观察 Shader Info Log | C++ 仍可能编译成功，但运行时 Shader 编译失败 |
| 01 | 把 `GL_FRAGMENT_SHADER` 写成 `GL_VERTEX_SHADER` | 单个 Shader 可能编译失败或 Program 链接失败 |
| 01 | 改 stride 或关闭属性 0 | 三角形消失或顶点位置异常 |
| 02 | 注释 `glEnable(GL_DEPTH_TEST)` 或不清深度缓冲 | 立方体前后遮挡错误或出现残影 |
| 02 | 改 near/far plane 和 field of view | 观察裁剪、透视强度和深度精度变化 |
| 03 | 修改 wrap/filter 和 UV 范围 | 观察重复、边缘夹取、放大模糊和缩小闪烁 |
| 03 | 故意把 UV offset 写错 | 认识 stride、offset 与纹理错位的因果关系 |
| 04 | 关闭帧时间修正，改变窗口拖动或负载 | 观察自动旋转速度对帧率的依赖 |
| 04 | 记录回调产生的 yaw/pitch/distance | 理解事件输入如何变成相机状态 |

每个实验完成后，都应该能回答“哪一个 OpenGL 状态或数据布局导致了这个现象”。这比只记住修复代码更重要。

### 7.11 从本项目继续学习的路线

建议按下面的依赖关系继续，而不是直接跳到模型加载：

1. **索引绘制：** 使用 EBO 和 `glDrawElements()`，理解 VAO 如何保存索引缓冲。
2. **颜色与插值：** 为顶点增加颜色属性，观察 Rasterizer 如何插值到 Fragment Shader。
3. **光照基础：** 加入法线、法线矩阵、方向光和 Phong/Blinn-Phong 光照。
4. **相机完善：** 从轨道相机扩展到自由飞行相机，区分世界上方向、相机前方向和右方向。
5. **透明与混合：** 学习 `glEnable(GL_BLEND)`、深度写入和透明物体排序。
6. **帧缓冲：** 使用离屏 framebuffer 做后处理和拾取。
7. **资源系统：** 使用 stb_image、Assimp 和 RAII 封装 Shader、Texture、Mesh。
8. **现代渲染：** 阴影、HDR、法线贴图、PBR 和 GPU 性能分析。

达到第 3、4 步后，才能比较稳地阅读更复杂的引擎或模型加载代码；否则容易把“模型数据问题、坐标变换问题、纹理问题、光照问题”混在一起。

### 7.12 推荐资料

下面资料分别适合查 API、学教程和补数学。在线资料的版本可能更新，阅读时优先看与 OpenGL 3.3 Core 相符的章节。

- [Khronos OpenGL Wiki：Rendering Pipeline Overview](https://wikis.khronos.org/opengl/Rendering_Pipeline_Overview)：查渲染阶段和 OpenGL 术语。
- [Khronos OpenGL Wiki：Shader Compilation](https://wikis.khronos.org/opengl/Shader_Compilation)：查 Shader 编译、链接和日志。
- [Khronos OpenGL Wiki：Depth Test](https://wikis.khronos.org/opengl/Depth_Test)：查深度测试状态和比较规则。
- [LearnOpenGL：Hello Triangle](https://learnopengl.com/Getting-started/Hello-Triangle)：用一个三角形串起 VAO、VBO 和 Shader。
- [LearnOpenGL：Coordinate Systems](https://learnopengl.com/Getting-started/Coordinate-Systems)：解释坐标空间、裁剪和透视除法。
- [OpenGL Programming Guide（红宝书，第 9 版）](https://www.opengl-redbook.com/)：适合按 API 和现代 OpenGL 主题查阅；阅读时结合 3.3 Core 的差异。
- [OpenGL SuperBible（第 7 版）](https://www.openglsuperbible.com/)：适合从完整示例理解对象、状态和程序结构。
- 《Real-Time Rendering》第 4 版：适合继续学习坐标变换、光照、阴影、可见性和渲染算法。
- 《Mathematics for 3D Game Programming and Computer Graphics》第 3 版：适合补向量、矩阵、四元数和相机数学。

---

# 附录：完整参考代码

下面的代码是每一课的完整参考实现。练习时先打开对应的 `src/*.cpp` 壳文件，按照正文中的顺序自己写；只有编译错误或逻辑问题无法解决时，再对照对应附录。每段代码都必须放回标题中写明的路径。

## 附录 0：`src/00_window.cpp`

将下面完整代码写入 `src/00_window.cpp`，然后使用文件头的命令编译运行。

```cpp
// ============================================================================
// 练习 00：创建 OpenGL 窗口与 Context
// 完整源码位置：src/00_window.cpp
// 对应手册：docs/动手学OpenGL_自学手册.md》第 1 课
//
// 运行：powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 00_window -Run
// ============================================================================
// GLAD 声明 OpenGL 函数类型，并在 Context 创建后加载实际函数地址。
#include <glad/gl.h>
// GLFW 负责窗口、OpenGL Context 以及键盘鼠标事件。
#include <GLFW/glfw3.h>

#include <cmath>
#include <iostream>

// 每个附录都是一个独立程序，因此从 main() 开始完成初始化、绘制和释放。
int main()
{
    // 1. 初始化 GLFW；失败时不要继续调用 GLFW API。
    // 初始化 GLFW；失败时没有可用的窗口系统，立即返回。
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }

    // 2. 请求 OpenGL 3.3 Core Profile。
    // 这些 Hint 必须在创建窗口前设置，决定新 Context 请求的 OpenGL 版本和模式。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // 3. 创建窗口和 OpenGL Context。
    // 创建窗口时同时创建与之关联的 OpenGL Context。
    GLFWwindow* window = glfwCreateWindow(640, 380, "QuickOpenGL - Window", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return 1;
    }

    // 4. 让这个 Context 成为当前线程的 Context。
    // 只有当前线程拥有有效 Context 后，glXXX 函数调用才有作用。
    glfwMakeContextCurrent(window);

    // 5. Context 创建后才能加载 OpenGL 函数指针。
    // GLFW 提供地址查询入口，GLAD 用它加载当前驱动支持的 OpenGL 函数。
    if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))) {
        std::cerr << "Failed to load OpenGL functions.\n";
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // 查询驱动报告的版本和渲染器，确认 Context 确实创建成功。
    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << '\n';
    std::cout << "Renderer: " << glGetString(GL_RENDERER) << '\n';

    // 6. 主循环：清屏、显示当前帧、处理输入事件。
    // 每次循环完成一帧：处理输入、更新状态、清除缓冲、绘制、交换前后缓冲。
    while (!glfwWindowShouldClose(window)) {
        // 使用经过的秒数驱动动画，避免把动画速度写死为某个帧数。
        const float time = static_cast<float>(glfwGetTime());

        // 三个颜色通道使用不同相位，形成缓慢变化的“五彩斑斓的黑”。
        const float red = 0.050f + 0.150f * (std::sin(time) + 1.0f) * 0.5f;
        const float green = 0.030f + 0.120f * (std::sin(time + 2.0f) + 1.0f) * 0.5f;
        const float blue = 0.080f + 0.180f * (std::sin(time + 4.0f) + 1.0f) * 0.5f;

        // glClearColor 只设置清屏状态，下一行 glClear 才真正写入颜色缓冲。
        glClearColor(red, green, blue, 1.0f);
        // 清除上一帧的颜色，避免新帧残留旧画面。
        glClear(GL_COLOR_BUFFER_BIT);

        // 双缓冲先绘制后台缓冲，再一次性显示，避免半帧画面闪烁。
        glfwSwapBuffers(window);
        // 取出操作系统事件，否则窗口无法响应移动、关闭和键盘鼠标输入。
        glfwPollEvents();
    }

    // 7. 退出时释放窗口和 GLFW 资源。
    // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
```

## 附录 A：`src/01_triangle.cpp`

将下面完整代码写入 `src/01_triangle.cpp`，然后使用文件头的命令编译运行。

```cpp
// ============================================================================
// 练习 01：使用 VAO、VBO 和 Shader 绘制三角形
// 完整源码位置：src/01_triangle.cpp
// 对应手册：docs/动手学OpenGL_自学手册.md》第 2 课
//
// 本课从 00_window.cpp 复制窗口初始化，然后在本文件中加入：
//   顶点数据 -> VBO -> VAO -> Vertex Shader/Fragment Shader -> 绘制
//
// 运行：powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 01_triangle -Run
// ============================================================================
// GLAD 声明 OpenGL 函数类型，并在 Context 创建后加载实际函数地址。
#include <glad/gl.h>
// GLFW 负责窗口、OpenGL Context 以及键盘鼠标事件。
#include <GLFW/glfw3.h>

#include <iostream>
#include <string>

namespace {

// 将一段 GLSL 源码编译成一个 Shader 对象；type 区分顶点和片段阶段。
GLuint compileShader(GLenum type, const char* source)
{
    // 先创建空对象，再上传源码并请求驱动编译。
    const GLuint shader = glCreateShader(type);
    // 把 C++ 字符串交给 OpenGL；第三个参数表示源码字符串数量为 1。
    glShaderSource(shader, 1, &source, nullptr);
    // 编译只检查 GLSL 语法和类型，失败信息要通过 GL_COMPILE_STATUS 查询。
    glCompileShader(shader);

    GLint success = GL_FALSE;
    // 读取编译状态；失败时下面会取得 Info Log。
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
            // Info Log 包含行号和错误原因，学习阶段应始终打印它。
    glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        std::cerr << "Shader compilation failed:\n" << log << '\n';
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

// 把两个已编译 Shader 链接成一次绘制使用的 Program。
GLuint createProgram(const char* vertexSource, const char* fragmentSource)
{
    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (vertexShader == 0 || fragmentShader == 0) {
        // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    // Program 保存 Shader 阶段之间的接口和最终可执行代码。
    const GLuint program = glCreateProgram();
    // 先附加顶点和片段阶段，再链接它们的输入输出接口。
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    // 链接阶段会检查两个 Shader 的接口是否匹配。
    glLinkProgram(program);

    GLint success = GL_FALSE;
    // 编译成功不代表链接成功，所以还要单独检查 GL_LINK_STATUS。
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        std::cerr << "Shader program linking failed:\n" << log << '\n';
        glDeleteProgram(program);
        // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

// framebuffer 尺寸变化时更新 viewport；这里的像素尺寸可能和窗口逻辑尺寸不同。
void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
    // viewport 把 OpenGL 的标准化设备坐标映射到当前 framebuffer。
    glViewport(0, 0, width, height);
}

} // namespace

// 每个附录都是一个独立程序，因此从 main() 开始完成初始化、绘制和释放。
int main()
{
    // 初始化 GLFW；失败时没有可用的窗口系统，立即返回。
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }

    // 这些 Hint 必须在创建窗口前设置，决定新 Context 请求的 OpenGL 版本和模式。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // 创建窗口时同时创建与之关联的 OpenGL Context。
    GLFWwindow* window = glfwCreateWindow(800, 600, "QuickOpenGL - Triangle", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return 1;
    }

    // 只有当前线程拥有有效 Context 后，glXXX 函数调用才有作用。
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    // GLFW 提供地址查询入口，GLAD 用它加载当前驱动支持的 OpenGL 函数。
    if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))) {
        std::cerr << "Failed to load OpenGL functions.\n";
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // 顶点着色器：把二维三角形顶点直接输出到裁剪空间。
    constexpr const char* vertexSource = R"(
        #version 330 core
        // location 0 接收位置，location 1 接收 UV；编号必须和 VAO 配置一致。
        layout (location = 0) in vec3 aPos;
        void main() {
            gl_Position = vec4(aPos, 1.0);
        }
    )";

    // 片段着色器：为三角形输出橙色。
    constexpr const char* fragmentSource = R"(
        #version 330 core
        out vec4 FragColor;
        void main() {
            FragColor = vec4(1.0, 0.35, 0.08, 1.0);
        }
    )";

    // 两个 Shader 都编译并链接成功后，program 才能用于绘制。
    const GLuint program = createProgram(vertexSource, fragmentSource);
    if (program == 0) {
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // 每个顶点包含 xyz 三个 float。
    constexpr float vertices[] = {
        -0.6f, -0.5f, 0.0f,
         0.6f, -0.5f, 0.0f,
         0.0f,  0.6f, 0.0f
    };

    // VAO 记录顶点属性解释方式，VBO 保存顶点字节；两者配合描述顶点输入。
    GLuint vao = 0;
    GLuint vbo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    // VAO 记录“如何解释 VBO 中的数据”。
    // 后续顶点属性配置会记录到当前 VAO。
    glBindVertexArray(vao);
    // 绑定 VBO 后，GL_ARRAY_BUFFER 操作都会作用于它。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // 把 CPU 端顶点数组复制到 GPU，并声明数据主要会被静态读取。
    // 把 CPU 端顶点数组复制到 GPU；GL_STATIC_DRAW 是使用频率提示。
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    // location 0 每次读取三个 float；stride 是相邻顶点的字节距离。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    // 属性配置完成后必须启用该 location，Shader 才能收到顶点位置。
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    // 每次循环完成一帧：处理输入、更新状态、清除缓冲、绘制、交换前后缓冲。
    while (!glfwWindowShouldClose(window)) {
        // glClearColor 只设置清屏状态，下一行 glClear 才真正写入颜色缓冲。
        glClearColor(0.012f, 0.006f, 0.025f, 1.0f);
        // 清除上一帧的颜色，避免新帧残留旧画面。
        glClear(GL_COLOR_BUFFER_BIT);

        // 选择当前绘制使用的 Shader Program。
        glUseProgram(program);
        // 后续顶点属性配置会记录到当前 VAO。
    glBindVertexArray(vao);
        // 从第 0 个顶点开始取 3 个顶点，组装成一个三角形。
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // 双缓冲先绘制后台缓冲，再一次性显示，避免半帧画面闪烁。
        glfwSwapBuffers(window);
        // 取出操作系统事件，否则窗口无法响应移动、关闭和键盘鼠标输入。
        glfwPollEvents();
    }

    // 删除 GPU 资源，避免在程序长时间运行或反复创建对象时泄漏。
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
    // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
```

## 附录 B：`src/02_cube.cpp`

将下面完整代码写入 `src/02_cube.cpp`，然后使用文件头的命令编译运行。

```cpp
// ============================================================================
// 练习 02：使用 MVP 矩阵绘制 3D 立方体
// 完整源码位置：src/02_cube.cpp
// 对应手册：docs/动手学OpenGL_自学手册.md》第 3 课
//
// 本课从 src/01_triangle.cpp 继续：
//   三角形顶点 -> 立方体顶点 -> Model/View/Projection -> 深度测试
//
// 运行：powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 02_cube -Run
// ============================================================================
// GLAD 声明 OpenGL 函数类型，并在 Context 创建后加载实际函数地址。
#include <glad/gl.h>
// GLFW 负责窗口、OpenGL Context 以及键盘鼠标事件。
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <iostream>
#include <string>

namespace {

// 将一段 GLSL 源码编译成一个 Shader 对象；type 区分顶点和片段阶段。
GLuint compileShader(GLenum type, const char* source)
{
    // 先创建空对象，再上传源码并请求驱动编译。
    const GLuint shader = glCreateShader(type);
    // 把 C++ 字符串交给 OpenGL；第三个参数表示源码字符串数量为 1。
    glShaderSource(shader, 1, &source, nullptr);
    // 编译只检查 GLSL 语法和类型，失败信息要通过 GL_COMPILE_STATUS 查询。
    glCompileShader(shader);

    GLint success = GL_FALSE;
    // 读取编译状态；失败时下面会取得 Info Log。
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
            // Info Log 包含行号和错误原因，学习阶段应始终打印它。
    glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        std::cerr << "Shader compilation failed:\n" << log << '\n';
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

// 把两个已编译 Shader 链接成一次绘制使用的 Program。
GLuint createProgram(const char* vertexSource, const char* fragmentSource)
{
    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (vertexShader == 0 || fragmentShader == 0) {
        // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    // Program 保存 Shader 阶段之间的接口和最终可执行代码。
    const GLuint program = glCreateProgram();
    // 先附加顶点和片段阶段，再链接它们的输入输出接口。
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    // 链接阶段会检查两个 Shader 的接口是否匹配。
    glLinkProgram(program);

    GLint success = GL_FALSE;
    // 编译成功不代表链接成功，所以还要单独检查 GL_LINK_STATUS。
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        std::cerr << "Shader program linking failed:\n" << log << '\n';
        glDeleteProgram(program);
        // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

// framebuffer 尺寸变化时更新 viewport；这里的像素尺寸可能和窗口逻辑尺寸不同。
void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
    // viewport 把 OpenGL 的标准化设备坐标映射到当前 framebuffer。
    glViewport(0, 0, width, height);
}

} // namespace

// 每个附录都是一个独立程序，因此从 main() 开始完成初始化、绘制和释放。
int main()
{
    // 初始化 GLFW；失败时没有可用的窗口系统，立即返回。
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }

    // 这些 Hint 必须在创建窗口前设置，决定新 Context 请求的 OpenGL 版本和模式。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // 创建窗口时同时创建与之关联的 OpenGL Context。
    GLFWwindow* window = glfwCreateWindow(800, 600, "QuickOpenGL - Cube", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return 1;
    }

    // 只有当前线程拥有有效 Context 后，glXXX 函数调用才有作用。
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    // GLFW 提供地址查询入口，GLAD 用它加载当前驱动支持的 OpenGL 函数。
    if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))) {
        std::cerr << "Failed to load OpenGL functions.\n";
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);

    constexpr const char* vertexSource = R"(
        #version 330 core
        // location 0 接收位置，location 1 接收 UV；编号必须和 VAO 配置一致。
        layout (location = 0) in vec3 aPos;
        uniform mat4 uMVP;
        void main() {
            // 顶点先经过 MVP 变换，才能从模型坐标进入裁剪空间。
            gl_Position = uMVP * vec4(aPos, 1.0);
        }
    )";

    constexpr const char* fragmentSource = R"(
        #version 330 core
        out vec4 FragColor;
        void main() {
            FragColor = vec4(0.18, 0.62, 0.92, 1.0);
        }
    )";

    // 两个 Shader 都编译并链接成功后，program 才能用于绘制。
    const GLuint program = createProgram(vertexSource, fragmentSource);
    if (program == 0) {
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // 立方体的 6 个面，每个面由 2 个三角形组成，共 36 个位置顶点。
    constexpr float vertices[] = {
        // front
        -0.5f, -0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f,  0.5f,  0.5f,
         0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f, -0.5f, -0.5f,  0.5f,
        // back
         0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f,  0.5f, -0.5f,
        -0.5f,  0.5f, -0.5f,  0.5f,  0.5f, -0.5f,  0.5f, -0.5f, -0.5f,
        // left
        -0.5f, -0.5f, -0.5f, -0.5f, -0.5f,  0.5f, -0.5f,  0.5f,  0.5f,
        -0.5f,  0.5f,  0.5f, -0.5f,  0.5f, -0.5f, -0.5f, -0.5f, -0.5f,
        // right
         0.5f, -0.5f,  0.5f,  0.5f, -0.5f, -0.5f,  0.5f,  0.5f, -0.5f,
         0.5f,  0.5f, -0.5f,  0.5f,  0.5f,  0.5f,  0.5f, -0.5f,  0.5f,
        // top
        -0.5f,  0.5f,  0.5f,  0.5f,  0.5f,  0.5f,  0.5f,  0.5f, -0.5f,
         0.5f,  0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f,  0.5f,  0.5f,
        // bottom
        -0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f,  0.5f, -0.5f,  0.5f,
         0.5f, -0.5f,  0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f, -0.5f
    };

    // VAO 记录顶点属性解释方式，VBO 保存顶点字节；两者配合描述顶点输入。
    GLuint vao = 0;
    GLuint vbo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    // 后续顶点属性配置会记录到当前 VAO。
    glBindVertexArray(vao);
    // 绑定 VBO 后，GL_ARRAY_BUFFER 操作都会作用于它。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // 把 CPU 端顶点数组复制到 GPU，并声明数据主要会被静态读取。
    // 把 CPU 端顶点数组复制到 GPU；GL_STATIC_DRAW 是使用频率提示。
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    // location 0 每次读取三个 float；stride 是相邻顶点的字节距离。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    // 属性配置完成后必须启用该 location，Shader 才能收到顶点位置。
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    // 深度测试让更近的片段遮挡更远的片段，立体物体必须开启它。
    glEnable(GL_DEPTH_TEST);
    // uniform 位置查询一次即可，之后每帧上传新的矩阵值。
    const GLint mvpLocation = glGetUniformLocation(program, "uMVP");

    // 每次循环完成一帧：处理输入、更新状态、清除缓冲、绘制、交换前后缓冲。
    while (!glfwWindowShouldClose(window)) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        const int width = std::max(1, framebufferWidth);
        const int height = std::max(1, framebufferHeight);
        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);

        // 使用 framebuffer 宽高比构造透视投影，避免窗口拉伸后模型变形。
        const float aspect = static_cast<float>(framebufferWidth) /
                             static_cast<float>(std::max(1, framebufferHeight));
        // 使用经过的秒数驱动动画，避免把动画速度写死为某个帧数。
        const float time = static_cast<float>(glfwGetTime());
        // Model 把立方体从局部坐标旋转到世界坐标；GLM 角度参数使用弧度。
        const glm::mat4 model = glm::rotate(glm::mat4(1.0f), time, glm::vec3(0.5f, 1.0f, 0.0f));
        // View 把世界坐标变换到摄像机坐标，lookAt 的三个参数是位置、目标和上方向。
        const glm::mat4 view = glm::lookAt(
            glm::vec3(2.0f, 1.8f, 3.2f),
            glm::vec3(0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f));
        // Projection 把摄像机空间投影到裁剪空间，形成近大远小的透视效果。
        const glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
        // 列向量约定下右侧的 Model 最先执行，组合顺序是 Projection * View * Model。
        const glm::mat4 mvp = projection * view * model;

        // viewport 把 OpenGL 的标准化设备坐标映射到当前 framebuffer。
    glViewport(0, 0, width, height);
        // glClearColor 只设置清屏状态，下一行 glClear 才真正写入颜色缓冲。
        glClearColor(0.008f, 0.012f, 0.025f, 1.0f);
        // 颜色和深度必须同时清除，否则上一帧的深度会影响当前帧。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 选择当前绘制使用的 Shader Program。
        glUseProgram(program);
        // glm::value_ptr 给出连续内存地址，OpenGL 将矩阵写入 Shader 的 uniform。
        glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, glm::value_ptr(mvp));
        // 后续顶点属性配置会记录到当前 VAO。
    glBindVertexArray(vao);
        // 36 个顶点组成 6 个面，每个面由两个三角形绘制。
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // 双缓冲先绘制后台缓冲，再一次性显示，避免半帧画面闪烁。
        glfwSwapBuffers(window);
        // 取出操作系统事件，否则窗口无法响应移动、关闭和键盘鼠标输入。
        glfwPollEvents();
    }

    // 删除 GPU 资源，避免在程序长时间运行或反复创建对象时泄漏。
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
    // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
```

## 附录 C：`src/03_texture.cpp`

将下面完整代码写入 `src/03_texture.cpp`，然后使用文件头的命令编译运行。

```cpp
// ============================================================================
// 练习 03：使用 PPM 纹理绘制立方体
// 完整源码位置：src/03_texture.cpp
// 对应手册：docs/动手学OpenGL_自学手册.md》第 4 课
//
// 本课从 src/02_cube.cpp 继续：
//   xyz -> xyzuv -> 读取 assets/checker.ppm -> GL_TEXTURE_2D -> 采样
//
// 运行：powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 03_texture -Run
// ============================================================================
// GLAD 声明 OpenGL 函数类型，并在 Context 创建后加载实际函数地址。
#include <glad/gl.h>
// GLFW 负责窗口、OpenGL Context 以及键盘鼠标事件。
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

// PPM 读取结果：像素按 RGBRGB... 连续保存，便于直接上传到 GL_RGB 纹理。
struct Image {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> pixels;
};

// P3 是 ASCII PPM 格式：读取头部后，后续整数依次表示 R、G、B 分量。
bool loadPpmP3(const std::string& path, Image& image)
{
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Cannot open texture: " << path << '\n';
        return false;
    }

    std::string magic;
    int maxValue = 0;
    if (!(file >> magic >> image.width >> image.height >> maxValue) ||
        magic != "P3" || image.width <= 0 || image.height <= 0 || maxValue <= 0) {
        std::cerr << "Invalid P3 PPM header: " << path << '\n';
        return false;
    }

    // 每个像素有 3 个颜色分量，因此需要 width * height * 3 个字节。
    image.pixels.resize(static_cast<std::size_t>(image.width) *
                        static_cast<std::size_t>(image.height) * 3);
    for (std::size_t i = 0; i < image.pixels.size(); ++i) {
        int value = 0;
        if (!(file >> value)) {
            std::cerr << "Not enough pixels in texture: " << path << '\n';
            return false;
        }
        value = std::clamp(value, 0, maxValue);
        // 将 PPM 的 0~maxValue 范围归一化为 OpenGL 常用的 0~255。
        image.pixels[i] = static_cast<unsigned char>(255 * value / maxValue);
    }
    return true;
}

// 将一段 GLSL 源码编译成一个 Shader 对象；type 区分顶点和片段阶段。
GLuint compileShader(GLenum type, const char* source)
{
    // 先创建空对象，再上传源码并请求驱动编译。
    const GLuint shader = glCreateShader(type);
    // 把 C++ 字符串交给 OpenGL；第三个参数表示源码字符串数量为 1。
    glShaderSource(shader, 1, &source, nullptr);
    // 编译只检查 GLSL 语法和类型，失败信息要通过 GL_COMPILE_STATUS 查询。
    glCompileShader(shader);

    GLint success = GL_FALSE;
    // 读取编译状态；失败时下面会取得 Info Log。
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
            // Info Log 包含行号和错误原因，学习阶段应始终打印它。
    glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        std::cerr << "Shader compilation failed:\n" << log << '\n';
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

// 把两个已编译 Shader 链接成一次绘制使用的 Program。
GLuint createProgram(const char* vertexSource, const char* fragmentSource)
{
    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (vertexShader == 0 || fragmentShader == 0) {
        // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    // Program 保存 Shader 阶段之间的接口和最终可执行代码。
    const GLuint program = glCreateProgram();
    // 先附加顶点和片段阶段，再链接它们的输入输出接口。
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    // 链接阶段会检查两个 Shader 的接口是否匹配。
    glLinkProgram(program);

    GLint success = GL_FALSE;
    // 编译成功不代表链接成功，所以还要单独检查 GL_LINK_STATUS。
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        std::cerr << "Shader program linking failed:\n" << log << '\n';
        glDeleteProgram(program);
        // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

// 一个顶点按 xyzuv 排列：前三个 float 是位置，后两个 float 是纹理坐标。
void addVertex(std::vector<float>& vertices, const glm::vec3& position, const glm::vec2& uv)
{
    vertices.insert(vertices.end(), {
        position.x, position.y, position.z, uv.x, uv.y
    });
}

// 一个四边形拆为两个三角形，顶点 c 会在两个三角形之间重复。
void addFace(std::vector<float>& vertices,
             const glm::vec3& a,
             const glm::vec3& b,
             const glm::vec3& c,
             const glm::vec3& d)
{
    addVertex(vertices, a, {0.0f, 0.0f});
    addVertex(vertices, b, {1.0f, 0.0f});
    addVertex(vertices, c, {1.0f, 1.0f});
    addVertex(vertices, c, {1.0f, 1.0f});
    addVertex(vertices, d, {0.0f, 1.0f});
    addVertex(vertices, a, {0.0f, 0.0f});
}

std::vector<float> makeTexturedCube()
{
    std::vector<float> vertices;
    // 36 个顶点、每个 5 个 float：预留容量可避免构造过程中反复扩容。
    vertices.reserve(36 * 5);

    // 每个面按照逆时针方向添加 6 个顶点。
    addFace(vertices, {-0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f,  0.5f},
                     { 0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f}); // front
    addFace(vertices, { 0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f},
                     {-0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f}); // back
    addFace(vertices, {-0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f,  0.5f},
                     {-0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f, -0.5f}); // left
    addFace(vertices, { 0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f, -0.5f},
                     { 0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f,  0.5f}); // right
    addFace(vertices, {-0.5f,  0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f},
                     { 0.5f,  0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f}); // top
    addFace(vertices, {-0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f, -0.5f},
                     { 0.5f, -0.5f,  0.5f}, {-0.5f, -0.5f,  0.5f}); // bottom
    return vertices;
}

// framebuffer 尺寸变化时更新 viewport；这里的像素尺寸可能和窗口逻辑尺寸不同。
void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
    // viewport 把 OpenGL 的标准化设备坐标映射到当前 framebuffer。
    glViewport(0, 0, width, height);
}

} // namespace

// 每个附录都是一个独立程序，因此从 main() 开始完成初始化、绘制和释放。
int main()
{
    // 初始化 GLFW；失败时没有可用的窗口系统，立即返回。
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }

    // 这些 Hint 必须在创建窗口前设置，决定新 Context 请求的 OpenGL 版本和模式。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // 创建窗口时同时创建与之关联的 OpenGL Context。
    GLFWwindow* window = glfwCreateWindow(800, 600, "QuickOpenGL - Textured Cube", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return 1;
    }

    // 只有当前线程拥有有效 Context 后，glXXX 函数调用才有作用。
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    // GLFW 提供地址查询入口，GLAD 用它加载当前驱动支持的 OpenGL 函数。
    if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))) {
        std::cerr << "Failed to load OpenGL functions.\n";
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);

    constexpr const char* vertexSource = R"(
        #version 330 core
        // location 0 接收位置，location 1 接收 UV；编号必须和 VAO 配置一致。
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec2 aTexCoord;
        uniform mat4 uMVP;
        out vec2 TexCoord;
        void main() {
            // 顶点先经过 MVP 变换，才能从模型坐标进入裁剪空间。
            gl_Position = uMVP * vec4(aPos, 1.0);
            // UV 会被光栅化器插值，片段 Shader 获得每个片段的纹理坐标。
            TexCoord = aTexCoord;
        }
    )";

    constexpr const char* fragmentSource = R"(
        #version 330 core
        in vec2 TexCoord;
        uniform sampler2D uTexture;
        out vec4 FragColor;
        void main() {
            // 使用插值后的 UV 从绑定的二维纹理采样最终颜色。
            FragColor = texture(uTexture, TexCoord);
        }
    )";

    // 两个 Shader 都编译并链接成功后，program 才能用于绘制。
    const GLuint program = createProgram(vertexSource, fragmentSource);
    if (program == 0) {
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    const std::vector<float> vertices = makeTexturedCube();
    // VAO 记录顶点属性解释方式，VBO 保存顶点字节；两者配合描述顶点输入。
    GLuint vao = 0;
    GLuint vbo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    // 后续顶点属性配置会记录到当前 VAO。
    glBindVertexArray(vao);
    // 绑定 VBO 后，GL_ARRAY_BUFFER 操作都会作用于它。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // 把 CPU 端顶点数组复制到 GPU，并声明数据主要会被静态读取。
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_STATIC_DRAW);
    // xyzuv 共 5 个 float；UV 的偏移是 3 个 float，也就是跳过 xyz。
    constexpr GLsizei stride = 5 * sizeof(float);
    // location 0 每次读取三个 float；stride 是相邻顶点的字节距离。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    // 属性配置完成后必须启用该 location，Shader 才能收到顶点位置。
    glEnableVertexAttribArray(0);
    // location 1 每个顶点读取两个 float，起点从 xyz 后的第 4 个 float 开始。
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // 先在 CPU 内存读取和校验纹理，成功后再创建 GPU 纹理对象。
    Image image;
    if (!loadPpmP3("assets/checker.ppm", image)) {
        // 删除 GPU 资源，避免在程序长时间运行或反复创建对象时泄漏。
    glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        glDeleteProgram(program);
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // texture 是 GPU 纹理对象的句柄，不是像素数据本身。
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // S/T 是纹理坐标的两个方向；Repeat 让超出 0~1 的坐标重复图案。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // 把 CPU 的 RGB 字节上传为二维纹理，Shader 才能通过 sampler2D 读取。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, image.width, image.height,
                 0, GL_RGB, GL_UNSIGNED_BYTE, image.pixels.data());
    // 生成缩小纹理所需的各级 Mipmap，配合 MIN_FILTER 使用。
    glGenerateMipmap(GL_TEXTURE_2D);

    // 深度测试让更近的片段遮挡更远的片段，立体物体必须开启它。
    glEnable(GL_DEPTH_TEST);
    // uniform 位置查询一次即可，之后每帧上传新的矩阵值。
    const GLint mvpLocation = glGetUniformLocation(program, "uMVP");
    const GLint textureLocation = glGetUniformLocation(program, "uTexture");

    // 每次循环完成一帧：处理输入、更新状态、清除缓冲、绘制、交换前后缓冲。
    while (!glfwWindowShouldClose(window)) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        // 使用 framebuffer 宽高比构造透视投影，避免窗口拉伸后模型变形。
        const float aspect = static_cast<float>(framebufferWidth) /
                             static_cast<float>(std::max(1, framebufferHeight));
        // 使用经过的秒数驱动动画，避免把动画速度写死为某个帧数。
        const float time = static_cast<float>(glfwGetTime());
        // Model 把立方体从局部坐标旋转到世界坐标；GLM 角度参数使用弧度。
        const glm::mat4 model = glm::rotate(glm::mat4(1.0f), time, glm::vec3(0.5f, 1.0f, 0.0f));
        // View 把世界坐标变换到摄像机坐标，lookAt 的三个参数是位置、目标和上方向。
        const glm::mat4 view = glm::lookAt(
            glm::vec3(2.0f, 1.8f, 3.2f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        // Projection 把摄像机空间投影到裁剪空间，形成近大远小的透视效果。
        const glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
        // 列向量约定下右侧的 Model 最先执行，组合顺序是 Projection * View * Model。
        const glm::mat4 mvp = projection * view * model;

        glViewport(0, 0, framebufferWidth, framebufferHeight);
        // glClearColor 只设置清屏状态，下一行 glClear 才真正写入颜色缓冲。
        glClearColor(0.008f, 0.012f, 0.025f, 1.0f);
        // 颜色和深度必须同时清除，否则上一帧的深度会影响当前帧。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 选择当前绘制使用的 Shader Program。
        glUseProgram(program);
        // glm::value_ptr 给出连续内存地址，OpenGL 将矩阵写入 Shader 的 uniform。
        glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, glm::value_ptr(mvp));
        // sampler uniform 保存的是纹理单元编号；先激活单元 0，再绑定 texture。
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        // 告诉 Shader 的 sampler2D 从纹理单元 0 取样。
        glUniform1i(textureLocation, 0);
        // 后续顶点属性配置会记录到当前 VAO。
    glBindVertexArray(vao);
        // 36 个顶点组成 6 个面，每个面由两个三角形绘制。
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // 双缓冲先绘制后台缓冲，再一次性显示，避免半帧画面闪烁。
        glfwSwapBuffers(window);
        // 取出操作系统事件，否则窗口无法响应移动、关闭和键盘鼠标输入。
        glfwPollEvents();
    }

    // 纹理对象也属于 GPU 资源，退出前显式释放。
    glDeleteTextures(1, &texture);
    // 删除 GPU 资源，避免在程序长时间运行或反复创建对象时泄漏。
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
    // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
```

## 附录 D：`src/04_interactive_cube.cpp`

将下面完整代码写入 `src/04_interactive_cube.cpp`，然后使用文件头的命令编译运行。

```cpp
// ============================================================================
// 练习 04：交互式纹理立方体（综合完整示例）
// 完整源码位置：src/04_interactive_cube.cpp
// 对应手册：docs/动手学OpenGL_自学手册.md》第 5、6 课
//
// 本课从 src/03_texture.cpp 继续加入：
//   鼠标左键旋转、滚轮缩放、F 自动旋转、R 重置视角、ESC 退出
//
// 运行：powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 04_interactive_cube -Run
// ============================================================================
// GLAD 声明 OpenGL 函数类型，并在 Context 创建后加载实际函数地址。
#include <glad/gl.h>
// GLFW 负责窗口、OpenGL Context 以及键盘鼠标事件。
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

// PPM 读取结果：像素按 RGBRGB... 连续保存，便于直接上传到 GL_RGB 纹理。
struct Image {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> pixels;
};

// 相机状态集中保存，GLFW 回调通过 window user pointer 访问它。
struct CameraState {
    // yaw 控制水平旋转，pitch 控制上下俯仰，distance 控制到目标点的距离。
    float yaw = 35.0f;
    float pitch = 20.0f;
    float distance = 3.5f;
    bool dragging = false;
    bool autoRotate = false;
    // 保存上一帧按键状态，用于只在按下瞬间切换 F/R 功能。
    bool fWasPressed = false;
    bool rWasPressed = false;
    double lastCursorX = 0.0;
    double lastCursorY = 0.0;
};

// P3 是 ASCII PPM 格式：读取头部后，后续整数依次表示 R、G、B 分量。
bool loadPpmP3(const std::string& path, Image& image)
{
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Cannot open texture: " << path << '\n';
        return false;
    }

    std::string magic;
    int maxValue = 0;
    if (!(file >> magic >> image.width >> image.height >> maxValue) ||
        magic != "P3" || image.width <= 0 || image.height <= 0 || maxValue <= 0) {
        std::cerr << "Invalid P3 PPM header: " << path << '\n';
        return false;
    }

    // 每个像素有 3 个颜色分量，因此需要 width * height * 3 个字节。
    image.pixels.resize(static_cast<std::size_t>(image.width) *
                        static_cast<std::size_t>(image.height) * 3);
    for (std::size_t i = 0; i < image.pixels.size(); ++i) {
        int value = 0;
        if (!(file >> value)) {
            std::cerr << "Not enough pixels in texture: " << path << '\n';
            return false;
        }
        value = std::clamp(value, 0, maxValue);
        // 将 PPM 的 0~maxValue 范围归一化为 OpenGL 常用的 0~255。
        image.pixels[i] = static_cast<unsigned char>(255 * value / maxValue);
    }
    return true;
}

// 将一段 GLSL 源码编译成一个 Shader 对象；type 区分顶点和片段阶段。
GLuint compileShader(GLenum type, const char* source)
{
    // 先创建空对象，再上传源码并请求驱动编译。
    const GLuint shader = glCreateShader(type);
    // 把 C++ 字符串交给 OpenGL；第三个参数表示源码字符串数量为 1。
    glShaderSource(shader, 1, &source, nullptr);
    // 编译只检查 GLSL 语法和类型，失败信息要通过 GL_COMPILE_STATUS 查询。
    glCompileShader(shader);

    GLint success = GL_FALSE;
    // 读取编译状态；失败时下面会取得 Info Log。
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
            // Info Log 包含行号和错误原因，学习阶段应始终打印它。
    glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        std::cerr << "Shader compilation failed:\n" << log << '\n';
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

// 把两个已编译 Shader 链接成一次绘制使用的 Program。
GLuint createProgram(const char* vertexSource, const char* fragmentSource)
{
    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (vertexShader == 0 || fragmentShader == 0) {
        // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    // Program 保存 Shader 阶段之间的接口和最终可执行代码。
    const GLuint program = glCreateProgram();
    // 先附加顶点和片段阶段，再链接它们的输入输出接口。
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    // 链接阶段会检查两个 Shader 的接口是否匹配。
    glLinkProgram(program);

    GLint success = GL_FALSE;
    // 编译成功不代表链接成功，所以还要单独检查 GL_LINK_STATUS。
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        std::cerr << "Shader program linking failed:\n" << log << '\n';
        glDeleteProgram(program);
        // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    // Program 链接完成后不再需要临时 Shader 对象，可以释放它们。
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

// 一个顶点按 xyzuv 排列：前三个 float 是位置，后两个 float 是纹理坐标。
void addVertex(std::vector<float>& vertices, const glm::vec3& position, const glm::vec2& uv)
{
    vertices.insert(vertices.end(), {
        position.x, position.y, position.z, uv.x, uv.y
    });
}

// 一个四边形拆为两个三角形，顶点 c 会在两个三角形之间重复。
void addFace(std::vector<float>& vertices,
             const glm::vec3& a,
             const glm::vec3& b,
             const glm::vec3& c,
             const glm::vec3& d)
{
    addVertex(vertices, a, {0.0f, 0.0f});
    addVertex(vertices, b, {1.0f, 0.0f});
    addVertex(vertices, c, {1.0f, 1.0f});
    addVertex(vertices, c, {1.0f, 1.0f});
    addVertex(vertices, d, {0.0f, 1.0f});
    addVertex(vertices, a, {0.0f, 0.0f});
}

std::vector<float> makeTexturedCube()
{
    std::vector<float> vertices;
    // 36 个顶点、每个 5 个 float：预留容量可避免构造过程中反复扩容。
    vertices.reserve(36 * 5);
    addFace(vertices, {-0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f,  0.5f},
                     { 0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f});
    addFace(vertices, { 0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f},
                     {-0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f});
    addFace(vertices, {-0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f,  0.5f},
                     {-0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f, -0.5f});
    addFace(vertices, { 0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f, -0.5f},
                     { 0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f,  0.5f});
    addFace(vertices, {-0.5f,  0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f},
                     { 0.5f,  0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f});
    addFace(vertices, {-0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f, -0.5f},
                     { 0.5f, -0.5f,  0.5f}, {-0.5f, -0.5f,  0.5f});
    return vertices;
}

// framebuffer 尺寸变化时更新 viewport；这里的像素尺寸可能和窗口逻辑尺寸不同。
void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
    // viewport 把 OpenGL 的标准化设备坐标映射到当前 framebuffer。
    glViewport(0, 0, width, height);
}

// 左键按下开始拖动并记录起点，释放后停止更新角度。
void mouseButtonCallback(GLFWwindow* window, int button, int action, int)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT) {
        return;
    }

    auto* state = static_cast<CameraState*>(glfwGetWindowUserPointer(window));
    if (action == GLFW_PRESS) {
        state->dragging = true;
        glfwGetCursorPos(window, &state->lastCursorX, &state->lastCursorY);
    } else if (action == GLFW_RELEASE) {
        state->dragging = false;
    }
}

// 光标回调通过本次位置减去上次位置得到拖动增量。
void cursorPositionCallback(GLFWwindow* window, double cursorX, double cursorY)
{
    auto* state = static_cast<CameraState*>(glfwGetWindowUserPointer(window));
    if (!state->dragging) {
        state->lastCursorX = cursorX;
        state->lastCursorY = cursorY;
        return;
    }

    const double dx = cursorX - state->lastCursorX;
    const double dy = cursorY - state->lastCursorY;
    state->lastCursorX = cursorX;
    state->lastCursorY = cursorY;

    constexpr float sensitivity = 0.25f;
    state->yaw += static_cast<float>(dx) * sensitivity;
    state->pitch -= static_cast<float>(dy) * sensitivity;
    // 限制俯仰角，避免相机与世界上方向平行导致 lookAt 退化。
    state->pitch = std::clamp(state->pitch, -89.0f, 89.0f);
}

// 滚轮只修改相机距离，并限制范围避免穿过模型。
void scrollCallback(GLFWwindow* window, double, double yOffset)
{
    auto* state = static_cast<CameraState*>(glfwGetWindowUserPointer(window));
    state->distance -= static_cast<float>(yOffset) * 0.35f;
    state->distance = std::clamp(state->distance, 2.0f, 9.0f);
}

// 每帧处理连续按键；F/R 通过边沿检测避免按住时重复切换。
void processInput(GLFWwindow* window, CameraState& state, float deltaTime)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    const bool fPressed = glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS;
    if (fPressed && !state.fWasPressed) {
        state.autoRotate = !state.autoRotate;
    }
    state.fWasPressed = fPressed;

    const bool rPressed = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
    if (rPressed && !state.rWasPressed) {
        state.yaw = 35.0f;
        state.pitch = 20.0f;
        state.distance = 3.5f;
    }
    state.rWasPressed = rPressed;

    if (state.autoRotate) {
        state.yaw += 25.0f * deltaTime;
    }
}

} // namespace

// 每个附录都是一个独立程序，因此从 main() 开始完成初始化、绘制和释放。
int main()
{
    // 初始化 GLFW；失败时没有可用的窗口系统，立即返回。
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }

    // 这些 Hint 必须在创建窗口前设置，决定新 Context 请求的 OpenGL 版本和模式。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // 创建窗口时同时创建与之关联的 OpenGL Context。
    GLFWwindow* window = glfwCreateWindow(900, 600, "QuickOpenGL - Interactive Cube", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return 1;
    }

    // 只有当前线程拥有有效 Context 后，glXXX 函数调用才有作用。
    glfwMakeContextCurrent(window);
    // GLFW 提供地址查询入口，GLAD 用它加载当前驱动支持的 OpenGL 函数。
    if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))) {
        std::cerr << "Failed to load OpenGL functions.\n";
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    CameraState camera;
    // GLFW 回调签名固定，使用 user pointer 把 camera 状态传入回调。
    glfwSetWindowUserPointer(window, &camera);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPositionCallback);
    glfwSetScrollCallback(window, scrollCallback);

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);

    constexpr const char* vertexSource = R"(
        #version 330 core
        // location 0 接收位置，location 1 接收 UV；编号必须和 VAO 配置一致。
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec2 aTexCoord;
        uniform mat4 uMVP;
        out vec2 TexCoord;
        void main() {
            // 顶点先经过 MVP 变换，才能从模型坐标进入裁剪空间。
            gl_Position = uMVP * vec4(aPos, 1.0);
            // UV 会被光栅化器插值，片段 Shader 获得每个片段的纹理坐标。
            TexCoord = aTexCoord;
        }
    )";

    constexpr const char* fragmentSource = R"(
        #version 330 core
        in vec2 TexCoord;
        uniform sampler2D uTexture;
        out vec4 FragColor;
        void main() {
            // 使用插值后的 UV 从绑定的二维纹理采样最终颜色。
            FragColor = texture(uTexture, TexCoord);
        }
    )";

    // 两个 Shader 都编译并链接成功后，program 才能用于绘制。
    const GLuint program = createProgram(vertexSource, fragmentSource);
    if (program == 0) {
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    const std::vector<float> vertices = makeTexturedCube();
    // VAO 记录顶点属性解释方式，VBO 保存顶点字节；两者配合描述顶点输入。
    GLuint vao = 0;
    GLuint vbo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    // 后续顶点属性配置会记录到当前 VAO。
    glBindVertexArray(vao);
    // 绑定 VBO 后，GL_ARRAY_BUFFER 操作都会作用于它。
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // 把 CPU 端顶点数组复制到 GPU，并声明数据主要会被静态读取。
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_STATIC_DRAW);
    // xyzuv 共 5 个 float；UV 的偏移是 3 个 float，也就是跳过 xyz。
    constexpr GLsizei stride = 5 * sizeof(float);
    // location 0 每次读取三个 float；stride 是相邻顶点的字节距离。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    // 属性配置完成后必须启用该 location，Shader 才能收到顶点位置。
    glEnableVertexAttribArray(0);
    // location 1 每个顶点读取两个 float，起点从 xyz 后的第 4 个 float 开始。
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // 先在 CPU 内存读取和校验纹理，成功后再创建 GPU 纹理对象。
    Image image;
    if (!loadPpmP3("assets/checker.ppm", image)) {
        // 删除 GPU 资源，避免在程序长时间运行或反复创建对象时泄漏。
    glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        glDeleteProgram(program);
        // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // texture 是 GPU 纹理对象的句柄，不是像素数据本身。
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // S/T 是纹理坐标的两个方向；Repeat 让超出 0~1 的坐标重复图案。
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // 把 CPU 的 RGB 字节上传为二维纹理，Shader 才能通过 sampler2D 读取。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, image.width, image.height,
                 0, GL_RGB, GL_UNSIGNED_BYTE, image.pixels.data());
    // 生成缩小纹理所需的各级 Mipmap，配合 MIN_FILTER 使用。
    glGenerateMipmap(GL_TEXTURE_2D);

    // 深度测试让更近的片段遮挡更远的片段，立体物体必须开启它。
    glEnable(GL_DEPTH_TEST);
    // uniform 位置查询一次即可，之后每帧上传新的矩阵值。
    const GLint mvpLocation = glGetUniformLocation(program, "uMVP");
    const GLint textureLocation = glGetUniformLocation(program, "uTexture");
    // 记录上一帧时间，用于得到与帧率无关的 deltaTime。
    double previousTime = glfwGetTime();

    // 每次循环完成一帧：处理输入、更新状态、清除缓冲、绘制、交换前后缓冲。
    while (!glfwWindowShouldClose(window)) {
        const double currentTime = glfwGetTime();
        // deltaTime 是两帧间隔秒数；限制最大值可避免调试暂停后相机突然跳动。
        const float deltaTime = static_cast<float>(currentTime - previousTime);
        previousTime = currentTime;
        processInput(window, camera, std::min(deltaTime, 0.1f));

        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        const int safeWidth = std::max(1, framebufferWidth);
        const int safeHeight = std::max(1, framebufferHeight);
        const float aspect = static_cast<float>(safeWidth) / static_cast<float>(safeHeight);

        const float yaw = glm::radians(camera.yaw);
        const float pitch = glm::radians(camera.pitch);
        // 将球面坐标 yaw/pitch/distance 转为世界坐标中的摄像机位置。
        const glm::vec3 cameraPosition(
            camera.distance * std::cos(pitch) * std::sin(yaw),
            camera.distance * std::sin(pitch),
            camera.distance * std::cos(pitch) * std::cos(yaw));

        // 这一课保持模型不动，用户通过改变 View 矩阵来观察它。
        const glm::mat4 model = glm::mat4(1.0f);
        // View 把世界坐标变换到摄像机坐标，lookAt 的三个参数是位置、目标和上方向。
        const glm::mat4 view = glm::lookAt(
            cameraPosition, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        // Projection 把摄像机空间投影到裁剪空间，形成近大远小的透视效果。
        const glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
        // 列向量约定下右侧的 Model 最先执行，组合顺序是 Projection * View * Model。
        const glm::mat4 mvp = projection * view * model;

        glViewport(0, 0, safeWidth, safeHeight);
        // glClearColor 只设置清屏状态，下一行 glClear 才真正写入颜色缓冲。
        glClearColor(0.008f, 0.012f, 0.025f, 1.0f);
        // 颜色和深度必须同时清除，否则上一帧的深度会影响当前帧。
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 选择当前绘制使用的 Shader Program。
        glUseProgram(program);
        // glm::value_ptr 给出连续内存地址，OpenGL 将矩阵写入 Shader 的 uniform。
        glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, glm::value_ptr(mvp));
        // sampler uniform 保存的是纹理单元编号；先激活单元 0，再绑定 texture。
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        // 告诉 Shader 的 sampler2D 从纹理单元 0 取样。
        glUniform1i(textureLocation, 0);
        // 后续顶点属性配置会记录到当前 VAO。
    glBindVertexArray(vao);
        // 36 个顶点组成 6 个面，每个面由两个三角形绘制。
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // 双缓冲先绘制后台缓冲，再一次性显示，避免半帧画面闪烁。
        glfwSwapBuffers(window);
        // 取出操作系统事件，否则窗口无法响应移动、关闭和键盘鼠标输入。
        glfwPollEvents();
    }

    // 纹理对象也属于 GPU 资源，退出前显式释放。
    glDeleteTextures(1, &texture);
    // 删除 GPU 资源，避免在程序长时间运行或反复创建对象时泄漏。
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
    // 退出时释放窗口和 Context；随后终止 GLFW 的全局资源。
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
```
