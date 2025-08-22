// ders6.c - OpenGL ES 2.0: Texture (Doku) örneği
// PNG yoksa yerleşik 2x2 RGBA yedek doku kullanır.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GLES2/gl2.h>
#include <GLFW/glfw3.h>

// STB image: paket olarak kuruluysa <stb/stb_image.h> bulunur.
// Kurulu değilse #include başarısız olur, ama kod fallback doku ile yine çalışır.
#ifdef __has_include
#  if __has_include(<stb/stb_image.h>)
#    define HAVE_STB 1
#    define STB_IMAGE_IMPLEMENTATION
#    include <stb/stb_image.h>
#  endif
#endif

// Pencere yeniden boyutlanınca viewport'u güncelle
static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, 1);
    }
}

// Basit log yardımcıları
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

// Vertex ve Fragment shaderlar (UV ile)
static const char* VSRC =
    "attribute vec2 aPos;\n"
    "attribute vec2 aTex;\n"
    "varying vec2 vTex;\n"
    "void main(){\n"
    "  gl_Position = vec4(aPos, 0.0, 1.0);\n"
    "  vTex = aTex;\n"
    "}\n";

static const char* FSRC =
    "precision mediump float;\n"
    "varying vec2 vTex;\n"
    "uniform sampler2D uTex;\n"
    "void main(){\n"
    "  gl_FragColor = texture2D(uTex, vTex);\n"
    "}\n";

// Basit doku yükleyici: PNG varsa onu yükler; yoksa 2x2 RGBA checker döner.
static GLuint create_texture_from_file_or_fallback(const char* path) {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);

    // Temel parametreler
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // Görünenin dışına taşarsa taşan kısımları uzatma (repeat)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Sıralama hatalarını önlemek için (satır hizalama)
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    int w = 0, h = 0, comp = 0;
    unsigned char* data = NULL;
#ifdef HAVE_STB
    // STB varsa dosyayı dene
    if (path) {
        // PNG'lerin tepesinin aşağı dönmesini önlemek için
        stbi_set_flip_vertically_on_load(1);
        data = stbi_load(path, &w, &h, &comp, 0);
    }
#endif

    if (data && w > 0 && h > 0) {
        GLenum fmt = (comp == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
#ifdef HAVE_STB
        stbi_image_free(data);
#endif
        glGenerateMipmap(GL_TEXTURE_2D);
        printf("Texture loaded from file: %s (%dx%d, comp=%d)\n", path, w, h, comp);
    } else {
        // Fallback: 2x2 RGBA checker
        w = 2; h = 2; comp = 4;
        unsigned char fallback[] = {
            255,   0,   0, 255,    0, 255,   0, 255,
              0,   0, 255, 255,  255, 255,   0, 255
        };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, fallback);
        glGenerateMipmap(GL_TEXTURE_2D);
        printf("Texture fallback used (2x2 RGBA checker)\n");
    }

    return tex;
}

int main(void) {
    if (!glfwInit()) {
        fprintf(stderr, "GLFW init failed\n");
        return -1;
    }

    // ES 2.0 bağlamı iste
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* win = glfwCreateWindow(800, 600, "ders6 - ES2 Texture", NULL, NULL);
    if (!win) {
        fprintf(stderr, "Window create failed\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(win);
    glfwSetFramebufferSizeCallback(win, framebuffer_size_callback);
    glfwSetKeyCallback(win, key_callback);
    glfwSwapInterval(1);

    // Program
    GLuint program = make_program(VSRC, FSRC);
    if (!program) {
        fprintf(stderr, "Shader program olusmadi\n");
        glfwDestroyWindow(win);
        glfwTerminate();
        return -1;
    }
    GLint aPos  = glGetAttribLocation(program, "aPos");
    GLint aTex  = glGetAttribLocation(program, "aTex");
    GLint uTex  = glGetUniformLocation(program, "uTex");

    // Dörtgeni iki üçgenle çizeceğiz. Interleaved: [x y u v] * 6
    GLfloat verts[] = {
        //   x      y       u     v
        -0.8f, -0.6f,   0.0f, 0.0f,
         0.8f, -0.6f,   1.0f, 0.0f,
         0.8f,  0.6f,   1.0f, 1.0f,

        -0.8f, -0.6f,   0.0f, 0.0f,
         0.8f,  0.6f,   1.0f, 1.0f,
        -0.8f,  0.6f,   0.0f, 1.0f
    };

    // VBO
    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    // Texture oluştur (brick.png varsa onu, yoksa fallback)
    GLuint tex = create_texture_from_file_or_fallback("brick.png");

    // Arka plan ve viewport
    glClearColor(0.08f, 0.10f, 0.14f, 1.0f);
    int w, h; glfwGetFramebufferSize(win, &w, &h); glViewport(0,0,w,h);

    // Stride/offset
    GLsizei stride = (GLsizei)(4 * sizeof(GLfloat));
    const void* posOffset = (const void*)(0);
    const void* uvOffset  = (const void*)(2 * sizeof(GLfloat));

    while (!glfwWindowShouldClose(win)) {
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(program);

        // Texture birimine bağla ve uniform'a bildir
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        glUniform1i(uTex, 0);

        // Attribute'lar
        glBindBuffer(GL_ARRAY_BUFFER, vbo);

        glEnableVertexAttribArray((GLuint)aPos);
        glVertexAttribPointer((GLuint)aPos, 2, GL_FLOAT, GL_FALSE, stride, posOffset);

        glEnableVertexAttribArray((GLuint)aTex);
        glVertexAttribPointer((GLuint)aTex, 2, GL_FLOAT, GL_FALSE, stride, uvOffset);

        // Çiz
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glDisableVertexAttribArray((GLuint)aPos);
        glDisableVertexAttribArray((GLuint)aTex);

        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    glDeleteTextures(1, &tex);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}
