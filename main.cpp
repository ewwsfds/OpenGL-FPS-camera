#include <windows.h>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>


#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>


// ---------------- CAMERA ----------------
struct Camera
{
    glm::vec3 position;
    float pitch;
    float yaw;
};

// ---------------- ENTITY ----------------
struct Entity
{
    glm::vec3 position;
    glm::vec3 rotation; // in degrees (x=pitch, y=yaw, z=roll)
    glm::vec3 scale;
};

// ---------------- FORWARD (Y UP WORLD) ----------------
// OpenGL standard: Y is UP, Z is forward (right-handed)

glm::vec3 getForward_when_up_Y(float pitch, float yaw)
{
    float radPitch = glm::radians(pitch);
    float radYaw = glm::radians(yaw);

    glm::vec3 forward;
    forward.x = cos(radYaw) * cos(radPitch);
    forward.y = sin(radPitch);
    forward.z = sin(radYaw) * cos(radPitch);

    return glm::normalize(forward);
}

// ---------------- FORWARD (Z UP WORLD) ----------------
// Used in some engines where Z is UP

glm::vec3 getForward_when_up_Z(float pitch, float yaw)
{
    float radPitch = glm::radians(pitch);
    float radYaw = glm::radians(yaw);

    glm::vec3 forward;
    forward.x = cos(radYaw) * cos(radPitch);
    forward.y = -sin(radYaw) * cos(radPitch);
    forward.z = sin(radPitch);

    return glm::normalize(forward);
}

// ---------------- MODEL MATRIX ----------------
glm::mat4 getModel(const Entity& gameObject)
{
    glm::mat4 model = glm::mat4(1.0f);

    // translation
    model = glm::translate(model, gameObject.position);

    // rotation (Euler angles)
    model = glm::rotate(model, glm::radians(gameObject.rotation.x), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(gameObject.rotation.y), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(gameObject.rotation.z), glm::vec3(0, 0, 1));

    // scale
    model = glm::scale(model, gameObject.scale);

    return model;
}

void initCamera(Camera& camera)
{
    camera.position = glm::vec3(0.0f, 0.0f, -3.0f);
    camera.pitch = 0.0f;
    camera.yaw = 0.0f;
}

void init(Entity& enemy)
{
    enemy.position = glm::vec3(0.0f, 0.0f, 0.0f);
    enemy.scale = glm::vec3(1.0f, 1.0f, 1.0f);
    enemy.rotation = glm::vec3(0.0f, 0.0f, 0.0f);

}


glm::mat4 getView(glm::vec3 Position, glm::vec3 Forward, glm::vec3 Up)
{
    return glm::lookAt(
        Position,
        Position + Forward,
        Up
    );
}


glm::mat4 getProjection(float fov, float width, float height)
{
    float aspectRatio = width / height;

    return glm::perspective(
        glm::radians(fov),
        aspectRatio,
        0.1f,
        100.0f
    );
}



Entity enemy;
Camera camera;


void updateCameraMouse(Camera& camera, float xoffset, float yoffset)
{
    float sensitivity = 0.1f;

    xoffset *= sensitivity;
    yoffset *= sensitivity;

    camera.yaw += xoffset;
    camera.pitch += yoffset;

    // clamp pitch so you don't flip upside down
    if (camera.pitch > 89.0f)
        camera.pitch = 89.0f;

    if (camera.pitch < -89.0f)
        camera.pitch = -89.0f;
}



void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    static float lastX = 400;
    static float lastY = 300;
    static bool firstMouse = true;

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed (important)

    lastX = xpos;
    lastY = ypos;

    updateCameraMouse(camera, xoffset, yoffset);
}


void updateCameraMovement(Camera& camera, float speed, glm::vec3& forward)
{
    // remove vertical movement from forward
    glm::vec3 flatForward = glm::normalize(glm::vec3(forward.x, 0.0f, forward.z));

    glm::vec3 right = glm::normalize(glm::cross(flatForward, glm::vec3(0, 1, 0)));

    if (glfwGetKey(glfwGetCurrentContext(), GLFW_KEY_W) == GLFW_PRESS)
        camera.position += flatForward * speed;

    if (glfwGetKey(glfwGetCurrentContext(), GLFW_KEY_S) == GLFW_PRESS)
        camera.position -= flatForward * speed;

    if (glfwGetKey(glfwGetCurrentContext(), GLFW_KEY_D) == GLFW_PRESS)
        camera.position += right * speed;

    if (glfwGetKey(glfwGetCurrentContext(), GLFW_KEY_A) == GLFW_PRESS)
        camera.position -= right * speed;
}




// Vertex shader
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

// Fragment shader
const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;

void main()
{
    FragColor = vec4(1.0, 0.5, 0.2, 1.0);
}
)";

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

int main()
{
    // Init GLFW
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // Window
    GLFWwindow* window = glfwCreateWindow(800, 600, "OpenGL Triangle", NULL, NULL);
    if (!window)
    {
        std::cout << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);

    // 🔥 ADD THIS:
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Load GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD\n";
        return -1;
    }

    // Build vertex shader
    int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    // Build fragment shader
    int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    // Shader program
    int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Triangle vertices
    float vertices[] = {
        -0.5f, -0.5f, 0.0f,
         0.5f, -0.5f, 0.0f,
         0.0f,  0.5f, 0.0f
    };

    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    initCamera(camera);
    init(enemy);


    std::cout << "Camera: 0x" << &camera.position << std::endl;
    std::cout << "PID: " << GetCurrentProcessId() << std::endl;

    // Render loop
    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);

        glm::vec3 forward = getForward_when_up_Y(camera.pitch, camera.yaw);

        updateCameraMovement(camera, 0.005f, forward);

        glm::mat4 view = getView(camera.position, forward, glm::vec3(0, 1, 0));

        glm::mat4 projection = getProjection(90.0f, 800.0f, 600.0f);

        glm::mat4 model = getModel(enemy);

        unsigned int modelLoc = glGetUniformLocation(shaderProgram, "model");
        unsigned int viewLoc = glGetUniformLocation(shaderProgram, "view");
        unsigned int projLoc = glGetUniformLocation(shaderProgram, "projection");

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));

        glDrawArrays(GL_TRIANGLES, 0, 3);





        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}
