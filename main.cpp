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
GLFWwindow *window;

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
#include <objectLoader.cpp>

// Texture
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
bool grayscale;
bool isGPressed = false;

// These two are for the figures
// Vertex Shader Cards
const char *vertexShaderSource = "#version 330 core\n"
                                 "layout (location = 0) in vec3 aPos;\n"
                                 "layout (location = 1) in vec3 aNormal;\n"
                                 "out vec3 Normal;\n"
                                 "uniform mat4 projection;\n"
                                 "uniform mat4 view;\n"
                                 "uniform mat4 model;\n"
                                 "void main()\n"
                                 "{\n"
                                 "   gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
                                 "   Normal = mat3(transpose(inverse(model)))*aNormal;\n"
                                 "}\0";

// Fragment Shader - calculating the color output of your pixels (vec4 is the final color) red heart
const char *fragmentShaderSourceRed = "#version 330 core\n"
                                   "out vec4 FragColor;\n"
                                   "in vec3 Normal;\n"
                                   "void main()\n"
                                   "{\n"
                                   "   vec3 lightDir = normalize(vec3(0.0,0.0,1.0));\n"
                                   "   vec3 norm = normalize(Normal);\n"
                                   "   float diff = max(dot(norm,lightDir), 0.2);\n"
                                   "   vec3 ourColor = vec3(1.0,0.0,0.0);\n"
                                   "   FragColor = vec4(diff*ourColor, 1.0f);\n"
                                   "}\0";

// Fragment Shader - calculating the color output of your pixels (vec4 is the final color) red heart
const char* fragmentShaderSourceBlack = "#version 330 core\n"
                                    "out vec4 FragColor;\n"
                                    "in vec3 Normal;\n"
                                    "void main()\n"
                                    "{\n"
                                    "   vec3 lightDir = normalize(vec3(0.0,0.0,1.0));\n"
                                    "   vec3 norm = normalize(Normal);\n"
                                    "   float diff = max(dot(norm,lightDir), 0.2);\n"
                                    "   vec3 ourColor = vec3(0.1,0.1,0.1);\n"
                                    "   FragColor = vec4(diff*ourColor, 1.0f);\n"
                                    "}\0";

// These two are for the background image (window)
// Vertex Shader - for texture
const char *vertexShaderSourceTexture = "#version 330 core\n"
                                        "layout (location = 0) in vec3 aPos;\n"
                                        "layout (location = 2) in vec2 aTexCoord;\n"
                                        "out vec2 TexCoord;\n"
                                        "void main()\n"
                                        "{\n"
                                        "   gl_Position = vec4(aPos, 1.0);\n"
                                        "   TexCoord = aTexCoord;\n"
                                        "}\0";

// Fragment Shader - for texture
const char *fragmentShaderSourceTexture = "#version 330 core\n"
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
bool initWindow(std::string windowName)
{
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
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE); // so i can change the size

    // Open a window
    window = glfwCreateWindow(1024, 768, windowName.c_str(), NULL, NULL);
    // and create its OpenGL context
    if (window == NULL)
    {
        fprintf(stderr, "Failed to open GLFW window. If you have an Intel GPU, they are not 3.3 compatible. .\n");
        getchar();
        glfwTerminate();
        return false;
    }

    // set the context as current - important!
    glfwMakeContextCurrent(window);

    return true;
}

