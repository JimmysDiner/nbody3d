#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include "simulation.h"

const int W = 1280, H = 720;
float camYaw = 0.0f, camPitch = 20.0f, camDist = 15.0f;
double lastX, lastY;
bool mouseDown = false;
Simulation sim;

const char* vertSrc = R"(
#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 MVP;
uniform vec3 uColor;
out vec3 vColor;
void main() {
    gl_Position = MVP * vec4(aPos, 1.0);
    vColor = uColor;
}
)";

const char* fragSrc = R"(
#version 330 core
in vec3 vColor;
out vec4 FragColor;
void main() {
    FragColor = vec4(vColor, 1.0);
}
)";

GLuint compileShader() {
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertSrc, nullptr);
    glCompileShader(vs);

    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragSrc, nullptr);
    glCompileShader(fs);

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

std::vector<float> makeSphere(int stacks, int slices) {
    std::vector<float> verts;
    for(int i = 0; i <= stacks; i++) {
        float phi = M_PI * i / stacks;
        for(int j = 0; j <= slices; j++) {
            float theta = 2.0f * M_PI * j / slices;
            verts.push_back(sin(phi)*cos(theta));
            verts.push_back(cos(phi));
            verts.push_back(sin(phi)*sin(theta));
        }
    }
    return verts;
}

std::vector<unsigned int> makeSphereIdx(int stacks, int slices) {
    std::vector<unsigned int> idx;
    for(int i = 0; i < stacks; i++) {
        for(int j = 0; j < slices; j++) {
            int a = i*(slices+1)+j;
            idx.push_back(a); idx.push_back(a+slices+1); idx.push_back(a+1);
            idx.push_back(a+1); idx.push_back(a+slices+1); idx.push_back(a+slices+2);
        }
    }
    return idx;
}

void mouseBtn(GLFWwindow*, int btn, int action, int) {
    if(btn == GLFW_MOUSE_BUTTON_LEFT) mouseDown = (action == GLFW_PRESS);
}

void mouseMove(GLFWwindow* w, double x, double y) {
    if(mouseDown) {
        camYaw   += (x - lastX) * 0.4f;
        camPitch += (y - lastY) * 0.4f;
        camPitch = glm::clamp(camPitch, -89.0f, 89.0f);
    }
    lastX = x; lastY = y;
}

void scroll(GLFWwindow*, double, double dy) {
    camDist -= dy * 0.5f;
    camDist = glm::clamp(camDist, 2.0f, 50.0f);
}

void keyCallback(GLFWwindow* w, int key, int, int action, int) {
    if(action != GLFW_PRESS) return;
    if(key == GLFW_KEY_1) sim.setupSolarSystem();
    if(key == GLFW_KEY_2) sim.setupChaos();
    if(key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, true);
}

void drawGrid(GLuint shader, GLint mvpLoc, GLint colorLoc, glm::mat4& proj, glm::mat4& view) {
    std::vector<float> lines;
    int size = 10;
    for(int i = -size; i <= size; i++) {
        lines.push_back(i);     lines.push_back(-0.01f); lines.push_back(-size);
        lines.push_back(i);     lines.push_back(-0.01f); lines.push_back(size);
        lines.push_back(-size); lines.push_back(-0.01f); lines.push_back(i);
        lines.push_back(size);  lines.push_back(-0.01f); lines.push_back(i);
    }

    GLuint gVAO, gVBO;
    glGenVertexArrays(1, &gVAO);
    glGenBuffers(1, &gVBO);
    glBindVertexArray(gVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gVBO);
    glBufferData(GL_ARRAY_BUFFER, lines.size()*4, lines.data(), GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, 0);
    glEnableVertexAttribArray(0);

    glm::mat4 MVP = proj * view * glm::mat4(1.0f);
    glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(MVP));
    glUniform3f(colorLoc, 0.2f, 0.2f, 0.35f);
    glDrawArrays(GL_LINES, 0, lines.size()/3);

    glDeleteBuffers(1, &gVBO);
    glDeleteVertexArrays(1, &gVAO);
}

void drawTrails(GLint mvpLoc, GLint colorLoc, glm::mat4& proj, glm::mat4& view) {
    for(auto& b : sim.bodies) {
        if(b.trail.size() < 2) continue;
        std::vector<float> tp;
        for(auto& p : b.trail) {
            tp.push_back(p.x);
            tp.push_back(p.y);
            tp.push_back(p.z);
        }

        GLuint tVAO, tVBO;
        glGenVertexArrays(1, &tVAO);
        glGenBuffers(1, &tVBO);
        glBindVertexArray(tVAO);
        glBindBuffer(GL_ARRAY_BUFFER, tVBO);
        glBufferData(GL_ARRAY_BUFFER, tp.size()*4, tp.data(), GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, 0);
        glEnableVertexAttribArray(0);

        glm::mat4 MVP = proj * view * glm::mat4(1.0f);
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(MVP));
        glm::vec3 dimColor = b.color * 0.5f;
        glUniform3fv(colorLoc, 1, glm::value_ptr(dimColor));
        glDrawArrays(GL_LINE_STRIP, 0, tp.size()/3);

        glDeleteBuffers(1, &tVBO);
        glDeleteVertexArrays(1, &tVAO);
    }
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(W, H, "N-Body 3D", nullptr, nullptr);
    glfwMakeContextCurrent(window);
    glewInit();

    glfwSetMouseButtonCallback(window, mouseBtn);
    glfwSetCursorPosCallback(window, mouseMove);
    glfwSetScrollCallback(window, scroll);
    glfwSetKeyCallback(window, keyCallback);

    GLuint shader = compileShader();
    auto verts = makeSphere(16, 16);
    auto idx   = makeSphereIdx(16, 16);

    GLuint VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size()*4, verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size()*4, idx.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, 0);
    glEnableVertexAttribArray(0);

    glEnable(GL_DEPTH_TEST);
    glUseProgram(shader);

    sim.setupSolarSystem();

    GLint mvpLoc   = glGetUniformLocation(shader, "MVP");
    GLint colorLoc = glGetUniformLocation(shader, "uColor");

    double prev = glfwGetTime();

    std::cout << "Tasten: [1] Sonnensystem  [2] Chaos  [Maus] Drehen  [Scroll] Zoom\n";

    while(!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = (float)(now - prev) * 0.5f;
        prev = now;

        for(int i = 0; i < 5; i++) sim.step(dt / 5.0f);

        glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)W/H, 0.01f, 200.0f);

        float cx = camDist * cos(glm::radians(camPitch)) * sin(glm::radians(camYaw));
        float cy = camDist * sin(glm::radians(camPitch));
        float cz = camDist * cos(glm::radians(camPitch)) * cos(glm::radians(camYaw));
        glm::mat4 view = glm::lookAt(glm::vec3(cx,cy,cz), {0,0,0}, {0,1,0});

        drawGrid(shader, mvpLoc, colorLoc, proj, view);
        drawTrails(mvpLoc, colorLoc, proj, view);

        glBindVertexArray(VAO);
        for(auto& b : sim.bodies) {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), b.position);
            model = glm::scale(model, glm::vec3(b.radius));
            glm::mat4 MVP = proj * view * model;
            glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(MVP));
            glUniform3fv(colorLoc, 1, glm::value_ptr(b.color));
            glDrawElements(GL_TRIANGLES, idx.size(), GL_UNSIGNED_INT, 0);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}