/* ------------------------------------------------------------------------- */
/* ---- INCLUDES ----------------------------------------------------------- */
/*
 * Include standard headers
 */

#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <iostream> //std::

 /*
  * Include Glad
  */

#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
  /*
   * Include GLFW
   * Multi-platform library for creating windows, contexts and surfaces, receiving input and events.
   */
#include <GLFW/glfw3.h>
GLFWwindow* window;

/*
 *Include GLM - OpenGL Maths
 */
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
using namespace glm;


/*
 *Include OpenCV to make texture A.1.5
 */
#include <opencv2/opencv.hpp> 
#include <opencv2/videoio.hpp>
#include <opencv2/highgui.hpp>
using namespace cv;
using namespace std;


// Include relevant functions 
#include <cameraCalibration.cpp>
#include <features.cpp>

//Texture
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
bool grayscale;
bool isGPressed = false;

// Vertex Shader 
const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aColor;\n"
"out vec3 ourColor;\n"
"uniform mat4 projection;\n"
"uniform mat4 view;\n"
"uniform mat4 model;\n"
"void main()\n"
"{\n"
"   gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
"   ourColor = aColor;\n"
"}\0";

// Fragment Shader - calculating the color output of your pixels (vec4 is the final color)
const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"in vec3 ourColor;\n"
"void main()\n"
"{\n"
"  FragColor = vec4(ourColor, 1.0f);\n"
"}\0";



// Vertex Shader - for texture
const char* vertexShaderSourceTexture = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 2) in vec2 aTexCoord;\n"
"out vec2 TexCoord;\n"
"void main()\n"
"{\n"
"   gl_Position = vec4(aPos, 1.0);\n"
"   TexCoord = aTexCoord;\n"
"}\0";

// Fragment Shader - for texture
const char* fragmentShaderSourceTexture = "#version 330 core\n"
"out vec4 FragColor;\n"
"in vec2 TexCoord;\n"
"uniform sampler2D ourTexture;\n"
"void main()\n"
"{\n"
"  FragColor = texture(ourTexture, TexCoord);\n"
"}\0";




/* ---- Helper Functions  ------------------------------------------------------- */

/*
 *  initWindow
 *
 *  This is used to set up a simple window using GLFW.
 *  Returns true if sucessful otherwise false.
 */
bool initWindow(std::string windowName) {


    // Initialise GLFW
    if (!glfwInit())
    {
        fprintf(stderr, "Failed to initialize GLFW\n");
        getchar();
        return false;
    }

    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE); //so i can change the size

    // Open a window 
    window = glfwCreateWindow(1024, 768, windowName.c_str(), NULL, NULL);
    // and create its OpenGL context
    if (window == NULL) {
        fprintf(stderr, "Failed to open GLFW window. If you have an Intel GPU, they are not 3.3 compatible. .\n");
        getchar();
        glfwTerminate();
        return false;
    }

    // set the context as current - important! 
    glfwMakeContextCurrent(window);

    return true;

}



GLuint loadTexture(const char* filename)
{
    // from Stefanie

    cv::Mat image = cv::imread(filename, cv::IMREAD_COLOR);
    if (image.empty()) {
        std::fprintf(stderr, "Could not load %s\\n", filename);
        return 0;
    }

    // OpenCV uses BGR and starts at the top-left.
    // OpenGL uses RGB and texture coordinates usually start at the bottom-left.
    cv::cvtColor(image, image, cv::COLOR_BGR2RGB);
    cv::flip(image, image, 0);

    //generate texture object
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    //set wrapping and filtering parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // needed if the texture size is not a multiple of 4
    // set to work with any image size
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB,
        image.cols, image.rows, 0,
        GL_RGB, GL_UNSIGNED_BYTE, image.data);

    return texture;

}


