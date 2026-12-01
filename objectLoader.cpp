#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <iostream> //std::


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


// Implemened using guide 
bool loadOBJ(const char *path, vector<vec3> &out_vertices, vector<vec2> &out_uvs, vector<vec3> &out_normals)
{

    vector<unsigned int> vertexIndices, uvIndices, normalIndices;
    vector<vec3> temp_vertices;
    vector<vec2> temp_uvs;
    vector<vec3> temp_normals;

    // loading the Obj file
    FILE *file = fopen(path, "r"); 

    if (file == NULL)
    {
        printf("failed to load that damn object file \n");
        return false;
    }

    // reading the file "until the end"
    cout << "starting to read the file "<< path << endl;
    while (1)
    {
        char lineHeader[128];
        int res = fscanf(file, "%s", lineHeader);
        if (res == EOF)
        {
            break;
        }
        // yoink the vertices
        if (strcmp(lineHeader, "v") == 0)
        {
            cout << "loading vertex" << endl;
            vec3 vertex;
            fscanf(file, "%f %f %f\n", &vertex.x, &vertex.y, &vertex.z);
            temp_vertices.push_back(vertex);
        }
        else if (strcmp(lineHeader, "vt") == 0)
        {
            cout << "loading uv" << endl;
            vec2 uv;
            fscanf(file, "%f %f\n", &uv.x, &uv.y);
            temp_uvs.push_back(uv);
        }
        else if (strcmp(lineHeader, "vn") == 0)
        {
            cout << "loading normal" << endl;
            vec3 normal;
            fscanf(file, "%f %f %f\n", &normal.x, &normal.y, &normal.z);
            temp_normals.push_back(normal);
        }
        else if (strcmp(lineHeader, "f") == 0)
        {
            cout << "loading fragments" << endl;
            // And now for the big boy.... *fragments*
            string vertex1, vertex2, vertex3;
            unsigned int vertexIndex[3], uvIndex[3], normalIndex[3];
            int matches = fscanf(file, "%d/%d/%d %d/%d/%d %d/%d/%d\n", &vertexIndex[0], &uvIndex[0], &normalIndex[0], &vertexIndex[1], &uvIndex[1], &normalIndex[1], &vertexIndex[2], &uvIndex[2], &normalIndex[2]);
            if (matches != 9)
            {
                printf("failed to read the file by the parser :( \n");
                return false;
            }
            for (int i = 0; i < 3; i++)
            {
                vertexIndices.push_back(vertexIndex[i]);
                uvIndices.push_back(uvIndex[i]);
                normalIndices.push_back(normalIndex[i]);
            }
        }
    }
    for (unsigned int i = 0; i < vertexIndices.size(); i++)
    {
        cout << "push back" << endl;

        unsigned int vertexIndex = vertexIndices[i];
        unsigned int normalIndex = normalIndices[i];
        vec3 vertex = temp_vertices[vertexIndex - 1];
        vec3 normals = temp_normals[normalIndex - 1];
        out_normals.push_back(normals);
        out_vertices.push_back(vertex);
    }
    cout << "finished reading"<< path << endl;

    fclose(file);
    return true;
}