GLuint loadTexture(const char *filename)
{
    // from Stefanie

    cv::Mat image = cv::imread(filename, cv::IMREAD_COLOR);
    if (image.empty())
    {
        std::fprintf(stderr, "Could not load %s\\n", filename);
        return 0;
    }

    // OpenCV uses BGR and starts at the top-left.
    // OpenGL uses RGB and texture coordinates usually start at the bottom-left.
    cv::cvtColor(image, image, cv::COLOR_BGR2RGB);
    cv::flip(image, image, 0);

    // generate texture object
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // set wrapping and filtering parameters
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

std::pair<unsigned int, unsigned int> initTexture()
{
    // ---------------- TEXTURE --------------
    // MAKING A NEW SHADER FOR THE TEXTURE

    // VERTEX SHADER
    // Compiling
    unsigned int vertexShaderT;
    vertexShaderT = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShaderT, 1, &vertexShaderSourceTexture, NULL);
    glCompileShader(vertexShaderT);

    // Check for mistakes and errors
    int successT;
    char infoLogT[512];
    glGetShaderiv(vertexShaderT, GL_COMPILE_STATUS, &successT);
    if (!successT)
    {
        glGetShaderInfoLog(vertexShaderT, 512, NULL, infoLogT);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n"
                  << infoLogT << std::endl;
    }

    // FRAGMENT SHADER
    // Compiling
    unsigned int fragmentShaderRed;
    fragmentShaderRed = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShaderRed, 1, &fragmentShaderSourceTexture, NULL);
    glCompileShader(fragmentShaderRed);

    // LINK SHADERS
    unsigned int shaderProgramT;
    shaderProgramT = glCreateProgram();

    // Attaching the shaders
    glAttachShader(shaderProgramT, vertexShaderT);
    glAttachShader(shaderProgramT, fragmentShaderRed);
    glLinkProgram(shaderProgramT);

    // Check if we were succesful in linking
    glGetProgramiv(shaderProgramT, GL_LINK_STATUS, &successT);
    if (!successT)
    {
        glGetProgramInfoLog(shaderProgramT, 512, NULL, infoLogT);
        std::cout << "ERROR::SHADER::LINKING::COMPILATION_FAILED\n"
                  << infoLogT << std::endl;
    }

    // Activating resulting program object
    glUseProgram(shaderProgramT);

    // Deleting the no longer used shaders
    glDeleteShader(vertexShaderT);
    glDeleteShader(fragmentShaderRed);

    float textures_cap_frame[] = {
        // positions          // texture coordinates
        -1.0f, 1.0f, 0.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 0.0f, 1.0f, 1.0f,
        1.0f, -1.0f, 0.0f, 1.0f, 0.0f,

        1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
        -1.0f, 1.0f, 0.0f, 0.0f, 1.0f};

    unsigned int VBOT, VAOT;
    glGenVertexArrays(1, &VAOT);
    glGenBuffers(1, &VBOT);

    glBindVertexArray(VAOT);
    glBindBuffer(GL_ARRAY_BUFFER, VBOT);
    glBufferData(GL_ARRAY_BUFFER, sizeof(textures_cap_frame), textures_cap_frame, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    // texture coord attribute
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);

    return {shaderProgramT, VAOT};
}

std::pair<unsigned int, unsigned int> initFigures(vector<vec3> vertices, vector<vec3> normals, int suit)
{
    // VERTEX SHADER
    // Compiling
    unsigned int vertexShader;
    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    // Check for mistakes and errors
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n"
                  << infoLog << std::endl;
    }

    // FRAGMENT SHADER
    // Compiling
    unsigned int fragmentShader;
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

    if (suit == 1 || suit == 2) {
        glShaderSource(fragmentShader, 1, &fragmentShaderSourceRed, NULL);
    }
    else {
        glShaderSource(fragmentShader, 1, &fragmentShaderSourceBlack, NULL);
    }
   
    glCompileShader(fragmentShader);

    // LINK SHADERS
    unsigned int shaderProgram;
    shaderProgram = glCreateProgram();

    // Attaching the shaders
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    // Check if we were succesful in linking
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::LINKING::COMPILATION_FAILED\n"
                  << infoLog << std::endl;
    }

    // Activating resulting program object
    glUseProgram(shaderProgram);

    // Deleting the no longer used shaders
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // generate vertex buffor object
    unsigned int VBO, normalVBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &normalVBO);

    // binding VBO to VAO
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), &vertices[0], GL_STATIC_DRAW);

    // vertex data into buffer memory
    // copy user-defined data into the currently bound buffer

    // Interpret the vertex data
    // position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void *)0);
    glEnableVertexAttribArray(0);

    // Adding the normals
    glBindBuffer(GL_ARRAY_BUFFER, normalVBO);
    glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(glm::vec3), &normals[0], GL_STATIC_DRAW);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void *)0);
    glEnableVertexAttribArray(1);

    // Use the shader
    glUseProgram(shaderProgram);

    return {shaderProgram, VAO};
}

// Projecting the figure on top of the cards
glm::mat4 projectionFromCameraMatrix(const Mat &cameraMatrix, float width, float height, float nearPlane, float farPlane)
{
    Mat k; // the intrinsic camera matrix
    cameraMatrix.convertTo(k, CV_32F);

    //float skew = k.at<float>(0, 1); <- empty :(
    float fx = k.at<float>(0, 0);
    float fy = k.at<float>(1, 1);
    float cx = k.at<float>(0, 2);
    float cy = k.at<float>(1, 2);

    //defines the 4x4 matrix because openGL uses that 
    glm::mat4 projection(0.0f);

    // since it expects (0,0) to be in the center, we map it, following:
    // https://strawlab.org/2011/11/05/augmented-reality-with-OpenGL/
    // we ignore the x0 and y0 from the guide though.
    projection[0][0] = 2.0f * fx / width;
    //projection[1][0] = -skew * fy / height; <- is ditched as there aint no skew no more... unless we're dealing with an old camera :x
    projection[1][1] = 2.0f * fy / height;
    projection[2][0] = (2.0f * cx / width) - 1.0f;
    projection[2][1] = (-height + 2.0f * cy) / height;
    projection[2][2] = (-farPlane - nearPlane) / (farPlane - nearPlane);
    projection[2][3] = -1.0f;
    projection[3][2] = -(2.0f * farPlane * nearPlane) / (farPlane - nearPlane);

    return projection;
}

