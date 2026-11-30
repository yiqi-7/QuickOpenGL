// ============================================================================
// 练习 02：使用 MVP 矩阵绘制 3D 立方体
// 对应手册：docs/动手学OpenGL_自学手册.md》第 3 课
//
// 本课目标
//   1. 为立方体准备 36 个顶点（6 个面，每面 2 个三角形）
//   2. 使用 GLM 构造 Model、View、Projection 矩阵
//   3. 将 MVP 矩阵传给 Vertex Shader 的 uniform
//   4. 开启深度测试，并在每帧清除颜色和深度缓冲
//   5. 让立方体随时间旋转
//
// 自己查文档时重点看
//   glm::rotate / glm::lookAt / glm::perspective
//   glUniformMatrix4fv / glm::value_ptr
//   GL_DEPTH_TEST / GL_COLOR_BUFFER_BIT / GL_DEPTH_BUFFER_BIT
//
// 验收
//   立方体前后遮挡正确；窗口尺寸变化时投影宽高比保持正确；模型持续旋转。
// ============================================================================
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <string>
#include <algorithm>
#include <cmath>


namespace {
    // 将一段GLSL源码编译成一个Shader对象, type区分是顶点还是片段
    GLuint compileShader(GLenum type, const char* source)
    {
        const GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader); 

        GLint success = GL_FALSE;
        // 读取编译状态 
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            GLint logLength = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
            std::string log(static_cast<std::size_t>(logLength), '\0');

            // log包含错误原因
            glGetShaderInfoLog(shader, logLength, nullptr, log.data());
            std::cerr << "Shader compilation failed: \n" << log << std::endl;
            glDeleteShader(shader);
            return 0;
        }
        return shader;
    }

    // 将两个Shader编译成 一次绘制使用的Program 
    GLuint createProgram(const char* vertexSouce, const char* fragmentSource)
    {
        const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSouce);
        const GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);

        if (vertexShader == 0 || fragmentShader == 0) {
            glDeleteShader(vertexShader);
            glDeleteShader(fragmentShader);
            return 0;
        }

        const GLuint program = glCreateProgram();
        // 先附加顶点和片段，再链接器输入输出接口
        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);
        // 链接阶段检测两个Shader的接口是否匹配
        glLinkProgram(program);

        GLint success = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (!success) {
            GLint logLength = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
            std::string log(static_cast<std::size_t>(logLength), '\0');
            glGetProgramInfoLog(program, logLength, nullptr, log.data());

            std::cerr << "Shader program linking failed:\n" << log << std::endl;
            glDeleteProgram(program);
            
            // 链接完成不在需要临时shader对象
            glDeleteShader(vertexShader);
            glDeleteShader(fragmentShader);
            return 0;
        }

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return program;
    }

    // framebuffer 
    void framebufferSizeCallback(GLFWwindow*, int width, int height)
    {
        // 把OpenGL的标准化设备坐标映射到当前的framebuffer
        glViewport(0, 0, width, height);
    }
} // namespace

int main()
{
    // 1. 初始化 GLFW；失败时不要继续调用 GLFW API。
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }

    // 2. 请求 OpenGL 3.3 Core Profile。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // 3. 创建窗口和 OpenGL Context。
    GLFWwindow* window = glfwCreateWindow(800, 600, "QuickOpenGL - Cube", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return 1;
    }

    // 4. 让这个 Context 成为当前线程的 Context。
    glfwMakeContextCurrent(window);
    // 5. Context 创建后才能加载 OpenGL 函数指针。
    if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))) {
        std::cerr << "Failed to load OpenGL functions.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);

    // 顶点着色器: 把二维三角形顶点输出到裁剪空间
    constexpr const char* vertexSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        uniform mat4 uMVP;
        void main() {
        // 顶带你先经过MVP变化，才能从模型坐标进入裁剪空间
            gl_Position = uMVP * vec4(aPos, 1.0);
        }
    )";

    // 片段着色器: 为三角形输出橙色
    constexpr const char* fragmentSource = R"(
        #version 330 core
        out vec4 FragColor;
        void main() {
            FragColor = vec4(0.18, 0.62, 0.92, 1.0);
        }
    )";

    // 两个Shader都编译成功后才能让program进行绘制 
    const GLuint program = createProgram(vertexSource, fragmentSource);
    if (program == 0) {
        // 释放窗口和Context
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // 立方体的6个面，每个面由2两个三角形组成，共36个位置顶点
    const float vertices[] = { 
        // front 
        -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f,
        0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f,
        // back
        0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f,
        -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, -0.5f, -0.5f,
        // left
        -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f,
        -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, -0.5f, -0.5f, -0.5f, -0.5f,
        // right 
        0.5f, -0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f,
        0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f, -0.5f, 0.5f,
        // top
        -0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, -0.5f,
        0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, 0.5f,
        // bottom
        -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f,
        0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, -0.5f, -0.5f,
    };

    GLuint vao = 0; 
    GLuint vbo = 0;
    glGenVertexArrays(1, &vao); // 创建顶点格式配置对象
    glGenBuffers(1, &vbo);      // 创建顶点数据缓冲

    glBindVertexArray(vao);      // 后续属性设置归这个 VAO 管理
    glBindBuffer(GL_ARRAY_BUFFER, vbo); // 绑定要写入的顶点缓冲
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW); // 上传顶点数据 GL_STATIC_DRAW 是使用频率提示。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr); // 属性 0 每顶点 3 个 float
    glEnableVertexAttribArray(0); // 启用顶点位置属性, 当前Location
    glBindVertexArray(0); //  解绑 VAO，避免后续代码误修改它

    // 深度测试让更近的片段遮挡更远的片段
    glEnable(GL_DEPTH_TEST);
    // uniform 位置查询一次即可，之后上传新的矩阵值
    const GLint mvpLocation = glGetUniformLocation(program, "uMVP");

    // 6. 主循环：清屏、显示当前帧、处理输入事件。
    while (!glfwWindowShouldClose(window)) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);

        const int width = std::max(1, framebufferWidth);
        const int height = std::max(1, framebufferHeight);
        

        // 使用framebuffer 宽高比构造透视投影
        const float aspect = static_cast<float>(width) / static_cast<float>(height);

        // 经过数秒驱动动画
        const float time = static_cast<float>(glfwGetTime());
        // MVP
        // model将立方体从局部左边旋转到世界坐标 glm角度使用弧度
        const glm::mat4 model = glm::rotate(glm::mat4(1.0f), time, glm::vec3(0.5f, 1.0f, 0.0f));
        // view 把世界坐标变换到摄像机坐标 lookat三个参数分别是 位置、目标和上方向
        const glm::mat4 view = glm::lookAt(
            glm::vec3(2.0f, 1.8f, 3.2f),
            glm::vec3(0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f));
        // project 把摄像机空间投影到裁剪空间 形成近大远小的透视效果
        const glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
        const glm::mat4 mvp = projection * view * model;
        
        glViewport(0, 0, width, height);

        glClearColor(0.008f, 0.012f, 0.025f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 使用当前program
        glUseProgram(program);
        // glm::value_ptr 给出连续内存地址，openGL将矩阵写入shader的uniform
        glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, glm::value_ptr(mvp));
        // 后续顶点属性记录到当前VAO
        glBindVertexArray(vao); 
        // 从顶点0开始取36个顶点，组成6个面，每个面由两个三角形绘制
        glDrawArrays(GL_TRIANGLES, 0, 36); 

        // 双缓冲
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // 删除GPU资源
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);

    // 7. 退出时释放窗口和 GLFW 资源。
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}