std::pair<unsigned int, unsigned int> initTexture() {
    // ---------------- TEXTURE -------------- 
    // MAKING A NEW SHADER FOR THE TEXTURE 

    // VERTEX SHADER 
    // Compiling
    unsigned int vertexShaderT;
    vertexShaderT = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShaderT, 1, &vertexShaderSourceTexture, NULL);
    glCompileShader(vertexShaderT);

    // Check for mistakes and errors
    int  successT;
    char infoLogT[512];
    glGetShaderiv(vertexShaderT, GL_COMPILE_STATUS, &successT);
    if (!successT) {
        glGetShaderInfoLog(vertexShaderT, 512, NULL, infoLogT);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLogT << std::endl;
    }

    // FRAGMENT SHADER 
    // Compiling
    unsigned int fragmentShaderT;
    fragmentShaderT = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShaderT, 1, &fragmentShaderSourceTexture, NULL);
    glCompileShader(fragmentShaderT);


    // LINK SHADERS 
    unsigned int shaderProgramT;
    shaderProgramT = glCreateProgram();

    // Attaching the shaders 
    glAttachShader(shaderProgramT, vertexShaderT);
    glAttachShader(shaderProgramT, fragmentShaderT);
    glLinkProgram(shaderProgramT);

    //Check if we were succesful in linking 
    glGetProgramiv(shaderProgramT, GL_LINK_STATUS, &successT);
    if (!successT) {
        glGetProgramInfoLog(shaderProgramT, 512, NULL, infoLogT);
        std::cout << "ERROR::SHADER::LINKING::COMPILATION_FAILED\n" << infoLogT << std::endl;

    }

    // Activating resulting program object 
    glUseProgram(shaderProgramT);


    // Deleting the no longer used shaders 
    glDeleteShader(vertexShaderT);
    glDeleteShader(fragmentShaderT);


    float textures_cap_frame[] = {
        // positions          // texture coordinates
        -1.0f,  1.0f, 0.0f,   0.0f, 1.0f,
         1.0f,  1.0f, 0.0f,   1.0f, 1.0f,
         1.0f, -1.0f, 0.0f,   1.0f, 0.0f,

         1.0f, -1.0f, 0.0f,   1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f,   0.0f, 0.0f,
        -1.0f,  1.0f, 0.0f,   0.0f, 1.0f
    };


    unsigned int VBOT, VAOT;
    glGenVertexArrays(1, &VAOT);
    glGenBuffers(1, &VBOT);


    glBindVertexArray(VAOT);
    glBindBuffer(GL_ARRAY_BUFFER, VBOT);
    glBufferData(GL_ARRAY_BUFFER, sizeof(textures_cap_frame), textures_cap_frame, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // texture coord attribute
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);


    return { shaderProgramT, VAOT };
}


std::pair<unsigned int, unsigned int> initCubes() {
    // VERTEX SHADER 
    // Compiling
    unsigned int vertexShader;
    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    // Check for mistakes and errors
    int  success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    // FRAGMENT SHADER 
    //Compiling
    unsigned int fragmentShader;
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);


    // LINK SHADERS 
    unsigned int shaderProgram;
    shaderProgram = glCreateProgram();

    // Attaching the shaders 
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    //Check if we were succesful in linking 
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::LINKING::COMPILATION_FAILED\n" << infoLog << std::endl;

    }

    // Activating resulting program object 
    glUseProgram(shaderProgram);

    // Deleting the no longer used shaders 
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);


    // SET UP DATA
    // vertex buffer object cordiantes - triangle 
    //float vertices[] = {
    //    // positions         // colors
    //     0.5f, -0.5f, 0.0f,  1.0f, 0.0f, 0.8f,   // bottom right
    //    -0.5f, -0.5f, 0.0f,  0.0f, 1.0f, 0.0f,   // bottom left
    //     0.0f,  0.5f, 0.0f,  0.0f, 0.0f, 1.0f    // top 
    //};

    // 3D - cube 
    float vertices[] = {
        -0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.8f,
         0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  0.0f, 0.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  0.0f, 0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.8f,

        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 1.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f,

        -0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 1.0f,

         0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 1.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,

        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
    };



    // generate vertex buffor object 
    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    // binding VBO to VAO 
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    // vertex data into buffer memory 
    // copy user-defined data into the currently bound buffer



    // Interpret the vertex data 
    //position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    //color 
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Use the shader
    glUseProgram(shaderProgram);

    return { shaderProgram, VAO };
}




/*
 *  renderLoop
 *
 *  This function is doing the actual render work
 *  In this example it does not nothing but only clearing the screen
 *  In the next examples we will see how the rendering will be done here.
 */