/*
 *  renderLoop
 *
 *  This function is doing the actual render work
 *  In this example it does not nothing but only clearing the screen
 *  In the next examples we will see how the rendering will be done here.
 */
void renderLoop(vector<vector<vec3>> vertices, vector<vector<vec3>> normals)
{

    std::filesystem::path yamlPath = std::filesystem::path(PROJECT_DIR) / "calibration" / "camera.yaml";
    // Only run calibration once if camera.yaml is missing
    if (!std::filesystem::exists(yamlPath))
    {
        Mat cameraMatrix = Mat::eye(3, 3, CV_64F);
        Mat distCoeffs = Mat::zeros(8, 1, CV_64F);
        if (!calibrateCamera(cameraMatrix, distCoeffs))
        {
            std::cerr << "Calibration of camera failed!" << std::endl;
            return;
        } else {
        cout << "CALIBRATION SUCCESSFUL" << endl;
    } 
    }
   

    
    // Initializing the tracker
    TrackerData tracker;
    if (!initFeatures(tracker))
    {
        std::cerr << "Failed to initialize feature tracker!" << std::endl;
        return;
    }

    // Initialize figure things
    vector<int> shaderProgram_of_suits;
    vector<int> VAO_of_suits;
    for (int ij = 0; ij < 4; ij++)
    {
        auto figureInfo = initFigures(vertices[ij], normals[ij], ij);
        shaderProgram_of_suits.push_back(figureInfo.first);
        VAO_of_suits.push_back(figureInfo.second);
    }

    // Initialize texture things
    auto textureInfo = initTexture();
    unsigned int shaderProgramT = textureInfo.first;
    unsigned int VAOT = textureInfo.second;
    // Get the texture
    string dinoPath = string(PROJECT_DIR) + "/trex-image-big.jpeg";
    const char *dinoPathChar = dinoPath.c_str();
    GLuint texture = loadTexture(dinoPathChar);

    const float physicalWidth = 5.5f; // cm, for example 7.8f = 7.8 cm
    const float physicalHeight = 8.5f;

    
    // Live background
    VideoCapture camera;
    Mat frame;
    camera.open(0);
    cout << "Live camera refution: "
         << camera.get(CAP_PROP_FRAME_WIDTH)
         << " x "
         << camera.get(CAP_PROP_FRAME_HEIGHT)
         << endl;

    // Check if the ESC key was pressed or the window was closed
    while (glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS && glfwWindowShouldClose(window) == 0)
    {
        camera >> frame;
        if (frame.empty())
        {
            glfwPollEvents();
            continue;
        }

        // Feature detection, description, then matching and tracking
        vector<Mat> rvec, tvec;
        vector<int> detectedCards = featureMatcher(frame, physicalWidth, physicalHeight, rvec, tvec, tracker);

        cout << "Found " << detectedCards.size() << " card(s)." << endl;

        // Clear the color
        glClearColor(0.0f, 0.0f, 0.4f, 1.0f);
        // Clear the screen.
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Changing the filter and making sure that the G button is pressed once
        if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS)
        {
            if (!isGPressed)
            {
                grayscale = !grayscale;
                isGPressed = true;
            }
        }
        else if (glfwGetKey(window, GLFW_KEY_G) == GLFW_RELEASE)
        {
            isGPressed = false;
        }

        // render background (texture)
        if (!frame.empty())
        {
            // OpenCV camera frames are BGR and start at the top-left. - from Stefanie
            flip(frame, frame, -1);
            if (grayscale)
            {
                cvtColor(frame, frame, COLOR_BGR2GRAY);
                cvtColor(frame, frame, COLOR_GRAY2RGB);
            }
            else
            {
                cvtColor(frame, frame, COLOR_BGR2RGB);
            }

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB,
                         frame.cols, frame.rows, 0,
                         GL_RGB, GL_UNSIGNED_BYTE, frame.data);
        }
        glDisable(GL_DEPTH_TEST); // putting it in the back so we can see the cubes
        glUseProgram(shaderProgramT);
        glBindVertexArray(VAOT);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // render figures
        if (detectedCards.size() > 0)
        {
            for (int i = 0; i < detectedCards.size(); ++i)
            {
                int cardIndex = detectedCards[i];
                int cardSymbol = tracker.symbolOfSpecificCard[cardIndex];
                glEnable(GL_DEPTH_TEST); // making the cubes render in the correct way
                glUseProgram(shaderProgram_of_suits[cardSymbol]);
                glBindVertexArray(VAO_of_suits[cardSymbol]);

                // camera/view transformation
                glm::mat4 view;
                view = glm::mat4(1.0f);
                unsigned int viewMatrix = glGetUniformLocation(shaderProgram_of_suits[cardSymbol], "view");
                glUniformMatrix4fv(viewMatrix, 1, GL_FALSE, glm::value_ptr(view));

                // 3D - projection
                glm::mat4 projection;
                projection = projectionFromCameraMatrix(
                    tracker.cameraMatrix,
                    static_cast<float>(frame.cols),
                    static_cast<float>(frame.rows),
                    0.1f, 1000.0f);
                unsigned int projectionLoc = glGetUniformLocation(shaderProgram_of_suits[cardSymbol], "projection");
                glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

                // 3D - model
                unsigned int modelLoc = glGetUniformLocation(shaderProgram_of_suits[cardSymbol], "model");

                // translating the figure onto the detected card
                // flipping y and z cause openGL is silly like that
                glm::vec3 position(
                    tvec[i].at<double>(0),
                    -tvec[i].at<double>(1),
                    -tvec[i].at<double>(2));

                // Get rotated idot
                cv::Vec3d rot(rvec[i]);
                float angle = (float)norm(rot);
                glm::vec3 axis(angle > 0.0f
                                   ? glm::normalize(glm::vec3(-rot[0], rot[1], rot[2]))
                                   : glm::vec3(1.0f, 0.0f, 0.0f));

                // mirroring cause yeah...
                glm::mat4 model = glm::scale(glm::mat4(1.0f), glm::vec3(-1.0f, 1.0f, 1.0f));

                // placement of the figure based on the position and rotation of the card
                model = glm::translate(model, position);
                model = glm::rotate(model, angle, axis);

                

                float imageWidth = tracker.cardSizes[cardIndex].width;
                float imageHeight = tracker.cardSizes[cardIndex].height;

                float scaleX = physicalWidth / imageWidth;
                float scaleY = physicalHeight / imageHeight;

                // placing heart at the center of each contour of the card
                for (int j = 0; j < tracker.allContourCenters[cardIndex].size(); j++)
                {
                    // glm::mat4 contourModel = model;
                    Point2f center = tracker.allContourCenters[cardIndex][j];
                    float x = center.x * scaleX;
                    float y = center.y * scaleY;
                    // Create a separate model matrix for this heart
                    glm::mat4 contourModel = model;
                    // Translate to the contour center
                    contourModel = glm::translate(contourModel, glm::vec3(x, -y, 0.0f));
                    // Making the figure stand up instead of laying down by rotating
                    contourModel = glm::rotate(contourModel, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
                    // Resize figures
                    contourModel = glm::scale(contourModel, glm::vec3(0.8f));
                    // Upload the individual model matrix
                    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(contourModel));
                    // Draw the heart
                    glDrawArrays(GL_TRIANGLES, 0, vertices[cardSymbol].size());
                }
            }
        }

        int width, height;
        glfwGetWindowSize(window, &width, &height);
        glfwSetWindowSize(window, width, height);

        // Swap buffers
        glfwSwapBuffers(window);
        // as for events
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
    // Init a basic window
    if (!initWindow("magic card"))
    {
        return -1;
    }

    // Init GLAD
    int version = gladLoadGL(glfwGetProcAddress);
    if (version == 0)
    {
        printf("Failed to initialize OpenGL context\n");
        return -1;
    }

    // Ensure we can capture the escape key being pressed below
    glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);

    // Dark blue background
    glClearColor(0.0f, 0.0f, 0.4f, 0.0f);

    // Read our .obj file and load a 3D object

    //  loading all four figures
    filesystem::path projectPath(PROJECT_DIR);
    filesystem::path figurePath = projectPath / "Figures";
    vector<String> figures;
    glob((figurePath / "*.obj").string(), figures);

    int i = 0;
    vector<vector<glm::vec3>> all_vertices;
    vector<vector<glm::vec3>> all_normals;
    vector<vector<glm::vec2>> all_uvs;
    for (const auto &fig : figures)
    {
        vector<glm::vec3> vertices;
        vector<glm::vec3> normals;
        vector<glm::vec2> uvs;
        cout << "Processing figure: " << fig << endl;
        const char *figPathChar = fig.c_str();
        bool resOfObjLoad = loadOBJ(figPathChar, vertices, uvs, normals);
        i++;
        cout << "pushing into all vertices" << endl;
        all_vertices.push_back(vertices);
        all_normals.push_back(normals);
        all_uvs.push_back(uvs);
        if (resOfObjLoad)
        {
            cout << "YAY it worked for:" << fig << endl;
        }
    }

    // Do the actual rendering work
    renderLoop(all_vertices, all_normals);

    // Close OpenGL window and terminate GLFW
    glfwTerminate();

    return 0;
}
