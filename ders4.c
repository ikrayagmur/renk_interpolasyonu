// ders4.c - OpenGL ES 2.0 ile renk interpolasyonu (köşe başı renkler)
#include <stdio.h>
#include <stdlib.h>
#include <GLES2/gl2.h>
#include <GLFW/glfw3.h>

static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, 1);
    }
}

// Log yardımcıları
static void print_shader_log(GLuint obj, int isProgram) {
    GLint len = 0;
    if (isProgram) glGetProgramiv(obj, GL_INFO_LOG_LENGTH, &len);
    else glGetShaderiv(obj, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        char* log = (char*)malloc(len);
        if (isProgram) glGetProgramInfoLog(obj, len, NULL, log);
        else glGetShaderInfoLog(obj, len, NULL, log);
        fprintf(stderr, "%s\n", log);
        free(log);
    }
}
static GLuint compile_shader(GLenum type, const char* src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, NULL);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        fprintf(stderr, "Shader derleme hatasi\n");
        print_shader_log(sh, 0);
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}
static GLuint make_program(const char* vsrc, const char* fsrc) {
    GLuint vs = compile_shader(GL_VERTEX_SHADER, vsrc);
    if (!vs) return 0;
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fsrc);
    if (!fs) { glDeleteShader(vs); return 0; }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        fprintf(stderr, "Program link hatasi\n");
        print_shader_log(prog, 1);
        glDeleteProgram(prog);
        prog = 0;
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

// ES 2.0 shaderları: attribute + varying
static const char* VSRC =
    "attribute vec2 aPos;\n"
    "attribute vec3 aColor;\n"
    "varying vec3 vColor;\n"
    "void main(){\n"
    "  vColor = aColor;\n"
    "  gl_Position = vec4(aPos, 0.0, 1.0);\n"
    "}\n";

static const char* FSRC =
    "precision mediump float;\n"
    "varying vec3 vColor;\n"
    "void main(){\n"
    "  gl_FragColor = vec4(vColor, 1.0);\n"
    "}\n";

int main(void) {
    if (!glfwInit()) {
        fprintf(stderr, "GLFW init failed\n");
        return -1;
    }

    // ES 2.0 bağlamı
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* win = glfwCreateWindow(800, 600, "ders4 - ES2 Renk Interpolasyonu", NULL, NULL);
    if (!win) {
        fprintf(stderr, "Window create failed\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(win);
    glfwSetKeyCallback(win, key_callback);
    glfwSetFramebufferSizeCallback(win, framebuffer_size_callback);
    glfwSwapInterval(1);

    GLuint program = make_program(VSRC, FSRC);
    if (!program) {
        fprintf(stderr, "Shader program olusmadi\n");
        glfwDestroyWindow(win);
        glfwTerminate();
        return -1;
    }

    // Attribute konumları
    GLint aPos   = glGetAttribLocation(program, "aPos");
    GLint aColor = glGetAttribLocation(program, "aColor");

    // Interleaved veriler: [x y r g b] * 3
    // Üç köşe: kırmızı, yeşil, mavi
    GLfloat verts[] = {
        //   x      y        r     g     b
        -0.6f, -0.5f,    1.0f, 0.0f, 0.0f,  // sol alt - kırmızı
         0.6f, -0.5f,    0.0f, 1.0f, 0.0f,  // sağ alt - yeşil
         0.0f,  0.6f,    0.0f, 0.0f, 1.0f   // üst     - mavi
    };

    // VBO
    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    // Arka plan
    glClearColor(0.08f, 0.10f, 0.14f, 1.0f);

    // Başlangıç viewport
    int w, h;
    glfwGetFramebufferSize(win, &w, &h);
    glViewport(0, 0, w, h);

    // Stride ve offsetler
    GLsizei stride = (GLsizei)(5 * sizeof(GLfloat));
    const void* posOffset   = (const void*)(0);
    const void* colorOffset = (const void*)(2 * sizeof(GLfloat));

    while (!glfwWindowShouldClose(win)) {
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(program);

        glBindBuffer(GL_ARRAY_BUFFER, vbo);

        // aPos: 2 float, offset 0
        glEnableVertexAttribArray((GLuint)aPos);
        glVertexAttribPointer((GLuint)aPos, 2, GL_FLOAT, GL_FALSE, stride, posOffset);

        // aColor: 3 float, offset 2*sizeof(float)
        glEnableVertexAttribArray((GLuint)aColor);
        glVertexAttribPointer((GLuint)aColor, 3, GL_FLOAT, GL_FALSE, stride, colorOffset);

        glDrawArrays(GL_TRIANGLES, 0, 3);

        glDisableVertexAttribArray((GLuint)aPos);
        glDisableVertexAttribArray((GLuint)aColor);

        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}