void renderLoop() {
    // Initialize cube things 
    auto cubeInfo = initCubes();
    unsigned int shaderProgram = cubeInfo.first;
    unsigned int VAO = cubeInfo.second;
    glm::vec3 cubePositions[] = {
        glm::vec3(0.0f,  0.0f,  0.0f),
        glm::vec3(2.0f,  5.0f, -15.0f),
        glm::vec3(-1.5f, -2.2f, -2.5f),
        glm::vec3(-3.8f, -2.0f, -12.3f),
        glm::vec3(2.4f, -0.4f, -3.5f),
        glm::vec3(-1.7f,  3.0f, -7.5f),
        glm::vec3(1.3f, -2.0f, -2.5f),
        glm::vec3(1.5f,  2.0f, -2.5f),
        glm::vec3(1.5f,  0.2f, -1.5f),
        glm::vec3(-1.3f,  1.0f, -1.5f)
    };

    // Initialize texture things 
    auto textureInfo = initTexture();
    unsigned int shaderProgramT = textureInfo.first;
    unsigned int VAOT = textureInfo.second;
    // Get the texture 
    GLuint texture = loadTexture("C:\\Users\\laura\\OneDrive\\Skrivebord\\Visual Computing\\OpenGLIntro_2026\\out\\build\\x64-Debug\\funny3.jpeg");

    // Live background 
    VideoCapture camera;
    Mat frame;
    camera.open(0);


    // Check if the ESC key was pressed or the window was closed
    while (glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS && glfwWindowShouldClose(window) == 0) {
        //Clear the color 
        glClearColor(0.0f, 0.0f, 0.4f, 1.0f);
        // Clear the screen.
        glClear(GL_COLOR_BUFFER_BIT);


        // camera/view transformation
        const float radius = 10.0f;
        float camX = sin(glfwGetTime()) * radius;
        float camZ = cos(glfwGetTime()) * radius;
        glm::mat4 view;
        view = glm::lookAt(glm::vec3(camX, 0.0, camZ), glm::vec3(0.0, 0.0, 0.0), glm::vec3(0.0, 1.0, 0.0));
        unsigned int viewMatrix = glGetUniformLocation(shaderProgram, "view");
        glUniformMatrix4fv(viewMatrix, 1, GL_FALSE, glm::value_ptr(view));

        // 3D - projection
        glm::mat4 projection;
        projection = glm::perspective(glm::radians(45.0f), 1024.0f / 768.0f, 0.1f, 100.0f);
        // 3D - modeLoc
        unsigned int projectionLoc = glGetUniformLocation(shaderProgram, "projection");
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));


        // 3D - model
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model, (float)glfwGetTime() * glm::radians(50.0f), glm::vec3(0.5f, 1.0f, 0.0f));
        // 3D - modeLoc
        unsigned int modelLoc = glGetUniformLocation(shaderProgram, "model");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));


        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Changing the filter and making sure that the G button is pressed once 
        if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS) {
            if (!isGPressed) {
                grayscale = !grayscale;
                isGPressed = true;
            }
        }
        else if (glfwGetKey(window, GLFW_KEY_G) == GLFW_RELEASE) {
            isGPressed = false;
        }

        // render background (texture)
        camera >> frame;
        if (!frame.empty()) {
            // OpenCV camera frames are BGR and start at the top-left. - from Stefanie
            flip(frame, frame, -1);
            if (grayscale) {
                cvtColor(frame, frame, COLOR_BGR2GRAY);
                cvtColor(frame, frame, COLOR_GRAY2RGB);
            }
            else {
                cvtColor(frame, frame, COLOR_BGR2RGB);
            }

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB,
                frame.cols, frame.rows, 0,
                GL_RGB, GL_UNSIGNED_BYTE, frame.data);
        }
        glDisable(GL_DEPTH_TEST); //putting it in the back so we can see the cubes
        glUseProgram(shaderProgramT);
        glBindVertexArray(VAOT);
        glDrawArrays(GL_TRIANGLES, 0, 6);


        // render triangle
        glEnable(GL_DEPTH_TEST); // making the cubes render in the correct way 
        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);
        // if you only want 1 cube, use this and remove "10 cubes rotating"
        //glDrawArrays(GL_TRIANGLES, 0, 36);

        // 10 cubes rotating 
        for (unsigned int i = 0; i < 10; i++)
        {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, cubePositions[i]); //placing them 

            float angle = 20.0f * i;
            model = glm::rotate(model, (float)glfwGetTime() * glm::radians(50.0f), glm::vec3(1.0f, 0.3f, 0.5f));
            unsigned int modelLoc = glGetUniformLocation(shaderProgram, "model");
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

            glDrawArrays(GL_TRIANGLES, 0, 36);
        }


        //change window size dynamically - TODO

        int width, height;
        glfwGetWindowSize(window, &width, &height);
        glfwSetWindowSize(window, width, height);



        // Swap buffers
        glfwSwapBuffers(window);
        //as for events
        glfwPollEvents();

    }
}

/*
 *  main
 *
 *  This is the main function that does all the work.
 *  Creates the window and than calls renderLoop.
 */
int main(void)
{
    const float physicalWidth = 7.8f; //cm, for example 7.8f = 7.8 cm 
    const float physicalHeight = 7.8f;


    // Calibrating the camera 
    Mat cameraMatrix = Mat::eye(3, 3, CV_64F); //The intrinsic matrix K
    Mat distCoeffs = Mat::zeros(8, 1, CV_64F);
    bool calibration = calibrateCamera(cameraMatrix, distCoeffs);

    if (!calibration) {
        cout << "Calibration of camera failed!" << endl;
        return -1;
    }
    else {
        cout << "CALIBRATION SUCCESSFUL" << endl;
    }

    // Feature detection, description, then matching and tracking
    bool feat = features(physicalWidth, physicalHeight);

    if (!feat) {
        cout << "No features!" << endl;
        return -1;
    }
    else {
        cout << "FEATURES WORKED!" << endl;
    }

    //Init a basic window
    bool windowInitSucess = initWindow("Part01");
    if (!windowInitSucess) {
        return -1;
    }

    // Init GLAD 
    int version = gladLoadGL(glfwGetProcAddress);
    if (version == 0) {
        printf("Failed to initialize OpenGL context\n");
        return -1;
    }

    // Ensure we can capture the escape key being pressed below
    glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);

    // Dark blue background
    glClearColor(0.0f, 0.0f, 0.4f, 0.0f);


    // Do the actual rendering work
    renderLoop();


    // Close OpenGL window and terminate GLFW
    glfwTerminate();

    return 0;
}
